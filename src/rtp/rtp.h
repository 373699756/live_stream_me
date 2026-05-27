#ifndef __RTP_H__
#define __RTP_H__


#ifdef ORTP_ENABLE

#include <ortp/ortp.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/time.h>
#include <stdio.h>

#include "hi_comm_venc.h"


#define Y_PLOAD_TYPE 96 //H.264
#define MAX_RTP_PKT_LENGTH 1400 //大于MTU就需要分包
//#define DefaultTimestampIncrement 3600 //(90000/25)
#define DefaultTimestampIncrement 3000 //(90000/30) h264的采样率位90000HZ,这个是标准固定死的

#define REMOTE_IP "192.168.1.100"
#define REMOTE_PORT 8080

int rtpInit( const char *remote_ip, int remote_port);

void Hisi_Send_RTP(VENC_STREAM_S *pstStream);

#endif

#endif