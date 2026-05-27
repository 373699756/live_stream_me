#ifndef __SPS_DECODE_H__
#define __SPS_DECODE_H__


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

// 类型定义
typedef uint8_t  BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
typedef int32_t  SINT32;
typedef uint32_t UINT32;

// 错误代码定义
typedef enum {
    SPS_SUCCESS = 0,
    SPS_INVALID_PARAM = -1,
    SPS_INVALID_DATA = -2,
    SPS_NOT_SPS_NALU = -3,
    SPS_BUFFER_TOO_SMALL = -4,
    SPS_MEMORY_ERROR = -5
} SPS_RET_CODE;

// SPS 信息结构体
typedef struct {
    // 基本视频参数
    int width;
    int height;
    int fps;                // 帧率（如果VUI中存在）
    int fixed_frame_rate;   // 是否固定帧率
    
    // 编码参数
    int profile_idc;
    int level_idc;
    int chroma_format_idc;  // 色度格式：0=monochrome, 1=4:2:0, 2=4:2:2, 3=4:4:4
    int bit_depth_luma;     // 亮度位深
    int bit_depth_chroma;   // 色度位深
    
    // 帧相关参数
    int log2_max_frame_num;
    int pic_order_cnt_type;
    int log2_max_pic_order_cnt_lsb;
    
    // 参考帧参数
    int num_ref_frames;
    int gaps_in_frame_num_allowed;
    
    // 帧/场编码
    int frame_mbs_only_flag;
    int mb_adaptive_frame_field_flag;
    
    // 裁剪参数
    int frame_cropping_flag;
    int frame_crop_left;
    int frame_crop_right;
    int frame_crop_top;
    int frame_crop_bottom;
    
    // VUI 参数
    int vui_parameters_present;
    int aspect_ratio_idc;
    int sar_width;
    int sar_height;
    int video_format;
    int video_full_range;
    int colour_primaries;
    int transfer_characteristics;
    int matrix_coefficients;
    
    // 时间信息
    int timing_info_present;
    UINT32 num_units_in_tick;
    UINT32 time_scale;
    
    // 原始SPS信息
    int seq_parameter_set_id;
} SPS_INFO;

// 位流读取上下文
typedef struct {
    const BYTE* buffer;     // 数据缓冲区
    UINT32 buffer_len;      // 缓冲区长度（字节）
    UINT32 bit_offset;      // 当前位偏移
    UINT32 total_bits;      // 总位数
} BIT_STREAM;

/*
去掉前面4字节的起始位
*/
SPS_RET_CODE parse_h264_sps(const BYTE* sps_data, UINT32 sps_len, SPS_INFO* sps_info);
void print_sps_info(const SPS_INFO* sps);

#endif
