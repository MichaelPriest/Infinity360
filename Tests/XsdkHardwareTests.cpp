// Host-only ABI simulation. These mocks never issue console commands.
#define __XSDK__ 1
#define INFINITY_EXPERIMENTAL_POWER 1
#define INFINITY_EXPERIMENTAL_SMC_READ 1
#include "../Platform/Xbox360/ConsolePower.h"
#include "../Platform/Xbox360/ThermalTelemetry.h"
#include <cassert>
static unsigned requested=0;
extern "C" void HalReturnToFirmware(unsigned routine){requested=routine;}
extern "C" void HalSendSMCMessage(void* input,void* output){
    auto* request=static_cast<unsigned char*>(input);
    auto* reply=static_cast<unsigned char*>(output);
    assert(request[0]==7);
    for(int i=1;i<16;++i)assert(!request[i]);
    reply[0]=7;
    for(int i=0;i<4;++i)reply[2+2*i]=60+i;
}
int main(){
    assert(ThermalTelemetry::Supported()&&ConsolePower::Supported());
    const auto sample=ThermalTelemetry::Read();
    assert(sample.state==ThermalTelemetry::Valid&&sample.raw[0]==60*256);
    ConsolePower::Confirmation c;
    for(auto action:{ConsolePower::Shutdown,ConsolePower::Reboot}){
        requested=0;
        c.Select(action);
        assert(c.Accept(true,false)==ConsolePower::Armed);
        assert(c.Accept(true,true)==ConsolePower::Busy&&!c.armed&&!requested);
        assert(c.Accept(true,false)==ConsolePower::Armed);
        assert(c.Accept(true,false)==ConsolePower::Requested);
        assert(ConsolePower::Invoke(c.action)==ConsolePower::Returned);
        assert(requested==(action==ConsolePower::Shutdown?5u:6u));
    }
}
