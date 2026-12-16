#pragma once
#include <string>
#include <algorithm>
#include <vector>
#include "UiLanguage.h"
#include "AppearanceSettings.h"

class HomeCanvas {
public:
    enum { Width = 1280, Height = 720 };
    HomeCanvas();
    bool LoadArt(const char* path);
    const unsigned* Pixels() const { return &frame_[0]; }
    void Background();
    void SetAppearance(const AppearanceSettings& appearance,const std::string& wallpaper);
    void ClearWallpaper(){wallpaperPath_.clear();wallpaperTried_=false;wallpaper_.clear();}
    bool WallpaperReady()const{return !wallpaper_.empty();}
    enum { ThemeCount=8, DefinitiveTheme=7 };
    bool IsDefinitive()const{return theme_==DefinitiveTheme;}
    void SetTheme(unsigned theme){theme_=theme<ThemeCount?theme:0;}
    void SetLanguage(unsigned language){language_=language<UiLanguage::Count?language:0;}
    const char* Tr(const char* key)const{return UiLanguage::Translate(language_,key);}
    unsigned Language()const{return language_;}
    static const char* ThemeName(unsigned theme);
    static const char* ThemeId(unsigned theme){
        static const char* ids[]={"infinity.green","infinity.blue","infinity.amber","infinity.violet","infinity.red","infinity.cyan","infinity.graphite","infinity.definitive"};
        return ids[theme<ThemeCount?theme:0];
    }
    static bool ThemeFromId(const std::string& id,unsigned& theme){
        for(unsigned i=0;i<ThemeCount;++i)if(id==ThemeId(i)){theme=i;return true;}
        return false;
    }
    void VideoRgb(const unsigned char* pixels,unsigned width,unsigned height,double pixelAspect=1.0);
    void CaptureBottom(unsigned rows,std::vector<unsigned>& pixels)const;
    bool RestoreBottom(unsigned rows,const std::vector<unsigned>& pixels);
    void Box(int x, int y, int w, int h, unsigned color, int radius = 0);
    void Glass(int x,int y,int w,int h,bool focused=false);
    void Surface(int x,int y,int w,int h,unsigned color=0xff172c28u,int radius=8,unsigned opacity=198);
    void GlassOutline(int x,int y,int w,int h,unsigned color,unsigned opacity,int radius);
    // Group frames are deliberately less dense than individual cards.
    void GroupGlass(int x,int y,int w,int h);
    void GlassBand(int y,int height,unsigned opacity=100);
    void Footer();
    void NoticeSurface(int x,int y,int w,int h);
    void Stroke(int x0,int y0,int x1,int y1,unsigned color,int width=3);
    void NeonBackground();
    void SeriesBackground();
    void SeriesFocus(int x,int y,int w,int h);
    void DimBackdrop();
    void SeriesTile(int x,int y,int w,int h,bool focused=false,unsigned opacity=204);
    void SetFocusAnimation(unsigned percent){focusAnimation_=percent>100?100:percent;}
    void SetSceneAnimation(unsigned percent){sceneAnimation_=percent>100?100:percent;}
    void SceneAccent();
    void SetFeaturedAnimation(unsigned p){featuredAnimation_=std::min(p,100u);}
    unsigned FeaturedProgress()const{return appearance_.animations?featuredAnimation_:100;}
    int FocusInset()const{return appearance_.animations?int((100-focusAnimation_)*5/100):0;}
    void FinishScene();
    void TextFit(int x,int y,const std::string& text,int size,unsigned color,int maxWidth);
    void Translucent(int x,int y,int w,int h,unsigned color,unsigned opacity,int radius=0);
    void Landscape(int x,int y,int w,int h,const std::string& title);
    void Shade(int x,int y,int w,int h,unsigned color,unsigned leftAlpha,unsigned rightAlpha);
    static int TextWidth(const std::string& text,int size);
    void CenterText(int x,int y,int w,const std::string& text,int size,unsigned color);
    void Image(int sx, int sy, int sw, int sh, int x, int y, int w, int h, unsigned tint = 0xffffffffu);
    bool ProfilePicture(const std::vector<unsigned char>& rgba,int x,int y,int size);
    bool AvatarFrame(const std::vector<unsigned char>& rgba,unsigned sw,unsigned sh,int x,int y,int w,int h);
    void BrandLogo(int x,int y);
    void PadShell();
    void ControllerButton(int kind,int x,int y,int height);
    void RasterIcon(int kind,int x,int y,int size,unsigned tint);
    bool Logo(const std::string& file, int x, int y, int w, int h);
    // HD and legacy raw RGBA artwork, cached with a bounded memory budget.
    bool LocalArt(const std::string& file,bool cover,int x,int y,int w,int h,bool crop=false,int radius=0);
    void ClearLocalArt() { localArt_.clear(); }
    void Text(int x, int y, const std::string& text, int size, unsigned color, int maxWidth);
private:
    struct ArtEntry {
        std::string file;
        bool cover;
        unsigned width=0,height=0;
        std::vector<unsigned char> rgba;
    };
    std::vector<ArtEntry> localArt_;
    std::vector<unsigned> frame_, art_;
    unsigned theme_=0,language_=0,focusAnimation_=100,sceneAnimation_=100,featuredAnimation_=100;
    AppearanceSettings appearance_;
    std::string wallpaperPath_;
    bool wallpaperTried_=false;
    std::vector<unsigned char> wallpaper_;
    unsigned ThemeColor(unsigned color) const;
};
