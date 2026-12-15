#pragma once
#include <cstdint>

// XInput and XSDK use the same four directional bits. Keep state per menu loop.
class MenuNavigation {
    unsigned axis_=0;
    uint32_t start_=0,last_=0;
    bool repeating_=false,blocked_=false;
public:
    void StopRepeat(){repeating_=false;}
    void Reset(){*this=MenuNavigation{};}
    void Suppress(){blocked_=true;repeating_=false;axis_=0;}
    uint16_t Buttons(unsigned raw,int x,int y){
        const unsigned digital=raw&15u;
        unsigned direction=0;
        if(digital){
            const unsigned h=(digital&12)==12?0:digital&12;
            const unsigned v=(digital&3)==3?0:digital&3;
            direction=(axis_&(h|v))?axis_:(v?v:h);
        }else{
            const int ax=x<0?-x:x,ay=y<0?-y:y;
            const unsigned h=x<0?4:8,v=y<0?2:1;
            // Separate engage/release thresholds. Keep the leading axis on near diagonals.
            if(axis_==h&&ax>=10500&&ay<=ax+3500)direction=h;
            else if(axis_==v&&ay>=10500&&ax<=ay+3500)direction=v;
            else if(ax>=15000&&ax>=ay)direction=h;
            else if(ay>=15000)direction=v;
        }
        axis_=direction;
        return static_cast<uint16_t>((raw&~15u)|direction);
    }
    uint16_t Edges(uint16_t buttons,uint16_t& previous,uint32_t now,bool overlay){
        const unsigned old=previous,edge=buttons&~old,dir=buttons&15;
        previous=buttons;
        if(overlay)Suppress();
        if(blocked_){
            if(!overlay&&!buttons)blocked_=false;
            return 0;
        }
        if(buttons&~15u){
            repeating_=false;
            // B cancels even if A was pressed simultaneously.
            return (edge&0x2000)?0x2000:static_cast<uint16_t>(edge&~15u);
        }
        if(!dir){repeating_=false;return 0;}
        if(dir!=(old&15)){
            start_=last_=now;repeating_=true;return static_cast<uint16_t>(dir);
        }
        if(!repeating_)return 0;
        const uint32_t held=now-start_;
        if(held<360||now-last_<(held>=1400?85u:135u))return 0;
        last_=now;
        return static_cast<uint16_t>(dir);
    }
};
