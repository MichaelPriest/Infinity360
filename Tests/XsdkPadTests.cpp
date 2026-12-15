// Compile against the same XSDK headers as the unified XEX, with simulated input.
#include "../IPTV/Cloud360/native/XsdkPad.h"
#include <cassert>
static INPUT_STATE pads[4]{};
static bool connected[4]{};
extern "C" uint32_t XamInputGetState(uint32_t i,uint32_t flags,INPUT_STATE* out){
    assert(i<4&&flags==0);
    if(!connected[i])return 1167;
    *out=pads[i];return ERROR_SUCCESS;
}
int main(){
    using namespace InfinityPad;
    Reader pad;
    INPUT_STATE s{};
    uint16_t previous=0;
    assert(pad.Read(&s)!=ERROR_SUCCESS);
    for(unsigned i=0;i<4;++i){
        connected[i]=true;
        auto& g=pads[i].gamepad;
        g.buttons=INPUT_GAMEPAD_A;
        assert(!pad.Read(&s)&&!MenuButtons(s));
        g.buttons=0;assert(!pad.Read(&s));
        g.buttons=INPUT_GAMEPAD_A;assert(!pad.Read(&s));
        assert(MenuEdges(MenuButtons(s),previous,false)==INPUT_GAMEPAD_A);
        assert(!MenuEdges(MenuButtons(s),previous,false));
        g.buttons=INPUT_GAMEPAD_B;assert(!pad.Read(&s));
        assert(!MenuEdges(MenuButtons(s),previous,true));
        assert(!MenuEdges(MenuButtons(s),previous,false));
        g.buttons=0;g.thumb_lx=-32000;g.thumb_ly=20000;assert(!pad.Read(&s));
        assert(MenuEdges(MenuButtons(s),previous,false)==INPUT_GAMEPAD_DPAD_LEFT);
        g.buttons=INPUT_GAMEPAD_A|INPUT_GAMEPAD_B;assert(!pad.Read(&s));
        assert(MenuEdges(MenuButtons(s),previous,false)==INPUT_GAMEPAD_B);
        connected[i]=false;assert(pad.Read(&s)!=ERROR_SUCCESS);
        assert(!MenuEdges(MenuButtons(s),previous,false));
    }
}
