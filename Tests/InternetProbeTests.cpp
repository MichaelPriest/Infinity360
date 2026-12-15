// Host test using the pinned XSDK ABI and simulated asynchronous DNS.
#define __XSDK__ 1
#define INFINITY_XSDK_HTTPS 1
#include "InternetProbe.h"
#include <cassert>
#include <cstring>
#include <thread>
static XNDNS answer{};
static int events=0,queries=0;
static bool ready=false;
extern "C" NTSTATUS NtCreateEvent(HANDLE* event,const OBJECT_ATTRIBUTES*,uint32_t,uint32_t){
    *event=42;++events;return 0;
}
extern "C" NTSTATUS NtClose(HANDLE event){assert(event==42);--events;return 0;}
extern "C" NTSTATUS NtWaitForSingleObjectEx(HANDLE,uint32_t,uint32_t,const int64_t* timeout){
    assert(*timeout==0);return ready?0:STATUS_TIMEOUT;
}
extern "C" int32_t NetDll_XNetDnsLookup(uint32_t,const char* host,HANDLE,XNDNS** data){
    assert(std::strcmp(host,"api.open-meteo.com")==0);
    *data=&answer;++queries;return 0;
}
extern "C" int32_t NetDll_XNetDnsRelease(uint32_t,XNDNS*){--queries;return 0;}
int main(int argc,char** argv){
    using namespace InfinityHttps;
    InternetProbe p;Status status;status.compiled=status.https=status.ssl=true;
    p.Start("",status);assert(!p.Running()&&!events);
    status.ca=true;
    p.Start("absent/",status);assert(!p.Running()&&!queries);
    p.Start("",status);assert(p.Running()&&!p.Tick());
    p.Cancel();assert(!p.Running()&&!queries&&!events);
    ready=true;
    p.Start("",status);assert(p.Tick()&&!p.Running()&&!queries&&!events);
    assert(p.Label().find("DNS")!=std::string::npos);
    answer.count=1;
    const unsigned char loopback[]={127,0,0,1};
    std::memcpy(answer.addresses,loopback,4);
    p.Start("",status);assert(p.Tick()&&p.Running());
    p.Cancel();assert(!p.Running()&&!queries&&!events);
    assert(InternetProbe::Result(CURLE_PEER_FAILED_VERIFICATION,0).find("TLS")!=std::string::npos);
    assert(InternetProbe::Result(CURLE_OK,405).find("HTTP 405")!=std::string::npos);
    if(argc==2){
        p.Start("",status);
        while(p.Running()){p.Tick();std::this_thread::sleep_for(std::chrono::milliseconds(5));}
        std::fprintf(stderr,"%s\n",p.Label().c_str());
        assert(p.Label().find(argv[1])!=std::string::npos);
    }
}
