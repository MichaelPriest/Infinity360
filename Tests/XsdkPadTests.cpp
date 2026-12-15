// Compile against the same XSDK headers as the unified XEX, with simulated input.
#include "../IPTV/Cloud360/native/XsdkPad.h"
#include <cassert>
static bool systemUi=false;
extern "C" uint32_t XamIsUIActive(){return systemUi;}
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

    Reader multi;
    for(int i=0;i<4;++i){pads[i]={};connected[i]=true;}
    assert(!multi.Read(&s)&&multi.Slot()==0);
    const unsigned initial=multi.Generation();
    pads[1].gamepad.buttons=INPUT_GAMEPAD_A;
    assert(!multi.Read(&s)&&!MenuButtons(s)&&multi.Slot()==0);
    pads[1]={};assert(!multi.Read(&s));
    pads[1].gamepad.thumb_lx=13000;assert(!multi.Read(&s)&&multi.Slot()==0);
    pads[1].gamepad.thumb_lx=20000;
    assert(!multi.Read(&s)&&multi.Slot()==1&&MenuButtons(s)==INPUT_GAMEPAD_DPAD_RIGHT);
    assert(multi.Generation()==initial+1);
    pads[3].gamepad.buttons=INPUT_GAMEPAD_LEFT_THUMB;
    assert(!multi.Read(&s)&&multi.Slot()==1);
    pads[1]={};assert(!multi.Read(&s)&&multi.Slot()==1);
    pads[3]={};assert(!multi.Read(&s));
    pads[3].gamepad.buttons=INPUT_GAMEPAD_LEFT_THUMB;
    assert(!multi.Read(&s)&&multi.Slot()==3&&MenuButtons(s)==INPUT_GAMEPAD_LEFT_THUMB);
    pads[0].gamepad.buttons=INPUT_GAMEPAD_A;connected[3]=false;
    assert(!multi.Read(&s)&&multi.Slot()==0&&!MenuButtons(s));
    assert(!multi.Read(&s)&&!MenuButtons(s));
    pads[0]={};assert(!multi.Read(&s));
    pads[0].gamepad.buttons=INPUT_GAMEPAD_A;
    assert(!multi.Read(&s)&&MenuButtons(s)==INPUT_GAMEPAD_A);

    pads[0]={};assert(!ReadPlayback(&s));
    pads[0].gamepad.buttons=INPUT_GAMEPAD_B;
    systemUi=true;
    assert(!ReadPlayback(&s)&&Playback().Blocked()&&!s.gamepad.buttons);
    systemUi=false;
    assert(!ReadPlayback(&s)&&Playback().Blocked()&&!s.gamepad.buttons);
    pads[0]={};assert(!ReadPlayback(&s)&&!Playback().Blocked());
    pads[0].gamepad.buttons=INPUT_GAMEPAD_B;
    assert(!ReadPlayback(&s)&&s.gamepad.buttons==INPUT_GAMEPAD_B);
    pads[0]={};pads[0].gamepad.thumb_ly=24000;
    assert(!ReadPlayback(&s)&&PlayerButtons(s,true)==INPUT_GAMEPAD_DPAD_UP);
    assert(!PlayerButtons(s,false));
    pads[0].gamepad.thumb_lx=-31000;
    assert(!ReadPlayback(&s)&&PlayerButtons(s,true)==INPUT_GAMEPAD_DPAD_LEFT);
    assert(!PlayerButtons(s,false));
}
