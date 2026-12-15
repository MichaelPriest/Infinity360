#pragma once
#include <xsdk/kernel.h>

// Only a fresh navigation gesture can take control from an idle pad.
// Never merge buttons from different players.
namespace InfinityPad {
class Reader {
    int slot_=-1;
    bool neutral_[4]{};
    bool armed_[4]{};
    bool waitNeutral_=false,digitalOnly_=false;
    unsigned generation_=0;
    INPUT_GAMEPAD raw_{};
    static bool Neutral(const INPUT_GAMEPAD& g){
        return !g.buttons&&g.thumb_lx<11000&&g.thumb_lx> -11000&&
            g.thumb_ly<11000&&g.thumb_ly> -11000&&g.left_trigger<=30&&g.right_trigger<=30;
    }
    static bool Claim(const INPUT_GAMEPAD& g){
        constexpr unsigned navigation=15|INPUT_GAMEPAD_LEFT_THUMB;
        return !(g.buttons&~navigation)&&(g.buttons||g.thumb_lx>16000||g.thumb_lx< -16000||
            g.thumb_ly>16000||g.thumb_ly< -16000);
    }
public:
    void DigitalOnly(bool on){digitalOnly_=on;}
    const INPUT_GAMEPAD& Raw()const{return raw_;}
    int Slot()const{return slot_;}
    unsigned Generation()const{return generation_;}
    unsigned Read(INPUT_STATE* out){
        INPUT_STATE states[4]{};INPUT_GAMEPAD samples[4]{};
        unsigned status[4]{};
        int first=-1,claim=-1;
        for(int i=0;i<4;++i){
            status[i]=XamInputGetState(i,0,&states[i]);
            if(status[i]!=ERROR_SUCCESS){armed_[i]=neutral_[i]=false;continue;}
            if(first<0)first=i;
            auto& pad=states[i].gamepad;samples[i]=pad;
            // Drift must not claim another slot or block the neutral gate.
            if(digitalOnly_)pad.thumb_lx=pad.thumb_ly=0;
            if(armed_[i]&&Claim(pad)&&claim<0)claim=i;
            neutral_[i]=Neutral(pad);
            if(neutral_[i])armed_[i]=true;
            else if(pad.buttons||Claim(pad))armed_[i]=false;
        }
        int next=slot_;
        if(slot_<0||status[slot_]!=ERROR_SUCCESS)next=first;
        else if(neutral_[slot_]&&claim>=0)next=claim;
        if(next!=slot_){
            ++generation_;
            waitNeutral_=next>=0&&!neutral_[next]&&next!=claim;
            slot_=next;
        }
        raw_=slot_<0||waitNeutral_?INPUT_GAMEPAD{}:samples[slot_];
        if(slot_<0){*out=INPUT_STATE{};return status[0];}
        if(neutral_[slot_])waitNeutral_=false;
        *out=waitNeutral_?INPUT_STATE{}:states[slot_];
        return ERROR_SUCCESS;
    }
};
inline Reader& Shared(){static Reader reader;return reader;}
inline unsigned Read(INPUT_STATE* out){return Shared().Read(out);}
inline uint16_t MenuButtons(const INPUT_STATE& state){
    const auto& g=state.gamepad;
    unsigned buttons=g.buttons;
    if(!(buttons&15)){
        const int x=g.thumb_lx,y=g.thumb_ly;
        const int ax=x<0?-x:x,ay=y<0?-y:y;
        if(ax>16000&&ax>=ay)buttons|=x<0?INPUT_GAMEPAD_DPAD_LEFT:INPUT_GAMEPAD_DPAD_RIGHT;
        else if(ay>16000)buttons|=y<0?INPUT_GAMEPAD_DPAD_DOWN:INPUT_GAMEPAD_DPAD_UP;
    }
    return static_cast<uint16_t>(buttons);
}
inline uint16_t MenuEdges(uint16_t buttons,uint16_t& previous,bool systemUi){
    const uint16_t edge=buttons&~previous;
    previous=buttons;
    if(systemUi)return 0;
    if(edge&INPUT_GAMEPAD_B)return INPUT_GAMEPAD_B;
    return edge&~15?edge&~15:edge;
}
// The movie loop and the curl cancellation callbacks share this gate.
// A button held when the official Xbox UI closes belongs to that UI.
class PlaybackGate {
    bool blocked_=false;
public:
    bool Blocked()const{return blocked_;}
    void Filter(INPUT_STATE& state,bool systemUi){
        if(systemUi)blocked_=true;
        if(!blocked_)return;
        const auto& g=state.gamepad;
        if(!systemUi&&!g.buttons&&g.thumb_lx<11000&&g.thumb_lx> -11000&&
           g.thumb_ly<11000&&g.thumb_ly> -11000)blocked_=false;
        state=INPUT_STATE{};
    }
};
inline PlaybackGate& Playback(){static PlaybackGate gate;return gate;}
inline unsigned ReadPlayback(INPUT_STATE* state){
    const auto rc=Read(state);
    Playback().Filter(*state,XamIsUIActive()!=0);
    return rc;
}
inline unsigned PlayerButtons(const INPUT_STATE& state,bool overlay){
    // Analog movement must never seek or switch channels outside a menu.
    return overlay?MenuButtons(state):state.gamepad.buttons;
}
}
