#ifndef __H264_LIVE_SMS_HH__
#define __H264_LIVE_SMS_HH__
#ifdef LIVE_ENABLE
#include <OnDemandServerMediaSubsession.hh>

class H264LiveServerMediaSubsession : public OnDemandServerMediaSubsession {
public:
    static H264LiveServerMediaSubsession* createNew(UsageEnvironment& env);

protected:
    H264LiveServerMediaSubsession(UsageEnvironment& env);
    virtual ~H264LiveServerMediaSubsession();
protected:
    virtual FramedSource* createNewStreamSource(unsigned, unsigned&);
    virtual RTPSink* createNewRTPSink(Groupsock*, unsigned char, FramedSource*);
};
#endif
#endif