#include "H264LiveStreamSource.h"

#ifdef LIVE_ENABLE
#include <algorithm>
#include <cstring>
#include "BasicUsageEnvironment.hh"
#include "Groupsock.hh"
#include "liveMedia.hh"

std::mutex H264LiveStreamSource::sRegistryMutex;
std::vector<H264LiveStreamSource*> H264LiveStreamSource::sSources;

H264LiveStreamSource* H264LiveStreamSource::createNew(UsageEnvironment& env) {
    return new H264LiveStreamSource(env);
}

H264LiveStreamSource::H264LiveStreamSource(UsageEnvironment& env)
    : FramedSource(env),
      mEventTriggerId(0),
      mNeedFrame(False),
      mNextSequence(0),
      mLastPts(0) {
    mEventTriggerId = envir().taskScheduler().createEventTrigger(onFrameEvent);

    std::lock_guard<std::mutex> lock(sRegistryMutex);
    sSources.push_back(this);
}

H264LiveStreamSource::~H264LiveStreamSource() {
    {
        std::lock_guard<std::mutex> lock(sRegistryMutex);
        auto it = std::find(sSources.begin(), sSources.end(), this);
        if (it != sSources.end()) {
            sSources.erase(it);
        }
    }

    if (mEventTriggerId != 0) {
        envir().taskScheduler().deleteEventTrigger(mEventTriggerId);
    }
}

void H264LiveStreamSource::signalAllSources() {
    std::vector<H264LiveStreamSource*> snapshot;
    {
        std::lock_guard<std::mutex> lock(sRegistryMutex);
        snapshot = sSources;
    }

    for (H264LiveStreamSource* source : snapshot) {
        if (source && source->mNeedFrame) {
            source->signalNewFrame();
        }
    }
}

void H264LiveStreamSource::doGetNextFrame() {
    mNeedFrame = True;
    deliverFrame();
}

void H264LiveStreamSource::onFrameEvent(void* clientData) {
    H264LiveStreamSource* source = static_cast<H264LiveStreamSource*>(clientData);
    if (source) {
        source->deliverFrame();
    }
}

void H264LiveStreamSource::signalNewFrame() {
    if (mEventTriggerId != 0) {
        envir().taskScheduler().triggerEvent(mEventTriggerId, this);
    }
}

void H264LiveStreamSource::deliverFrame() {
    unsigned int frame_len = 0;
    unsigned long long frame_pts = 0;
    unsigned int truncated_bytes = 0;
    if (!mNeedFrame || !isCurrentlyAwaitingData()) {
        return;
    }

    unsigned long long next_sequence = mNextSequence;
    int ret = ring_buffer_read_frame(&g_h264_ring_buf, mNextSequence,
                                     fTo, fMaxSize,
                                     &frame_len, &frame_pts, &truncated_bytes,
                                     &next_sequence);
    if (ret < 0) {
        return;
    }

    fFrameSize = frame_len;
    fNumTruncatedBytes = truncated_bytes;
    fPresentationTime.tv_sec = frame_pts / 1000000;
    fPresentationTime.tv_usec = frame_pts % 1000000;

    if (mLastPts != 0 && frame_pts > mLastPts) {
        unsigned long long delta = frame_pts - mLastPts;
        fDurationInMicroseconds = (delta >= 1000 && delta <= 1000000) ? (unsigned)delta : 33333;
    } else {
        fDurationInMicroseconds = 33333;
    }

    mLastPts = frame_pts;
    mNextSequence = next_sequence;
    mNeedFrame = False;

    FramedSource::afterGetting(this);
}

#endif
