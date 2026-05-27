#ifndef __MEDIA_SERVER_H__
#define __MEDIA_SERVER_H__

#include "hi_comm_venc.h"

#ifdef __cplusplus
extern "C" {
#endif

void Hisi_Send_ZLMediaKit_Stream(VENC_STREAM_S *pstStream);

int media_server_init(void);

void stop_zlMediaKit_server(void);

#ifdef __cplusplus
}
#endif

#endif
