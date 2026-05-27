// librtmp_send264.c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdbool.h>

#include "librtmp/rtmp.h"   
#include "librtmp/amf.h"  
#include "sps_decoding.h"

#include "rtmp_sendH264.h"



//定义包头长度，RTMP_MAX_HEADER_SIZE=18
#define RTMP_HEAD_SIZE   (sizeof(RTMPPacket)+RTMP_MAX_HEADER_SIZE)
//存储Nal单元数据的buffer大小
#define BUFFER_SIZE 32768
//搜寻Nal单元时的一些标志
#define GOT_A_NAL_CROSS_BUFFER (BUFFER_SIZE+1)
#define GOT_A_NAL_INCLUDE_A_BUFFER (BUFFER_SIZE+2)
#define NO_MORE_BUFFER_TO_READ (BUFFER_SIZE+3)

/**
 * _NaluUnit
 * 内部结构体。该结构体主要用于存储和传递Nal单元的类型、大小和数据
 */ 
typedef struct _NaluUnit  
{  
	int type;  
    int size;  
	unsigned char *data;  
}NaluUnit;

/**
 * _RTMPMetadata
 * 内部结构体。该结构体主要用于存储和传递元数据信息
 */ 
typedef struct _RTMPMetadata  
{  
	// video, must be h264 type   
	unsigned int    nWidth;  
	unsigned int    nHeight;  
	unsigned int    nFrameRate;      
	unsigned int    nSpsLen;  
	unsigned char   *Sps;  
	unsigned int    nPpsLen;  
	unsigned char   *Pps;   
} RTMPMetadata,*LPRTMPMetadata;  

enum  
{  
	 VIDEO_CODECID_H264 = 7,  
};  


static RTMP* m_pRtmp;  
static RTMPMetadata metaData;


unsigned int tick = 0;  
unsigned int tick_gap = 0; 


// 全局变量声明
// static unsigned int  m_nFileBufSize; 
// static unsigned int  nalhead_pos;
// static unsigned char *m_pFileBuf;  
// static unsigned char *m_pFileBuf_tmp;
// static unsigned char* m_pFileBuf_tmp_old;	//used for realloc

/**
 * 初始化winsock
 *					
 * @成功则返回1 , 失败则返回0
 */ 
static int InitSockets()    
{    
	#ifdef WIN32     
		WORD version;    
		WSADATA wsaData;    
		version = MAKEWORD(1, 1);    
		return (WSAStartup(version, &wsaData) == 0);    
	#else     
		return TRUE;    
	#endif     
}

/**
 * 释放winsock
 */ 
static void CleanupSockets()
{    
	#ifdef WIN32     
		WSACleanup();    
	#endif     
}    

//网络字节序转换
char * put_byte( char *output, uint8_t nVal )    
{    
	output[0] = nVal;    
	return output+1;    
}   

char * put_be16(char *output, uint16_t nVal )    
{    
	output[1] = nVal & 0xff;    
	output[0] = nVal >> 8;    
	return output+2;    
}  

char * put_be24(char *output,uint32_t nVal )    
{    
	output[2] = nVal & 0xff;    
	output[1] = nVal >> 8;    
	output[0] = nVal >> 16;    
	return output+3;    
}    
char * put_be32(char *output, uint32_t nVal )    
{    
	output[3] = nVal & 0xff;    
	output[2] = nVal >> 8;    
	output[1] = nVal >> 16;    
	output[0] = nVal >> 24;    
	return output+4;    
}    

char *  put_be64( char *output, uint64_t nVal )    
{    
	output = put_be32(output, (unsigned int)(nVal >> 32));    
	output = put_be32(output, (unsigned int)nVal);    
	return output;    
}  

char * put_amf_string( char *c, const char *str )    
{    
	uint16_t len = strlen( str );    
	c=put_be16( c, len );    
	memcpy(c,str,len);    
	return c+len;    
}    

char * put_amf_double( char *c, double d )    
{    
	*c++ = AMF_NUMBER;  /* type: Number */    
	{    
		unsigned char *ci, *co;    
		ci = (unsigned char *)&d;    
		co = (unsigned char *)c;    
		co[0] = ci[7];    
		co[1] = ci[6];    
		co[2] = ci[5];    
		co[3] = ci[4];    
		co[4] = ci[3];    
		co[5] = ci[2];    
		co[6] = ci[1];    
		co[7] = ci[0];    
	}    
	return c+8;    
}  

/**
 * 初始化并连接到服务器
 *
 * @param url 服务器上对应webapp的地址
 *					
 * @成功则返回1 , 失败则返回0
 */ 
int RTMP264_Connect(const char* url)  
{  
	// nalhead_pos = 0;
	// m_nFileBufSize = BUFFER_SIZE;
	// m_pFileBuf = (unsigned char*)malloc(BUFFER_SIZE);
	// m_pFileBuf_tmp = (unsigned char*)malloc(BUFFER_SIZE);
	
	// if (m_pFileBuf == NULL || m_pFileBuf_tmp == NULL) {
	// 	return 0;
	// }
	
	InitSockets();  

	m_pRtmp = RTMP_Alloc();
	RTMP_Init(m_pRtmp);
	/*设置URL*/
	if (RTMP_SetupURL(m_pRtmp,(char*)url) == FALSE)
	{
		RTMP_Free(m_pRtmp);
		return false;
	}
	/*设置可写,即发布流,这个函数必须在连接前使用,否则无效*/
	RTMP_EnableWrite(m_pRtmp);
	/*连接服务器*/
	if (RTMP_Connect(m_pRtmp, NULL) == FALSE) 
	{
		RTMP_Free(m_pRtmp);
		return false;
	} 

	/*连接流*/
	if (RTMP_ConnectStream(m_pRtmp,0) == FALSE)
	{
		RTMP_Close(m_pRtmp);
		RTMP_Free(m_pRtmp);
		return false;
	}
	return true;  
}  

/**
 * 断开连接，释放相关的资源。
 */    
void RTMP264_Close()  
{  
	if(m_pRtmp)  
	{  
		RTMP_Close(m_pRtmp);  
		RTMP_Free(m_pRtmp);  
		m_pRtmp = NULL;  
	}  
	CleanupSockets();   
	// if (m_pFileBuf != NULL)
	// {  
	// 	free(m_pFileBuf);
	// 	m_pFileBuf = NULL;
	// }  
	// if (m_pFileBuf_tmp != NULL)
	// {  
	// 	free(m_pFileBuf_tmp);
	// 	m_pFileBuf_tmp = NULL;
	// }
} 

/**
 * 发送RTMP数据包
 *
 * @param nPacketType 数据类型
 * @param data 存储数据内容
 * @param size 数据大小
 * @param nTimestamp 当前包的时间戳
 *
 * @成功则返回 1 , 失败则返回0
 */
int SendPacket(unsigned int nPacketType,unsigned char *data,unsigned int size,unsigned int nTimestamp)  
{  
	RTMPPacket* packet;
	/*分配包内存和初始化,len为包体长度*/
	packet = (RTMPPacket *)malloc(RTMP_HEAD_SIZE + size);
	if (packet == NULL) {
		return 0;
	}
	
	memset(packet, 0, RTMP_HEAD_SIZE);
	/*包体内存*/
	packet->m_body = (char *)packet + RTMP_HEAD_SIZE;
	packet->m_nBodySize = size;
	memcpy(packet->m_body, data, size);
	packet->m_hasAbsTimestamp = 0;
	packet->m_packetType = nPacketType; /*此处为类型有两种一种是音频,一种是视频*/
	packet->m_nInfoField2 = m_pRtmp->m_stream_id;
	packet->m_nChannel = 0x04;

	packet->m_headerType = RTMP_PACKET_SIZE_LARGE;
	if (RTMP_PACKET_TYPE_AUDIO == nPacketType && size != 4)
	{
		packet->m_headerType = RTMP_PACKET_SIZE_MEDIUM;
	}
	packet->m_nTimeStamp = nTimestamp;
	/*发送*/
	int nRet = 0;
	if (RTMP_IsConnected(m_pRtmp))
	{
		nRet = RTMP_SendPacket(m_pRtmp,packet,TRUE); /*TRUE为放进发送队列,FALSE是不放进发送队列,直接发送*/
	}
	/*释放内存*/
	free(packet);
	return nRet;  
}  

/**
 * 发送视频的sps和pps信息
 *
 * @param pps 存储视频的pps信息
 * @param pps_len 视频的pps信息长度
 * @param sps 存储视频的pps信息
 * @param sps_len 视频的sps信息长度
 *
 * @成功则返回 1 , 失败则返回0
 */
int SendVideoSpsPps(unsigned char *pps,int pps_len,unsigned char * sps,int sps_len)
{
	RTMPPacket *packet = NULL; //rtmp包结构
	unsigned char *body = NULL;
	int i;
	packet = (RTMPPacket *)malloc(RTMP_HEAD_SIZE + 1024);
	if (packet == NULL) {
		return 0;
	}
	
	memset(packet, 0, RTMP_HEAD_SIZE + 1024);
	packet->m_body = (char *)packet + RTMP_HEAD_SIZE;
	body = (unsigned char *)packet->m_body;
	i = 0;
	body[i++] = 0x17;
	body[i++] = 0x00;

	body[i++] = 0x00;
	body[i++] = 0x00;
	body[i++] = 0x00;

	/*AVCDecoderConfigurationRecord*/
	body[i++] = 0x01;
	body[i++] = sps[1];
	body[i++] = sps[2];
	body[i++] = sps[3];
	body[i++] = 0xff;

	/*sps*/
	body[i++]   = 0xe1;
	body[i++] = (sps_len >> 8) & 0xff;
	body[i++] = sps_len & 0xff;
	memcpy(&body[i], sps, sps_len);
	i +=  sps_len;

	/*pps*/
	body[i++]   = 0x01;
	body[i++] = (pps_len >> 8) & 0xff;
	body[i++] = (pps_len) & 0xff;
	memcpy(&body[i], pps, pps_len);
	i +=  pps_len;

	packet->m_packetType = RTMP_PACKET_TYPE_VIDEO;
	packet->m_nBodySize = i;
	packet->m_nChannel = 0x04;
	packet->m_nTimeStamp = 0;
	packet->m_hasAbsTimestamp = 0;
	packet->m_headerType = RTMP_PACKET_SIZE_MEDIUM;
	packet->m_nInfoField2 = m_pRtmp->m_stream_id;

	/*调用发送接口*/
	int nRet = RTMP_SendPacket(m_pRtmp,packet,TRUE);
	free(packet);    //
	return nRet;
}

/**
 * 发送H264数据帧
 *
 * @param data 存储数据帧内容
 * @param size 数据帧的大小
 * @param bIsKeyFrame 记录该帧是否为关键帧
 * @param nTimeStamp 当前帧的时间戳
 *
 * @成功则返回 1 , 失败则返回0
 */
int SendH264Packet(unsigned char *data,unsigned int size,int bIsKeyFrame,unsigned int nTimeStamp)  
{  
	if(data == NULL && size<11){  
		return false;  
	}  

	unsigned char *body = (unsigned char*)malloc(size + 9);  
	if (body == NULL) {
		return 0;
	}
	
	memset(body, 0, size + 9);

	int i = 0; 
	if(bIsKeyFrame){  
		body[i++] = 0x17; // 1:Iframe  7:AVC   
		body[i++] = 0x01; // AVC NALU   
		body[i++] = 0x00;  
		body[i++] = 0x00;  
		body[i++] = 0x00;  

		// NALU size   
		body[i++] = (size >> 24) & 0xff;  
		body[i++] = (size >> 16) & 0xff;  
		body[i++] = (size >> 8) & 0xff;  
		body[i++] = size & 0xff;
		// NALU data   
		memcpy(&body[i], data, size);  

		SendVideoSpsPps(metaData.Pps, metaData.nPpsLen, metaData.Sps, metaData.nSpsLen);

		free(metaData.Pps);
		free(metaData.Sps);
		
	} else {  
		body[i++] = 0x27; // 2:Pframe  7:AVC   
		body[i++] = 0x01; // AVC NALU   
		body[i++] = 0x00;  
		body[i++] = 0x00;  
		body[i++] = 0x00;  

		// NALU size   
		body[i++] = (size >> 24) & 0xff;  
		body[i++] = (size >> 16) & 0xff;  
		body[i++] = (size >> 8) & 0xff;  
		body[i++] = size & 0xff;
		// NALU data   
		memcpy(&body[i], data, size);  
	}  
	
	int bRet = SendPacket(RTMP_PACKET_TYPE_VIDEO, body, i + size, nTimeStamp);  
	free(body);  
	return bRet;  
} 



void Hisi_Send_RTMP(VENC_STREAM_S *pstStream)
{
	// RTMPMetadata metaData;

	for (uint32_t i = 0; i < pstStream->u32PackCount; i++)
	{
		// printf("pstStream->u32PackCount = %d, pstStream->pstPack[%d].DataType.enH264EType = %d, len=%d, offset=%d\n",
		// 						pstStream->u32PackCount,  i, pstStream->pstPack[i].DataType.enH264EType,
		// 						pstStream->pstPack[i].u32Len, pstStream->pstPack[i].u32Offset);
		if(pstStream->pstPack[i].DataType.enH264EType == H264E_NALU_SPS)
		{
			memset(&metaData, 0, sizeof(RTMPMetadata));
			uint32_t spslen = pstStream->pstPack[i].u32Len - pstStream->pstPack[i].u32Offset - START_CODE_LEN;
			uint8_t* pH254SpsBuffer = pstStream->pstPack[i].pu8Addr + pstStream->pstPack[i].u32Offset + START_CODE_LEN;

			metaData.nSpsLen = spslen;
			metaData.Sps = (unsigned char*)malloc(metaData.nSpsLen);
			memcpy(metaData.Sps, pH254SpsBuffer, spslen);

			// 解码SPS,获取视频图像宽、高信息   
			// int width = 0,
			// int height = 0, 
			// int fps=0;  
			// h264_decode_sps(metaData.Sps, metaData.nSpsLen, &width, &height, &fps);  
			SPS_INFO sps_info;
    		SPS_RET_CODE ret = parse_h264_sps(metaData.Sps, metaData.nSpsLen, &sps_info);

			if (ret == SPS_SUCCESS) {
				print_sps_info(&sps_info);
			} else {
				printf("解析失败，错误代码: %d\n", ret);
				return;
			}

			// printf("h264_decode_sps w=%d, h=%d,fps=%d\n", width, height, fps);
			if(sps_info.fps)
				metaData.nFrameRate = sps_info.fps; 
			else
				metaData.nFrameRate = 25;

			tick_gap = 1000/metaData.nFrameRate; 
			continue;
		}
		else if(pstStream->pstPack[i].DataType.enH264EType == H264E_NALU_PPS)
		{

			uint32_t ppslen = pstStream->pstPack[i].u32Len - pstStream->pstPack[i].u32Offset - START_CODE_LEN;
			uint8_t* pH254PpsBuffer = pstStream->pstPack[i].pu8Addr + pstStream->pstPack[i].u32Offset + START_CODE_LEN;

			metaData.nPpsLen = ppslen;
			metaData.Pps = (unsigned char*)malloc(ppslen);
			memcpy(metaData.Pps, pH254PpsBuffer, ppslen);
			continue;
		}
		else if (pstStream->pstPack[i].DataType.enH264EType == H264E_NALU_SEI)
		{
			continue;   //这个sei忽略掉
		}
		else if ((pstStream->pstPack[i].DataType.enH264EType == H264E_NALU_IDRSLICE )
		    || (pstStream->pstPack[i].DataType.enH264EType == H264E_NALU_PSLICE))
		{

			uint8_t* pH254Buffer = pstStream->pstPack[i].pu8Addr + pstStream->pstPack[i].u32Offset;
			uint32_t H254_Size = pstStream->pstPack[i].u32Len - pstStream->pstPack[i].u32Offset ;
			if (H254_Size > START_CODE_LEN)
			{
				int nalu_type = pH254Buffer[START_CODE_LEN] & 0x1f; 
				int bKeyframe  = (nalu_type == 0x05) ? TRUE : FALSE;
				
				tick += tick_gap;
				// printf("bKeyframe = %d, tick=%d\n", bKeyframe, tick);
				SendH264Packet(pH254Buffer + START_CODE_LEN ,H254_Size - START_CODE_LEN, bKeyframe, tick);
			}
		}
	}
}