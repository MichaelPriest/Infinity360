#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>

// Session-local measurements. Menu commands never count as newly tested buttons.
struct PadReport {
    enum Phase { Idle, Prepare, Sampling, Complete, Interrupted };
    Phase phase=Idle;
    bool visible=false;
    unsigned seen=0,samples=0,progress=0;
    int peak[2]{},rest[2]{};
    uint64_t started=0,last=0;
    static int Percent(int raw){return (raw*100+16384)/32768;}
    template<class Sample>
    bool Update(const Sample& p,unsigned previous,uint64_t now){
        const unsigned edge=p.buttons&~previous;
        if(!visible){
            seen|=edge;
            peak[0]=std::max(peak[0],p.lt);
            peak[1]=std::max(peak[1],p.rt);
        }
        if(edge&0x10){
            visible=!visible;
            if(phase==Prepare||phase==Sampling)phase=Interrupted;
            return true;
        }
        if(!visible)return false;
        if(edge&0x4000){*this=PadReport{};return true;}
        if(edge&0x8000){
            phase=Prepare;started=last=now;progress=samples=0;rest[0]=rest[1]=0;
            return true;
        }
        if(phase!=Prepare&&phase!=Sampling)return false;
        if(now<last||now-last>500){phase=Interrupted;return true;}
        last=now;
        const auto elapsed=now-started;
        if(elapsed>=3000){phase=samples>=8?Complete:Interrupted;return true;}
        const unsigned step=unsigned(elapsed/100);
        const bool changed=progress!=step;
        progress=step;
        if(elapsed>=1000){
            phase=Sampling;++samples;
            rest[0]=std::max(rest[0],std::max(std::abs(p.lx),std::abs(p.ly)));
            rest[1]=std::max(rest[1],std::max(std::abs(p.rx),std::abs(p.ry)));
        }
        return changed;
    }
};
