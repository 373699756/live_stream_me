#ifdef LIVE_ENABLE
#include "H264LiveStreamSource.h"
#include "BasicUsageEnvironment.hh"
#include "GenericMediaServer.hh"
#include "Groupsock.hh"
#include "H264ServerMediaSubsession.h"
#include "live.h"
#include "liveMedia.hh"
#include "ringbuffer.h"

extern "C" {

static unsigned char sps[1024];
static unsigned char pps[1024];
static int sps_len = 0;
static int pps_len = 0;
static UsageEnvironment* env = nullptr;

int Hisi_Send_LIVE555_RTSP(VENC_STREAM_S *pstStream) {
    if (!pstStream || !pstStream->pstPack || pstStream->u32PackCount == 0) {
        return -1;
    }

    static unsigned char frame_data[H264_MAX_FRAME_SIZE];
    unsigned int frame_len = 0;
    unsigned long long frame_pts = 0;
    int is_key_frame = 0;

    for (uint32_t i = 0; i < pstStream->u32PackCount; i++) {
        VENC_PACK_S* pack = &pstStream->pstPack[i];
        uint32_t payload_len = pack->u32Len - pack->u32Offset;
        uint8_t* payload = pack->pu8Addr + pack->u32Offset;

        if (payload_len == 0 || !payload) {
            continue;
        }

        if (pack->DataType.enH264EType == H264E_NALU_SPS) {
            if (payload_len > sizeof(sps)) {
                return -3;
            }
            memcpy(sps, payload, payload_len);
            sps_len = payload_len;
            continue;
        }

        if (pack->DataType.enH264EType == H264E_NALU_PPS) {
            if (payload_len > sizeof(pps)) {
                return -4;
            }
            memcpy(pps, payload, payload_len);
            pps_len = payload_len;
            continue;
        }

        if (pack->DataType.enH264EType == H264E_NALU_SEI) {
            continue;
        }

        if (pack->DataType.enH264EType != H264E_NALU_IDRSLICE &&
            pack->DataType.enH264EType != H264E_NALU_PSLICE) {
            continue;
        }

        frame_pts = pack->u64PTS / 1000;

        if (pack->DataType.enH264EType == H264E_NALU_IDRSLICE) {
            is_key_frame = 1;
            if (sps_len > 0) {
                if (frame_len + (unsigned int)sps_len > H264_MAX_FRAME_SIZE) {
                    return -5;
                }
                memcpy(frame_data + frame_len, sps, sps_len);
                frame_len += sps_len;
            }
            if (pps_len > 0) {
                if (frame_len + (unsigned int)pps_len > H264_MAX_FRAME_SIZE) {
                    return -6;
                }
                memcpy(frame_data + frame_len, pps, pps_len);
                frame_len += pps_len;
            }
        }

        if (frame_len + payload_len > H264_MAX_FRAME_SIZE) {
            return -7;
        }
        memcpy(frame_data + frame_len, payload, payload_len);
        frame_len += payload_len;
    }

    if (frame_len == 0) {
        return 0;
    }

    if (ring_buffer_write_nal(&g_h264_ring_buf, frame_data, frame_len, frame_pts, is_key_frame) != 0) {
        return -8;
    }
    H264LiveStreamSource::signalAllSources();
    return 0;
}

int start_live555_rtsp_server(void) {
    if (ring_buffer_init(&g_h264_ring_buf) != 0) {
        printf("Failed to initialize ring buffer\n");
        return -1;
    }

    TaskScheduler* scheduler = BasicTaskScheduler::createNew();
    env = BasicUsageEnvironment::createNew(*scheduler);

    UserAuthenticationDatabase* authDB = NULL;
    RTSPServer* rtspServer = RTSPServer::createNew(*env, 554, authDB);
    if (rtspServer == NULL)  {
        printf("Failed to create RTSP server\n");
        return -1;
    }

    char const* descriptionString = "HiSilicon Camera Stream";
    char const* streamName = "live";
    ServerMediaSession* sms = ServerMediaSession::createNew(
        *env, streamName, streamName, descriptionString);

    sms->addSubsession(H264LiveServerMediaSubsession::createNew(*env));
    rtspServer->addServerMediaSession(sms);

    char* url = rtspServer->rtspURL(sms);
    printf("Live555 RTSP server started: %s\n", url);

    return 0;
}

int run_live555_event_loop(void) {
    env->taskScheduler().doEventLoop();
    printf("Live555 event loop ended\n");
    return 0;
}

}

#endif
