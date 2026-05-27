#ifndef GLOBAL_CONFIG_H
#define GLOBAL_CONFIG_H

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

#define RTSP_SERVER_PORT        554
#define RTSP_STREAM_NAME        "h264_stream"
#define HISI_VENC_CHN           0
#define H264_MAX_FRAME_SIZE     (1024 * 1024 * 2)
#define FRAME_SLOT_COUNT        32

typedef struct {
    unsigned char* data;
    unsigned int len;
    unsigned long long pts;
    unsigned long long sequence;
    int is_key_frame;
    int valid;
} H264_FrameSlot_t;

typedef struct {
    H264_FrameSlot_t slots[FRAME_SLOT_COUNT];
    int write_index;
    unsigned long long latest_sequence;
    pthread_mutex_t mutex;
} RingBuffer_t;

#ifdef __cplusplus
extern "C" {
#endif

int ring_buffer_init(RingBuffer_t* rb);
int ring_buffer_write_nal(RingBuffer_t* rb, const unsigned char* data,
                          unsigned int len, unsigned long long pts,
                          int is_key_frame);
int ring_buffer_read_frame(RingBuffer_t* rb, unsigned long long wanted_sequence,
                           unsigned char* out_data, unsigned int out_capacity,
                           unsigned int* out_len, unsigned long long* out_pts,
                           unsigned int* out_truncated_bytes,
                           unsigned long long* next_sequence);

#ifdef __cplusplus
}
#endif

extern RingBuffer_t g_h264_ring_buf;

#endif
