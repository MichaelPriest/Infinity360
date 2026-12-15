// Compile against the same XSDK headers as the unified XEX, with simulated input.
#include "../IPTV/Cloud360/native/XsdkPad.h"
#include <cassert>
#include "../Platform/Xbox360/MenuNavigation.h"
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
    {
        MenuNavigation nav;uint16_t old=0;
        const auto poll=[&](unsigned time,unsigned raw,int x=0,int y=0,bool ui=false){
            return nav.Edges(nav.Buttons(raw,x,y),old,time,ui);
        };
        assert(!poll(0,0,12000));
        assert(poll(10,0,18000)==INPUT_GAMEPAD_DPAD_RIGHT);
        assert(!poll(80,0,13200));
        assert(!poll(200,0,17500,18000));
        assert(!poll(369,0,18000));
        assert(poll(370,0,18000)==INPUT_GAMEPAD_DPAD_RIGHT);
        assert(!poll(480,0,18000));
        assert(poll(505,0,18000)==INPUT_GAMEPAD_DPAD_RIGHT);
        assert(poll(1410,0,18000)==INPUT_GAMEPAD_DPAD_RIGHT);
        assert(poll(1495,0,18000)==INPUT_GAMEPAD_DPAD_RIGHT);
        assert(poll(1500,0,17000,27000)==INPUT_GAMEPAD_DPAD_UP);
        assert(poll(1501,INPUT_GAMEPAD_DPAD_LEFT,0,32000)==INPUT_GAMEPAD_DPAD_LEFT);
        assert(!poll(1510,INPUT_GAMEPAD_DPAD_UP|INPUT_GAMEPAD_DPAD_LEFT));
        assert(!poll(1520,INPUT_GAMEPAD_DPAD_UP|INPUT_GAMEPAD_DPAD_DOWN));
        assert(poll(1600,INPUT_GAMEPAD_A|INPUT_GAMEPAD_DPAD_DOWN)==INPUT_GAMEPAD_A);
        assert(!poll(2600,INPUT_GAMEPAD_A|INPUT_GAMEPAD_DPAD_DOWN));
        assert(!poll(2700,INPUT_GAMEPAD_DPAD_DOWN));
        assert(!poll(2800,INPUT_GAMEPAD_DPAD_DOWN,0,0,true));
        assert(!poll(3800,INPUT_GAMEPAD_DPAD_DOWN));
        assert(!poll(3801,0));
        assert(poll(3802,INPUT_GAMEPAD_A|INPUT_GAMEPAD_B)==INPUT_GAMEPAD_B);
        assert(!poll(3900,0));
        assert(poll(0xfffffff0u,0,-32768)==INPUT_GAMEPAD_DPAD_LEFT);
        assert(poll(350,0,-32768)==INPUT_GAMEPAD_DPAD_LEFT);
        nav.StopRepeat();assert(!poll(900,0,-32768));
        assert(!poll(901,0));
        assert(poll(902,INPUT_GAMEPAD_DPAD_DOWN)==INPUT_GAMEPAD_DPAD_DOWN);
    }
    {
        NavigationSettings config;
        assert(!config.Parse("999")&&!config.Parse("12")&&config.Encode()=="111");
        MenuNavigation n;uint16_t old=0;
        assert(config.Parse("020"));n.Configure(config);
        assert(!n.Buttons(0,18000,0));
        assert(n.Buttons(0,22000,0)==INPUT_GAMEPAD_DPAD_RIGHT);
        assert(n.Edges(2,old,0,false)==2&&!n.Edges(2,old,269,false));
        assert(n.Edges(2,old,270,false)==2&&n.Edges(2,old,1500,false)==2);
        assert(!n.Edges(2,old,1570,false)&&n.Edges(2,old,1600,false)==2);
        assert(config.Parse("231"));n.Configure(config);n.Reset();old=0;
        assert(n.Buttons(0,-12500,0)==4&&n.Edges(4,old,0,false)==4&&!n.Edges(4,old,5000,false));
        assert(config.Parse("301"));n.Configure(config);
        assert(!n.Buttons(0,32767,-32768)&&n.Buttons(1,32767,-32768)==1);
        Reader reader;reader.DigitalOnly(true);INPUT_STATE sample{};
        connected[0]=true;pads[0].gamepad.thumb_lx=32000;
        assert(!reader.Read(&sample)&&!MenuButtons(sample));
        assert(reader.Raw().thumb_lx==32000&&sample.gamepad.thumb_lx==0);
        pads[0].gamepad.buttons=INPUT_GAMEPAD_DPAD_DOWN;
        assert(!reader.Read(&sample)&&MenuButtons(sample)==INPUT_GAMEPAD_DPAD_DOWN);
        connected[0]=false;pads[0]={};
    }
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
