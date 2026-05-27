#ifndef __H264_LIVE_STREAM_SOURCE_H__
#define __H264_LIVE_STREAM_SOURCE_H__

#include "ringbuffer.h"

#ifdef LIVE_ENABLE
#include <mutex>
#include <vector>
#include "FramedSource.hh"

class H264LiveStreamSource : public FramedSource {
public:
    static H264LiveStreamSource* createNew(UsageEnvironment& env);
    static void signalAllSources();

protected:
    H264LiveStreamSource(UsageEnvironment& env);
    ~H264LiveStreamSource() override;

    void doGetNextFrame() override;

private:
    static void onFrameEvent(void* clientData);
    void signalNewFrame();
    void deliverFrame();

private:
    EventTriggerId mEventTriggerId;
    Boolean mNeedFrame;
    unsigned long long mNextSequence;
    unsigned long long mLastPts;

    static std::mutex sRegistryMutex;
    static std::vector<H264LiveStreamSource*> sSources;
};

#endif
#endif
