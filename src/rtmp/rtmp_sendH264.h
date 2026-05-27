#ifndef __RTMP_SENDH264_H__
#define __RTMP_SENDH264_H__

#include "librtmp/log.h"   
#include "hi_comm_venc.h"
#define START_CODE_LEN 4




/**
 * 初始化并连接到服务器
 *
 * @param url 服务器上对应webapp的地址
 *					
 * @成功则返回1 , 失败则返回0
 */ 
int RTMP264_Connect(const char* url);    
    

void Hisi_Send_RTMP(VENC_STREAM_S *pstStream);
/**
 * 断开连接，释放相关的资源。
 *
 */    
void RTMP264_Close();  




#endif

