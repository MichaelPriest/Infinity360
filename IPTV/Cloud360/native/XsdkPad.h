#pragma once
#include <xsdk/kernel.h>

// Keep the current pad until disconnected. A replacement must be released
// before it can act on a dialog opened by the previous player.
namespace InfinityPad {
class Reader {
    unsigned slot_=0;
    bool waitNeutral_=false;
public:
    unsigned Read(INPUT_STATE* out){
        unsigned status=0;
        for(unsigned i=0;i<4;++i){
            const unsigned candidate=(slot_+i)%4;
            INPUT_STATE state{};
            status=XamInputGetState(candidate,0,&state);
            if(status!=ERROR_SUCCESS){waitNeutral_=true;continue;}
            slot_=candidate;
            const auto& g=state.gamepad;
            if(waitNeutral_&&!g.buttons&&g.thumb_lx<11000&&g.thumb_lx> -11000&&
               g.thumb_ly<11000&&g.thumb_ly> -11000&&g.left_trigger<=30&&g.right_trigger<=30)
                waitNeutral_=false;
            *out=waitNeutral_?INPUT_STATE{}:state;
            return status;
        }
        *out=INPUT_STATE{};
        return status;
    }
};
inline unsigned Read(INPUT_STATE* out){static Reader reader;return reader.Read(out);}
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
}
