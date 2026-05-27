#ifdef LIVE_ENABLE

#include "H264ServerMediaSubsession.h"
#include "H264LiveStreamSource.h"
#include "live.h"
#include <H264VideoRTPSink.hh>
#include <H264VideoStreamFramer.hh>
#include <MultiFramedRTPSink.hh>
#include <GroupsockHelper.hh>

H264LiveServerMediaSubsession*
H264LiveServerMediaSubsession::createNew(UsageEnvironment& env) {
    return new H264LiveServerMediaSubsession(env);
}

H264LiveServerMediaSubsession::H264LiveServerMediaSubsession(UsageEnvironment& env)
    : OnDemandServerMediaSubsession(env, False) {}

H264LiveServerMediaSubsession::~H264LiveServerMediaSubsession() {
}

FramedSource* H264LiveServerMediaSubsession::createNewStreamSource(unsigned, unsigned& estBitrate) {
    estBitrate = 4096;

    FramedSource* source = H264LiveStreamSource::createNew(envir());
    return H264VideoStreamFramer::createNew(envir(), source);
}

RTPSink* H264LiveServerMediaSubsession::createNewRTPSink(
    Groupsock* rtpGroupsock,
    unsigned char pt,
    FramedSource*) {
    OutPacketBuffer::maxSize = 600000;
    increaseSendBufferTo(envir(), rtpGroupsock->socketNum(), 512 * 1024);

    RTPSink* rtpSink = H264VideoRTPSink::createNew(envir(), rtpGroupsock, pt);
    static_cast<MultiFramedRTPSink*>(rtpSink)->setPacketSizes(1450, 1448);

    return rtpSink;
}

#endif
