#pragma once
// Original procedural character. Independent of Xbox avatar account data and XDK assets.
// Orthographic 3D ray casting with oriented ellipsoids, depth and per-pixel lighting.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
namespace InfinityAvatar3D {
constexpr unsigned Width=128,Height=192,Fields=5;
struct Style {
    unsigned skin=1,hair=0,shirt=0,pants=0,pose=0;
    static unsigned Count(unsigned field){const unsigned counts[]={6,5,7,5,3};return field<Fields?counts[field]:1;}
    unsigned& At(unsigned f){return f==0?skin:f==1?hair:f==2?shirt:f==3?pants:pose;}
    unsigned At(unsigned f)const{return f==0?skin:f==1?hair:f==2?shirt:f==3?pants:pose;}
    bool Valid()const{for(unsigned i=0;i<Fields;++i)if(At(i)>=Count(i))return false;return true;}
    std::string Encode()const{std::string s;for(unsigned i=0;i<Fields;++i)s+=char('0'+At(i));return s;}
    static bool Parse(const std::string& s,Style& out){
        if(s.size()!=Fields)return false;Style candidate;
        for(unsigned i=0;i<Fields;++i){if(s[i]<'0'||s[i]>='0'+int(Count(i)))return false;candidate.At(i)=s[i]-'0';}
        out=candidate;return true;
    }
    void Cycle(unsigned field,int direction){if(field<Fields)At(field)=(At(field)+(direction<0?Count(field)-1:1))%Count(field);}
};
inline const char* FieldName(unsigned field){const char* names[]={"Pele","Cabelo","Camiseta","Calca","Animacao"};return field<Fields?names[field]:"";}
inline const char* ValueName(const Style& s,unsigned field){
    static const char* names[5][7]={{"Clara","Dourada","Media","Oliva","Morena","Escura"},
        {"Curto","Ondulado","Lateral","Alto","Raspado"},
        {"Verde Infinity","Azul","Rubro","Lilás","Grafite","Off-white","Laranja"},
        {"Denim","Preta","Cinza","Caqui","Marinho"},
        {"Descanso","Aceno","Dança"}};
    return s.Valid()&&field<Fields?names[field][s.At(field)]:"";
}
struct V{float x,y,z;};
inline V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline V operator*(V a,float b){return {a.x*b,a.y*b,a.z*b};}
inline float Dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V Unit(V v){const float length=std::sqrt(Dot(v,v));return length>0?v*(1/length):V{0,1,0};}
inline V Cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
struct Color{unsigned r,g,b;};
class Renderer{
    std::vector<unsigned char> pixels_;
    std::vector<float> depth_;
    float sy_,cy_;
    V Rotate(V v)const{return {cy_*v.x+sy_*v.z,v.y,-sy_*v.x+cy_*v.z};}
    static constexpr float scale=46.0f,base=178.0f;
public:
    explicit Renderer(float yaw):pixels_(Width*Height*4,0),depth_(Width*Height,-100.0f),sy_(std::sin(yaw)),cy_(std::cos(yaw)){}
    void Shape(V center,V radius,Color color,V axis={0,1,0}){
        center=Rotate(center);V b=Unit(Rotate(axis)),a=Unit(Cross(b,Rotate({0,0,1}))),c=Cross(a,b);
        if(Dot(a,a)<0.5f)return;
        const float maxr=std::max(radius.x,std::max(radius.y,radius.z));
        const int left=std::max(0,int(Width/2+(center.x-maxr)*scale)-1),
                  right=std::min(int(Width)-1,int(Width/2+(center.x+maxr)*scale)+1),
                  top=std::max(0,int(base-(center.y+maxr)*scale)-1),
                  bottom=std::min(int(Height)-1,int(base-(center.y-maxr)*scale)+1);
        const V dir={a.z/radius.x,b.z/radius.y,c.z/radius.z};
        const float A=Dot(dir,dir);
        const V light=Unit({-0.6f,0.9f,1.0f});
        for(int y=top;y<=bottom;++y)for(int x=left;x<=right;++x){
            const V ray={(x+0.5f-Width/2)/scale-center.x,(base-y-0.5f)/scale-center.y,0};
            const V p={Dot(ray,a)/radius.x,Dot(ray,b)/radius.y,Dot(ray,c)/radius.z};
            const float B=Dot(p,dir),disc=B*B-A*(Dot(p,p)-1);
            if(disc<0)continue;
            const float z=(-B+std::sqrt(disc))/A;const size_t i=size_t(y)*Width+x;
            if(z+center.z<=depth_[i])continue;
            depth_[i]=z+center.z;const V point=p+dir*z;
            const V normal=Unit(a*(point.x/radius.x)+b*(point.y/radius.y)+c*(point.z/radius.z));
            const float diffuse=std::max(0.0f,Dot(normal,light));
            const float spec=std::pow(std::max(0.0f,Dot(normal,Unit(light+V{0,0,1}))),18.0f)*20;
            const float shade=0.49f+0.54f*diffuse;
            pixels_[i*4]=static_cast<unsigned char>(std::min(255.0f,color.r*shade+spec));
            pixels_[i*4+1]=static_cast<unsigned char>(std::min(255.0f,color.g*shade+spec));
            pixels_[i*4+2]=static_cast<unsigned char>(std::min(255.0f,color.b*shade+spec));
            pixels_[i*4+3]=255;
        }
    }
    void Limb(V from,V to,float width,float depth,Color color){
        const V delta=to-from;Shape((from+to)*0.5f,{width,std::sqrt(Dot(delta,delta))*0.56f+width*0.35f,depth},color,delta);
    }
    std::vector<unsigned char> Finish(){return pixels_;}
};
inline std::vector<unsigned char> Render(const Style& style,unsigned frame,int rotation=0){
    const Style s=style.Valid()?style:Style{};
    static const Color skins[]={{249,210,180},{222,167,119},{194,133,90},{153,110,74},{120,75,51},{81,48,37}};
    static const Color hairs[]={{48,30,26},{90,48,29},{40,34,40},{175,119,56},{53,42,32}};
    static const Color shirts[]={{60,186,117},{63,135,222},{198,63,85},{145,102,211},{65,78,92},{228,231,220},{230,117,43}};
    static const Color trousers[]={{43,66,99},{40,41,44},{104,114,120},{150,127,89},{34,44,74}};
    const Color skin=skins[s.skin],hair=hairs[s.hair],shirt=shirts[s.shirt],pants=trousers[s.pants],shoe={35,42,51};
    const float t=(frame%96)*0.13f,breathe=0.025f*std::sin(t);
    Renderer r(0.10f*std::sin(t*0.5f)+float(rotation%24)*0.261799f);
    // Lower body, articulated arms, torso, and head all share the same depth buffer.
    r.Shape({0,1.32f,0},{0.37f,0.25f,0.22f},pants);
    for(int side=-1;side<=1;side+=2){
        const float stride=s.pose==2?0.12f*side*std::sin(t*1.4f):0;
        const V hip={0.19f*side,1.36f,0},knee={0.22f*side+stride,0.86f,0.02f},ankle={0.22f*side+stride,0.34f,0};
        r.Limb(hip,knee,0.15f,0.16f,pants);r.Limb(knee,ankle,0.135f,0.145f,pants);
        r.Shape({ankle.x,0.23f,0.11f},{0.17f,0.125f,0.27f},shoe);
        r.Shape({ankle.x,0.16f,0.12f},{0.174f,0.045f,0.269f},{193,204,201});
    }
    r.Shape({0,1.82f+breathe,0},{0.42f,0.55f,0.25f},shirt);
    r.Shape({0,2.31f+breathe,0},{0.15f,0.20f,0.14f},skin);
    for(int side=-1;side<=1;side+=2){
        const V shoulder={0.39f*side,2.08f+breathe,0};
        V elbow={0.53f*side,1.70f+breathe,0.03f},wrist={0.52f*side,1.36f+breathe,0.12f};
        if(s.pose==1&&side==1){elbow={0.65f,2.02f,0.03f};wrist={0.72f+0.17f*std::sin(t*1.8f),2.61f,0.08f};}
        if(s.pose==2){elbow={side*(0.56f+0.08f*std::sin(t)),1.94f+0.16f*side*std::sin(t),0};wrist={side*0.82f,2.08f+0.28f*side*std::sin(t),0.10f};}
        r.Limb(shoulder,shoulder+(elbow-shoulder)*0.52f,0.16f,0.16f,shirt);
        r.Limb(shoulder+(elbow-shoulder)*0.44f,elbow,0.103f,0.108f,skin);
        r.Limb(elbow,wrist,0.095f,0.097f,skin);
        r.Shape(wrist,{0.115f,0.147f,0.11f},skin,Unit(wrist-elbow));
    }
    const float h=2.78f+breathe;
    r.Shape({0,h,0.02f},{0.43f,0.49f,0.39f},skin);
    for(int side=-1;side<=1;side+=2)r.Shape({side*0.42f,h-0.025f,0.01f},{0.09f,0.13f,0.10f},skin);
    if(s.hair!=4){
        r.Shape({0,h+0.29f,-0.065f},{0.44f,s.hair==3?0.35f:0.26f,0.405f},hair);
        r.Shape({s.hair==2?-0.17f:0.08f,h+0.29f,0.215f},{s.hair==2?0.28f:0.37f,0.14f,0.19f},hair,{0.28f,1,0});
        if(s.hair==1)for(int i=-2;i<=2;++i)r.Shape({i*0.14f,h+0.41f,0.1f},{0.145f,0.15f,0.19f},hair);
    }else r.Shape({0,h+0.24f,-0.10f},{0.40f,0.24f,0.34f},hair);
    const bool blink=frame%40==14;
    for(int side=-1;side<=1;side+=2){
        const float x=side*0.16f;
        r.Shape({x,h+0.105f,0.365f},{0.105f,0.026f,0.027f},hair,{side*0.13f,1,0});
        r.Shape({x,h+0.005f,0.365f},{0.091f,blink?0.014f:0.058f,0.041f},{247,245,235});
        if(!blink){r.Shape({x+0.01f,h+0.002f,0.403f},{0.043f,0.043f,0.023f},{56,76,76});
            r.Shape({x+0.014f,h+0.005f,0.423f},{0.022f,0.026f,0.01f},{22,24,29});
            r.Shape({x-0.001f,h+0.018f,0.433f},{0.013f,0.013f,0.009f},{255,255,250});}
    }
    r.Shape({0,h-0.09f,0.385f},{0.065f,0.089f,0.073f},skin);
    r.Shape({0,h-0.219f,0.348f},{0.117f,0.035f,0.025f},{105,59,53});
    r.Shape({0,h-0.207f,0.369f},{0.077f,0.015f,0.011f},{232,218,201});
    return r.Finish();
}
}
