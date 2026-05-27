
 
#ifndef __LIVE_H__
#define __LIVE_H__

#include "hi_comm_venc.h"
// C 接口函数，用于从 C 代码启动 RTSP 服务器
#ifdef __cplusplus
extern "C" {
#endif

int Hisi_Send_LIVE555_RTSP(VENC_STREAM_S *pstStream);
int start_live555_rtsp_server(void);
int run_live555_event_loop(void);

#ifdef __cplusplus
}
#endif


#endif