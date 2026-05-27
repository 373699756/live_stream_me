#include "ringbuffer.h"

RingBuffer_t g_h264_ring_buf;

static void free_slots(RingBuffer_t* rb, int count) {
    int i;

    for (i = 0; i < count; ++i) {
        free(rb->slots[i].data);
        rb->slots[i].data = NULL;
    }
}

static int sequence_to_index(unsigned long long sequence) {
    return (int)((sequence - 1) % FRAME_SLOT_COUNT);
}

int ring_buffer_init(RingBuffer_t* rb) {
    int i;

    if (!rb) {
        return -1;
    }

    memset(rb, 0, sizeof(*rb));
    pthread_mutex_init(&rb->mutex, NULL);

    for (i = 0; i < FRAME_SLOT_COUNT; ++i) {
        rb->slots[i].data = (unsigned char*)malloc(H264_MAX_FRAME_SIZE);
        if (!rb->slots[i].data) {
            free_slots(rb, i);
            pthread_mutex_destroy(&rb->mutex);
            return -2;
        }
    }

    return 0;
}

int ring_buffer_write_nal(RingBuffer_t* rb, const unsigned char* data,
                          unsigned int len, unsigned long long pts,
                          int is_key_frame) {
    H264_FrameSlot_t* slot;
    unsigned long long sequence;

    if (!rb || !data || len == 0) {
        return -1;
    }
    if (len > H264_MAX_FRAME_SIZE) {
        return -2;
    }

    pthread_mutex_lock(&rb->mutex);

    slot = &rb->slots[rb->write_index];
    memcpy(slot->data, data, len);

    sequence = rb->latest_sequence + 1;
    slot->len = len;
    slot->pts = pts;
    slot->sequence = sequence;
    slot->is_key_frame = is_key_frame;
    slot->valid = 1;

    rb->latest_sequence = sequence;

    rb->write_index = (rb->write_index + 1) % FRAME_SLOT_COUNT;
    pthread_mutex_unlock(&rb->mutex);
    return 0;
}

int ring_buffer_read_frame(RingBuffer_t* rb, unsigned long long wanted_sequence,
                           unsigned char* out_data, unsigned int out_capacity,
                           unsigned int* out_len, unsigned long long* out_pts,
                           unsigned int* out_truncated_bytes,
                           unsigned long long* next_sequence) {
    H264_FrameSlot_t* slot;
    unsigned long long oldest_sequence;
    unsigned long long sequence;
    unsigned long long scan_sequence;

    if (!rb || !out_data || !out_len || !out_pts) {
        return -1;
    }

    pthread_mutex_lock(&rb->mutex);

    if (rb->latest_sequence == 0) {
        pthread_mutex_unlock(&rb->mutex);
        return -2;
    }

    oldest_sequence = (rb->latest_sequence >= FRAME_SLOT_COUNT)
        ? (rb->latest_sequence - FRAME_SLOT_COUNT + 1)
        : 1;

    if (wanted_sequence == 0 || wanted_sequence < oldest_sequence) {
        sequence = oldest_sequence;
        for (scan_sequence = rb->latest_sequence; scan_sequence >= oldest_sequence; --scan_sequence) {
            slot = &rb->slots[sequence_to_index(scan_sequence)];
            if (slot->valid &&
                slot->sequence == scan_sequence &&
                slot->is_key_frame) {
                sequence = scan_sequence;
                break;
            }
            if (scan_sequence == oldest_sequence) {
                break;
            }
        }
    } else if (wanted_sequence > rb->latest_sequence) {
        pthread_mutex_unlock(&rb->mutex);
        return -2;
    } else {
        sequence = wanted_sequence;
    }

    slot = &rb->slots[sequence_to_index(sequence)];
    if (!slot->valid || slot->sequence != sequence) {
        pthread_mutex_unlock(&rb->mutex);
        return -2;
    }

    *out_len = (slot->len > out_capacity) ? out_capacity : slot->len;
    if (out_truncated_bytes) {
        *out_truncated_bytes = slot->len - *out_len;
    }

    memcpy(out_data, slot->data, *out_len);
    *out_pts = slot->pts;
    if (next_sequence) {
        *next_sequence = slot->sequence + 1;
    }

    pthread_mutex_unlock(&rb->mutex);
    return 0;
}
