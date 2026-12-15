#pragma once
#include <cstdint>
#include <string>

struct NavigationSettings {
    unsigned sensitivity=1,speed=1,accelerate=1;
    bool DigitalOnly()const{return sensitivity==3;}
    int Threshold()const{return sensitivity==0?21000:sensitivity==2?12000:15000;}
    int Release()const{return Threshold()*7/10;}
    unsigned Delay()const{return speed==0?500:speed==2?270:speed==3?0:360;}
    unsigned Interval(bool fast)const{
        if(speed==3)return 0;
        if(fast&&accelerate)return speed==0?135:speed==2?65:85;
        return speed==0?210:speed==2?100:135;
    }
    std::string Encode()const{return std::to_string(sensitivity)+std::to_string(speed)+std::to_string(accelerate);}
    bool Parse(const std::string& value){
        if(value.size()!=3||value[0]<'0'||value[0]>'3'||value[1]<'0'||value[1]>'3'||value[2]<'0'||value[2]>'1')return false;
        sensitivity=value[0]-'0';speed=value[1]-'0';accelerate=value[2]-'0';return true;
    }
};

// XInput and XSDK use the same four directional bits. Keep state per menu loop.
class MenuNavigation {
    NavigationSettings settings_;
    unsigned axis_=0;
    uint32_t start_=0,last_=0;
    bool repeating_=false,blocked_=false;
public:
    void StopRepeat(){repeating_=false;}
    void Configure(const NavigationSettings& value){settings_=value;}
    void Reset(){axis_=0;repeating_=blocked_=false;}
    void Suppress(){blocked_=true;repeating_=false;axis_=0;}
    uint16_t Buttons(unsigned raw,int x,int y){
        const unsigned digital=raw&15u;
        unsigned direction=0;
        if(digital){
            const unsigned h=(digital&12)==12?0:digital&12;
            const unsigned v=(digital&3)==3?0:digital&3;
            direction=(axis_&(h|v))?axis_:(v?v:h);
        }else if(!settings_.DigitalOnly()){
            const int ax=x<0?-x:x,ay=y<0?-y:y;
            const unsigned h=x<0?4:8,v=y<0?2:1;
            // Separate engage/release thresholds. Keep the leading axis on near diagonals.
            if(axis_==h&&ax>=settings_.Release()&&ay<=ax+3500)direction=h;
            else if(axis_==v&&ay>=settings_.Release()&&ax<=ay+3500)direction=v;
            else if(ax>=settings_.Threshold()&&ax>=ay)direction=h;
            else if(ay>=settings_.Threshold())direction=v;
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
        if(!settings_.Delay()||held<settings_.Delay()||now-last_<settings_.Interval(held>=1400))return 0;
        last_=now;
        return static_cast<uint16_t>(dir);
    }
};
