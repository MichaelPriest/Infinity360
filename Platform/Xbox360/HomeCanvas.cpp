#include "HomeCanvas.h"
#include "BrandLogoPixels.h"
#include "InfinityIconPixels.h"
#include "ControllerButtonPixels.h"
#include "GlyphWidths.h"
#include "HdArtwork.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <utility>

namespace {
const int ArtWidth = 1024, ArtHeight = 512;
unsigned pixel(const unsigned char* b) {
    return (unsigned(b[3])<<24) | (unsigned(b[2])<<16) | (unsigned(b[1])<<8) | b[0];
}
unsigned blend(unsigned fg, unsigned bg, unsigned a) {
    if (a == 255) return 0xff000000u | fg;
    unsigned rb = (((fg & 0xff00ff)*a + (bg & 0xff00ff)*(256-a)) >> 8) & 0xff00ff;
    unsigned g = (((fg & 0xff00)*a + (bg & 0xff00)*(256-a)) >> 8) & 0xff00;
    return 0xff000000u | rb | g;
}
// Local file names may be ANSI. M3U names are usually UTF-8.
unsigned nextGlyph(const std::string& text, size_t& i) {
    unsigned first = static_cast<unsigned char>(text[i++]);
    if (first < 0xc2 || first > 0xf4) return first;
    size_t extra = first < 0xe0 ? 1 : first < 0xf0 ? 2 : 3;
    if (extra > text.size()-i) return first;
    unsigned cp = first & (0x3f >> extra);
    for (size_t n = 0; n < extra; ++n) {
        unsigned b = static_cast<unsigned char>(text[i+n]);
        if ((b & 0xc0) != 0x80) return first;
        cp = (cp<<6) | (b&63);
    }
    i += extra;
    switch(cp) {
        case 0x2018: case 0x2019: return 39;
        case 0x201c: case 0x201d: return '"';
        case 0x2013: case 0x2014: return '-';
        default:return cp<=255 ? cp : '?';
    }
}
}
HomeCanvas::HomeCanvas() : frame_(Width*Height) {}
bool HomeCanvas::LoadArt(const char* path) {
    FILE* f = fopen(path,"rb");
    if (!f) return false;
    unsigned char h[18];
    bool ok = fread(h,1,sizeof h,f)==sizeof h && !h[1] && h[2]==10 &&
        (h[12]+256*h[13])==ArtWidth && (h[14]+256*h[15])==ArtHeight &&
        h[16]==32 && !(h[17]&0xd0) && fseek(f,h[0],SEEK_CUR)==0;
    if (ok) art_.resize(ArtWidth*ArtHeight);
    size_t index=0;
    while (ok && index<art_.size()) {
        const int packet=fgetc(f);
        const size_t count=(packet & 127)+1;
        if (packet==EOF || count>art_.size()-index) { ok=false; break; }
        unsigned char bgra[4];
        for (size_t n=0; n<count; ++n) {
            if ((n==0 || !(packet&128)) && fread(bgra,1,4,f)!=4) { ok=false; break; }
            size_t row=index/ArtWidth;
            if (!(h[17]&32)) row=ArtHeight-1-row;
            art_[row*ArtWidth+index%ArtWidth]=pixel(bgra);
            ++index;
        }
    }
    fclose(f);
    if (!ok) art_.clear();
    return ok;
}
const char* HomeCanvas::ThemeName(unsigned theme){
    static const char* names[]={"Verde Infinity","Azul","Ambar","Violeta","Vermelho","Ciano","Grafite","Infinity Definitive"};
    return names[theme<ThemeCount?theme:0];
}
unsigned HomeCanvas::ThemeColor(unsigned color) const {
    if(!theme_)return color;
    const unsigned r=(color>>16)&255,g=(color>>8)&255,b=color&255;
    // Recolor only green UI accents and green-tinted panels; retain warning colors and artwork.
    if(g<=r||g<=b)return color;
    // Distinct high-contrast focus on every palette; muted green surfaces retain luminance mapping.
    if(g>=210&&g-b>=140&&g-r>=40){
        static const unsigned accents[]={0xffa8ff00u,0xff49cfff,0xffffc54du,0xffd090ffu,0xffff7676u,0xff53f6e5u,0xffe1e7e5u,0xffa0f16bu};
        return (color&0xff000000u)|(accents[theme_]&0x00ffffffu);
    }
    if(theme_==1){const unsigned low=std::min(r,b),delta=g-low;return (color&0xff000000u)|(low<<16)|((low+delta/2)<<8)|g;}
    if(theme_==2)return (color&0xff000000u)|(g<<16)|(r<<8)|b;
    // Preserve luminance contrast and use only green-dominant UI pixels.
    // Text, artwork, video and non-green semantic warning colors stay intact.
    const unsigned low=std::min(r,b),delta=g-low;
    const auto rgb=[&](unsigned rr,unsigned gg,unsigned bb){return (color&0xff000000u)|(rr<<16)|(gg<<8)|bb;};
    switch(theme_){
        case 3:return rgb(low+delta*3/4,low,g);
        case 4:return rgb(g,low+delta/5,low+delta/4);
        case 5:return rgb(low,g,g);
        case 6:{const unsigned gray=(g+low)/2;return rgb(gray,gray,gray);}
        case 7:{const unsigned base=(r+g+b)/3;return rgb(base*4/5,base+ (255-base)*delta/510,base*9/10); }
        default:return color;
    }
}
void HomeCanvas::VideoRgb(const unsigned char* rgb,unsigned width,unsigned height,double pixelAspect){
    if(!rgb||!width||!height||width>1280||height>720)return;
    std::fill(frame_.begin(),frame_.end(),0xff000000u);
    if(!(pixelAspect>=0.25&&pixelAspect<=4.0))pixelAspect=1.0;
    const double aspect=width*pixelAspect/height;
    unsigned w=Width,h=Height;
    if(aspect>double(Width)/Height)h=std::max(1u,static_cast<unsigned>(Width/aspect));
    else w=std::max(1u,static_cast<unsigned>(Height*aspect));
    const unsigned x0=(Width-w)/2,y0=(Height-h)/2;
    for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){
        const auto* p=rgb+3*((y*height/h)*width+x*width/w);
        frame_[(y+y0)*Width+x+x0]=0xff000000u|(unsigned(p[0])<<16)|(unsigned(p[1])<<8)|p[2];
    }
}
void HomeCanvas::CaptureBottom(unsigned rows,std::vector<unsigned>& pixels)const{
    rows=std::min(rows,unsigned(Height));pixels.assign(frame_.end()-rows*Width,frame_.end());
}
bool HomeCanvas::RestoreBottom(unsigned rows,const std::vector<unsigned>& pixels){
    if(rows>Height||pixels.size()!=size_t(rows)*Width)return false;
    std::copy(pixels.begin(),pixels.end(),frame_.end()-rows*Width);return true;
}
void HomeCanvas::Box(int x,int y,int w,int h,unsigned color,int radius) {
    color=ThemeColor(color);
    for (int j=std::max(0,-y); j<h && y+j<Height; ++j) {
        int cut=0, edge=std::min(j,h-1-j);
        if (edge<radius) {
            int dy=radius-edge-1;
            while (cut<radius && (radius-cut-1)*(radius-cut-1)+dy*dy>radius*radius) ++cut;
        }
        int start=std::max(0,x+cut), end=std::min(int(Width),x+w-cut);
        if (start<end) std::fill(frame_.begin()+(y+j)*Width+start,frame_.begin()+(y+j)*Width+end,color);
    }
}
void HomeCanvas::SetAppearance(const AppearanceSettings& appearance,const std::string& path){
    appearance_=appearance.Valid()?appearance:AppearanceSettings{};
    if(path!=wallpaperPath_){ClearWallpaper();wallpaperPath_=path;}
    if(appearance_.background!=AppearanceSettings::Wallpaper||wallpaperTried_)return;
    wallpaperTried_=true;
    if(path.empty())return;
    HdArtwork::Size size{};std::vector<unsigned char> data;
    if(!HdArtwork::Read(path,false,data,size))return;
    if(size.width==Width){wallpaper_.swap(data);return;}
    // Resample old wallpaper once, not on every frame. Alpha is ignored.
    for(std::size_t i=3;i<data.size();i+=4)data[i]=255;
    wallpaper_.resize(Width*Height*4);
    for(unsigned y=0;y<Height;++y)for(unsigned x=0;x<Width;++x)
        HdArtwork::Write(wallpaper_.data()+4*(y*Width+x),HdArtwork::Sample(data.data(),size.width,size.width,size.height,x,y,Width,Height));
}
void HomeCanvas::Background() {
    if(appearance_.background==AppearanceSettings::Solid){
        std::fill(frame_.begin(),frame_.end(),ThemeColor(0xff031310u));return;
    }
    if(appearance_.background==AppearanceSettings::Wallpaper&&!wallpaper_.empty()){
        const unsigned light=100-AppearanceSettings::Darkness(appearance_.dim);
        // HD wallpaper has one source pixel per framebuffer pixel.
        for(std::size_t i=0;i<frame_.size();++i){
            const auto* p=wallpaper_.data()+4*i;
            frame_[i]=0xff000000u|((unsigned(p[0])*light/100)<<16)|((unsigned(p[1])*light/100)<<8)|(unsigned(p[2])*light/100);
        }
        return;
    }
    for(int y=0; y<Height; ++y) {
        const unsigned amount = 52*(Height-y)/Height;
        unsigned* row=&frame_[y*Width];
        for(int x=0;x<Width;++x) {
            const unsigned glow = amount*x/Width*x/Width;
            row[x] = ThemeColor(0xff031310u + (glow<<8) + glow/3);
        }
    }
}
void HomeCanvas::Image(int sx,int sy,int sw,int sh,int x,int y,int w,int h,unsigned tint) {
    if (art_.empty() || sw<=0 || sh<=0 || w<=0 || h<=0) return;
    for (int j=std::max(0,-y); j<h && y+j<Height; ++j) {
        const unsigned* src=&art_[(sy+j*sh/h)*ArtWidth+sx];
        unsigned* dst=&frame_[(y+j)*Width];
        for (int i=std::max(0,-x); i<w && x+i<Width; ++i) {
            unsigned color=src[i*sw/w], alpha=color>>24;
            if (alpha) dst[x+i]=blend(tint==0xffffffffu ? color : tint,dst[x+i],alpha);
        }
    }
}
void HomeCanvas::RasterIcon(int kind,int x,int y,int size,unsigned tint){
    if(kind<0||kind>=InfinityIconPixels::Count||size<=0||size>256)return;
    tint=ThemeColor(tint);
    const int extent=InfinityIconPixels::Size;
    // Bilinear alpha sampling of stored pixels, no paths or line primitives.
    for(int j=std::max(0,-y);j<size&&y+j<Height;++j){
        const int sy=std::min((j*256+128)*extent/size-128,(extent-1)*256);
        const int v=std::max(0,sy),iy=v/256,fy=v%256,iy1=std::min(iy+1,extent-1);
        for(int i=std::max(0,-x);i<size&&x+i<Width;++i){
            const int sx=std::min((i*256+128)*extent/size-128,(extent-1)*256);
            const int u=std::max(0,sx),ix=u/256,fx=u%256,ix1=std::min(ix+1,extent-1);
            const unsigned a=(InfinityIconPixels::Alpha(kind,ix,iy)*(256-fx)*(256-fy)+InfinityIconPixels::Alpha(kind,ix1,iy)*fx*(256-fy)+InfinityIconPixels::Alpha(kind,ix,iy1)*(256-fx)*fy+InfinityIconPixels::Alpha(kind,ix1,iy1)*fx*fy+32768u)>>16;
            if(a){unsigned& dest=frame_[(y+j)*Width+x+i];dest=blend(tint,dest,std::min(255u,a+a/4));}
        }
    }
}
void HomeCanvas::ControllerButton(int kind,int x,int y,int h){
    if(kind<0||kind>=ControllerButtonPixels::Count||h<=0||h>128)return;
    const bool wide=kind>=4&&kind<=9;
    const int sw=wide?48:32,sx=wide?0:8,w=wide?h*3/2:h;
    // Supersample when reducing; average premultiplied colors to retain transparent edges.
    for(int j=std::max(0,-y);j<h&&j+y<Height;++j)for(int i=std::max(0,-x);i<w&&i+x<Width;++i){
        unsigned a=0,r=0,g=0,b=0;
        for(int yy=0;yy<2;++yy)for(int xx=0;xx<2;++xx){
            const unsigned p=ControllerButtonPixels::Pixel(kind,sx+((i*4+1+2*xx)*sw)/(w*4),((j*4+1+2*yy)*32)/(h*4));
            const unsigned alpha=p>>24;a+=alpha;r+=((p>>16)&255)*alpha;g+=((p>>8)&255)*alpha;b+=(p&255)*alpha;
        }
        if(a){const unsigned rgb=((r/a)<<16)|((g/a)<<8)|(b/a);auto& dest=frame_[(y+j)*Width+x+i];dest=blend(rgb,dest,(a+2)/4);}
    }
}
void HomeCanvas::BrandLogo(int x,int y){
    if(x<0||y<0||x+InfinityBrand::Width>Width||y+InfinityBrand::Height>Height)return;
    for(int j=0;j<InfinityBrand::Height;++j)for(int i=0;i<InfinityBrand::Width;++i){
        const unsigned p=InfinityBrand::Pixel(i,j),a=p>>24;
        if(a){unsigned& d=frame_[(y+j)*Width+x+i];d=blend(p,d,a);}
    }
}
bool HomeCanvas::Logo(const std::string& file,int x,int y,int w,int h) {
    if(w<=0 || h<=0 || x<0 || y<0 || x+w>Width || y+h>Height) return false;
    FILE* f=std::fopen(file.c_str(),"rb");if(!f) return false;
    std::vector<unsigned char> rgba(128*72*4);
    const bool good=std::fread(&rgba[0],1,rgba.size(),f)==rgba.size() && std::fgetc(f)==EOF;
    std::fclose(f);if(!good) return false;
    for(int j=0;j<h;++j) for(int i=0;i<w;++i) {
        const unsigned p=HdArtwork::Sample(rgba.data(),128,128,72,i,j,w,h);
        unsigned& dest=frame_[(y+j)*Width+x+i];
        if(p>>24)dest=blend(p,dest,p>>24);
    }
    return true;
}
bool HomeCanvas::ProfilePicture(const std::vector<unsigned char>& rgba,int x,int y,int size) {
    if(rgba.size()!=64u*64u*4u||size<=0||size>128||x<0||y<0||
       x>Width-size||y>Height-size)return false;
    bool visible=false;
    for(std::size_t i=3;i<rgba.size();i+=4)if(rgba[i]){visible=true;break;}
    if(!visible)return false;
    for(int j=0;j<size;++j)for(int i=0;i<size;++i){
        const int dx=2*i+1-size,dy=2*j+1-size;
        if(dx*dx+dy*dy>size*size)continue;
        const unsigned p=HdArtwork::Sample(rgba.data(),64,64,64,i,j,size,size);
        if(p>>24){auto& dest=frame_[(y+j)*Width+x+i];dest=blend(p,dest,p>>24);}
    }
    return true;
}
bool HomeCanvas::AvatarFrame(const std::vector<unsigned char>& rgba,unsigned sw,unsigned sh,int x,int y,int w,int h){
    if(!sw||!sh||sw>256||sh>384||rgba.size()!=std::size_t(sw)*sh*4||
       x<0||y<0||w<=0||h<=0||x>=Width||y>=Height||w>Width-x||h>Height-y)return false;
    bool visible=false;for(std::size_t i=3;i<rgba.size();i+=4)if(rgba[i]){visible=true;break;}
    if(!visible)return false;
    int dw=w,dh=h;
    if(int(sw)*h>w*int(sh))dh=std::max(1,w*int(sh)/int(sw));
    else dw=std::max(1,h*int(sw)/int(sh));
    x+=(w-dw)/2;y+=(h-dh)/2;
    for(int j=0;j<dh;++j)for(int i=0;i<dw;++i){
        const unsigned p=HdArtwork::Sample(rgba.data(),sw,sw,sh,i,j,dw,dh);
        if(p>>24){auto& dest=frame_[(y+j)*Width+x+i];dest=blend(p,dest,p>>24);}
    }
    return true;
}
bool HomeCanvas::LocalArt(const std::string& file,bool cover,int x,int y,int w,int h,bool crop,int radius) {
    if(file.empty() || w<=0 || h<=0 || x<0 || y<0 || x>=Width || y>=Height ||
       w>Width-x || h>Height-y) return false;
    size_t slot=0;
    for(;slot<localArt_.size();++slot)
        if(localArt_[slot].file==file && localArt_[slot].cover==cover) break;
    if(slot==localArt_.size()) {
        // Bound the combined decoded art to 16 MiB; at most 16 entries,
        // including negative lookups. Keep the last requested image even on a full cache.
        ArtEntry entry;entry.file=file;entry.cover=cover;
        HdArtwork::Size size{};
        if(HdArtwork::Read(file,cover,entry.rgba,size)){entry.width=size.width;entry.height=size.height;}
        std::size_t used=entry.rgba.size();
        for(const auto& old:localArt_)used+=old.rgba.size();
        while(!localArt_.empty()&&(localArt_.size()>=16||used>16u*1024u*1024u)){
            used-=localArt_.front().rgba.size();localArt_.erase(localArt_.begin());
        }
        slot=localArt_.size();localArt_.push_back(std::move(entry));
    }
    const auto& entry=localArt_[slot];const auto& data=entry.rgba;
    if(data.empty())return false;
    const int sw=entry.width,sh=entry.height;
    int cw=sw,ch=sh,sx=0,sy=0;
    if(crop){
        if(sw*h>w*sh){cw=std::max(1,sh*w/h);sx=(sw-cw)/2;}
        else {ch=std::max(1,sw*h/w);sy=cover?0:(sh-ch)/2;}
    }
    radius=std::max(0,std::min(radius,std::min(w,h)/2));
    for(int j=0;j<h;++j){
        int cut=0,edge=std::min(j,h-1-j);
        if(edge<radius){const int dy=radius-edge-1;while(cut<radius&&(radius-cut-1)*(radius-cut-1)+dy*dy>radius*radius)++cut;}
        for(int i=cut;i<w-cut;++i){
            const unsigned p=HdArtwork::Sample(data.data()+4*(sy*sw+sx),sw,cw,ch,i,j,w,h);
            unsigned& dest=frame_[(y+j)*Width+x+i];
            if(p>>24)dest=blend(p,dest,p>>24);
        }
    }
    return true;
}
void HomeCanvas::Text(int x,int y,const std::string& text,int size,unsigned color,int maxWidth) {
    if(art_.empty()||size<=0||maxWidth<=0)return;
    color=ThemeColor(color);
    const int right=x+maxWidth, w=std::max(1,30*size/22),h=std::max(1,34*size/22);
    // Bilinear alpha resampling of the original font atlas, without double-drawing bold glyphs.
    for(size_t pos=0;pos<text.size();){
        unsigned cp=nextGlyph(text,pos);if(cp<32)cp=' ';
        const int index=int(cp)-32,advance=(glyphWidths[index]*size+11)/22;
        if(x+advance>right)break;
        const int sx=index%32*30,sy=234+index/32*34;
        for(int j=std::max(0,-y);j<h&&y+j<Height;++j){
            const int fy=std::max(0,std::min(33*256,((2*j+1)*34*128/h)-128));
            const int iy=fy>>8,ay=fy&255,iy1=std::min(33,iy+1);
            for(int i=std::max(0,-x);i<w&&x+i<Width&&x+i<right;++i){
                const int fx=std::max(0,std::min(29*256,((2*i+1)*30*128/w)-128));
                const int ix=fx>>8,ax=fx&255,ix1=std::min(29,ix+1);
                const unsigned a0=(art_[(sy+iy)*ArtWidth+sx+ix]>>24)*(256-ax)+(art_[(sy+iy)*ArtWidth+sx+ix1]>>24)*ax;
                const unsigned a1=(art_[(sy+iy1)*ArtWidth+sx+ix]>>24)*(256-ax)+(art_[(sy+iy1)*ArtWidth+sx+ix1]>>24)*ax;
                const unsigned alpha=(a0*(256-ay)+a1*ay+32768)>>16;
                if(alpha){auto& dest=frame_[(y+j)*Width+x+i];dest=blend(color,dest,alpha);}
            }
        }
        x+=advance;
    }
}

void HomeCanvas::Stroke(int x0,int y0,int x1,int y1,unsigned color,int width){
    // Antialiased line capsules, with a bounded pixel rectangle.
    if(width<=0)return;
    color=ThemeColor(color);
    const float dx=float(x1-x0),dy=float(y1-y0),length=dx*dx+dy*dy,r=float(width)/2;
    const int pad=width/2+2;
    for(int y=std::max(0,std::min(y0,y1)-pad);y<std::min(int(Height),std::max(y0,y1)+pad+1);++y)
        for(int x=std::max(0,std::min(x0,x1)-pad);x<std::min(int(Width),std::max(x0,x1)+pad+1);++x){
            const float px=float(x-x0),py=float(y-y0);
            const float t=length?std::max(0.0f,std::min(1.0f,(px*dx+py*dy)/length)):0.0f;
            const float ex=px-t*dx,ey=py-t*dy;
            const float coverage=std::max(0.0f,std::min(1.0f,r+0.5f-std::sqrt(ex*ex+ey*ey)));
            if(coverage>0){auto& dest=frame_[y*Width+x];dest=blend(color,dest,unsigned(coverage*255+0.5f));}
        }
}
// Procedural artwork for titles without a cover. Stable across launches and
// devices, no disk writes, textures, additional frame buffer or network calls.
void HomeCanvas::Landscape(int x,int y,int w,int h,const std::string& title){
    if(w<32||h<32||x<0||y<0||w>Width-x||h>Height-y)return;
    unsigned seed=2166136261u;
    for(unsigned char ch:title)seed=(seed^ch)*16777619u;
    const auto random=[&](){seed=1664525u*seed+1013904223u;return seed>>8;};
    static const unsigned colors[][4]={
        {0xff223066,0xffff897a,0xff704889,0xffffe7a6},
        {0xff101e59,0xff53d9e9,0xff225da0,0xffd7ffff},
        {0xff481f70,0xfff88fe1,0xff8039a2,0xffffd1be},
        {0xff0b3647,0xff9beac2,0xff257981,0xfff9fed6},
        {0xff712440,0xffffb152,0xffa83e46,0xffffeca8},
        {0xff201955,0xff9595fe,0xff4549ac,0xfff5c6fe}
    };
    const auto& pal=colors[(seed>>4)%6];
    const int sun=w*(52+int(random()%24))/100,cy=h*(31+int(random()%12))/100,r=std::min(h/6,w/5);
    for(int j=0;j<h;++j){
        const int corner=std::min(j,h-1-j),cut=corner<8?8-int(std::sqrt(64-(7-corner)*(7-corner))):0;
        auto* line=&frame_[(y+j)*Width+x];
        std::fill(line+cut,line+w-cut,blend(pal[1],pal[0],std::min(255,j*390/h)));
        const int dy=j-cy;
        if(std::abs(dy)<r){
            const int half=int(std::sqrt(r*r-dy*dy));
            std::fill(line+std::max(cut,sun-half),line+std::min(w-cut,sun+half),pal[3]);
        }
    }
    for(int i=0;i<w/6;++i){
        const int px=9+random()%(w-18),py=6+random()%(h/4);
        auto& dest=frame_[(y+py)*Width+x+px];dest=blend(0xffffffff,dest,80+random()%150);
    }
    for(int layer=0;layer<4;++layer){
        int height=0,next=0,base=0;
        const int step=std::max(8,w/(10-layer));
        const auto peak=[&](){return h*(34+layer*11+int(random()%22))/100;};
        height=peak();next=peak();
        const unsigned ink=blend(0xff091125,pal[2],layer*66);
        for(int i=0;i<w;++i){
            if(i-base==step){base=i;height=next;next=peak();}
            const int top=height+(next-height)*(i-base)/step+int(random()%3);
            const int edge=std::min(i,w-1-i);
            const int bottom=h-(edge<8?8-int(std::sqrt(64-(7-edge)*(7-edge))):0);
            for(int j=top;j<bottom;++j)
                frame_[(j+y)*Width+x+i]=ink;
        }
    }
}

void HomeCanvas::Shade(int x,int y,int w,int h,unsigned color,unsigned a,unsigned b){
    if(w<=0||h<=0)return;color=ThemeColor(color);a=std::min(a,255u);b=std::min(b,255u);
    for(int j=std::max(0,-y);j<h&&y+j<Height;++j)
        for(int i=std::max(0,-x);i<w&&x+i<Width;++i){
            unsigned alpha=unsigned((int(a)*(w-i)+int(b)*i)/w);
            auto& p=frame_[(y+j)*Width+x+i];p=blend(color,p,alpha);
        }
}
void HomeCanvas::Glass(int x,int y,int w,int h,bool focused){SeriesTile(x,y,w,h,focused,focused?215:190);}
void HomeCanvas::NeonBackground(){
    // Respect explicit solid/wallpaper preferences; default gradient becomes
    // graphite with luminous curved ribbons, computed without external art.
    if(appearance_.background!=AppearanceSettings::Gradient)return;
    for(int y=0;y<Height;++y)for(int x=0;x<Width;++x){
        int wave=Height-36-(x-Width/2)*(x-Width/2)/4600;
        int d=std::abs(y-wave),d2=std::abs(y-wave+27+x/50);
        int glow=std::max(0,36-d)*2+std::max(0,21-d2)*3;
        int glint=std::max(0,3-d)*30;
        unsigned g=unsigned(std::min(255,18+glow+glint)),rr=unsigned(std::min(255,9+glow/5+glint/2)),bb=unsigned(12+glow/12);
        frame_[y*Width+x]=ThemeColor(0xff000000u|(rr<<16)|(g<<8)|bb);
    }
}
int HomeCanvas::TextWidth(const std::string& text,int size){
    int width=0;
    for(size_t i=0;i<text.size();){
        const auto cp=std::max(32u,nextGlyph(text,i));
        width+=(glyphWidths[cp-32]*size+11)/22;
    }
    return width;
}
void HomeCanvas::CenterText(int x,int y,int w,const std::string& text,int size,unsigned color){
    const int width=TextWidth(text,size);
    Text(x+std::max(0,(w-width)/2),y,text,size,color,w-std::max(0,(w-width)/2));
}


void HomeCanvas::Translucent(int x,int y,int w,int h,unsigned color,unsigned opacity,int radius){
    if(w<=0||h<=0)return;
    radius=std::max(0,std::min(radius,std::min(w,h)/2));
    color=ThemeColor(color);opacity=std::min(opacity,255u);
    for(int j=std::max(0,-y);j<h&&y+j<Height;++j){
        int cut=0,edge=std::min(j,h-1-j);
        if(edge<radius){int dy=radius-edge-1;
            while(cut<radius&&(radius-cut-1)*(radius-cut-1)+dy*dy>radius*radius)++cut;
        }
        for(int i=std::max(cut,-x);i<w-cut&&x+i<Width;++i){
            auto& p=frame_[(y+j)*Width+x+i];p=blend(color,p,opacity);
        }
    }
}
// Draw only the one-pixel rounded perimeter. Do not tint the entire interior.
void HomeCanvas::GlassOutline(int x,int y,int w,int h,unsigned color,unsigned opacity,int radius){
    if(w<3||h<3)return;
    radius=std::max(0,std::min(radius,std::min(w,h)/2));color=ThemeColor(color);
    const auto inset=[](int row,int height,int r){
        int cut=0;const int edge=std::min(row,height-1-row);
        if(edge<r){const int dy=r-edge-1;while(cut<r&&(r-cut-1)*(r-cut-1)+dy*dy>r*r)++cut;}
        return cut;
    };
    for(int j=std::max(0,-y);j<h&&y+j<Height;++j){
        const int outer=inset(j,h,radius);
        const int inner=j==0||j==h-1?w:1+inset(j-1,h-2,std::max(0,radius-1));
        const int left=std::max(outer,-x),right=std::min(w-outer,int(Width)-x);
        const auto paint=[&](int from,int to){for(int i=from;i<to;++i){auto& p=frame_[(y+j)*Width+x+i];p=blend(color,p,std::min(255u,opacity));}};
        // Skip the interior altogether, including on large group frames.
        const int split=std::min(right,inner);
        paint(left,split);paint(std::max(left,std::max(split,w-inner)),right);
    }
}
void HomeCanvas::Surface(int x,int y,int w,int h,unsigned color,int radius,unsigned opacity){
    if(w<=0||h<=0)return;
    const unsigned alpha=appearance_.Opacity(opacity);
    if(w<12||h<12){Translucent(x,y,w,h,color,alpha,radius);return;}
    Translucent(x+1,y+1,w-2,h-2,color,alpha,std::max(0,radius-1));
    GlassOutline(x,y,w,h,0xff709b82u,75,radius);
}
void HomeCanvas::GroupGlass(int x,int y,int w,int h){
    if(w<12||h<12)return;
    // Avoid double darkening when a card is placed inside a category or list.
    Translucent(x+1,y+1,w-2,h-2,0xff081b13u,appearance_.Opacity(72),10);
    GlassOutline(x,y,w,h,0xff709b82u,48,11);
}
void HomeCanvas::GlassBand(int y,int height,unsigned opacity){
    // Theme-aware top/navigation/footer bands, without grey or fixed opacity.
    Translucent(0,y,Width,height,0xff081b13u,appearance_.Opacity(opacity));
}
void HomeCanvas::Footer(){GlassBand(663,57,120);Translucent(28,663,1224,1,0xff709b82u,75);}
void HomeCanvas::NoticeSurface(int x,int y,int w,int h){Translucent(x,y,w,h,0xff102923u,std::max(128u,appearance_.Opacity(242)),6);GlassOutline(x,y,w,h,0xff709b82u,100,6);}
void HomeCanvas::SeriesBackground(){
    if(appearance_.background!=AppearanceSettings::Gradient)return;
    if(theme_==7){
        // Definitive: restrained emerald ambient light over charcoal.
        for(int y=0;y<Height;++y){
            const unsigned vertical=unsigned(Height-y)*24/Height;
            for(int x=0;x<Width;++x){
                const unsigned glow=vertical*unsigned(x)/Width*unsigned(x)/Width;
                frame_[y*Width+x]=0xff000000u|((11+glow/3)<<16)|((17+glow)<<8)|(19+glow/2);
            }
        }
        return;
    }
    // Dark theme-tinted background with off-center ribbons; no neutral grey veil.
    for(int y=0;y<Height;++y)for(int x=0;x<Width;++x){
        const int waveBottom=760-x*3/11+(x-690)*(x-690)/7800;
        const int waveRight=570-(x-960)*3/4+(x-1150)*(x-1150)/2100;
        const int waveLeft=110-x*3/5+x*x/2200;
        const int d0=std::abs(y-waveBottom),d1=std::abs(y-waveRight),d2=std::abs(y-waveLeft);
        const int a0=std::max(0,64-d0),a1=std::max(0,52-d1),a2=std::max(0,40-d2);
        const int glow=a0*a0/150+a1*a1/125*std::max(0,x-850)/430+a2*a2/100*std::max(0,300-x)/300;
        const int glint=std::max(0,3-d0)*8+std::max(0,2-d1)*std::max(0,x-1000)/50;
        const unsigned base=unsigned(6+5*(Height-y)/Height);
        const unsigned red=std::min(255u,base+unsigned(glow/9+glint/4));
        const unsigned green=std::min(255u,base+13+unsigned(glow+glint));
        const unsigned blue=std::min(255u,base+6+unsigned(glow/10));
        frame_[y*Width+x]=ThemeColor(0xff000000u|(red<<16)|(green<<8)|blue);
    }
}
void HomeCanvas::SeriesFocus(int x,int y,int w,int h){
    if(w<12||h<12)return;
    const int pad=FocusInset();
    if(pad)GlassOutline(x-pad,y-pad,w+2*pad,h+2*pad,0xffa8ff00u,80+pad*22,10+pad);
    const unsigned accent=ThemeColor(0xffa8ff00u);
    const int radius=10;
    for(int yy=std::max(0,y);yy<std::min(int(Height),y+h);++yy)
        for(int xx=std::max(0,x);xx<std::min(int(Width),x+w);++xx){
            const float dx=float(std::max(std::abs(2*(xx-x)-(w-1))-(w-2*radius),0))/2;
            const float dy=float(std::max(std::abs(2*(yy-y)-(h-1))-(h-2*radius),0))/2;
            const float d=std::sqrt(dx*dx+dy*dy);
            const float outer=std::max(0.0f,std::min(1.0f,float(radius)+0.5f-d));
            const float inner=std::max(0.0f,std::min(1.0f,float(radius)-2.0f-d));
            const unsigned alpha=unsigned(std::max(0.0f,outer-inner)*255+0.5f)*(75+(appearance_.animations?focusAnimation_:100)/4)/100;
            if(alpha){auto& p=frame_[yy*Width+xx];p=blend(accent,p,alpha);}
        }
}
void HomeCanvas::SeriesTile(int x,int y,int w,int h,bool focused,unsigned opacity){
    if(w<12||h<12)return;
    if(theme_==7){
        Translucent(x+1,y+1,w-2,h-2,0xff202b2cu,std::max(150u,appearance_.Opacity(opacity)),12);
        GlassOutline(x,y,w,h,0xff748484u,focused?105:45,12);
        if(focused){
            if(appearance_.animations)GlassOutline(x,y,w,h,0xffa8ff00u,35+focusAnimation_*45/100,12);
            SeriesFocus(x,y,w,h);
        }
        return;
    }
    // One tinted glass fill. A perimeter-only highlight replaces stacked grey fills.
    Translucent(x+1,y+1,w-2,h-2,0xff081b13u,appearance_.Opacity(opacity),10);
    GlassOutline(x,y,w,h,0xff709b82u,focused?105:72,11);
    const unsigned highlight=ThemeColor(0xff547a60u),reflection=ThemeColor(0xff32633fu);
    for(int yy=3;yy<h-3;++yy){
        const int inset=(yy<10||yy>=h-10)?9:3;
        const unsigned light=unsigned(12*(h-yy)/h);
        for(int xx=inset;xx<w-inset;++xx){
            if(x+xx<0||x+xx>=Width||y+yy<0||y+yy>=Height)continue;
            auto& dest=frame_[(y+yy)*Width+x+xx];
            dest=blend(highlight,dest,light);
            const unsigned glow=unsigned(12*xx/w)*unsigned(yy)/unsigned(h);
            dest=blend(reflection,dest,glow);
        }
    }
    if(focused){Translucent(x+3,y+3,w-6,h-6,0xff448a18u,24+(appearance_.animations?focusAnimation_:100)*26/100,8);SeriesFocus(x,y,w,h);}
}
void HomeCanvas::FinishScene(){
    if(!appearance_.animations||sceneAnimation_>=100)return;
    // Move the completed frame once, including screens with early returns.
    // Replicate the first scanline in the empty top margin.
    const unsigned remaining=100-sceneAnimation_;
    const int rows=theme_==7?int(remaining*remaining*18/10000):int(remaining*12/100);
    if(!rows)return;
    std::memmove(frame_.data()+rows*Width,frame_.data(),(Height-rows)*Width*sizeof(unsigned));
    for(int y=1;y<rows;++y)std::copy_n(frame_.begin(),Width,frame_.begin()+y*Width);
}
void HomeCanvas::SceneAccent(){
    if(!appearance_.animations||sceneAnimation_>=100)return;
    const unsigned progress=theme_==7?100-(100-sceneAnimation_)*(100-sceneAnimation_)/100:sceneAnimation_;
    const int width=24+int(progress)*12;
    Translucent(28,79,std::min(1224,width),2,0xffa8ff00u,(100-sceneAnimation_)*170/100);
}
void HomeCanvas::DimBackdrop(){
    // Bounded three-sample horizontal softening, in place, no additional full-size buffer.
    const unsigned target=appearance_.glass==AppearanceSettings::OpaqueGlass?165:appearance_.glass==AppearanceSettings::DenseGlass?105:appearance_.glass==AppearanceSettings::LightGlass?48:72;
    const unsigned strength=appearance_.animations?target*(40+sceneAnimation_*60/100)/100:target;
    for(int y=0;y<Height;++y){
        unsigned prev=frame_[y*Width];
        for(int x=0;x<Width;++x){
            const unsigned current=frame_[y*Width+x];
            const unsigned next=frame_[y*Width+std::min(x+1,int(Width)-1)];
            frame_[y*Width+x]=blend(0xff040e08u,blend(current,blend(prev,next,128),128),strength);
            prev=current;
        }
    }
}
void HomeCanvas::TextFit(int x,int y,const std::string& text,int size,unsigned color,int maxWidth){
    if(size<=0||maxWidth<=0)return;
    auto advance=[&](unsigned cp){if(cp<32)cp=' ';return (glyphWidths[cp-32]*size+11)/22;};
    const int total=TextWidth(text,size);
    if(total<=maxWidth){Text(x,y,text,size,color,maxWidth);return;}
    const int dots=3*advance('.');
    if(dots>maxWidth)return;
    int used=0;size_t end=0;
    for(size_t i=0;i<text.size();){const int n=advance(nextGlyph(text,i));if(used+n+dots>maxWidth)break;used+=n;end=i;}
    Text(x,y,text.substr(0,end)+"...",size,color,maxWidth);
}

// Symmetric cubic contours in 1280x720 menu coordinates. Rasterize one
// horizontal span on each side without a separate texture or framebuffer.
void HomeCanvas::PadShell(){
    struct Span {int lo=400,hi=0;};
    struct Shape {
        Span rows[405];
        Shape(){
            int x=0,y=233;
            auto curve=[&](int ax,int ay,int bx,int by,int ex,int ey){
                for(int i=0;i<=512;++i){
                    const float t=i/512.f,u=1-t;
                    auto cubic=[&](int a,int b,int c,int d){
                        return int(u*u*u*a+3*u*u*t*b+3*u*t*t*c+t*t*t*d+0.5f);
                    };
                    const int r=cubic(x,ax,bx,ex),j=cubic(y,ay,by,ey)-210;
                    if(j>=0&&j<405){rows[j].lo=std::min(rows[j].lo,r);rows[j].hi=std::max(rows[j].hi,r);}
                }
                x=ex;y=ey;
            };
            curve(112,233,143,211,222,216);
            curve(309,221,316,288,338,390);
            curve(356,473,369,600,316,610);
            curve(266,621,231,543,189,516);
            curve(151,490,82,506,0,506);
        }
    };
    static const Shape shell;
    for(int j=0;j<405;++j){
        auto row=shell.rows[j];if(row.lo>row.hi)continue;
        if(j>=23&&j<=296)row.lo=0;
        const unsigned base=blend(0xff555c63u,0xff171a20u,unsigned((404-j)*220/404));
        for(int r=row.lo;r<=row.hi;++r){
            const int edge=std::min(row.hi-r,row.lo?r-row.lo:400);
            unsigned color=edge<3?0xff111519u:edge<6?0xff777f86u:blend(base,0xff0c1015u,std::min(255,edge*6+75));
            if(j<196&&r>=shell.rows[std::max(0,j-4)].hi&&(j<=26||r>0))color=0xff91989du;
            if(j>287&&(r<shell.rows[std::min(404,j+9)].lo||r>shell.rows[std::min(404,j+9)].hi))color=0xff101317u;
            auto* center=frame_.data()+(210+j)*Width+640;
            center[r]=center[-r]=color;
        }
    }
}
