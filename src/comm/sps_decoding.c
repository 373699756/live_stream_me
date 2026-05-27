/**
 * h264_sps_parser.c
 * 增强版 H.264 SPS 解析器
 * 支持：解析视频尺寸、帧率、配置文件等完整 SPS 信息
 */


#include "sps_decoding.h"


/**
 * 初始化位流读取器
 */
static BIT_STREAM* bit_stream_init(const BYTE* buffer, UINT32 len) {
    if (!buffer || len == 0) {
        return NULL;
    }
    
    BIT_STREAM* bs = (BIT_STREAM*)malloc(sizeof(BIT_STREAM));
    if (!bs) {
        return NULL;
    }
    
    bs->buffer = buffer;
    bs->buffer_len = len;
    bs->bit_offset = 0;
    bs->total_bits = len * 8;
    
    return bs;
}

/**
 * 释放位流读取器
 */
static void bit_stream_free(BIT_STREAM* bs) {
    if (bs) {
        free(bs);
    }
}

/**
 * 检查是否有足够的位可读
 */
static int bit_stream_available(const BIT_STREAM* bs, UINT32 bits) {
    if (!bs) {
        return 0;
    }
    return (bs->bit_offset + bits) <= bs->total_bits;
}

/**
 * 读取单个位
 */
static int bit_stream_read_bit(BIT_STREAM* bs) {
    if (!bs || !bit_stream_available(bs, 1)) {
        return 0;
    }
    
    UINT32 byte_pos = bs->bit_offset >> 3;
    UINT32 bit_pos = 7 - (bs->bit_offset & 0x07);
    int bit = (bs->buffer[byte_pos] >> bit_pos) & 0x01;
    
    bs->bit_offset++;
    return bit;
}

/**
 * 读取指定位数的无符号整数
 */
static UINT32 bit_stream_read_bits(BIT_STREAM* bs, UINT32 n) {
    if (n == 0 || n > 32 || !bs || !bit_stream_available(bs, n)) {
        return 0;
    }
    
    UINT32 value = 0;
    for (UINT32 i = 0; i < n; i++) {
        value = (value << 1) | bit_stream_read_bit(bs);
    }
    return value;
}

/**
 * 读取无符号指数哥伦布编码 (ue(v))
 */
static UINT32 bit_stream_read_ue(BIT_STREAM* bs) {
    if (!bs) {
        return 0;
    }
    
    int leading_zero_bits = -1;
    int b = 0;
    
    // 统计前导0
    do {
        b = bit_stream_read_bit(bs);
        leading_zero_bits++;
    } while (b == 0);
    
    // 读取剩余位
    UINT32 value = (1U << leading_zero_bits) - 1;
    value += bit_stream_read_bits(bs, leading_zero_bits);
    
    return value;
}

/**
 * 读取有符号指数哥伦布编码 (se(v))
 */
static SINT32 bit_stream_read_se(BIT_STREAM* bs) {
    if (!bs) {
        return 0;
    }
    
    UINT32 ue_val = bit_stream_read_ue(bs);
    SINT32 k = (SINT32)ue_val;
    
    // 公式: se(v) = (-1)^(k+1) * ceil(k/2)
    SINT32 se_val = ((k + 1) >> 1);
    if ((ue_val & 1) == 0) {
        se_val = -se_val;
    }
    
    return se_val;
}

/**
 * 去除 H.264 防竞争字节 (0x000003)
 * 返回处理后的数据长度
 */
static UINT32 remove_emulation_prevention(const BYTE* src, UINT32 src_len, 
                                          BYTE* dst, UINT32 dst_capacity) {
    if (!src || !dst || src_len < 3 || dst_capacity < src_len) {
        return 0;
    }
    
    UINT32 dst_len = 0;
    for (UINT32 i = 0; i < src_len; i++) {
        if (i + 2 < src_len && 
            src[i] == 0x00 && 
            src[i + 1] == 0x00 && 
            src[i + 2] == 0x03) {
            // 复制前两个0x00
            if (dst_len + 2 <= dst_capacity) {
                dst[dst_len++] = 0x00;
                dst[dst_len++] = 0x00;
            }
            i += 2;  // 跳过三个字节
        } else {
            if (dst_len < dst_capacity) {
                dst[dst_len++] = src[i];
            }
        }
    }
    
    return dst_len;
}

/**
 * 解析 H.264 SPS 的 VUI 参数
 */
static void parse_vui_parameters(BIT_STREAM* bs, SPS_INFO* sps) {
    if (!bs || !sps) {
        return;
    }
    sps->aspect_ratio_idc = 0;
    
    int aspect_ratio_info_present = bit_stream_read_bit(bs);
    if (aspect_ratio_info_present) {
        sps->aspect_ratio_idc = bit_stream_read_bits(bs, 8);
        if (sps->aspect_ratio_idc == 255) {  // Extended_SAR
            sps->sar_width = bit_stream_read_bits(bs, 16);
            sps->sar_height = bit_stream_read_bits(bs, 16);
        }
    }
    
    int overscan_info_present = bit_stream_read_bit(bs);
    if (overscan_info_present) {
        bit_stream_read_bit(bs);  // overscan_appropriate_flag
    }
    
    int video_signal_type_present = bit_stream_read_bit(bs);
    if (video_signal_type_present) {
        sps->video_format = bit_stream_read_bits(bs, 3);
        sps->video_full_range = bit_stream_read_bit(bs);
        int colour_description_present = bit_stream_read_bit(bs);
        if (colour_description_present) {
            sps->colour_primaries = bit_stream_read_bits(bs, 8);
            sps->transfer_characteristics = bit_stream_read_bits(bs, 8);
            sps->matrix_coefficients = bit_stream_read_bits(bs, 8);
        }
    }
    
    int chroma_loc_info_present = bit_stream_read_bit(bs);
    if (chroma_loc_info_present) {
        bit_stream_read_ue(bs);  // chroma_sample_loc_type_top_field
        bit_stream_read_ue(bs);  // chroma_sample_loc_type_bottom_field
    }
    
    sps->timing_info_present = bit_stream_read_bit(bs);
    if (sps->timing_info_present) {
        sps->num_units_in_tick = bit_stream_read_bits(bs, 32);
        sps->time_scale = bit_stream_read_bits(bs, 32);
        sps->fixed_frame_rate = bit_stream_read_bit(bs);
        
        if (sps->num_units_in_tick > 0 && sps->time_scale > 0) {
            sps->fps = sps->time_scale / (2 * sps->num_units_in_tick);
        }
    }
    
    // 继续解析其他VUI参数...
    // 这里可以添加对NAL HRD参数、VCL HRD参数等的解析
}

/**
 * 解析 H.264 SPS 的主要函数
 * 返回: 成功返回0，失败返回负值错误代码
 */
SPS_RET_CODE parse_h264_sps(const BYTE* sps_data, UINT32 sps_len, SPS_INFO* sps_info) {
    if (!sps_data || sps_len < 4 || !sps_info) {
        return SPS_INVALID_PARAM;
    }
    
    // 初始化输出结构
    memset(sps_info, 0, sizeof(SPS_INFO));
    
    // 去除防竞争字节
    BYTE* clean_buffer = (BYTE*)malloc(sps_len);
    if (!clean_buffer) {
        return SPS_MEMORY_ERROR;
    }
    
    UINT32 clean_len = remove_emulation_prevention(sps_data, sps_len, 
                                                  clean_buffer, sps_len);
    if (clean_len < 4) {
        free(clean_buffer);
        return SPS_INVALID_DATA;
    }
    
    // 初始化位流读取器
    BIT_STREAM* bs = bit_stream_init(clean_buffer, clean_len);
    if (!bs) {
        free(clean_buffer);
        return SPS_MEMORY_ERROR;
    }
    
    // 解析NAL头
    int forbidden_zero_bit = bit_stream_read_bit(bs);
    (void)bit_stream_read_bits(bs, 2);  // nal_ref_idc
    int nal_unit_type = (int)bit_stream_read_bits(bs, 5);
    
    if (forbidden_zero_bit != 0) {
        bit_stream_free(bs);
        free(clean_buffer);
        return SPS_INVALID_DATA;
    }
    
    if (nal_unit_type != 7) {  // 7 = SPS
        bit_stream_free(bs);
        free(clean_buffer);
        return SPS_NOT_SPS_NALU;
    }
    
    // 解析SPS主体
    sps_info->profile_idc = bit_stream_read_bits(bs, 8);
    
    // 约束标志
    bit_stream_read_bit(bs);  // constraint_set0_flag
    bit_stream_read_bit(bs);  // constraint_set1_flag
    bit_stream_read_bit(bs);  // constraint_set2_flag
    bit_stream_read_bit(bs);  // constraint_set3_flag
    
    // 保留位
    bit_stream_read_bits(bs, 4);  // reserved_zero_4bits
    
    sps_info->level_idc = bit_stream_read_bits(bs, 8);
    sps_info->seq_parameter_set_id = bit_stream_read_ue(bs);
    
    // 处理高级配置文件
    if (sps_info->profile_idc == 100 || sps_info->profile_idc == 110 ||
        sps_info->profile_idc == 122 || sps_info->profile_idc == 144) {
        
        sps_info->chroma_format_idc = bit_stream_read_ue(bs);
        if (sps_info->chroma_format_idc == 3) {
            bit_stream_read_bit(bs);  // residual_colour_transform_flag
        }
        
        int bit_depth_luma_minus8 = bit_stream_read_ue(bs);
        int bit_depth_chroma_minus8 = bit_stream_read_ue(bs);
        sps_info->bit_depth_luma = bit_depth_luma_minus8 + 8;
        sps_info->bit_depth_chroma = bit_depth_chroma_minus8 + 8;
        
        bit_stream_read_bit(bs);  // qpprime_y_zero_transform_bypass_flag
        int seq_scaling_matrix_present = bit_stream_read_bit(bs);
        
        if (seq_scaling_matrix_present) {
            for (int i = 0; i < 8; i++) {
                (void)bit_stream_read_bit(bs);
            }
        }
    } else {
        sps_info->chroma_format_idc = 1;  // 默认4:2:0
        sps_info->bit_depth_luma = 8;
        sps_info->bit_depth_chroma = 8;
    }
    
    // 帧相关参数
    int log2_max_frame_num_minus4 = bit_stream_read_ue(bs);
    sps_info->log2_max_frame_num = log2_max_frame_num_minus4 + 4;
    
    sps_info->pic_order_cnt_type = bit_stream_read_ue(bs);
    if (sps_info->pic_order_cnt_type == 0) {
        int log2_max_pic_order_cnt_lsb_minus4 = bit_stream_read_ue(bs);
        sps_info->log2_max_pic_order_cnt_lsb = log2_max_pic_order_cnt_lsb_minus4 + 4;
    } else if (sps_info->pic_order_cnt_type == 1) {
        bit_stream_read_bit(bs);  // delta_pic_order_always_zero_flag
        bit_stream_read_se(bs);   // offset_for_non_ref_pic
        bit_stream_read_se(bs);   // offset_for_top_to_bottom_field
        
        int num_ref_frames_in_pic_order_cnt_cycle = bit_stream_read_ue(bs);
        for (int i = 0; i < num_ref_frames_in_pic_order_cnt_cycle; i++) {
            bit_stream_read_se(bs);  // offset_for_ref_frame[i]
        }
    }
    
    sps_info->num_ref_frames = bit_stream_read_ue(bs);
    sps_info->gaps_in_frame_num_allowed = bit_stream_read_bit(bs);
    
    // 解析图像尺寸
    int pic_width_in_mbs_minus1 = bit_stream_read_ue(bs);
    int pic_height_in_map_units_minus1 = bit_stream_read_ue(bs);
    
    sps_info->width = (pic_width_in_mbs_minus1 + 1) * 16;
    sps_info->height = (pic_height_in_map_units_minus1 + 1) * 16;
    
    sps_info->frame_mbs_only_flag = bit_stream_read_bit(bs);
    if (!sps_info->frame_mbs_only_flag) {
        sps_info->mb_adaptive_frame_field_flag = bit_stream_read_bit(bs);
    }
    
    bit_stream_read_bit(bs);  // direct_8x8_inference_flag
    
    sps_info->frame_cropping_flag = bit_stream_read_bit(bs);
    if (sps_info->frame_cropping_flag) {
        sps_info->frame_crop_left = bit_stream_read_ue(bs);
        sps_info->frame_crop_right = bit_stream_read_ue(bs);
        sps_info->frame_crop_top = bit_stream_read_ue(bs);
        sps_info->frame_crop_bottom = bit_stream_read_ue(bs);
        
        // 应用裁剪
        int crop_unit_x = 2;  // 亮度样本
        int crop_unit_y = 2 * (2 - sps_info->frame_mbs_only_flag);
        
        if (sps_info->chroma_format_idc == 1) {  // 4:2:0
            crop_unit_x = 2;
            crop_unit_y = 2 * (2 - sps_info->frame_mbs_only_flag);
        } else if (sps_info->chroma_format_idc == 2) {  // 4:2:2
            crop_unit_x = 2;
            crop_unit_y = 2 - sps_info->frame_mbs_only_flag;
        } else {  // 4:4:4 或单色
            crop_unit_x = 1;
            crop_unit_y = 2 - sps_info->frame_mbs_only_flag;
        }
        
        sps_info->width -= (sps_info->frame_crop_left + sps_info->frame_crop_right) * crop_unit_x;
        sps_info->height -= (sps_info->frame_crop_top + sps_info->frame_crop_bottom) * crop_unit_y;
    }
    
    sps_info->vui_parameters_present = bit_stream_read_bit(bs);
    if (sps_info->vui_parameters_present) {
        parse_vui_parameters(bs, sps_info);
    }
    
    // 清理资源
    bit_stream_free(bs);
    free(clean_buffer);
    
    return SPS_SUCCESS;
}

/**
 * 打印 SPS 信息
 */
void print_sps_info(const SPS_INFO* sps) {
    if (!sps) return;
    
    printf("\n========== H.264 SPS 信息 ==========\n");
    printf("视频尺寸:     %d x %d\n", sps->width, sps->height);
    
    if (sps->fps > 0) {
        printf("帧率:         %d fps\n", sps->fps);
    }
    printf("fixed_frame_rate = %d\n", sps->fixed_frame_rate);
    
    printf("配置文件:     %d (", sps->profile_idc);
    switch (sps->profile_idc) {
        case 66:  printf("Baseline"); break;
        case 77:  printf("Main"); break;
        case 88:  printf("Extended"); break;
        case 100: printf("High"); break;
        case 110: printf("High 10"); break;
        case 122: printf("High 4:2:2"); break;
        case 144: printf("High 4:4:4"); break;
        default:  printf("未知"); break;
    }
    printf(")\n");
    
    printf("级别:         %d\n", sps->level_idc);
    printf("色度格式:     %d ", sps->chroma_format_idc);
    switch (sps->chroma_format_idc) {
        case 0: printf("(单色)"); break;
        case 1: printf("(4:2:0)"); break;
        case 2: printf("(4:2:2)"); break;
        case 3: printf("(4:4:4)"); break;
    }
    printf("\n");
    
    printf("位深:         Y:%dbit, C:%dbit\n", 
           sps->bit_depth_luma, sps->bit_depth_chroma);
    
    if (sps->frame_cropping_flag) {
        printf("裁剪参数:     L:%d, R:%d, T:%d, B:%d\n",
               sps->frame_crop_left, sps->frame_crop_right,
               sps->frame_crop_top, sps->frame_crop_bottom);
    }
    
    if (sps->vui_parameters_present) {
        printf("VUI参数:      存在\n");
        if (sps->aspect_ratio_idc > 0 && sps->aspect_ratio_idc <= 16) {
            const char* aspect_ratios[] = {
                "", "1:1", "12:11", "10:11", "16:11", "40:33",
                "24:11", "20:11", "32:11", "80:33", "18:11",
                "15:11", "64:33", "160:99", "4:3", "3:2", "2:1"
            };
            printf("宽高比:       %s\n", aspect_ratios[sps->aspect_ratio_idc]);
        } else if (sps->aspect_ratio_idc == 255) {
            printf("宽高比:       %d:%d\n", sps->sar_width, sps->sar_height);
        }
    }
    
    printf("=====================================\n");
}

