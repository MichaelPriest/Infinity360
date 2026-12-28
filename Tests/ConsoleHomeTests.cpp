#include "WeatherJson.h"
#include "ConsoleHome.h"
#include "PlaybackHud.h"
#include "DashboardMotion.h"
#include "LaunchStatistics.h"
#include "DashboardLayout.h"
#include "ApprovedHome.h"
#include "InfinityIcons.h"
#include "ControllerButtons.h"
#include "ControllerButtonPixels.h"
#include "GameGrid.h"
#include "DashboardScreenshot.h"
#include "MediaUrl.h"
#include "../Platform/Xbox360/Modules/Emulators/Ps1CoverIndex.h"
#include "../Platform/Xbox360/Modules/Patches/FpsCatalog.h"
#include "../Platform/Xbox360/Modules/IPTV/SourcePolicy.h"
#include <cassert>
#include <algorithm>
#include <chrono>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>

// Explicitly exercise historic controller routes in legacy regression fixtures.
class LegacyFixtureHome : public ConsoleHome {
public:
    LegacyFixtureHome(const std::string& dir,const std::vector<std::string>& roots)
        : ConsoleHome(dir,roots,DashboardLayout::Classic){}
};

#ifdef INFINITY_WITH_LUA
static void openLuaScriptsFromHome(LegacyFixtureHome& home){
    // Normalize the classic Home focus, then follow System > Plugins > R3.
    for(auto key:{ConsoleHome::Up,ConsoleHome::Up,ConsoleHome::Up,ConsoleHome::Left,
                  ConsoleHome::Right,ConsoleHome::Down,ConsoleHome::Right,ConsoleHome::Accept,
                  ConsoleHome::Right,ConsoleHome::Right,ConsoleHome::Right,ConsoleHome::Right,
                  ConsoleHome::Accept,ConsoleHome::Search})home.Press(key);
}
#endif

static int captureScreens(const char* atlas,const char* destination) {
    namespace fs=std::filesystem;
    const auto output=fs::absolute(destination);
    fs::create_directories(output);
    const fs::path root=fs::temp_directory_path()/("infinity-capture-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root/"Games");
    fs::create_directories(root/"UserFiles");
    const std::string dir=root.string()+"/";
    const char* games[]={"Forza Horizon","Halo 3","Gears of War 3","Minecraft","Fable III","Castle Crashers"};
    for(const char* name:games) {
        fs::create_directories(root/"Games"/name);
        // A synthetic XEX2 header supplies metadata without a commercial executable.
        unsigned char raw[160]={};
        auto put=[&](size_t at,unsigned v){for(unsigned i=0;i<4;++i)raw[at+i]=static_cast<unsigned char>(v>>(24-8*i));};
        put(0,0x58455832);put(8,128);put(0x14,1);put(24,0x00040006);put(28,64);
        put(64,0x12345678);put(68,0x20010002);put(72,0x20000000);
        unsigned title=0x494e4600u;
        for(const char* p=name;*p;++p)title=title*31u+static_cast<unsigned char>(*p);
        put(76,title);raw[82]=1;raw[83]=1;
        std::ofstream out(root/"Games"/name/"default.xex",std::ios::binary);
        out.write(reinterpret_cast<const char*>(raw),sizeof raw);
        const auto hex=[](unsigned v){char b[9];std::snprintf(b,sizeof b,"%08X",v);return std::string(b);};
        // Optional authorized artwork inputs for a real-render capture; default CI
        // remains an honest no-art capture. Use the game folder names above.
        if(const char* artRoot=std::getenv("INFINITY_CAPTURE_ART_DIR")){
            const auto source=fs::path(artRoot)/name;
            const auto target=root/"Art"/hex(title);
            for(const auto& art: {std::make_pair("cover.rgba",160u*240u*4u),std::make_pair("background.rgba",640u*360u*4u)}){
                std::error_code ec;
                if(fs::is_regular_file(source/art.first,ec)&&!ec&&fs::file_size(source/art.first,ec)==art.second&&!ec){
                    fs::create_directories(target);
                    fs::copy_file(source/art.first,target/art.first,fs::copy_options::overwrite_existing);
                }
            }
        }
        const auto tu=root/"Content/0000000000000000"/hex(title)/"000B0000";
        fs::create_directories(tu);
        std::string package(0x1800,'\0');package.replace(0,4,"LIVE");
        const auto write=[&](size_t at,unsigned v){for(unsigned i=0;i<4;++i)package[at+i]=static_cast<char>(v>>(24-8*i));};
        write(0x344,0xb0000);write(0x354,0x12345678);write(0x358,0x20010003);write(0x35c,0x20000000);write(0x360,title);
        std::ofstream pkg(tu/"tu00000003_00000000",std::ios::binary);pkg.write(package.data(),package.size());
    }
    {std::ofstream out(root/"aurorax-profile.txt");
     out<<"R\t"<<(root/"Games"/"Halo 3"/"default.xex").string()<<"\n";
     out<<"R\t"<<(root/"Games"/"Forza Horizon"/"default.xex").string()<<"\n";
     out<<"R\t"<<(root/"Games"/"Gears of War 3"/"default.xex").string()<<"\n";
     out<<"F\t"<<(root/"Games"/"Forza Horizon"/"default.xex").string()<<"\n";}
    {std::ofstream out(root/"aurorax-store.tsv");
     for(int i=0;i<5;++i)out<<"demo"<<i<<"\thomebrew\t"<<(i==0?"Demo Homebrew":i==1?"Retro Player":i==2?"Media Tools":i==3?"Demo Theme":"File Utility")
        <<"\t1.0\t"<<(i+1)*1048576<<"\t"<<std::string(64,'a')<<"\thttps://example.invalid/demo"<<i<<".zip\tDemonstration only\n";}
    {std::ofstream out(root/"infinity360-native-queue.tsv");
     for(int i:{2,0,1})out<<"demo"<<i<<"\t"<<std::string(64,'a')<<"\n";}
    {std::ofstream out(root/"playlist.m3u");
     out<<"#EXTM3U\n";
     for(int i=1;i<=5;++i)out<<"#EXTINF:-1 group-title=\"TV ao vivo\",Canal demonstrativo "<<i<<"\nhttps://example.invalid/stream"<<i<<".ts\n";}
    {const auto p=root/"Plugins"/"Demo";fs::create_directories(p);std::ofstream(p/"plugin.axplugin")<<"schema=1\nid=demo.local\nname=Demo local plugin\nversion=1.0\ncategory=app\nentry=default.xex\nenabled=true\n";std::ofstream x(p/"default.xex",std::ios::binary);char header[24]={'X','E','X','2'};x.write(header,sizeof header);}
    {std::ofstream out(root/"launch.ini");
     out<<"[Plugins]\nplugin1=Hdd1:\\LiveEmulation.xex\nplugin2=\nplugin3=\nplugin4=\nplugin5=\n";}
    {std::ofstream out(root/"infinity360-events.log");out<<"N1 U 2026-11-25 21:41Z | Download nativo verificado\nN1 U 2026-11-25 21:40Z | Backup recusado\n2026-11-25 21:30Z | FTP iniciado\n";}
    HomeCanvas canvas;
    if(!canvas.LoadArt(atlas)){fs::remove_all(root);return 2;}
    const std::vector<std::string> roots(1,(root/"Games").string());
    const auto writeFrame=[&](const char* name) {
        std::ofstream out(output/(std::string(name)+".ppm"),std::ios::binary);
        out<<"P6\n1280 720\n255\n";
        const unsigned* pixel=canvas.Pixels();
        for(size_t i=0;i<1280*720;++i) {
            const char rgb[]={static_cast<char>(pixel[i]>>16),static_cast<char>(pixel[i]>>8),static_cast<char>(pixel[i])};
            out.write(rgb,3);
        }
        return !!out;
    };
    const auto save=[&](const char* name,ConsoleHome& menu){
        menu.Draw(canvas,"21:42",1795570920);
        return writeFrame(name);
    };
    bool ok=true;
#ifdef INFINITY_WITH_LUA
    const auto luaDir=root/"Legendas";
    const auto scripts=luaDir/"Scripts"/"Subtitles";
    fs::create_directories(scripts);
    const auto defaults=fs::path(atlas).parent_path().parent_path()/"ReleaseDefaults"/"Scripts"/"Subtitles";
    fs::copy(defaults,scripts,fs::copy_options::recursive);
    const auto previousDirectory=fs::current_path();
    fs::current_path(root);
    for(const bool grid:{true,false}){
        std::ofstream(luaDir/"aurorax-profile.txt")<<"G\t"<<(grid?2:1)<<"\n";
        LegacyFixtureHome captions(luaDir.string()+"/",{"Games"});
        captions.Load();
        openLuaScriptsFromHome(captions);
        captions.Press(ConsoleHome::PageUp);
        captions.Press(ConsoleHome::Down);
        captions.Press(ConsoleHome::Down);
        if(grid)ok=save("79-scripts-legendas",captions)&&ok;
        captions.Press(ConsoleHome::Accept);
        captions.Tick();
        ok=save(grid?"80-grade-legendas":"81-lista-legendas",captions)&&ok;
    }
    fs::current_path(previousDirectory);
#endif
    assert(StoreDownloadHistory::Save(dir,{{"Media Tools","",true,"verified"},{"Demo Theme","",false,"paused"},{"File Utility","",false,"failed"}}));
    ConsoleHome approved(dir,roots);approved.Load();assert(approved.ApprovedHeader());
    ok=save("01-inicio",approved)&&ok;
    {
        ConsoleHome::DownloadView view;
        approved.LoadRemoteStore();
        StoreItem demo{};demo.name="Retro Player";demo.id="demo1";demo.sha256=std::string(64,'a');
        approved.BrowseDownload(view,ConsoleHome::Favorite);
        assert(view.tab==1&&view.library.size()>=6);
        approved.BrowseDownload(view,ConsoleHome::PageDown);assert(view.row==5);
        approved.BrowseDownload(view,ConsoleHome::PageUp);assert(view.row==0);
        approved.BrowseDownload(view,ConsoleHome::Right);assert(view.row==1);
        approved.DrawDownload(canvas,view,demo,67108864,104857600,"4 MiB/s");
        ok=writeFrame("116-download-biblioteca")&&ok;
        approved.BrowseDownload(view,ConsoleHome::Refresh);assert(view.tab==2&&view.row==0);
        approved.DrawDownload(canvas,view,demo,67108864,104857600,"4 MiB/s");
        approved.BrowseDownload(view,ConsoleHome::PageDown);assert(view.row==2);
        ok=writeFrame("117-download-fila")&&ok;
        // Only the active item is protected from removal/reprioritization.
        approved.ManageActiveDownload(view,ConsoleHome::Favorite,demo);
        assert(view.notice.find("pacote ativo")!=std::string::npos);
        view.row=0;approved.ManageActiveDownload(view,ConsoleHome::Accept,demo);
        assert(view.notice.find("inicio")!=std::string::npos);
        approved.BrowseDownload(view,ConsoleHome::Refresh);assert(view.tab==0);
        approved.DrawDownload(canvas,view,demo,67108864,104857600,"4 MiB/s");
        ok=writeFrame("118-download")&&ok;
        approved.BrowseDownload(view,ConsoleHome::Guide);assert(view.tab==3);
        approved.DrawDownload(canvas,view,demo,67108864,104857600,"4 MiB/s");
        ok=writeFrame("127-download-store")&&ok;
        approved.BrowseDownload(view,ConsoleHome::Guide);assert(view.tab==4);
        approved.DrawDownload(canvas,view,demo,67108864,104857600,"4 MiB/s");
        ok=writeFrame("128-download-historico")&&ok;
        ConsoleHome library(dir,roots);library.Load();
        library.Press(ConsoleHome::Right);library.Press(ConsoleHome::Accept);
        ok=save("119-biblioteca",library)&&ok;
        const auto initial=library.VisualScene();
        library.Press(ConsoleHome::Left);library.Press(ConsoleHome::Down);
        assert(library.VisualScene()!=initial);
        library.Press(ConsoleHome::Up);library.Press(ConsoleHome::Right);assert(!library.CategoryFocused());
        assert(library.VisualScene()==initial);
        library.Press(ConsoleHome::Right);
        ok=save("120-biblioteca-foco",library)&&ok;
    }
    { ConsoleHome nav(dir,roots);nav.Load();nav.Press(ConsoleHome::Accept);
      const auto hero=nav.FeaturedKey();nav.Press(ConsoleHome::Favorite);
      assert(nav.FeaturedKey()!=hero); }
    for(int theme : {1,3}){
        auto folder=root/("Palette"+std::to_string(theme));
        fs::create_directories(folder);
        std::ofstream(folder/"aurorax-profile.txt")<<std::ifstream(root/"aurorax-profile.txt").rdbuf()<<"T\t"<<theme<<"\nJ\t1\nM\t1\n";
        ConsoleHome variant(folder.string()+"/",roots);
        variant.Load();
        variant.Press(ConsoleHome::Down);
        ok=save(theme==1?"114-tema-1":"115-tema-3",variant)&&ok;
    }
    {
        ConsoleHome ui(dir,roots);ui.Load();
        ui.Press(ConsoleHome::GlobalGuide);
        for(int i=0;i<6;++i)ui.Press(ConsoleHome::Down);
        ui.Press(ConsoleHome::Accept);
        ok=save("111-aparencia",ui)&&ok;
        ui.Press(ConsoleHome::PageUp);
        ok=save("123-controles",ui)&&ok;
        for(int i=0;i<3;++i)ui.Press(ConsoleHome::Down);
        ui.Press(ConsoleHome::Accept);assert(ui.TestingPad());
        ui.ObservePad({0});
        ui.ObservePad({0,0x1100,8,24200,8300,-12800,-9600,153,229});
        ok=save("124-teste-controle",ui)&&ok;
        ui.ObservePad({0,0x4081,1,-32768,0,32767,-32768,255,0});
        ok=save("125-teste-direcional",ui)&&ok;
        ui.ObservePad({0,16},0);
        ui.ObservePad({0,32768},10);
        for(int i=1;i<=30;++i)ui.ObservePad({0,0,0,865,211,-530,151},10+i*100);
        ok=save("126-resumo-controle",ui)&&ok;
        ui.Press(ConsoleHome::Context);
        ui.Press(ConsoleHome::PageDown);
        ui.Press(ConsoleHome::Up);
        ok=save("121-categorias-config",ui)&&ok;
        ui.Press(ConsoleHome::Right);
        if(std::getenv("INFINITY_CAPTURE_MOTION")){
            DashboardMotion motion;
            motion.Observe(0,ui.VisualScene(),false,true);
            int index=0;
            const auto step=[&](ConsoleHome::Key key,bool page){
                const auto before=ui.VisualScene();
                ui.Press(key);
                assert((before!=ui.VisualScene())==page);
                const unsigned now=1000u*(index/8+1);
                motion.Observe(now,ui.VisualScene(),true,ui.AnimationsEnabled());
                for(unsigned ms=0;ms<=280;ms+=40){
                    const auto frame=motion.Sample(now+ms,true);
                    canvas.SetFocusAnimation(frame.focus);
                    canvas.SetSceneAnimation(frame.scene);
                    ok=save(("motion-"+std::to_string(1000+index++)).c_str(),ui)&&ok;
                }
            };
            step(ConsoleHome::Down,false);
            step(ConsoleHome::Up,false);
            for(int i=0;i<4;++i)step(ConsoleHome::PageDown,true);
            step(ConsoleHome::Down,false);
            step(ConsoleHome::Accept,true);
            step(ConsoleHome::PageDown,true);
            step(ConsoleHome::PageDown,true);
            step(ConsoleHome::Down,false);
            step(ConsoleHome::Back,true);
            fs::remove_all(root);
            return ok?0:1;
        }
        for(int i=0;i<4;++i)ui.Press(ConsoleHome::PageDown);
        ui.Press(ConsoleHome::Down);ui.Press(ConsoleHome::Accept);
        ok=save("112-recursos",ui)&&ok;
        ui.Press(ConsoleHome::Left);
        ok=save("122-categorias-recursos",ui)&&ok;
        ui.Press(ConsoleHome::Right);
        ui.Press(ConsoleHome::PageDown);ui.Press(ConsoleHome::PageDown);
        ok=save("113-recursos-rede",ui)&&ok;
    }
    {ConsoleHome groups(dir,roots);groups.Load();for(int i=0;i<5;++i)groups.Press(ConsoleHome::Right);groups.Press(ConsoleHome::Accept);ok=save("72-home-grupos",groups)&&ok;groups.Press(ConsoleHome::Back);assert(groups.ApprovedHeader());}
    {using namespace ApprovedHome;
     ConsoleHome profile(dir,roots);profile.Load();
     std::vector<std::vector<int>> routes(End);std::vector<bool> seen(End,false);std::vector<int> queue{Home};seen[Home]=true;
     for(size_t k=0;k<queue.size()&&!seen[Awards];++k)for(int d=0;d<4;++d){int n=Move(queue[k],d,6);if(!seen[n]){seen[n]=true;routes[n]=routes[queue[k]];routes[n].push_back(d);queue.push_back(n);}}
     assert(seen[Awards]);for(int d:routes[Awards])profile.Press(static_cast<ConsoleHome::Key>(d));
     profile.Press(ConsoleHome::Accept);profile.Press(ConsoleHome::Down);profile.Press(ConsoleHome::Down);profile.Press(ConsoleHome::Accept);
     assert(profile.QuickGuideOpen()&&profile.SocialGuideFocused());ok=save("78-perfis-home",profile)&&ok;}
    approved.Press(ConsoleHome::Search);assert(approved.QuickGuideOpen());ok=save("40-guia-rapido",approved)&&ok;
    approved.Press(ConsoleHome::Favorite);approved.Press(ConsoleHome::PageDown);ok=save("41-guia-edicao",approved)&&ok;
    approved.Press(ConsoleHome::Back);assert(approved.QuickGuideOrder()==QuickGuide::Default());approved.Press(ConsoleHome::Back);assert(!approved.QuickGuideOpen());
    LegacyFixtureHome menu(dir,roots);menu.Load();
    menu.Press(ConsoleHome::Accept);ok=save("02-biblioteca",menu)&&ok;
    menu.Press(ConsoleHome::Accept);ok=save("03-detalhes",menu)&&ok;
    menu.Press(ConsoleHome::PageDown);ok=save("10-conteudo-tu",menu)&&ok;
    for(const char* name:{"11-dlc","12-saves","13-trainers","14-tu-baixadas","15-backups","16-tu-arquivadas","26-tu-retiradas"}){
        menu.Press(ConsoleHome::Right);ok=save(name,menu)&&ok;
    }
    LegacyFixtureHome apps(dir,roots);apps.Load();apps.Press(ConsoleHome::Down);apps.Press(ConsoleHome::Accept);
    ok=save("17-aplicativos",apps)&&ok;
    LegacyFixtureHome emu(dir,roots);emu.Load();emu.Press(ConsoleHome::Down);emu.Press(ConsoleHome::Right);emu.Press(ConsoleHome::Accept);
    ok=save("18-emuladores",emu)&&ok;
    LegacyFixtureHome files(dir,roots);files.Load();files.Press(ConsoleHome::Right);files.Press(ConsoleHome::Down);files.Press(ConsoleHome::Accept);
    ok=save("19-arquivos",files)&&ok;
    LegacyFixtureHome store(dir,roots);store.Load();store.Press(ConsoleHome::PageDown);
    ok=save("04-loja",store)&&ok;
    store.Press(ConsoleHome::Accept);ok=save("05-produto",store)&&ok;
    LegacyFixtureHome tv(dir,roots);tv.Load();tv.Press(ConsoleHome::Right);tv.Press(ConsoleHome::Accept);
    tv.Press(ConsoleHome::Right);ok=save("06-iptv",tv)&&ok;
    LegacyFixtureHome system(dir,roots);system.Load();
    system.Press(ConsoleHome::Right);system.Press(ConsoleHome::Down);
    system.Press(ConsoleHome::Right);system.Press(ConsoleHome::Accept);
    ok=save("07-sistema",system)&&ok;
    const char* pages[]={"20-armazenamento","08-rede","21-sensores","22-downloads","09-plugins","23-eventos","24-dvd","25-configuracoes"};
    for(int i=0;i<8;++i){
        system.Press(ConsoleHome::Accept);ok=save(pages[i],system)&&ok;
        if(i==1){system.Press(ConsoleHome::PageDown);ok=save("29-rede-udp",system)&&ok;system.Press(ConsoleHome::Search);ok=save("50-link-opcoes",system)&&ok;system.Press(ConsoleHome::Back);system.Press(ConsoleHome::Guide);ok=save("43-configurar-rede",system)&&ok;system.Press(ConsoleHome::Back);system.Press(ConsoleHome::PageUp);system.Press(ConsoleHome::Guide);ok=save("48-smb",system)&&ok;system.Press(ConsoleHome::Guide);ok=save("49-smb-config",system)&&ok;system.Press(ConsoleHome::Back);system.Press(ConsoleHome::Back);}
        if(i==2){system.Press(ConsoleHome::PageDown);ok=save("28-video-kernel",system)&&ok;system.Press(ConsoleHome::PageUp);system.Press(ConsoleHome::Guide);ok=save("45-temperaturas",system)&&ok;system.Press(ConsoleHome::PageDown);ok=save("47-refrigeracao",system)&&ok;system.Press(ConsoleHome::PageUp);system.Press(ConsoleHome::Guide);}
        if(i==4){system.Press(ConsoleHome::Guide);ok=save("44-plugins-locais",system)&&ok;system.Press(ConsoleHome::Guide);}
        if(i==5){system.Press(ConsoleHome::PageDown);ok=save("38-notificacoes-pendentes",system)&&ok;system.Press(ConsoleHome::PageDown);ok=save("39-notificacoes-alertas",system)&&ok;system.Press(ConsoleHome::Favorite);assert(system.UnreadNotifications()==0);}
        if(i==3){
            system.Press(ConsoleHome::PageDown);ok=save("27-fila-store",system)&&ok;
            system.Press(ConsoleHome::PageDown);
        }
        system.Press(ConsoleHome::Back);
        if(i<7)system.Press(ConsoleHome::Right);
        else {
            system.Press(ConsoleHome::Accept);
            for(const char* name:{"30-tema-azul","31-tema-ambar","32-tema-violeta","33-tema-vermelho","34-tema-ciano","35-tema-grafite"}){
                system.Press(ConsoleHome::Right);ok=save(name,system)&&ok;
            }
            system.Press(ConsoleHome::Right);
            system.Press(ConsoleHome::PageDown);assert(system.Language()==1);ok=save("36-english",system)&&ok;
            system.Press(ConsoleHome::PageDown);assert(system.Language()==2);ok=save("37-espanol",system)&&ok;
            {LegacyFixtureHome persisted(dir,roots);persisted.Load();assert(persisted.Language()==2);}
            system.Press(ConsoleHome::PageDown);assert(system.Language()==0);
            system.Press(ConsoleHome::Down);ok=save("42-marcos-locais",system)&&ok;system.Press(ConsoleHome::Accept);ok=save("52-conquistas-gpd",system)&&ok;system.Press(ConsoleHome::Favorite);system.Press(ConsoleHome::Accept);assert(system.TakeNativeSocialRequest()==InfinitySocial::NativeAction::None);system.Press(ConsoleHome::Back);system.Press(ConsoleHome::Back);system.Press(ConsoleHome::Favorite);ok=save("53-aparencia",system)&&ok;system.Press(ConsoleHome::Back);system.Press(ConsoleHome::Guide);ok=save("51-perfis-saves",system)&&ok;system.Press(ConsoleHome::Back);system.Press(ConsoleHome::Up);system.Press(ConsoleHome::Accept);ok=save("46-energia",system)&&ok;system.Press(ConsoleHome::Back);system.Press(ConsoleHome::Back);
        }
    }
    {
        ConsoleHome hub(dir,roots);hub.Load();
        for(int i=0;i<5;++i)hub.Press(ConsoleHome::Right);
        hub.Press(ConsoleHome::Accept);hub.Press(ConsoleHome::Accept);
        hub.Press(ConsoleHome::Accept);ok=save("89-armazenamento-moderno",hub)&&ok;hub.Press(ConsoleHome::Back);
        hub.Press(ConsoleHome::Right);hub.Press(ConsoleHome::Accept);ok=save("90-rede-moderna",hub)&&ok;hub.Press(ConsoleHome::Back);
        for(int i=0;i<3;++i)hub.Press(ConsoleHome::Right);
        hub.Press(ConsoleHome::Accept);hub.Press(ConsoleHome::Search);ok=save("91-lua-moderno",hub)&&ok;hub.Press(ConsoleHome::Back);hub.Press(ConsoleHome::Back);
        for(int i=0;i<3;++i)hub.Press(ConsoleHome::Right);
        hub.Press(ConsoleHome::Accept);ok=save("92-perfis-moderno",hub)&&ok;
        hub.Press(ConsoleHome::Down);hub.Press(ConsoleHome::Accept);ok=save("99-conquistas-moderno",hub)&&ok;
        hub.Press(ConsoleHome::Back);hub.Press(ConsoleHome::Guide);ok=save("100-saves-moderno",hub)&&ok;
    }
    {
        ConsoleHome context(dir,roots);context.Load();context.Press(ConsoleHome::Right);context.Press(ConsoleHome::Accept);
        context.Press(ConsoleHome::Context);assert(context.ContextOpen());ok=save("93-opcoes-contextuais",context)&&ok;
        context.Press(ConsoleHome::Back);assert(!context.ContextOpen());
        context.Press(ConsoleHome::Context);context.Press(ConsoleHome::GlobalGuide);assert(!context.ContextOpen()&&context.QuickGuideOpen());
        context.Press(ConsoleHome::GlobalGuide);assert(!context.QuickGuideOpen());
    }
    {
        ConsoleHome filesModern(dir,roots);filesModern.Load();
        using namespace ApprovedHome;
        std::vector<std::vector<int>> routes(End);std::vector<bool> seen(End,false);std::vector<int> queue{Home};seen[Home]=true;
        for(size_t k=0;k<queue.size()&&!seen[Disc];++k)for(int d=0;d<4;++d){int n=Move(queue[k],d,6);if(!seen[n]){seen[n]=true;routes[n]=routes[queue[k]];routes[n].push_back(d);queue.push_back(n);}}
        assert(seen[Disc]);for(int d:routes[Disc])filesModern.Press(static_cast<ConsoleHome::Key>(d));
        filesModern.Press(ConsoleHome::Accept);filesModern.Press(ConsoleHome::Down);filesModern.Press(ConsoleHome::Accept);
        assert(!filesModern.ApprovedHeader());ok=save("96-arquivos-moderno",filesModern)&&ok;
        ConsoleHome events(dir,roots);events.Load();events.Press(ConsoleHome::PageUp);
        assert(!events.ApprovedHeader());ok=save("97-notificacoes-moderno",events)&&ok;
        ConsoleHome telemetry(dir,roots);telemetry.Load();
        for(int i=0;i<5;++i)telemetry.Press(ConsoleHome::Right);
        telemetry.Press(ConsoleHome::Accept);telemetry.Press(ConsoleHome::Accept);
        telemetry.Press(ConsoleHome::Right);telemetry.Press(ConsoleHome::Right);telemetry.Press(ConsoleHome::Accept);
        ok=save("98-telemetria-moderno",telemetry)&&ok;
        telemetry.Press(ConsoleHome::Guide);ok=save("101-temperaturas-moderno",telemetry)&&ok;
        telemetry.Press(ConsoleHome::PageDown);ok=save("102-refrigeracao-moderno",telemetry)&&ok;
        filesModern.Press(ConsoleHome::Back);
    }
    {
        const auto netRoot=root/"NetworkModern";fs::create_directories(netRoot);
        std::ofstream(netRoot/"aurorax-profile.txt")<<"J\t1\nM\t1\n";
        ConsoleHome net(netRoot.string()+"/",roots);net.Load();assert(net.ApprovedHeader());
        // From Home, enter System hub explicitly, then the network panel.
        for(int i=0;i<5;++i)net.Press(ConsoleHome::Right);
        net.Press(ConsoleHome::Accept);net.Press(ConsoleHome::Accept);
        net.Press(ConsoleHome::Right);net.Press(ConsoleHome::Accept);
        net.Press(ConsoleHome::PageDown);ok=save("106-udp-moderno",net)&&ok;
        net.Press(ConsoleHome::Context);assert(net.ContextOpen());net.Press(ConsoleHome::Accept);ok=save("107-udp-opcoes-moderno",net)&&ok;
        net.Press(ConsoleHome::Back);net.Press(ConsoleHome::PageUp);net.Press(ConsoleHome::Guide);ok=save("108-smb-moderno",net)&&ok;
        net.Press(ConsoleHome::Guide);ok=save("109-smb-ip-moderno",net)&&ok;
    }
    {
        const auto glassRoot=root/"GlassPreview";fs::create_directories(glassRoot);
        std::ofstream(glassRoot/"aurorax-profile.txt")<<"J\t1\nM\t1\n";
        ConsoleHome glass(glassRoot.string()+"/",roots);glass.Load();assert(glass.ApprovedHeader());
        glass.Press(ConsoleHome::GlobalGuide);
        for(int i=0;i<6;++i)glass.Press(ConsoleHome::Down);
        glass.Press(ConsoleHome::Accept);glass.Press(ConsoleHome::Right);
        glass.Press(ConsoleHome::Down);glass.Press(ConsoleHome::Down); // glass mode
        glass.Press(ConsoleHome::Left); // balanced default -> light
        const char* names[]={"110-vidro-leve","111-vidro-equilibrado","112-vidro-denso","113-vidro-opaco"};
        for(const char* name:names){ok=save(name,glass)&&ok;glass.Press(ConsoleHome::Right);}
    }
    // The actual settings editor (not the old console-status panel), all seven palettes.
    {
        ConsoleHome themed(dir,roots);themed.Load();
        themed.Press(ConsoleHome::GlobalGuide);
        for(int i=0;i<6;++i)themed.Press(ConsoleHome::Down);
        themed.Press(ConsoleHome::Accept);themed.Press(ConsoleHome::Right);
        for(unsigned i=0;i<HomeCanvas::ThemeCount;++i){
            const auto name=std::to_string(82+i)+"-config-tema-"+std::to_string(i);
            ok=save(name.c_str(),themed)&&ok;themed.Press(ConsoleHome::Right);
        }
        themed.Press(ConsoleHome::PageDown);themed.Press(ConsoleHome::PageDown);
        themed.Press(ConsoleHome::GlobalGuide);assert(themed.QuickGuideOpen());
        themed.Press(ConsoleHome::GlobalGuide);assert(!themed.QuickGuideOpen());
    }
    // Real renderer captures for the nine modern home layouts and cover grid.
    for(unsigned style=1;style<DashboardLayout::Count;++style){
        {std::ofstream out(root/"aurorax-profile.txt",std::ios::app);out<<"J\t"<<style<<"\nG\t2\n";}
        LegacyFixtureHome modern(dir,roots);modern.Load();
        const auto name=std::to_string(53+style)+"-layout-"+std::to_string(style);
        ok=save(name.c_str(),modern)&&ok;
        if(style==DashboardLayout::TopIcons){modern.Press(ConsoleHome::Right);modern.Press(ConsoleHome::Accept);ok=save("63-biblioteca-grade",modern)&&ok;
            modern.Press(ConsoleHome::Up);ok=save("64-biblioteca-filtros",modern)&&ok;
            modern.Press(ConsoleHome::Right);modern.Press(ConsoleHome::Accept);ok=save("65-detalhes-moderno",modern)&&ok;
            modern.Press(ConsoleHome::Guide);ok=save("103-arte-moderna",modern)&&ok;modern.Press(ConsoleHome::Back);
            modern.Press(ConsoleHome::PageDown);ok=save("94-conteudo-moderno",modern)&&ok;
            modern.Press(ConsoleHome::Right);ok=save("95-dlc-moderno",modern)&&ok;modern.Press(ConsoleHome::Back);
            modern.Press(ConsoleHome::Back);modern.Press(ConsoleHome::Guide);ok=save("104-teclado-moderno",modern)&&ok;modern.Press(ConsoleHome::Back);
            modern.Press(ConsoleHome::PageDown);ok=save("105-colecoes-moderno",modern)&&ok;modern.Press(ConsoleHome::Back);
            modern.Press(ConsoleHome::Back);modern.Press(ConsoleHome::PageDown);ok=save("66-store-moderna",modern)&&ok;
            modern.Press(ConsoleHome::Accept);ok=save("67-store-produto-moderno",modern)&&ok;
            modern.Press(ConsoleHome::Back);modern.Press(ConsoleHome::Search);ok=save("68-fontes-store",modern)&&ok;
            fs::create_directories(root/"UserFiles/StoreCatalogs");
            {std::ofstream sources(root/"UserFiles/StoreCatalogs/providers-import.tsv");sources<<"fixture\tCatalogo de teste\thttps://example.invalid/catalog.tsv\t3\t"<<std::string(64,'a')<<"\n";}
            modern.Press(ConsoleHome::PageUp);ok=save("131-store-fontes-revisao",modern)&&ok;
            modern.ControllerChanged();modern.Press(ConsoleHome::PageUp);
            assert(!fs::exists(root/"UserFiles/StoreCatalogs/providers-config.tsv"));
            modern.Press(ConsoleHome::Back);

            modern.Press(ConsoleHome::Back);modern.Press(ConsoleHome::Back);
            modern.Press(ConsoleHome::Right);modern.Press(ConsoleHome::Right);modern.Press(ConsoleHome::Accept);ok=save("69-iptv-moderno",modern)&&ok;
            LegacyFixtureHome profile(dir,roots);profile.Load();
            InfinitySocial::Snapshot fixture;
            fixture.slots[0]={InfinitySocial::SignIn::Local,InfinitySocial::Origin::Test,false,"PerfilTeste","",false,0};
            // Synthetic color tile exercises the renderer; origin remains Test.
            fixture.slots[0].gamerpic.resize(InfinitySocial::GamerpicBytes);
            for(std::size_t i=0;i<InfinitySocial::GamerpicBytes;i+=4){
                fixture.slots[0].gamerpic[i]=40;
                fixture.slots[0].gamerpic[i+1]=static_cast<unsigned char>((i/4)%64*4);
                fixture.slots[0].gamerpic[i+2]=180;
                fixture.slots[0].gamerpic[i+3]=255;
            }
            profile.SetSocialSnapshot(fixture,0);
            assert(profile.SocialHeader().origin==InfinitySocial::Origin::Test);
            ok=save("70-perfil-teste",profile)&&ok;
            // Second synthetic tile verifies avatar + gamerpic compositing, never a real identity.
            fixture.slots[0].avatarPortrait.resize(InfinitySocial::GamerpicBytes);
            for(std::size_t i=0;i<InfinitySocial::GamerpicBytes;i+=4){
                fixture.slots[0].avatarPortrait[i]=180;
                fixture.slots[0].avatarPortrait[i+1]=85;
                fixture.slots[0].avatarPortrait[i+2]=static_cast<unsigned char>((i/4)%64*4);
                fixture.slots[0].avatarPortrait[i+3]=255;
            }
            profile.SetSocialSnapshot(fixture,0);
            assert(InfinitySocial::ValidGamerpic(profile.SocialHeader().avatarPortrait));
            ok=save("74-avatar-perfil-teste",profile)&&ok;
            profile.Press(ConsoleHome::Search);
            assert(profile.QuickGuideOpen());
            profile.Press(ConsoleHome::PageUp);
            assert(!profile.TakeSigninRequest()); // Host never opens a native Xbox dialog.
            assert(profile.QuickGuideOpen());
            profile.Press(ConsoleHome::Right);
            assert(profile.SocialGuideFocused());
            profile.Press(ConsoleHome::Refresh);assert(profile.AvatarGuideOpen());
            profile.Press(ConsoleHome::Favorite);
            assert(profile.TakeNativeSocialRequest()==InfinitySocial::NativeAction::None);
            profile.Press(ConsoleHome::Refresh);assert(!profile.TakeAvatarBodyRequest());
            assert(!profile.AvatarAutoDue(0)); // fixture never arms native artwork
            profile.Press(ConsoleHome::Accept);profile.Press(ConsoleHome::Accept);
            assert(profile.TakeNativeSocialRequest()==InfinitySocial::NativeAction::None);
            profile.Press(ConsoleHome::PageDown);
            {std::ifstream in(dir+"aurorax-profile.txt");std::string data((std::istreambuf_iterator<char>(in)),{});assert(data.find("B\t1\n")!=std::string::npos);}
            profile.Press(ConsoleHome::PageDown);profile.Press(ConsoleHome::PageDown);
            profile.Press(ConsoleHome::PageDown); // return to official display
            ok=save("75-avatar-diagnostico",profile)&&ok;
            profile.Press(ConsoleHome::Guide);
            ok=save("129-avatar-editor-3d",profile)&&ok;
            profile.Press(ConsoleHome::Right);
            profile.Press(ConsoleHome::Down);profile.Press(ConsoleHome::Right);
            profile.Press(ConsoleHome::Down);profile.Press(ConsoleHome::Right);
            profile.Press(ConsoleHome::PageDown);profile.Press(ConsoleHome::PageDown);
            ok=save("130-avatar-personalizado-3d",profile)&&ok;
            profile.Press(ConsoleHome::Accept);
            {std::ifstream in(dir+"aurorax-profile.txt");std::string data((std::istreambuf_iterator<char>(in)),{});assert(data.find("B\t3\n")!=std::string::npos&&data.find("E\t21100\n")!=std::string::npos);}
            profile.Press(ConsoleHome::PageDown); // restore official art for legacy diagnostics
            profile.Press(ConsoleHome::Back);assert(!profile.AvatarGuideOpen());
            {HomeCanvas frameCanvas;std::vector<unsigned char> frame(32*64*4,255);
             assert(frameCanvas.AvatarFrame(frame,32,64,0,0,100,100));
             assert(!frameCanvas.AvatarFrame(frame,32,64,-1,0,100,100));
             assert(!frameCanvas.AvatarFrame(frame,32,63,0,0,100,100));}
            profile.Press(ConsoleHome::Accept);
            assert(profile.TakeNativeSocialRequest()==InfinitySocial::NativeAction::None);
            profile.Press(ConsoleHome::Down);
            profile.Press(ConsoleHome::Accept);
            assert(profile.FriendGuideOpen());
            assert(!profile.TakeFriendRosterRequest());
            assert(!profile.HasFriendPresence()&&profile.FriendsPlaying(1)==0);
            assert(profile.UpdateFriendPresence(0,true,true));
            assert(!profile.TakeFriendRosterRequest()); // auto never arms without a successful native result
            assert(profile.UpdateFriendPresence(0,false,true));
            profile.Press(ConsoleHome::Accept);profile.Press(ConsoleHome::Right);
            assert(profile.TakeNativeSocialRequest()==InfinitySocial::NativeAction::None);
            ok=save("73-amigos-xbox",profile)&&ok;
            profile.Press(ConsoleHome::PageDown);profile.Press(ConsoleHome::Refresh);
            assert(!profile.TakeFriendRosterRequest());
            profile.Press(ConsoleHome::Favorite);
            assert(profile.TakeNativeSocialRequest()==InfinitySocial::NativeAction::None);
            profile.Press(ConsoleHome::Back);assert(!profile.FriendGuideOpen());
            profile.Press(ConsoleHome::Down);profile.Press(ConsoleHome::Accept);
            assert(profile.TakeNativeSocialRequest()==InfinitySocial::NativeAction::None);
            profile.Press(ConsoleHome::Down);profile.Press(ConsoleHome::Accept);
            assert(profile.CommunicationGuideOpen());
            ok=save("76-comunicacao-xbox",profile)&&ok;
            profile.Press(ConsoleHome::Favorite);assert(profile.PrivilegeGuideOpen());
            profile.Press(ConsoleHome::Refresh);assert(!profile.TakePrivilegeRequest());
            ok=save("77-permissoes-xbox",profile)&&ok;
            profile.Press(ConsoleHome::Back);assert(!profile.PrivilegeGuideOpen()&&profile.CommunicationGuideOpen());
            for(int i=0;i<4;++i){
                profile.Press(ConsoleHome::Accept);
                assert(profile.TakeNativeSocialRequest()==InfinitySocial::NativeAction::None);
                profile.Press(ConsoleHome::Down);
            }
            profile.Press(ConsoleHome::Back);assert(!profile.CommunicationGuideOpen());
            profile.Press(ConsoleHome::Down);profile.Press(ConsoleHome::Accept);
            assert(profile.TakeNativeSocialRequest()==InfinitySocial::NativeAction::None);
            profile.Press(ConsoleHome::Down);profile.Press(ConsoleHome::Accept);
            assert(profile.TakeNativeSocialRequest()==InfinitySocial::NativeAction::None);
            ok=save("71-guia-perfil-teste",profile)&&ok;
            profile.Press(ConsoleHome::Left);
            assert(!profile.SocialGuideFocused());
            assert(profile.QuickGuideOpen());
        }
    }
    fs::remove_all(root);
    return ok?0:3;
}

int main(int argc,char** argv) {
    {
        using namespace InfinityAvatar3D;
        Style s,parsed;assert(Style::Parse(s.Encode(),parsed)&&!Style::Parse("99999",parsed));
        const auto a=Render(s,0),b=Render(s,0),c=Render(s,0,6);
        assert(a==b&&a!=c&&a.size()==Width*Height*4);
        size_t opaque=0;for(size_t i=3;i<a.size();i+=4)opaque+=a[i]!=0;
        assert(opaque>Width*Height/8&&opaque<Width*Height*3/4);
        s.Cycle(0,1);assert(Render(s,0)!=a);
        s.pose=1;assert(Render(s,4)!=Render(s,20));
    }
    if(argc==3)return captureScreens(argv[1],argv[2]);
    assert(argc==2);
    namespace fs=std::filesystem;
    const auto root=fs::temp_directory_path()/("aurorax-home-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
#ifdef INFINITY_STORE_ZIP
    {
        // Exercise the actual update screen; approval is local, a second press
        // is required, and installation consent cannot turn into launch consent.
        const auto p=root/"UpdateUI",store=p/"UserFiles/Store";
        fs::create_directories(store);
        const std::string id="infinity-0123456789ab",hash(64,'a');
        const auto target=p/"UserFiles/DashboardVersions"/id;
        std::ofstream(p/"infinity360-update.tsv")<<id<<"\t9.9.9\t4096\t"<<hash<<"\n";
        std::ofstream(p/"enable-dashboard-update.txt")<<"ENABLE-DASHBOARD-UPDATE\n";
        std::ofstream(store/"Infinity360-Update-XSDK-9.9.9.pkg",std::ios::binary)<<std::string(4096,'p');
        LegacyFixtureHome app(p.string()+"/",{});app.Load();
        for(auto k:{ConsoleHome::Right,ConsoleHome::Down,ConsoleHome::Right,ConsoleHome::Accept})app.Press(k);
        for(int i=0;i<7;++i)app.Press(ConsoleHome::Right);
        app.Press(ConsoleHome::Accept);app.Press(ConsoleHome::Search);
        StoreItem item;
        assert(!app.RemoteAllowed(ConsoleHome::Accept));
        app.Press(ConsoleHome::Accept);assert(!app.TakeDashboardUpdate(item));
        app.ControllerChanged();
        app.Press(ConsoleHome::Accept);assert(!app.TakeDashboardUpdate(item));
        app.Press(ConsoleHome::Accept);assert(app.TakeDashboardUpdate(item)&&item.id==id);
        app.Press(ConsoleHome::Accept);
        fs::create_directories(target);
        std::string raw(8192,'\0');raw.replace(0,4,"XEX2");
        raw[10]=16;raw[19]=32;
        std::ofstream(target/"default.xex",std::ios::binary).write(raw.data(),raw.size());
        std::ofstream(target/"infinity-install.txt")<<hash<<"\t8192\n";
        app.Press(ConsoleHome::Accept);assert(!app.TakeDashboardLaunch(item)&&!app.TakeDashboardUpdate(item));
        app.Press(ConsoleHome::Accept);assert(!app.TakeDashboardLaunch(item));
        app.Press(ConsoleHome::Accept);assert(app.TakeDashboardLaunch(item)&&item.id==id);
        app.Press(ConsoleHome::Accept);app.Press(ConsoleHome::Back);
        assert(!app.TakeDashboardLaunch(item));
        app.Press(ConsoleHome::Accept);app.ControllerChanged();app.Press(ConsoleHome::Accept);
        assert(!app.TakeDashboardLaunch(item));
        // Simulate the verified response from the native HTTPS backend.
        app.ControllerChanged();
        StoreItem offer;
        const std::string newerId="infinity-123456789abc";
        const std::string row=newerId+"\t10.0.0\t4096\t"+hash+"\n";
        assert(DashboardUpdate::Parse(row,offer));
        app.DashboardReleaseResult(offer,"Official release",true);
        app.Press(ConsoleHome::Accept);assert(!app.TakeDashboardDownload(item));
        app.ControllerChanged();
        app.Press(ConsoleHome::Accept);assert(!app.TakeDashboardDownload(item));
        app.Press(ConsoleHome::Accept);assert(app.TakeDashboardDownload(item)&&item.id==newerId);
        assert(!app.TakeDashboardUpdate(item));
        std::ofstream(store/"infinity360-online-update.tsv")<<row;
        std::ofstream(store/(newerId+".pkg"),std::ios::binary)<<std::string(4096,'p');
        app.DashboardDownloadResult("Verified",true);
        app.Press(ConsoleHome::Accept);assert(!app.TakeDashboardUpdate(item));
        app.Press(ConsoleHome::Accept);assert(app.TakeDashboardUpdate(item)&&item.id==newerId);
        fs::remove(p/"enable-dashboard-update.txt");
        app.Press(ConsoleHome::Accept);assert(!app.TakeDashboardLaunch(item)&&!app.TakeDashboardUpdate(item)&&!app.TakeDashboardDownload(item));
    }
#endif
    {
        PadReport report;
        using Sample=ConsoleHome::PadSample;
        report.Update(Sample{0,0x1001,0,0,0,0,0,127,255},0,0);
        report.Update(Sample{0,16},0,10);
        assert(report.visible&&report.seen==0x1011&&report.peak[0]==127&&report.peak[1]==255);
        report.Update(Sample{0,32768},0,100);
        for(int i=1;i<=30;++i)report.Update(Sample{0,0,0,i<10?32767:1400,0,-32768,0},0,100+i*100);
        assert(report.phase==PadReport::Complete&&report.samples==20&&report.rest[0]==1400&&report.rest[1]==32768);
        assert(report.seen==0x1011);
        report.Update(Sample{0,32768},0,3200);report.Update(Sample{0},0,4000);
        assert(report.phase==PadReport::Interrupted);
        report.Update(Sample{0,16384},0,4100);
        assert(!report.visible&&!report.seen&&!report.peak[1]);
    }
    {
        const auto p=root/"Navigation";fs::create_directories(p);
        const auto open=[](ConsoleHome& app){
            app.Press(ConsoleHome::GlobalGuide);
            for(int i=0;i<6;++i)app.Press(ConsoleHome::Down);
            app.Press(ConsoleHome::Accept);app.Press(ConsoleHome::PageUp);
        };
        ConsoleHome app(p.string()+"/",{});app.Load();open(app);
        assert(app.Navigation().Encode()=="111");
        for(int i=0;i<3;++i)app.Press(ConsoleHome::Down);
        app.Press(ConsoleHome::Accept);assert(app.TestingPad());
        assert(app.ObservePad({2,0x2000,0,-32768,32767,0,0,255,0}));
        assert(!app.ObservePad({2,0x2000,0,-32768,32767,0,0,255,0}));
        assert(app.ObservePad({}));
        for(auto k:{ConsoleHome::GlobalGuide,ConsoleHome::Accept,ConsoleHome::Back,ConsoleHome::Refresh,ConsoleHome::Right})
            assert(app.Press(k).empty()&&app.TestingPad());
        assert(!app.RemoteAllowed(ConsoleHome::Accept));
        app.Press(ConsoleHome::Context);assert(!app.TestingPad());
        app.Press(ConsoleHome::Down); // stay on the last row
        for(int i=0;i<3;++i)app.Press(ConsoleHome::Up);
        app.Press(ConsoleHome::Right);app.Press(ConsoleHome::Right);
        app.Press(ConsoleHome::Down);app.Press(ConsoleHome::Right);
        app.Press(ConsoleHome::Down);app.Press(ConsoleHome::Left);
        assert(app.Navigation().Encode()=="320");app.Press(ConsoleHome::Refresh);
        ConsoleHome saved(p.string()+"/",{});saved.Load();
        assert(saved.Navigation().Encode()=="320");open(saved);
        saved.Press(ConsoleHome::Favorite);assert(saved.Navigation().Encode()=="111");
        saved.Press(ConsoleHome::Back);saved.Press(ConsoleHome::Back);
        assert(saved.Navigation().Encode()=="320");
    }
    {
        const auto p=root/"Resources";fs::create_directories(p);
        ConsoleHome dash(p.string()+"/",{});dash.Load();
        dash.Press(ConsoleHome::GlobalGuide);
        for(int i=0;i<6;++i)dash.Press(ConsoleHome::Down);
        dash.Press(ConsoleHome::Accept);
        assert(dash.CategoryFocused());
        const auto appearance=dash.VisualScene();
        dash.Press(ConsoleHome::Up);assert(dash.CategoryFocused());
        dash.Press(ConsoleHome::Down);assert(dash.VisualScene()!=appearance);
        dash.Press(ConsoleHome::Up);assert(dash.VisualScene()==appearance);
        for(int i=0;i<4;++i)dash.Press(ConsoleHome::Down);
        dash.Press(ConsoleHome::Right);assert(!dash.CategoryFocused());
        dash.Press(ConsoleHome::Left);assert(dash.CategoryFocused());
        dash.Press(ConsoleHome::Right);dash.Press(ConsoleHome::Down);dash.Press(ConsoleHome::Right);
        const auto resources=dash.VisualScene();
        dash.Press(ConsoleHome::Left);assert(dash.CategoryFocused());
        dash.Press(ConsoleHome::Down);assert(dash.VisualScene()!=resources);
        dash.Press(ConsoleHome::Up);assert(dash.VisualScene()==resources);
        dash.Press(ConsoleHome::Accept);assert(!dash.CategoryFocused());
        const auto marker=p/"enable-content-backup.txt";
        dash.Press(ConsoleHome::Accept);dash.Press(ConsoleHome::Back);
        assert(!fs::exists(marker));
        dash.Press(ConsoleHome::Accept);dash.ControllerChanged();
        dash.Press(ConsoleHome::Accept);assert(!fs::exists(marker));
        dash.Press(ConsoleHome::Back);
        dash.Press(ConsoleHome::Accept);dash.Press(ConsoleHome::Accept);
        assert(TvPreferences::Read(marker.string())=="ENABLE-CONTENT-BACKUP");
        dash.Press(ConsoleHome::PageUp);dash.Press(ConsoleHome::Up);
        dash.Press(ConsoleHome::PageDown);
        dash.Press(ConsoleHome::Accept);dash.Press(ConsoleHome::Accept);
        assert(TvPreferences::Read(marker.string())=="DISABLED");
        dash.Press(ConsoleHome::Back);dash.Press(ConsoleHome::Back);
    }
    {const auto p=root/"ApprovedDefault";fs::create_directories(p);
     const std::vector<std::string> noGameRoots;
     ConsoleHome fresh(p.string()+"/",noGameRoots);fresh.Load();assert(fresh.ApprovedHeader());
     std::ofstream(p/"aurorax-profile.txt")<<"J\t0\n";
     ConsoleHome migrated(p.string()+"/",noGameRoots);migrated.Load();assert(migrated.ApprovedHeader());
     std::ofstream(p/"aurorax-profile.txt")<<"J\t0\nM\t1\n";
     ConsoleHome explicitClassic(p.string()+"/",noGameRoots);explicitClassic.Load();assert(!explicitClassic.ApprovedHeader());
    }
    {using namespace ApprovedHome;
     assert(Pages(0)==1&&Pages(6)==1&&Pages(7)==2&&Pages(13)==3);
     assert(PageIndex(99,7)==1&&Visible(0,7)==6&&Visible(1,7)==1&&Visible(2,0)==0);
     assert(Featured(4,8)==0&&Featured(3,2)==1&&Featured(99,0)==0);
     assert(ValidOrder("012345")&&ValidOrder("543210")&&!ValidOrder("012344")&&!ValidOrder("01234"));
     assert(Move(LibraryLink,3,6)>=FirstCover&&Move(LibraryLink,3,6)<Weather);
     assert(GroupOrder("450123")[0]==2&&GroupActions(0,"102345")[0]==Files);
     for(int i=0;i<End;++i)if(!HiddenSlot(i))for(int d=0;d<4;++d)assert(!HiddenSlot(Move(i,d,6)));
    }
    {using namespace ApprovedHome;
     const auto p=root/"ApprovedNavigation";fs::create_directories(p);
     for(int n=1;n<=7;++n){auto g=p/"Games"/("Title"+std::to_string(n));fs::create_directories(g);std::ofstream(g/"default.xex")<<"fixture";}
     ConsoleHome home(p.string()+"/",{(p/"Games").string()});home.Load();
     // Find a route using the same public directional geometry, then execute it.
     auto go=[&](int target){std::vector<std::vector<int>> routes(End);std::vector<bool> seen(End,false);std::vector<int> queue{Home};seen[Home]=true;
        for(size_t k=0;k<queue.size()&&!seen[target];++k)for(int d=0;d<4;++d){int n=Move(queue[k],d,6);if(!seen[n]){seen[n]=true;routes[n]=routes[queue[k]];routes[n].push_back(d);queue.push_back(n);}}
        assert(seen[target]);for(int d:routes[target])home.Press(static_cast<ConsoleHome::Key>(d));};
     home.Press(ConsoleHome::Guide);home.Press(ConsoleHome::PageDown);home.Press(ConsoleHome::Refresh);
     {std::ifstream in(p/"aurorax-profile.txt");std::string data((std::istreambuf_iterator<char>(in)),{});assert(data.find("U\t102345\n")!=std::string::npos);}
     home.Load();go(Awards);home.Press(ConsoleHome::Accept);
     home.Press(ConsoleHome::Down);home.Press(ConsoleHome::Down);home.Press(ConsoleHome::Accept);
     assert(home.QuickGuideOpen()&&home.SocialGuideFocused()&&home.ApprovedHeader());
     home.Press(ConsoleHome::Back);assert(!home.QuickGuideOpen()&&home.ApprovedHeader());
     home.Load();go(FirstCover);home.Press(ConsoleHome::PageDown);home.Press(ConsoleHome::Favorite);
     {std::ifstream in(p/"aurorax-profile.txt");std::string data((std::istreambuf_iterator<char>(in)),{});assert(data.find("F\t")!=std::string::npos&&data.find("Title7")!=std::string::npos);}
    }
    fs::create_directories(root/"Games"/"Halo 3");
    const std::string exe=(root/"Games"/"Halo 3"/"default.xex").string();
    std::ofstream(exe)<<"fixture";
    const std::string dir=root.string()+"/";
    const std::vector<std::string> roots(1,(root/"Games").string());
    LegacyFixtureHome menu(dir,roots);
    menu.Load();
    HomeCanvas canvas;
    assert(canvas.LoadArt(argv[1]));
    // Each approved raster image must produce visible ink in the actual framebuffer.
    {HomeCanvas icons;for(int kind=0;kind<InfinityIcons::Count;++kind){icons.SeriesBackground();unsigned before=icons.Pixels()[105*HomeCanvas::Width+105];(void)before;InfinityIcons::Draw(icons,kind,100,100,32,0xffffffffu);bool visible=false;for(int y=98;y<136;++y)for(int x=98;x<136;++x)if((icons.Pixels()[y*HomeCanvas::Width+x]&0xffffffu)>0x999999u)visible=true;assert(visible);}}
    // The actual approved image must composite alpha and preserve brand colors across themes.
    {HomeCanvas brand;brand.SeriesBackground();brand.BrandLogo(28,15);
     std::vector<unsigned> first;
     for(int y=15;y<61;++y)for(int x=28;x<348;++x)first.push_back(brand.Pixels()[y*1280+x]);
     brand.SeriesBackground();bool changed=false;size_t n=0;
     for(int y=15;y<61;++y)for(int x=28;x<348;++x)if(first[n++]!=brand.Pixels()[y*1280+x])changed=true;
     assert(changed);}
    {using namespace InfinityButtons;
     const auto commands=ParseCommands("LB/RB Página | START Opções | B Voltar | Fonte: local");
     assert(commands.size()==4&&commands[0].first==LB&&commands[0].second==RB&&commands[0].label=="Página");
     assert(commands[1].first==Start&&commands[2].first==B&&commands[3].first==-1);
     assert(ParseCommand("BACKUP local").first==-1&&ParseCommand("RS Buscar").first==R3);
     assert(ParseCommand("Esq/Dir Campo").first==Dpad);
     HomeCanvas hints;Strip(hints,45,610,"LB/RB Página | B Voltar",18,0xffffffffu,600);
    }
    // Check the exact original alpha silhouette for each of the 14 XNA images.
    for(int k=0;k<ControllerButtonPixels::Count;++k){
        unsigned h=2166136261u;
        for(int y=0;y<32;++y)for(int x=0;x<48;++x)h=(h^(ControllerButtonPixels::Pixel(k,x,y)>>24))*16777619u;
        assert(h==ControllerButtonPixels::OriginalAlphaHash[k]);
    }
    // Verify every controller sprite changes pixels, remains clipped, and preserves physical button colors across themes.
    {HomeCanvas buttons;buttons.SeriesBackground();
     for(int k=0;k<InfinityButtons::Count;++k){
         buttons.Box(80,80,100,50,0xff101010u);
         InfinityButtons::Draw(buttons,k,80,80,32);
         bool changed=false;for(int y=80;y<112;++y)for(int x=80;x<80+InfinityButtons::Width(k,32);++x)if(buttons.Pixels()[y*1280+x]!=0xff101010u)changed=true;
         assert(changed&&buttons.Pixels()[80*1280+80]==0xff101010u);
     }
     buttons.SetTheme(0);buttons.Box(100,100,32,32,0xff101010u);InfinityButtons::Draw(buttons,InfinityButtons::A,100,100,32);unsigned green=buttons.Pixels()[106*1280+116];
     buttons.SetTheme(1);buttons.Box(100,100,32,32,0xff101010u);InfinityButtons::Draw(buttons,InfinityButtons::A,100,100,32);assert(buttons.Pixels()[106*1280+116]==green);
     // All labels are part of the raster texture: shared Draw must equal raw sprite rendering.
     for(int k=0;k<InfinityButtons::Count;++k)for(int h:{20,27,32}){
        buttons.Box(100,100,80,40,0xff101010u);InfinityButtons::Draw(buttons,k,100,100,h);
        std::vector<unsigned> region;
        for(int y=100;y<100+h;++y)for(int x=100;x<100+InfinityButtons::Width(k,h);++x)region.push_back(buttons.Pixels()[y*1280+x]);
        buttons.Box(100,100,80,40,0xff101010u);buttons.ControllerButton(k,100,100,h);
        size_t n=0;for(int y=100;y<100+h;++y)for(int x=100;x<100+InfinityButtons::Width(k,h);++x)assert(region[n++]==buttons.Pixels()[y*1280+x]);
     }
     InfinityButtons::Draw(buttons,InfinityButtons::RB,-10,-10,32);
    }
    // Exercise actual framebuffer composition, not a screenshot mockup.
    {
        HomeCanvas modern;modern.SeriesBackground();
        const unsigned original=modern.Pixels()[100*HomeCanvas::Width+100];
        modern.Translucent(80,80,40,40,0xffffffffu,0,6);
        assert(modern.Pixels()[100*HomeCanvas::Width+100]==original);
        modern.Translucent(80,80,40,40,0xffffffffu,128,6);
        const unsigned mixed=modern.Pixels()[100*HomeCanvas::Width+100];
        assert(mixed!=original&&mixed!=0xffffffffu);
        modern.SeriesTile(200,200,80,70,true);
        assert(modern.Pixels()[200*HomeCanvas::Width+240]==0xffa8ff00u);
        assert(modern.Pixels()[201*HomeCanvas::Width+201]!=0xffa8ff00u); // rounded corner, not a square outline
    }

    // A 2:1 source with 2:3 pixel aspect displays as 4:3, not stretched.
    const unsigned char rgb[]={255,0,0,255,0,0};
    canvas.VideoRgb(rgb,2,1,2.0/3.0);
    assert(canvas.Pixels()[360*1280+159]==0xff000000u);
    assert(canvas.Pixels()[360*1280+160]==0xffff0000u);
    assert(canvas.Pixels()[360*1280+1119]==0xffff0000u);
    assert(canvas.Pixels()[360*1280+1120]==0xff000000u);
    canvas.VideoRgb(rgb,2,1,1.0);
    assert(canvas.Pixels()[360*1280+0]==0xffff0000u);
    menu.Draw(canvas,"19:42");
    // The active Library tile now uses the approved rounded lime focus,
    // rather than the legacy opaque green border. Verify an actual mid-edge pixel.
    assert(canvas.Pixels()[200*1280+42]==0xffa8ff00u);
    menu.Press(ConsoleHome::Accept);                 // Library
    menu.Press(ConsoleHome::Favorite);
    assert(menu.Press(ConsoleHome::Accept).empty()); // Details
    {std::ifstream profile(root/"aurorax-profile.txt");
     const std::string data((std::istreambuf_iterator<char>(profile)),
                            std::istreambuf_iterator<char>());
     assert(data.find("R\t")==std::string::npos); // Not recently played yet
    }
    assert(menu.Press(ConsoleHome::Accept)==exe);
    LegacyFixtureHome restored(dir,roots); restored.Load();
    restored.Press(ConsoleHome::Down); restored.Press(ConsoleHome::Down); // Recent
    restored.Press(ConsoleHome::Accept); restored.Press(ConsoleHome::Accept);
    assert(restored.Press(ConsoleHome::Accept)==exe);
    restored.Press(ConsoleHome::Back); restored.Press(ConsoleHome::Back);
    restored.Press(ConsoleHome::Right); restored.Press(ConsoleHome::Accept); // Favorites
    restored.Press(ConsoleHome::Accept); assert(restored.Press(ConsoleHome::Accept)==exe);
    restored.Press(ConsoleHome::Favorite);           // Remove last favorite in Details
    assert(restored.Press(ConsoleHome::Accept).empty());

    std::ofstream(dir+"playlist.m3u")<<"#EXTM3U\n#EXTINF:-1 group-title=\"Filmes\",Filme de teste\nhttps://example.invalid/film.mp4\n";
    menu.Press(ConsoleHome::Back); menu.Press(ConsoleHome::Back); menu.Press(ConsoleHome::Right);
    menu.Press(ConsoleHome::Accept);                 // Cloud360
    menu.Press(ConsoleHome::Right);                  // Live list is empty
    menu.Press(ConsoleHome::Favorite);
    assert(!fs::exists(root/"favorites.txt"));
    menu.Press(ConsoleHome::Right);                  // Movies
    menu.Press(ConsoleHome::Favorite);
    CloudFavorites fav = {};
    assert(cloud_favorites_load(&fav,(dir+"favorites.txt").c_str())==0 && fav.count==1);
    fs::remove(root/"playlist.m3u");
    menu.Press(ConsoleHome::Refresh); menu.Press(ConsoleHome::Favorite);
    assert(cloud_favorites_load(&fav,(dir+"favorites.txt").c_str())==0 && fav.count==1);
    menu.Draw(canvas,"19:43");                       // Render missing-playlist state
    // Both URL-only categories and catalogues beyond the legacy fixed buffer are common.
    fs::create_directories(root/"Listas");
    const auto sub=root/"Listas";
    const auto cinema=sub/"Cinema.m3u";
    {
        std::ofstream list(cinema);
        for(int i=0;i<1650;++i)
            list<<"#EXTINF:-1 group-title=\"Filmes\",Filme "<<i<<", Parte 2\nhttps://example.invalid/catalog/"<<i<<"\n";
        list<<"#EXTINF:-1 group-title=\"Animes\",Órbita\nhttps://example.invalid/catalog/a\n"
            <<"#EXTINF:-1 group-title=\"Desenhos\",Lume\nhttps://example.invalid/catalog/c\n"
            <<"#EXTINF:-1 group-title=\"Séries\",Estrada S02E01\nvideo/segundo.wmv\n"
            <<"#EXTINF:-1 group-title=\"Séries\",Estrada S01E02\nvideo/dois.wmv\n"
            <<"#EXTINF:-1 group-title=\"Séries\",Estrada S01E01\nvideo/um.wmv\n";
    }
    TvCatalog catalogue;assert(catalogue.Load(cinema.string()));
    assert(catalogue.Items().size()==1655 && !catalogue.Limited());
    assert(catalogue.Items()[0].name=="Filme 0, Parte 2");
    CloudItem oldItem={};std::strcpy(oldItem.name,"Parte 2");std::strcpy(oldItem.url,"https://example.invalid/catalog/0");
    assert(catalogue.Items()[0].id==cloud_item_id(&oldItem));
    assert(catalogue.Items()[1650].category==TvAnime && catalogue.Items()[1651].category==TvCartoon);
    assert(!catalogue.Load((sub/"gone.m3u").string()) && catalogue.Items().size()==1655);
    TvEpisode ep;assert(tvEpisode("Céu - 2x07 - Ilha",ep) && ep.show=="Céu" && ep.season==2 && ep.episode==7);
    assert(!tvEpisode("Céu 1920x1080",ep));assert(!tvEpisode("Noite Solar",ep));
    assert(tvLocalMovie("game:\\Listas\\Cinema.m3u","clips/01.WMV")=="game:\\Listas\\clips\\01.WMV");
    assert(tvLocalMovie("game:\\list.m3u","USB0:/TV/Canal.wmv")=="USB0:\\TV\\Canal.wmv");
    assert(tvLocalMovie("game:\\list.m3u","https://example.invalid/clip.wmv").empty());
    assert(tvLocalMovie("game:\\list.m3u","arquivo.xex").empty());

    MediaUrl url;
    assert(url.Parse("HTTPS://example.invalid:8443/channel?sig=a%2Bb#position"));
    assert(url.secure && url.host=="example.invalid" && url.port==8443 && url.target=="/channel?sig=a%2Bb");
    assert(!url.NeedsConverter());
    assert(url.Parse("http://192.168.1.3:8090/live.mpg") && !url.NeedsConverter());
    assert(url.Parse("https://example.invalid/live.M3U8?token=x") && url.NeedsConverter());
    assert(!url.Parse("brazucaplay:opaque") && !url.Parse("http://host:99999/file"));
    {const auto policy=root/"IptvPolicy";fs::create_directories(policy);const auto policyRoot=policy.string()+"/";
     assert(InfinityIptv::NetworkAllowed("https://other.example:8443/live",policyRoot));
     assert(InfinityIptv::NetworkAllowed("http://other.example:8080/live",policyRoot));
     std::ofstream(policy/"infinity360-iptv-network.txt")<<"INVALID";
     assert(!InfinityIptv::OpenMode(policyRoot));
     std::ofstream(policy/"infinity360-iptv-network.txt")<<"RESTRICTED";
     std::ofstream(policy/"infinity360-store-network.txt")<<"OPEN";
     std::ofstream(policy/"infinity360-store-hosts.txt")<<"allowed.example\n";
     std::ofstream(policy/"infinity360-iptv-relay.txt")<<"192.168.1.10\n";
     assert(InfinityIptv::NetworkAllowed("https://allowed.example/live.m3u8",policyRoot));
     assert(!InfinityIptv::NetworkAllowed("https://other.example/live.m3u8",policyRoot));
     assert(InfinityIptv::NetworkAllowed("http://192.168.1.10:8090/live.ts",policyRoot));
     assert(!InfinityIptv::NetworkAllowed("http://192.168.1.11:8090/live.ts",policyRoot));
     assert(InfinityIptv::NetworkAllowed("brazucaplay:opaque",policyRoot));
     std::ofstream(policy/"infinity360-iptv-network.txt")<<"OPEN\r\n";
     assert(InfinityIptv::NetworkAllowed("http://other.example:8080/live.ts",policyRoot));
     assert(InfinityIptv::NetworkAllowed("https://other.example:8443/movie.mp4",policyRoot));
     assert(StoreHostPolicy::Allowed("https://other.example/live.m3u8",policyRoot));
     std::ofstream(policy/"infinity360-iptv-network.txt")<<"RESTRICTED\n";
     assert(!InfinityIptv::NetworkAllowed("http://other.example:8080/live.ts",policyRoot));
     fs::remove_all(policy); }
    assert(!url.Parse("http://host/path\r\nheader") && !url.Parse("http://user:pass@host/"));

    const std::string xmlPath=(root/"guide.xml").string();
    std::ofstream(xmlPath)<<"<tv><channel id='tv.a'><display-name>Rota</display-name></channel><programme channel='tv.a' start='20261123200000 -0300' stop='20261123203000 -0300'>"
        "<title>Depois</title></programme><programme channel='tv.a' start='20261123193000 -0300'>"
        "<title>Rota &amp; Serra</title></programme><programme channel='other' start='20260230190000 +0000' "
        "stop='20260301193000 +0000'><title>Invalid date</title></programme></tv>";
    TvGuide epg;assert(epg.Load(xmlPath)==TvGuide::Ready);
    const auto& schedule=epg.For("tv.a","");assert(schedule.size()==2 && schedule[0].stop==schedule[1].start);
    const int64_t clock=1795473720; // 2026-11-23T22:42:00Z
    assert(TvGuide::Current(schedule,clock) && TvGuide::Current(schedule,clock)->title=="Rota & Serra");
    assert(TvGuide::Next(schedule,clock)->title=="Depois");
    assert(!TvGuide::Current(schedule,schedule[1].stop));
    assert(epg.For("other","").empty());assert(epg.For("","tv.a").size()==2);assert(epg.For("","Rota").size()==2);
    std::ofstream(xmlPath)<<"<tv><programme></tv>";assert(epg.Load(xmlPath)==TvGuide::Invalid);
    assert(epg.For("tv.a","").empty());assert(epg.Load(dir+"ausente.xml")==TvGuide::Absent);

    {
        const auto folder=root/"ZapTest";fs::create_directories(folder);
        std::ofstream(folder/"playlist.m3u")<<"#EXTM3U\n#EXTINF:-1 group-title=\"TV ao vivo\",Alpha\nhttps://example.invalid/a.mpg\n#EXTINF:-1 group-title=\"TV ao vivo\",Beta\nhttps://example.invalid/b\n#EXTINF:-1 group-title=\"TV ao vivo\",Gamma\nhttps://example.invalid/c.mpg\n";
        CloudTv z(folder.string()+"/");z.Open();z.Press(MenuAccept);z.RecordPlayed();
        auto playable=[](const std::string& uri){return tvEndsWith(uri,".mpg");};
        assert(z.CanZap()&&z.ChannelChoices(playable).size()==2);
        assert(z.ChooseChannel(1,playable).empty()&&z.PlayingInfo(0).channel=="Alpha");
        assert(z.Zap(1,playable)=="https://example.invalid/c.mpg");z.RecordPlayed();
        assert(z.Zap(0,playable)=="https://example.invalid/a.mpg");z.RecordPlayed();
        assert(z.Zap(-1,playable)=="https://example.invalid/c.mpg");
        assert(z.Zap(1,[](const std::string&){return false;}).empty());
        assert(z.PlayingInfo(0).channel=="Gamma");
    }
    CloudTv tv(dir);tv.Open();assert(tv.Count()==1655); // finds Listas/Cinema.m3u
    tv.Press(MenuRight);tv.Press(MenuRight);tv.Press(MenuRight); // Séries
    tv.Press(MenuAccept);tv.Press(MenuAccept);tv.Press(MenuAccept); // Temporada 1, primeiro episódio
    assert(tv.TakeMovie()==(sub/"video/um.wmv").string());assert(tv.TakeMovie().empty());
    tv.Press(MenuBack);tv.Press(MenuRight);tv.Press(MenuAccept);tv.Press(MenuAccept);
    assert(tv.TakeMovie()==(sub/"video/segundo.wmv").string());tv.Press(MenuBack);tv.Press(MenuBack);
    tv.Press(MenuRight); // Animes
    tv.Press(MenuSearch); // Search O without typing its accent
    tv.Press(MenuDown);tv.Press(MenuDown);tv.Press(MenuRight);tv.Press(MenuRight);tv.Press(MenuAccept);
    tv.Press(MenuRefresh);tv.Press(MenuFavorite);
    CloudFavorites f2={};assert(cloud_favorites_load(&f2,(dir+"favorites.txt").c_str())==0);
    assert(cloud_favorite_has_id(&f2,catalogue.Items()[1650].id));
    tv.Press(MenuAccept);tv.Press(MenuAccept);assert(tv.TakeMovie()=="https://example.invalid/catalog/a");tv.Press(MenuBack);
    tv.Press(MenuGuide);tv.Press(MenuRight);tv.Draw(canvas,clock);tv.Press(MenuBack);
    assert(!tv.Press(MenuBack));

    std::ofstream(root/"playlist.m3u")<<"#EXTM3U\n#EXTINF:-1 group-title=\"TV ao vivo\",Teste local\nclip.wmv\n";
    CloudTv source(dir);source.Open();assert(source.Count()==1);
    source.Press(MenuLeft); // Historico
    source.Press(MenuLeft); // Fontes, selecionar Cinema na subpasta
    source.Press(MenuAccept);
    assert(source.Count()==1655);CloudTv again(dir);again.Open();assert(again.Count()==1655);

    // A WMV request passes through the real dashboard without entering the XEX launch channel.
    fs::remove(root/"cloud360-source.txt");
    LegacyFixtureHome mediaMenu(dir,roots);mediaMenu.Load();mediaMenu.Press(ConsoleHome::Right);
    mediaMenu.Press(ConsoleHome::Accept);mediaMenu.Press(ConsoleHome::Accept);
    assert(mediaMenu.Press(ConsoleHome::Accept).empty());assert(mediaMenu.TakeMovie()==dir+"clip.wmv");
    std::ofstream(root/"playlist.m3u")<<"#EXTM3U\n#EXTINF:-1,Canal na rede\nhttp://192.168.1.10:8090/channel/id.mpg\n"
        "#EXTINF:-1,HLS original\nhttps://example.invalid/live.m3u8\n#EXTINF:-1,Nexus\nbrazucaplay:sample\n";
    LegacyFixtureHome streamMenu(dir,roots);streamMenu.Load();streamMenu.Press(ConsoleHome::Right);
    streamMenu.Press(ConsoleHome::Accept);streamMenu.Press(ConsoleHome::Accept);
    assert(streamMenu.Press(ConsoleHome::Accept).empty());
    assert(streamMenu.TakeMovie()=="http://192.168.1.10:8090/channel/id.mpg" && streamMenu.TakeMovie().empty());
    for(int i=0;i<2;++i) {
        streamMenu.Press(ConsoleHome::Back);streamMenu.Press(ConsoleHome::Down);
        streamMenu.Press(ConsoleHome::Accept);assert(streamMenu.Press(ConsoleHome::Accept).empty());
        assert(streamMenu.TakeMovie().empty());
    }

    // Optional local XEX plugins extend Apps and Emulators without changing Home.
    const fs::path music=root/"Plugins"/"Music";
    fs::create_directories(music);
    {std::ofstream out(music/"default.xex",std::ios::binary);char header[24]={'X','E','X','2'};out.write(header,sizeof header);}
    std::ofstream(music/"plugin.axplugin")
        <<"schema=1\n"<<"id=aurorax.music\n"<<"name=Music Player\n"
        <<"version=0.1\n"<<"category=app\n"
        <<"entry=default.xex\n"<<"enabled=true\n";
    const fs::path emulator=root/"Plugins"/"Retro";
    fs::create_directories(emulator);
    {std::ofstream out(emulator/"default.xex",std::ios::binary);char header[24]={'X','E','X','2'};out.write(header,sizeof header);}
    std::ofstream(emulator/"plugin.axplugin")
        <<"schema=1\n"<<"id=aurorax.retro\n"<<"name=Retro Plugin\n"
        <<"version=0.1\n"<<"category=emulator\n"
        <<"entry=default.xex\n"<<"enabled=true\n";
    LegacyFixtureHome pluginMenu(dir,roots); pluginMenu.Load();
    pluginMenu.Press(ConsoleHome::Down);   // Apps at home position 2
    pluginMenu.Press(ConsoleHome::Accept); // Apps listing
    pluginMenu.Press(ConsoleHome::Accept); // App details
    assert(pluginMenu.Press(ConsoleHome::Accept)==(music/"default.xex").string());
    pluginMenu.Press(ConsoleHome::Back);
    pluginMenu.Press(ConsoleHome::Back);
    pluginMenu.Press(ConsoleHome::Right);  // Emulators at home position 3
    pluginMenu.Press(ConsoleHome::Accept);
    pluginMenu.Press(ConsoleHome::Accept);
    assert(pluginMenu.Press(ConsoleHome::Accept)==(emulator/"default.xex").string());

    // New Apps -> Homebrew tab uses real local XEX discovery.
    const fs::path brew=root/"Homebrew"/"RetroArch 360";
    fs::create_directories(brew);
    std::ofstream(brew/"default.xex")<<"homebrew fixture";
    LegacyFixtureHome tabsMenu(dir,roots); tabsMenu.Load();
    tabsMenu.Press(ConsoleHome::Down);             // Apps
    tabsMenu.Press(ConsoleHome::Accept);
    tabsMenu.Press(ConsoleHome::Right);            // Instalados (empty)
    assert(tabsMenu.Press(ConsoleHome::Accept).empty());
    tabsMenu.Press(ConsoleHome::Right);            // Plugins
    tabsMenu.Press(ConsoleHome::Accept);
    assert(tabsMenu.Press(ConsoleHome::Accept)==(music/"default.xex").string());
    tabsMenu.Press(ConsoleHome::Back);             // Return to tabbed listing
    tabsMenu.Press(ConsoleHome::Right);            // Homebrew
    tabsMenu.Press(ConsoleHome::Accept);
    assert(tabsMenu.Press(ConsoleHome::Accept)==(brew/"default.xex").string());
    tabsMenu.Press(ConsoleHome::Back);
    tabsMenu.Press(ConsoleHome::Left);             // Plugins remains selectable
    tabsMenu.Press(ConsoleHome::Accept);
    assert(tabsMenu.Press(ConsoleHome::Accept)==(music/"default.xex").string());
    tabsMenu.Press(ConsoleHome::Back);
    tabsMenu.Draw(canvas,"19:42");                // Render Homebrew/Plugins tab UI

    // System panel keeps the AuroraX theme, and clearly marks providers
    // which are not yet supported on physical Xbox 360 hardware.
    LegacyFixtureHome sysMenu(dir,roots); sysMenu.Load();
    sysMenu.Press(ConsoleHome::Right);  // Cloud360
    sysMenu.Press(ConsoleHome::Down);   // Arquivos
    sysMenu.Press(ConsoleHome::Right);  // Sistema
    sysMenu.Press(ConsoleHome::Accept);
    sysMenu.Draw(canvas,"19:45");
    std::vector<unsigned> storageScreen(canvas.Pixels(),
        canvas.Pixels()+HomeCanvas::Width*HomeCanvas::Height);
    // Storage details: actual portable filesystem snapshot, refresh and return.
    sysMenu.Press(ConsoleHome::Accept);
    sysMenu.Draw(canvas,"19:45");
    assert(!std::equal(storageScreen.begin(),storageScreen.end(),canvas.Pixels()));
    sysMenu.Press(ConsoleHome::Refresh);
    sysMenu.Draw(canvas,"19:45");
    sysMenu.Press(ConsoleHome::Back);
    sysMenu.Press(ConsoleHome::Right);  // Rede e FTP card
    sysMenu.Draw(canvas,"19:45");
    assert(!std::equal(storageScreen.begin(),storageScreen.end(),canvas.Pixels()));
    sysMenu.Press(ConsoleHome::Accept);
    sysMenu.Draw(canvas,"19:45");
    sysMenu.Press(ConsoleHome::Refresh); // refresh network without leaving details
    sysMenu.Draw(canvas,"19:45");
    sysMenu.Press(ConsoleHome::Back);  // System listing
    sysMenu.Press(ConsoleHome::Back);  // Home

    // Series360 parity: scan additional paths configured without rewriting
    // or deleting the console's existing game/library data.
    const fs::path extraDir=root/"XBOX 360"/"Forza Horizon";
    fs::create_directories(extraDir);
    std::ofstream(extraDir/"default.xex")<<"extra test";
    const fs::path scanConfig=root/"aurorax-scanpaths.txt";
    std::ofstream(scanConfig)<<extraDir.parent_path().string()<<"\n";
    LegacyFixtureHome extraMenu(dir,roots); extraMenu.Load();
    extraMenu.Press(ConsoleHome::Accept); // Library, now includes configured path
    extraMenu.Press(ConsoleHome::Accept); // First game alphabetically
    assert(extraMenu.Press(ConsoleHome::Accept)==(extraDir/"default.xex").string());
    extraMenu.Press(ConsoleHome::Back);   // Listing
    fs::remove(scanConfig);
    extraMenu.Press(ConsoleHome::Refresh); // Re-read configured roots
    extraMenu.Press(ConsoleHome::Accept);
    assert(extraMenu.Press(ConsoleHome::Accept)==exe);

    // Series360 categories: only extracted XEX entries are indexed here.
    const fs::path arcade=root/"XBLA"/"Geometry Wars 2";
    const fs::path original=root/"Xbox Original"/"Fable";
    fs::create_directories(arcade);
    fs::create_directories(original);
    std::ofstream(arcade/"default.xex")<<"arcade fixture";
    std::ofstream(original/"default.xex")<<"original fixture";
    std::ofstream(scanConfig)
        <<extraDir.parent_path().string()<<"\n"
        <<arcade.parent_path().string()<<"\n"
        <<original.parent_path().string()<<"\n";
    LegacyFixtureHome categoryMenu(dir,roots); categoryMenu.Load();
    categoryMenu.Press(ConsoleHome::Accept);  // Library
    categoryMenu.Press(ConsoleHome::Right);   // Xbox 360 (Forza + Halo)
    categoryMenu.Press(ConsoleHome::Accept);
    assert(categoryMenu.Press(ConsoleHome::Accept)==(extraDir/"default.xex").string());
    categoryMenu.Press(ConsoleHome::Back);
    categoryMenu.Press(ConsoleHome::Right);   // XBLA
    categoryMenu.Press(ConsoleHome::Accept);
    assert(categoryMenu.Press(ConsoleHome::Accept)==(arcade/"default.xex").string());
    categoryMenu.Press(ConsoleHome::Back);
    categoryMenu.Press(ConsoleHome::Right);   // Xbox Original
    categoryMenu.Press(ConsoleHome::Accept);
    assert(categoryMenu.Press(ConsoleHome::Accept)==(original/"default.xex").string());
    categoryMenu.Draw(canvas,"19:45");

    // Series360 RS Ordenar: stable native sort, no web mockup required.
    LegacyFixtureHome orderedMenu(dir,roots); orderedMenu.Load();
    orderedMenu.Press(ConsoleHome::Accept); // Library: A-Z
    orderedMenu.Press(ConsoleHome::Search); // RS -> Z-A
    orderedMenu.Press(ConsoleHome::Accept);
    assert(orderedMenu.Press(ConsoleHome::Accept)==exe); // Halo 3 sorts first
    orderedMenu.Press(ConsoleHome::Back);
    orderedMenu.Press(ConsoleHome::Search); // RS -> device ordering
    orderedMenu.Draw(canvas,"19:45");

    // Library search: Start opens on-screen keyboard, A types, Y applies.
    LegacyFixtureHome searchMenu(dir,roots); searchMenu.Load();
    searchMenu.Press(ConsoleHome::Accept); // Library / Todos
    searchMenu.Press(ConsoleHome::Guide);  // Start: keyboard
    for(int i=0;i<6;++i) searchMenu.Press(ConsoleHome::Right);
    searchMenu.Press(ConsoleHome::Accept); // letter G
    searchMenu.Press(ConsoleHome::Refresh); // Y: apply
    searchMenu.Draw(canvas,"19:46");
    searchMenu.Press(ConsoleHome::Accept);
    assert(searchMenu.Press(ConsoleHome::Accept)==
           (arcade/"default.xex").string());
    searchMenu.Press(ConsoleHome::Back);
    searchMenu.Press(ConsoleHome::Guide);
    searchMenu.Press(ConsoleHome::Favorite); // X: remove G
    searchMenu.Press(ConsoleHome::Refresh);  // clear applied search
    searchMenu.Press(ConsoleHome::Accept);
    assert(searchMenu.Press(ConsoleHome::Accept)==
           (original/"default.xex").string());

    // Persisted hidden games never show in default tabs; Ocultos allows unhide.
    LegacyFixtureHome hideMenu(dir,roots); hideMenu.Load();
    hideMenu.Press(ConsoleHome::Accept);
    hideMenu.Press(ConsoleHome::PageUp); // LB: hide first game (Fable)
    hideMenu.Press(ConsoleHome::Accept);
    assert(hideMenu.Press(ConsoleHome::Accept)==
           (extraDir/"default.xex").string());
    hideMenu.Press(ConsoleHome::Back);
    for(int i=0;i<7;++i) hideMenu.Press(ConsoleHome::Right); // Ocultos tab
    hideMenu.Press(ConsoleHome::Accept);
    assert(hideMenu.Press(ConsoleHome::Accept)==
           (original/"default.xex").string());
    hideMenu.Press(ConsoleHome::Back);
    hideMenu.Press(ConsoleHome::PageUp); // LB: show Fable again
    hideMenu.Draw(canvas,"19:46");
    LegacyFixtureHome showAgain(dir,roots); showAgain.Load();
    showAgain.Press(ConsoleHome::Accept);
    showAgain.Press(ConsoleHome::Accept);
    assert(showAgain.Press(ConsoleHome::Accept)==
           (original/"default.xex").string());

    // A GOD/STFS package is catalogued but never passed to XLaunchNewImage.
    const fs::path godDir=root/"Content"/"0000000000000000"/"4D5307E6"/"00007000";
    fs::create_directories(godDir);
    const fs::path godFile=godDir/"default.xex"; // Malicious-looking package must remain non-launchable
    std::vector<unsigned char> stfs(0x1711u,0u);
    stfs[0]='L';stfs[1]='I';stfs[2]='V';stfs[3]='E';
    stfs[0x344u+2]=0x70;                 // GOD 0x00007000
    stfs[0x360u]=0x4d;stfs[0x361u]=0x53;
    stfs[0x362u]=0x07;stfs[0x363u]=0xe6;
    const char* godName="AAAA GOD";
    for(int i=0;godName[i];++i)
        stfs[0x411u+2u*(size_t)i+1u]=(unsigned char)godName[i];
    {std::ofstream pkg(godFile,std::ios::binary);
     pkg.write(reinterpret_cast<const char*>(&stfs[0]),stfs.size());}
    LegacyFixtureHome godMenu(dir,roots); godMenu.Load();
    godMenu.Press(ConsoleHome::Accept);   // Library
    for(int i=0;i<4;++i) godMenu.Press(ConsoleHome::Right); // Packages
    godMenu.Press(ConsoleHome::Accept);   // Details
    assert(godMenu.Press(ConsoleHome::Accept).empty()); // Safe: no XEX launch
    godMenu.Draw(canvas,"19:48");

    // Series360 collection workflow: create, assign, rename, remove and delete
    // entirely with the controller; no title data is modified.
    LegacyFixtureHome collectionMenu(dir,roots); collectionMenu.Load();
    collectionMenu.Press(ConsoleHome::Accept);  // Library
    for(int i=0;i<5;++i) collectionMenu.Press(ConsoleHome::Right); // Collections
    collectionMenu.Press(ConsoleHome::PageDown);  // Manage
    collectionMenu.Press(ConsoleHome::Accept);    // + New collection
    collectionMenu.Press(ConsoleHome::Accept);    // Type "A"
    collectionMenu.Press(ConsoleHome::Refresh);   // Save collection name
    CollectionStore collectionData((root/"aurorax-collections.txt").string());
    assert(collectionData.Load());
    assert(collectionData.Items().size()==1);
    assert(collectionData.Items()[0].name=="A");
    for(int i=0;i<2;++i) collectionMenu.Press(ConsoleHome::Left); // Original
    collectionMenu.Press(ConsoleHome::PageDown);  // Add selected Fable
    collectionMenu.Press(ConsoleHome::Accept);    // Toggle membership
    assert(collectionData.Load());
    assert(collectionData.Contains(0,(original/"default.xex").string()));
    collectionMenu.Press(ConsoleHome::Accept);    // Collection game details
    assert(collectionMenu.Press(ConsoleHome::Accept)==
           (original/"default.xex").string());
    collectionMenu.Press(ConsoleHome::Back);
    collectionMenu.Press(ConsoleHome::PageDown);  // Manage selected collection
    collectionMenu.Press(ConsoleHome::Favorite);  // X: Rename
    collectionMenu.Press(ConsoleHome::Right);     // B key on keyboard
    collectionMenu.Press(ConsoleHome::Accept);    // Append B => AB
    collectionMenu.Press(ConsoleHome::Refresh);   // Save
    assert(collectionData.Load());
    assert(collectionData.Items()[0].name=="AB");
    collectionMenu.Press(ConsoleHome::PageDown);  // Manage membership
    collectionMenu.Press(ConsoleHome::Accept);    // Remove Fable
    assert(collectionData.Load());
    assert(collectionData.Items()[0].games.empty());
    collectionMenu.Press(ConsoleHome::PageDown);  // Manage empty collection
    collectionMenu.Press(ConsoleHome::Refresh);   // Y: request delete
    collectionMenu.Press(ConsoleHome::Refresh);   // Y: confirm delete
    assert(collectionData.Load() && collectionData.Items().empty());
    collectionMenu.Draw(canvas,"19:49");

    // "Nunca" includes only XEX not yet requested for launch from AuroraX.
    const fs::path fresh=root/"Games"/"NeverOpened"/"default.xex";
    fs::create_directories(fresh.parent_path());
    std::ofstream(fresh)<<"unlaunched game fixture";
    LegacyFixtureHome neverMenu(dir,roots); neverMenu.Load();
    neverMenu.Press(ConsoleHome::Accept); // Library
    for(int i=0;i<6;++i) neverMenu.Press(ConsoleHome::Right); // Nunca
    neverMenu.Press(ConsoleHome::Accept); // Details
    assert(neverMenu.Press(ConsoleHome::Accept)==fresh.string());
    neverMenu.Press(ConsoleHome::Back);
    neverMenu.Press(ConsoleHome::Refresh); // Rebuild filters with play ledger
    assert(neverMenu.Press(ConsoleHome::Accept).empty());
    {
        std::ifstream ledger(root/"aurorax-profile.txt");
        const std::string data((std::istreambuf_iterator<char>(ledger)),
                               std::istreambuf_iterator<char>());
        assert(data.find(std::string("P\t")+fresh.string())!=std::string::npos);
    }

    // Per-title content view: controller can browse all three categories,
    // without launching a TU, deleting saves, or changing installed files.
    LegacyFixtureHome contentMenu(dir,roots); contentMenu.Load();
    contentMenu.Press(ConsoleHome::Accept);
    for(int i=0;i<4;++i) contentMenu.Press(ConsoleHome::Right); // Pacotes
    contentMenu.Press(ConsoleHome::Accept); // GOD details
    contentMenu.Press(ConsoleHome::PageDown); // RB: content manager
    contentMenu.Draw(canvas,"19:52");
    contentMenu.Press(ConsoleHome::Right); // DLC
    assert(contentMenu.Press(ConsoleHome::Accept).empty());
    contentMenu.Press(ConsoleHome::Right); // Saves
    assert(contentMenu.Press(ConsoleHome::Accept).empty());
    contentMenu.Press(ConsoleHome::Refresh);
    contentMenu.Press(ConsoleHome::Back); // Original game details
    assert(contentMenu.Press(ConsoleHome::Accept).empty()); // GOD launch blocked

    // Files: isolated workspace navigation, clipboard and explicit confirmation.
    const fs::path fileRoot=root/"FileMenuFixture";
    fs::create_directories(fileRoot);
    std::ofstream(fileRoot/"source.txt")<<"local file";
    LegacyFixtureHome fileMenu(fileRoot.string()+"/",std::vector<std::string>());
    fileMenu.Load();
    fileMenu.Press(ConsoleHome::Right);  // IPTV tile
    fileMenu.Press(ConsoleHome::Down);   // Arquivos
    fileMenu.Press(ConsoleHome::Accept);
    fileMenu.Press(ConsoleHome::Favorite); // X marks source.txt
    fileMenu.Press(ConsoleHome::Guide);    // Start: create personal workspace
    fileMenu.Press(ConsoleHome::Refresh);  // Y confirms prefilled UserFiles
    assert(fs::is_directory(fileRoot/"UserFiles"));
    fileMenu.Press(ConsoleHome::Accept);   // first row is UserFiles
    fileMenu.Press(ConsoleHome::PageUp);   // LB requests paste
    fileMenu.Press(ConsoleHome::Back);     // cancel
    assert(!fs::exists(fileRoot/"UserFiles"/"source.txt"));
    fileMenu.Press(ConsoleHome::PageUp);
    fileMenu.Press(ConsoleHome::Accept);   // confirm paste
    assert(fileMenu.TransferRunning());
    for(int i=0;i<20 && fileMenu.TransferRunning();++i)fileMenu.Tick();
    assert(!fileMenu.TransferRunning());
    assert(fs::exists(fileRoot/"UserFiles"/"source.txt"));
    assert(fs::exists(fileRoot/"source.txt"));
    fileMenu.Press(ConsoleHome::Search);   // RS opens rename keyboard
    for(int i=0;i<10;++i)fileMenu.Press(ConsoleHome::Favorite);
    fileMenu.Press(ConsoleHome::Accept);   // type A
    fileMenu.Press(ConsoleHome::Refresh);  // confirm rename
    assert(fs::exists(fileRoot/"UserFiles"/"A"));
    assert(!fs::exists(fileRoot/"UserFiles"/"source.txt"));
    fileMenu.Draw(canvas,"19:55");

    // Pins are independent of stars, survive restart, and obey hidden filtering.
    const fs::path pinRoot=root/"PinFixture";
    const fs::path pinGame=pinRoot/"Games"/"Alpha"/"default.xex";
    fs::create_directories(pinGame.parent_path());
    std::ofstream(pinGame)<<"pin fixture";
    const std::string pinDir=pinRoot.string()+"/";
    const std::vector<std::string> pinRoots(1,(pinRoot/"Games").string());
    LegacyFixtureHome pinMenu(pinDir,pinRoots); pinMenu.Load();
    pinMenu.Press(ConsoleHome::Accept); // Library
    pinMenu.Press(ConsoleHome::Accept); // Details
    pinMenu.Press(ConsoleHome::PageUp); // LB pins, does not launch
    {
        std::ifstream in(pinRoot/"aurorax-profile.txt");
        const std::string data((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        assert(data.find("K\t"+pinGame.string())!=std::string::npos);
        assert(data.find("F\t"+pinGame.string())==std::string::npos);
    }
    LegacyFixtureHome pinReload(pinDir,pinRoots); pinReload.Load();
    pinReload.Draw(canvas,"19:56");
    pinReload.Press(ConsoleHome::Accept);
    for(int i=0;i<8;++i)pinReload.Press(ConsoleHome::Right); // Fixados
    pinReload.Press(ConsoleHome::Accept);
    assert(pinReload.Press(ConsoleHome::Accept)==pinGame.string());
    pinReload.Press(ConsoleHome::Back);
    pinReload.Press(ConsoleHome::PageUp); // hide pinned game from listing
    assert(pinReload.Press(ConsoleHome::Accept).empty());
    pinReload.Press(ConsoleHome::Back); // home
    pinReload.Press(ConsoleHome::Down); // apps
    pinReload.Press(ConsoleHome::Down); // recent
    pinReload.Press(ConsoleHome::Right); // pinned / favorites
    pinReload.Press(ConsoleHome::Accept);
    assert(pinReload.Press(ConsoleHome::Accept).empty());
    pinReload.Press(ConsoleHome::Back);
    pinReload.Press(ConsoleHome::Left);
    pinReload.Press(ConsoleHome::Accept); // recent
    assert(pinReload.Press(ConsoleHome::Accept).empty());
    LegacyFixtureHome unpin(pinDir,pinRoots);unpin.Load();
    unpin.Press(ConsoleHome::Accept);
    for(int i=0;i<7;++i)unpin.Press(ConsoleHome::Right); // hidden
    unpin.Press(ConsoleHome::PageUp); // unhide
    unpin.Press(ConsoleHome::Right); // pins
    unpin.Press(ConsoleHome::Accept);
    unpin.Press(ConsoleHome::PageUp); // unpin
    assert(unpin.Press(ConsoleHome::Accept).empty());
    {
        std::ifstream in(pinRoot/"aurorax-profile.txt");
        const std::string data((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        assert(data.find("K\t"+pinGame.string())==std::string::npos);
    }

    // Home layout: cancel, save, restart, route to moved tile, restore defaults.
    const fs::path layoutRoot=root/"LayoutFixture";
    fs::create_directories(layoutRoot);
    const std::string layoutDir=layoutRoot.string()+"/";
    const std::vector<std::string> noRoots;
    const fs::path profile=layoutRoot/"aurorax-profile.txt";
    LegacyFixtureHome layout(layoutDir,noRoots);layout.Load();
    layout.Press(ConsoleHome::Guide); // Start editor
    layout.Press(ConsoleHome::Right);
    layout.Press(ConsoleHome::Right); // Files slot
    layout.Press(ConsoleHome::PageUp);
    layout.Press(ConsoleHome::PageUp); // Files, Apps, Emulators, System
    layout.Draw(canvas,"20:01");
    layout.Press(ConsoleHome::Back); // cancel draft
    assert(!fs::exists(profile));
    layout.Press(ConsoleHome::Guide);
    layout.Press(ConsoleHome::Right);
    layout.Press(ConsoleHome::Right);
    layout.Press(ConsoleHome::PageUp);
    layout.Press(ConsoleHome::PageUp);
    layout.Press(ConsoleHome::Refresh); // commit
    {
        std::ifstream in(profile);
        const std::string data((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        assert(data.find("O\t2013")!=std::string::npos);
    }
    LegacyFixtureHome restoredLayout(layoutDir,noRoots);restoredLayout.Load();
    restoredLayout.Press(ConsoleHome::Down); // first middle slot is now Files
    restoredLayout.Press(ConsoleHome::Accept);
    restoredLayout.Press(ConsoleHome::Guide); // Files creates personal workspace
    restoredLayout.Press(ConsoleHome::Refresh);
    assert(fs::is_directory(layoutRoot/"UserFiles"));
    restoredLayout.Press(ConsoleHome::Back);
    restoredLayout.Press(ConsoleHome::Guide);
    restoredLayout.Press(ConsoleHome::Favorite); // default draft
    restoredLayout.Press(ConsoleHome::Refresh);
    {
        std::ifstream in(profile);
        const std::string data((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        assert(data.find("O\t0123")!=std::string::npos);
    }
    // Malformed permutations must never index an invalid section.
    std::ofstream(profile)<<"O\t2229\n";
    LegacyFixtureHome invalidLayout(layoutDir,noRoots);invalidLayout.Load();
    invalidLayout.Draw(canvas,"20:02");
    invalidLayout.Press(ConsoleHome::Guide);
    invalidLayout.Press(ConsoleHome::Refresh);
    {
        std::ifstream in(profile);
        const std::string data((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        assert(data.find("O\t0123")!=std::string::npos);
    }

    // TitleID-based local artwork for packages, bounded raw RGBA and refresh.
    const fs::path artRoot=root/"ArtFixture";
    const fs::path artPkg=artRoot/"Content"/"0000000000000000"/"4D5307E6"/"00007000"/"game";
    const fs::path artFolder=artRoot/"Art"/"4D5307E6";
    fs::create_directories(artPkg.parent_path());
    fs::create_directories(artFolder);
    {std::ofstream out(artPkg,std::ios::binary);
     out.write(reinterpret_cast<const char*>(&stfs[0]),stfs.size());}
    const auto writeArt=[](const fs::path& file,size_t pixels,unsigned char red,unsigned char green) {
        std::vector<unsigned char> rgba(pixels*4);
        for(size_t i=0;i<pixels;++i) {rgba[i*4]=red;rgba[i*4+1]=green;rgba[i*4+3]=255;}
        std::ofstream out(file,std::ios::binary);
        out.write(reinterpret_cast<const char*>(rgba.data()),rgba.size());
    };
    writeArt(artFolder/"cover.rgba",160*240,200,10);
    writeArt(artFolder/"background.rgba",640*360,10,200);
    writeArt(artFolder/"cover-back.rgba",160*240,90,110);
    {ConsoleHome home(artRoot.string()+"/",noRoots);home.Load();
     using namespace ApprovedHome;
     std::vector<std::vector<int>> routes(End);std::vector<bool> seen(End,false);std::vector<int> queue{Home};seen[Home]=true;
     for(size_t k=0;k<queue.size()&&!seen[FirstCover];++k)for(int d=0;d<4;++d){int n=Move(queue[k],d,1);if(!seen[n]){seen[n]=true;routes[n]=routes[queue[k]];routes[n].push_back(d);queue.push_back(n);}}
     assert(seen[FirstCover]);for(int d:routes[FirstCover])home.Press(static_cast<ConsoleHome::Key>(d));
     home.Draw(canvas,"20:05");assert(canvas.Pixels()[500*1280+110]==0xffc80a00u);
     home.Press(ConsoleHome::Back);home.Draw(canvas,"20:05");assert(canvas.Pixels()[500*1280+110]==0xff5a6e00u);
     home.Press(ConsoleHome::Back);home.Draw(canvas,"20:05");assert(canvas.Pixels()[500*1280+110]==0xffc80a00u);
    }
    LegacyFixtureHome artwork(artRoot.string()+"/",noRoots);artwork.Load();
    artwork.Press(ConsoleHome::Accept);
    artwork.Draw(canvas,"20:05");
    assert(canvas.Pixels()[250*1280+60]==0xffc80a00u);
    artwork.Press(ConsoleHome::Favorite);
    artwork.Press(ConsoleHome::Accept);
    artwork.Draw(canvas,"20:05");
    assert(canvas.Pixels()[220*1280+850]==0xff0ac800u);
    assert(canvas.Pixels()[250*1280+100]==0xffc80a00u);
    // Truncation is rejected after explicit reload; cached bytes remain stable until then.
    std::ofstream(artFolder/"cover.rgba",std::ios::binary|std::ios::trunc)<<"bad";
    artwork.Draw(canvas,"20:05");
    assert(canvas.Pixels()[250*1280+100]==0xffc80a00u);
    artwork.Press(ConsoleHome::Refresh); // Back to listing, invalidate cache
    artwork.Draw(canvas,"20:05");
    assert(canvas.Pixels()[250*1280+60]!=0xffc80a00u);
    writeArt(artFolder/"cover.rgba",160*240,200,10);
    artwork.Press(ConsoleHome::Refresh);
    artwork.Press(ConsoleHome::Back); // home, favorite card
    artwork.Draw(canvas,"20:05");
    assert(canvas.Pixels()[520*1280+860]==0xffc80a00u);
    // Direct renderer rejects trailing bytes and invalid destinations.
    canvas.ClearLocalArt();
    {std::ofstream out(artFolder/"cover.rgba",std::ios::binary|std::ios::app);out.put('x');}
    assert(!canvas.LocalArt((artFolder/"cover.rgba").string(),true,0,0,30,45));
    assert(!canvas.LocalArt((artFolder/"background.rgba").string(),false,1200,0,100,100));

    // HD and legacy files share the same slots. Reject arbitrary dimensions.
    writeArt(artFolder/"cover.rgba",480*720,200,10);
    writeArt(artFolder/"background.rgba",1280*720,10,200);
    canvas.ClearLocalArt();
    assert(canvas.LocalArt((artFolder/"cover.rgba").string(),true,0,0,480,720));
    assert(canvas.Pixels()[350*1280+200]==0xffc80a00u);
    assert(canvas.LocalArt((artFolder/"background.rgba").string(),false,0,0,1280,720));
    assert(canvas.Pixels()[350*1280+200]==0xff0ac800u);
    writeArt(artFolder/"background.rgba",640*360,10,200);
    canvas.ClearLocalArt();
    // Controller artwork editor: preview, independent variants, cancellation,
    // persistence across restart, and non-destructive reset.
    writeArt(artFolder/"cover.rgba",160*240,200,10);
    writeArt(artFolder/"cover-alt.rgba",160*240,5,180);
    writeArt(artFolder/"background-alt.rgba",640*360,180,5);
    LegacyFixtureHome artEdit(artRoot.string()+"/",noRoots);artEdit.Load();
    artEdit.Press(ConsoleHome::Accept);
    artEdit.Press(ConsoleHome::Accept);
    artEdit.Press(ConsoleHome::Guide);
    artEdit.Press(ConsoleHome::Right); // alternate cover
    artEdit.Draw(canvas,"20:06");
    assert(canvas.Pixels()[250*1280+155]==0xff05b400u);
    artEdit.Press(ConsoleHome::Back); // cancel
    artEdit.Draw(canvas,"20:06");
    assert(canvas.Pixels()[250*1280+100]==0xffc80a00u);
    artEdit.Press(ConsoleHome::Guide);
    artEdit.Press(ConsoleHome::Right); // alternate cover
    artEdit.Press(ConsoleHome::Down);
    artEdit.Press(ConsoleHome::Left); // original background
    artEdit.Press(ConsoleHome::Refresh); // save
    artEdit.Draw(canvas,"20:06");
    assert(canvas.Pixels()[250*1280+100]==0xff05b400u);
    assert(canvas.Pixels()[220*1280+850]!=0xff0ac800u);
    LegacyFixtureHome artRestored(artRoot.string()+"/",noRoots);artRestored.Load();
    artRestored.Press(ConsoleHome::Accept);
    artRestored.Draw(canvas,"20:07");
    assert(canvas.Pixels()[250*1280+60]==0xff05b400u);
    artRestored.Press(ConsoleHome::Accept);
    artRestored.Press(ConsoleHome::Guide);
    artRestored.Press(ConsoleHome::Favorite); // reset both to main
    artRestored.Press(ConsoleHome::Refresh);
    artRestored.Draw(canvas,"20:07");
    assert(canvas.Pixels()[250*1280+100]==0xffc80a00u);
    assert(canvas.Pixels()[220*1280+850]==0xff0ac800u);
    assert(fs::file_size(artFolder/"cover-alt.rgba")==160u*240u*4u);
    assert(fs::file_size(artFolder/"background-alt.rgba")==640u*360u*4u);

    // Imported titles can rename only an existing, locally verified title.
    {std::ofstream names(artRoot/"aurorax-aurora-names.tsv");
     names<<"4D5307E6\tImported Halo\n";
     names<<"DEADBEEF\tNot installed\n";
     names<<"00000000\tInvalid ID\n";}
    LegacyFixtureHome imported(artRoot.string()+"/",noRoots);imported.Load();
    imported.Press(ConsoleHome::Accept);
    imported.Press(ConsoleHome::Guide); // search by imported name
    // I: second row, second column
    imported.Press(ConsoleHome::Down);imported.Press(ConsoleHome::Right);
    imported.Press(ConsoleHome::Accept);imported.Press(ConsoleHome::Refresh);
    imported.Press(ConsoleHome::Accept);
    imported.Press(ConsoleHome::Guide); // art editor works only from actual details
    imported.Draw(canvas,"20:08");
    assert(canvas.Pixels()[250*1280+155]==0xffc80a00u);
    imported.Press(ConsoleHome::Back);
    assert(imported.Press(ConsoleHome::Accept).empty()); // GOD remains blocked
    // Explicit profile merge: cancellation, verified titles, no fabricated path.
    const fs::path migrateRoot=root/"MigrateProfileFixture";
    const fs::path migratePkg=migrateRoot/"Content"/"0000000000000000"/"4D5307E6"/"00007000"/"game";
    fs::create_directories(migratePkg.parent_path());
    {std::ofstream out(migratePkg,std::ios::binary);
     out.write(reinterpret_cast<const char*>(&stfs[0]),stfs.size());}
    {std::ofstream out(migrateRoot/"aurorax-aurora-profile.tsv");
     out<<"F\t4D5307E6\nF\tDEADBEEF\nR\t4D5307E6\n";}
    const fs::path migrateProfile=migrateRoot/"aurorax-profile.txt";
    LegacyFixtureHome migrate(migrateRoot.string()+"/",noRoots);migrate.Load();
    migrate.Press(ConsoleHome::Favorite); // preview
    migrate.Draw(canvas,"20:09");
    migrate.Press(ConsoleHome::Back);
    assert(!fs::exists(migrateProfile));
    migrate.Press(ConsoleHome::Favorite);
    migrate.Press(ConsoleHome::Accept);
    {
        std::ifstream in(migrateProfile);
        const std::string data((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        assert(data.find("F\t"+migratePkg.string())!=std::string::npos);
        assert(data.find("DEADBEEF")==std::string::npos);
        assert(data.find("R\t")==std::string::npos); // nonlaunchable package
    }
    LegacyFixtureHome migrateAgain(migrateRoot.string()+"/",noRoots);migrateAgain.Load();
    migrateAgain.Press(ConsoleHome::Favorite);
    migrateAgain.Press(ConsoleHome::Accept);
    {
        std::ifstream in(migrateProfile);
        const std::string data((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        const std::string entry="F\t"+migratePkg.string();
        assert(data.find(entry)!=std::string::npos);
        assert(data.find(entry,data.find(entry)+1)==std::string::npos);
    }

    // Trainer catalogue: exact title/media/version, no auto-launch, two confirmations.
    const fs::path trainerRoot=root/"TrainerFixture";
    const fs::path trainerGame=trainerRoot/"Games"/"TestGame"/"default.xex";
    const fs::path trainerFolder=trainerRoot/"Trainers"/"4D5307E6"/"Example";
    fs::create_directories(trainerGame.parent_path());
    fs::create_directories(trainerFolder);
    std::vector<unsigned char> trainerGameHeader(128,0);
    const auto trainerPut=[&](size_t at,unsigned n) {
        for(int i=0;i<4;++i)trainerGameHeader[at+i]=static_cast<unsigned char>(n>>(24-8*i));
    };
    trainerPut(0,0x58455832);trainerPut(8,128);trainerPut(0x14,1);
    trainerPut(24,0x00040006);trainerPut(28,64);
    trainerPut(64,0x12345678);trainerPut(68,0x20010002);trainerPut(76,0x4d5307e6);
    {std::ofstream out(trainerGame,std::ios::binary);
     out.write(reinterpret_cast<const char*>(trainerGameHeader.data()),trainerGameHeader.size());}
#ifdef INFINITY_DISC_INSTALL
    {
        // Drive aliases are ordinary directories inside a private host fixture.
        const auto previous=fs::current_path();
        const auto drives=root/"DvdMenuFixture";
        fs::create_directories(drives/"dvd:");fs::create_directory(drives/"hdd:");fs::create_directory(drives/"usb0:");
        fs::copy_file(trainerGame,drives/"dvd:"/"default.xex");
        fs::current_path(drives);
        LegacyFixtureHome dvdMenu(dir,roots);dvdMenu.Load();
        for(auto key:{ConsoleHome::Right,ConsoleHome::Down,ConsoleHome::Right,ConsoleHome::Accept})dvdMenu.Press(key);
        for(int i=0;i<6;++i)dvdMenu.Press(ConsoleHome::Right);
        dvdMenu.Press(ConsoleHome::Accept); // DVD panel, initially Extract
        dvdMenu.Press(ConsoleHome::Right);dvdMenu.Press(ConsoleHome::Accept); // Confirm GOD on HDD
        DiscInstallRequest request;
        assert(!dvdMenu.TakeDiscInstallRequest(request));
        dvdMenu.Press(ConsoleHome::Down); // Changing destination invalidates the first confirmation
        dvdMenu.Press(ConsoleHome::Accept);assert(!dvdMenu.TakeDiscInstallRequest(request));
        dvdMenu.Press(ConsoleHome::Back);dvdMenu.Press(ConsoleHome::Accept);
        assert(!dvdMenu.TakeDiscInstallRequest(request));
        dvdMenu.Press(ConsoleHome::Accept);
        assert(dvdMenu.TakeDiscInstallRequest(request) && request.format==DiscInstallRequest::Format::God);
        assert(request.mount=="usb0:/" && request.identity.titleId==0x4d5307e6);
        assert(!dvdMenu.TakeDiscInstallRequest(request));
        dvdMenu.Press(ConsoleHome::Left);dvdMenu.Press(ConsoleHome::Accept);dvdMenu.Press(ConsoleHome::Accept);
        assert(dvdMenu.TakeDiscInstallRequest(request) && request.format==DiscInstallRequest::Format::Extracted);
        dvdMenu.Press(ConsoleHome::Left);dvdMenu.Press(ConsoleHome::Accept);dvdMenu.Press(ConsoleHome::Accept);
        assert(dvdMenu.TakeDiscSystemExit());
        fs::current_path(previous);
    }
#endif

    const fs::path trainerLauncher=trainerFolder/"trainer.xex";
    std::ofstream(trainerLauncher,std::ios::binary)<<"XEX2 fixture";
    const fs::path trainerManifest=trainerFolder/"trainer.axtrainer";
    const auto writeTrainer=[&](const char* version,const char* entry) {
        std::ofstream out(trainerManifest);
        out<<"schema=1\nmode=standalone\nname=Example Trainer\ntitle_id=4D5307E6\n"
           <<"media_id=12345678\nversion="<<version<<"\nentry="<<entry<<"\n";
    };
    writeTrainer("20010002","trainer.xex");
    fs::create_directories(trainerRoot/"Patches");
    {std::ofstream f(trainerRoot/"Patches/FpsPatchCatalog.xml");f<<"<files>\n<file name=\"4D5307E6 - Example.patch.toml\" source=\"original\">\n</file>\n<file name=\"4D5307E6 - Example.patch.toml\">\n</file>\n<file name=\"4D5307E6 - Example (TU1).patch.toml\">\n</file>\n<file name=\"12345678 - Other.patch.toml\">\n</file>\n</files>\n";}
    assert(InfinityFps::CountFor(trainerRoot.string()+"/",0x4d5307e6)==2);
    assert(InfinityFps::CountFor(trainerRoot.string()+"/",0x12345678)==1);
    assert(InfinityFps::CountFor(trainerRoot.string()+"/",0)==0);
    fs::create_directories(trainerRoot/"Andromeda");
    {std::ofstream f(trainerRoot/"Andromeda/Ps1CoverIndex.txt");f<<"NEXUS_PS1_COVERS_V1\nExample (Japan).png\nexample (japan).PNG\nAnother.png\n../escape.png\nfile.exe\n";}
    {const auto idx=InfinityPs1::Load(trainerRoot.string()+"/");assert(idx.valid&&idx.names.size()==2);assert(idx.Find("EXAMPLE (JAPAN).bin")=="Example (Japan).png");assert(idx.Find("../Example (Japan).bin").empty());}
    const auto trainerItems=TrainerCatalog::Scan(trainerRoot.string()+"/",0x4d5307e6);
    assert(trainerItems.size()==1);
    const auto runtime=trainerRoot/"MenuPreview";
    fs::create_directories(runtime);
    assert(TrainerCatalog::Scan(runtime.string()+"/",0x4d5307e6).size()==1);
    const auto duplicate=runtime/"Trainers"/"4D5307E6"/"Example";
    fs::create_directories(duplicate);
    fs::copy_file(trainerManifest,duplicate/"trainer.axtrainer");
    fs::copy_file(trainerLauncher,duplicate/"trainer.xex");
    assert(TrainerCatalog::Scan(runtime.string()+"/",0x4d5307e6).empty());
    assert(!TrainerCatalog::Recheck(trainerRoot.string()+"/",trainerItems[0]));
    fs::remove_all(runtime);
    XboxExecutionInfo trainerInfo;
    assert(ContentCatalog::ReadExecutionInfo(trainerGame.string(),trainerInfo));
    assert(trainerItems[0].Compatibility(trainerInfo)==TrainerEntry::HeaderMatches);
    trainerInfo.mediaId=1;
    assert(trainerItems[0].Compatibility(trainerInfo)==TrainerEntry::DifferentMedia);
    LegacyFixtureHome trainerMenu(trainerRoot.string()+"/",std::vector<std::string>(1,(trainerRoot/"Games").string()));
    trainerMenu.Load();
    trainerMenu.Press(ConsoleHome::Accept);trainerMenu.Press(ConsoleHome::Accept);
    trainerMenu.Press(ConsoleHome::PageDown);
    for(int i=0;i<3;++i)trainerMenu.Press(ConsoleHome::Right);
    trainerMenu.Draw(canvas,"20:10");
    assert(trainerMenu.Press(ConsoleHome::Accept).empty()); // prompt only
    assert(trainerMenu.Press(ConsoleHome::Back).empty()); // cancel
    assert(trainerMenu.Press(ConsoleHome::Accept).empty());
    assert(trainerMenu.Press(ConsoleHome::Accept)==trainerLauncher.string());
    writeTrainer("20010003","trainer.xex");
    trainerMenu.Press(ConsoleHome::Refresh);
    assert(trainerMenu.Press(ConsoleHome::Accept).empty());
    assert(trainerMenu.Press(ConsoleHome::Accept).empty()); // incompatible
    writeTrainer("20010002","../trainer.xex");
    assert(TrainerCatalog::Scan(trainerRoot.string()+"/",0x4d5307e6).empty());
    writeTrainer("20010002","trainer.xex");
    trainerMenu.Press(ConsoleHome::Refresh);
    assert(trainerMenu.Press(ConsoleHome::Accept).empty());
    fs::remove(trainerLauncher);
    assert(trainerMenu.Press(ConsoleHome::Accept).empty()); // recheck blocks removed file

    std::ofstream(trainerLauncher,std::ios::binary)<<"XEX2 fixture";
    {std::ofstream out(trainerManifest);
     out<<"schema=2\nmode=standalone\nname=TU Trainer\ntitle_id=4D5307E6\n"
        <<"media_id=12345678\nversion=20010002\nentry=trainer.xex\ntu=20020003\n";}
    const auto tuTrainers=TrainerCatalog::Scan(trainerRoot.string()+"/",0x4d5307e6);
    assert(tuTrainers.size()==1);
    assert(tuTrainers[0].CheckUpdates(std::vector<XboxContentPackage>())==TrainerEntry::RequiredMissing);
    XboxContentPackage candidate={};
    candidate.titleId=0x4d5307e6;candidate.mediaId=0x12345678;
    candidate.version=0x20020003;candidate.contentType=0x000b0000;
    std::vector<XboxContentPackage> candidates(1,candidate);
    assert(tuTrainers[0].CheckUpdates(candidates)==TrainerEntry::RequiredLocal);
    candidates.push_back(candidate);
    assert(tuTrainers[0].CheckUpdates(candidates)==TrainerEntry::RequiredAmbiguous);
    trainerMenu.Press(ConsoleHome::Refresh);
    assert(trainerMenu.Press(ConsoleHome::Accept).empty());
    assert(trainerMenu.Press(ConsoleHome::Accept).empty());
    // Persistent manual pin ordering; both rows and home use pinned_ order.
    const fs::path orderedRoot=root/"OrderedPinFixture";
    fs::create_directories(orderedRoot/"Games"/"A");
    fs::create_directories(orderedRoot/"Games"/"B");
    const fs::path orderedA=orderedRoot/"Games"/"A"/"default.xex";
    const fs::path orderedB=orderedRoot/"Games"/"B"/"default.xex";
    std::ofstream(orderedA)<<"a";std::ofstream(orderedB)<<"b";
    {std::ofstream out(orderedRoot/"aurorax-profile.txt");
     out<<"K\t"<<orderedA.string()<<"\nK\t"<<orderedB.string()<<"\n";}
    const std::vector<std::string> orderedRoots(1,(orderedRoot/"Games").string());
    LegacyFixtureHome ordered(orderedRoot.string()+"/",orderedRoots);ordered.Load();
    ordered.Press(ConsoleHome::Accept);
    for(int i=0;i<8;++i)ordered.Press(ConsoleHome::Right);
    ordered.Press(ConsoleHome::Search); // move A down
    LegacyFixtureHome orderedReload(orderedRoot.string()+"/",orderedRoots);orderedReload.Load();
    orderedReload.Press(ConsoleHome::Accept);
    for(int i=0;i<8;++i)orderedReload.Press(ConsoleHome::Right);
    orderedReload.Press(ConsoleHome::Accept);
    assert(orderedReload.Press(ConsoleHome::Accept)==orderedB.string());

    // Queue two copies, pause, resume and complete from the system panel.
    const fs::path queueRoot=root/"QueueFixture";
    fs::create_directories(queueRoot/"UserFiles");
    {std::ofstream out(queueRoot/"a.bin",std::ios::binary);out.seekp(200000);out.put('a');}
    {std::ofstream out(queueRoot/"b.bin",std::ios::binary);out.seekp(200000);out.put('b');}
    LegacyFixtureHome queueMenu(queueRoot.string()+"/",noRoots);queueMenu.Load();
    queueMenu.Press(ConsoleHome::Right);queueMenu.Press(ConsoleHome::Down);
    queueMenu.Press(ConsoleHome::Accept); // Files; directories sort first
    queueMenu.Press(ConsoleHome::Down);queueMenu.Press(ConsoleHome::Favorite); // a.bin
    queueMenu.Press(ConsoleHome::Up);queueMenu.Press(ConsoleHome::Accept); // UserFiles
    queueMenu.Press(ConsoleHome::PageUp);queueMenu.Press(ConsoleHome::Accept);
    assert(queueMenu.TransferRunning());
    queueMenu.Press(ConsoleHome::Back);
    queueMenu.Press(ConsoleHome::Down);queueMenu.Press(ConsoleHome::Down);
    queueMenu.Press(ConsoleHome::Favorite); // b.bin
    queueMenu.Press(ConsoleHome::Up);queueMenu.Press(ConsoleHome::Up);
    queueMenu.Press(ConsoleHome::Accept);
    queueMenu.Press(ConsoleHome::PageUp);queueMenu.Press(ConsoleHome::Accept);
    queueMenu.Press(ConsoleHome::Back);queueMenu.Press(ConsoleHome::Back); // Home
    queueMenu.Press(ConsoleHome::Right);queueMenu.Press(ConsoleHome::Accept); // System
    for(int i=0;i<3;++i)queueMenu.Press(ConsoleHome::Right);
    queueMenu.Press(ConsoleHome::Accept); // Downloads
    queueMenu.Press(ConsoleHome::Accept); // pause
    for(int i=0;i<20;++i)assert(!queueMenu.Tick());
    assert(!fs::exists(queueRoot/"UserFiles"/"a.bin"));
    queueMenu.Press(ConsoleHome::Accept); // resume
    for(int i=0;i<50 && queueMenu.TransferRunning();++i)queueMenu.Tick();
    assert(!queueMenu.TransferRunning());
    assert(fs::file_size(queueRoot/"UserFiles"/"a.bin")==200001);
    assert(fs::file_size(queueRoot/"UserFiles"/"b.bin")==200001);
    // Scan paths selected in the native explorer, persisted separately.
    const fs::path scanUiRoot=root/"ScanUiFixture";
    fs::create_directories(scanUiRoot/"CustomGames"/"Example");
    const fs::path scanUiExe=scanUiRoot/"CustomGames"/"Example"/"default.xex";
    std::ofstream(scanUiExe)<<"fixture";
    const fs::path scanUiConfig=scanUiRoot/"aurorax-scanpaths-ui.txt";
    LegacyFixtureHome scanUi(scanUiRoot.string()+"/",noRoots);scanUi.Load();
    scanUi.Press(ConsoleHome::Right);scanUi.Press(ConsoleHome::Down);
    scanUi.Press(ConsoleHome::Accept); // Files
    scanUi.Press(ConsoleHome::Accept); // CustomGames
    scanUi.Press(ConsoleHome::Left);scanUi.Press(ConsoleHome::Back); // cancel
    assert(!fs::exists(scanUiConfig));
    scanUi.Press(ConsoleHome::Left);scanUi.Press(ConsoleHome::Accept);
    assert(fs::exists(scanUiConfig));
    LegacyFixtureHome scanUiReload(scanUiRoot.string()+"/",noRoots);scanUiReload.Load();
    scanUiReload.Press(ConsoleHome::Accept);scanUiReload.Press(ConsoleHome::Accept);
    assert(scanUiReload.Press(ConsoleHome::Accept)==scanUiExe.string());
    scanUi.Press(ConsoleHome::Left);scanUi.Press(ConsoleHome::Accept); // remove
    assert(fs::file_size(scanUiConfig)==0);
    assert(fs::exists(scanUiExe));
    const auto packageConfig=scanUiRoot/"infinity360-package-paths.txt";
    scanUi.Press(ConsoleHome::Left);scanUi.Press(ConsoleHome::Favorite);
    assert(fs::exists(packageConfig)&&fs::file_size(packageConfig)>0);
    assert(fs::file_size(scanUiConfig)==0);
    scanUi.Press(ConsoleHome::Left);scanUi.Press(ConsoleHome::Favorite);
    assert(fs::file_size(packageConfig)==0&&fs::exists(scanUiExe));
    // Dedicated library picker, no file actions or root-wide registration.
    LegacyFixtureHome pathManager(scanUiRoot.string()+"/",noRoots);pathManager.Load();
    pathManager.Press(ConsoleHome::Right);pathManager.Press(ConsoleHome::Down);pathManager.Press(ConsoleHome::Right);pathManager.Press(ConsoleHome::Accept); // System
    pathManager.Press(ConsoleHome::Accept); // Console details
    pathManager.Press(ConsoleHome::Guide); // library paths
    pathManager.Press(ConsoleHome::Up); // clamp at first row
    pathManager.Press(ConsoleHome::Accept); // picker
    pathManager.Press(ConsoleHome::Up); // clamp at first folder
    pathManager.Press(ConsoleHome::Favorite); // reject device root
    assert(fs::file_size(scanUiConfig)==0);
    pathManager.Press(ConsoleHome::Accept); // CustomGames
    pathManager.Press(ConsoleHome::Favorite); // add current folder
    assert(fs::file_size(scanUiConfig)>0);
    pathManager.Press(ConsoleHome::Refresh);
    pathManager.Press(ConsoleHome::Search);pathManager.Press(ConsoleHome::Back); // cancel removal
    assert(fs::file_size(scanUiConfig)>0);
    pathManager.Press(ConsoleHome::Search);pathManager.Press(ConsoleHome::Accept);
    assert(fs::file_size(scanUiConfig)==0&&fs::exists(scanUiExe));
#ifdef INFINITY_WITH_LUA
    {
        const auto luaRoot=root/"LuaFilterFixture";
        fs::create_directories(luaRoot/"Games"/"Alpha");fs::create_directories(luaRoot/"Games"/"Beta");
        fs::create_directories(luaRoot/"Scripts"/"Filters");fs::create_directories(luaRoot/"Scripts"/"Sorts");
        std::ofstream(luaRoot/"Games"/"Alpha"/"default.xex")<<"fixture";
        std::ofstream(luaRoot/"Games"/"Beta"/"default.xex")<<"fixture";
        std::ofstream(luaRoot/"Scripts"/"Filters"/"Beta.lua")<<"local r={} for i=1,infinity.game_count do if infinity.game(i).name=='Beta' then r[#r+1]=i end end return r";
        LegacyFixtureHome luaHome(luaRoot.string()+"/",{(luaRoot/"Games").string()});luaHome.Load();
        luaHome.Press(ConsoleHome::Right);luaHome.Press(ConsoleHome::Down);luaHome.Press(ConsoleHome::Right);luaHome.Press(ConsoleHome::Accept);
        for(int i=0;i<4;++i)luaHome.Press(ConsoleHome::Right);
        luaHome.Press(ConsoleHome::Accept);luaHome.Press(ConsoleHome::Search);luaHome.Press(ConsoleHome::PageDown);luaHome.Press(ConsoleHome::Accept);
        luaHome.Press(ConsoleHome::Accept);
        assert(luaHome.Press(ConsoleHome::Accept)==(luaRoot/"Games"/"Beta"/"default.xex").string());
        std::ofstream(luaRoot/"Scripts"/"Sorts"/"Reverse.lua")<<"return {2,1}";
        LegacyFixtureHome sortHome(luaRoot.string()+"/",{(luaRoot/"Games").string()});sortHome.Load();
        sortHome.Press(ConsoleHome::Right);sortHome.Press(ConsoleHome::Down);sortHome.Press(ConsoleHome::Right);sortHome.Press(ConsoleHome::Accept);
        for(int i=0;i<4;++i)sortHome.Press(ConsoleHome::Right);
        sortHome.Press(ConsoleHome::Accept);sortHome.Press(ConsoleHome::Search);sortHome.Press(ConsoleHome::PageDown);sortHome.Press(ConsoleHome::PageDown);sortHome.Press(ConsoleHome::Accept);
        sortHome.Press(ConsoleHome::Accept);
        assert(sortHome.Press(ConsoleHome::Accept)==(luaRoot/"Games"/"Beta"/"default.xex").string());
    }
    for(const bool grid:{false,true}){
        const auto dir=root/(grid?"LuaSubtitleGrid":"LuaSubtitleList");
        const auto games=dir/"Games",scripts=dir/"Scripts";
        for(int i=0;i<15;++i){
            const auto game=games/(std::string(i<10?"Game0":"Game")+std::to_string(i));
            fs::create_directories(game);
            std::ofstream(game/"default.xex")<<"fixture";
        }
        for(const char* category:{"Filters","Sorts","Subtitles"})fs::create_directories(scripts/category);
        std::ofstream(dir/"aurorax-profile.txt")<<"G\t"<<(grid?2:1)<<"\n";
        std::ofstream(scripts/"Filters"/"Filter.lua")<<"local r={} for i=1,infinity.game_count-1 do r[i]=i end return r";
        std::ofstream(scripts/"Sorts"/"Reverse.lua")<<"local r={} for i=1,infinity.game_count do r[i]=infinity.game_count-i+1 end return r";
        const auto caption=scripts/"Subtitles"/"A.lua";
        std::ofstream(caption)<<"return function(i) local n=infinity.game(i).name "
            "if n=='Game13' or n=='Game06' or n=='Game01' then return 'USB - '..n end end";
        std::ofstream(scripts/"Subtitles"/"Z.lua")<<"return function() return {} end";
        LegacyFixtureHome home(dir.string()+"/",{games.string()});
        home.Load();
        auto openLibrary=[&](){
            // Leave the scripts manager and enter the library from the System tile.
            for(auto key:{ConsoleHome::Back,ConsoleHome::Back,ConsoleHome::Back,ConsoleHome::Up,
                          ConsoleHome::Left,ConsoleHome::Accept})home.Press(key);
            home.Tick();
        };
        auto nextPage=[&](){for(int i=0;i<(grid?2:7);++i)home.Press(ConsoleHome::Down);home.Tick();};
        auto textBand=[&](int slot){
            home.Draw(canvas,"12:00",1795570920);
            const int x=grid?55+slot*200:96,y=grid?388:265+slot*55;
            std::vector<unsigned> pixels;
            for(int dy=0;dy<17;++dy){
                const auto* start=canvas.Pixels()+(y+dy)*HomeCanvas::Width+x;
                pixels.insert(pixels.end(),start,start+166);
            }
            return pixels;
        };
        for(int category:{1,2}){
            openLuaScriptsFromHome(home);
            for(int i=0;i<category;++i)home.Press(ConsoleHome::PageDown);
            home.Press(ConsoleHome::Accept);
            if(category==1)home.Press(ConsoleHome::Back);
        }
        const auto nativeFirst=textBand(0),nativeSecond=textBand(1);
        nextPage();
        const auto nativeNext=textBand(0);
        home.Press(ConsoleHome::Back);
        openLuaScriptsFromHome(home);
        home.Press(ConsoleHome::PageUp);home.Press(ConsoleHome::Accept);
        const auto labeledFirst=textBand(0);
        assert(labeledFirst!=nativeFirst && textBand(1)==nativeSecond);
        std::ofstream(caption)<<"return function() return nil end";
        nextPage();
        assert(textBand(0)!=nativeNext);
        home.Press(ConsoleHome::Refresh);home.Tick();
        assert(textBand(0)!=nativeNext);
        home.Press(ConsoleHome::Back);
        openLuaScriptsFromHome(home);
        home.Press(ConsoleHome::PageUp);home.Press(ConsoleHome::Down);home.Press(ConsoleHome::Accept);
        openLibrary();
        assert(textBand(0)==labeledFirst);
        home.Press(ConsoleHome::Back);
        openLuaScriptsFromHome(home);
        home.Press(ConsoleHome::PageUp);home.Press(ConsoleHome::Favorite);
        openLibrary();
        assert(textBand(0)==nativeFirst);
        home.Press(ConsoleHome::Accept);
        assert(home.Press(ConsoleHome::Accept)==(games/"Game13"/"default.xex").string());
    }
#endif
    // Native explorer context actions: confirmed deletion, cancel and cut/paste.
    const fs::path actionRoot=root/"FileActionsFixture";
    fs::create_directories(actionRoot/"UserFiles"/"Dest");
    std::ofstream(actionRoot/"UserFiles"/"test.txt")<<"personal";
    LegacyFixtureHome actions(actionRoot.string()+"/",noRoots);actions.Load();
    actions.Press(ConsoleHome::Right);actions.Press(ConsoleHome::Down);
    actions.Press(ConsoleHome::Accept);actions.Press(ConsoleHome::Accept); // Files/UserFiles
    actions.Press(ConsoleHome::Down); // test.txt
    actions.Press(ConsoleHome::Right);actions.Press(ConsoleHome::Down);
    actions.Press(ConsoleHome::Accept);actions.Press(ConsoleHome::Back); // cancel deletion
    assert(fs::exists(actionRoot/"UserFiles"/"test.txt"));
    actions.Press(ConsoleHome::Right);actions.Press(ConsoleHome::Accept); // cut
    actions.Press(ConsoleHome::Up);actions.Press(ConsoleHome::Accept); // Dest
    actions.Press(ConsoleHome::PageUp);actions.Press(ConsoleHome::Accept); // move
    assert(!fs::exists(actionRoot/"UserFiles"/"test.txt"));
    assert(fs::exists(actionRoot/"UserFiles"/"Dest"/"test.txt"));
    actions.Press(ConsoleHome::Right);actions.Press(ConsoleHome::Down);
    actions.Press(ConsoleHome::Accept);actions.Press(ConsoleHome::Accept); // delete
    assert(!fs::exists(actionRoot/"UserFiles"/"Dest"/"test.txt"));
    // Multi-selection copies a directory tree and a separate file.
    const fs::path batchRoot=root/"BatchFixture";
    fs::create_directories(batchRoot/"Bundle"/"Empty");
    fs::create_directories(batchRoot/"UserFiles");
    std::ofstream(batchRoot/"Bundle"/"nested.txt")<<"nested";
    std::ofstream(batchRoot/"single.txt")<<"single";
    LegacyFixtureHome batch(batchRoot.string()+"/",noRoots);batch.Load();
    batch.Press(ConsoleHome::Right);batch.Press(ConsoleHome::Down);
    batch.Press(ConsoleHome::Accept); // Bundle, UserFiles, single.txt
    batch.Press(ConsoleHome::Right);batch.Press(ConsoleHome::Down);batch.Press(ConsoleHome::Down);
    batch.Press(ConsoleHome::Accept); // mark Bundle, enable multi-select
    batch.Press(ConsoleHome::Down);batch.Press(ConsoleHome::Down);
    batch.Press(ConsoleHome::Favorite); // mark single.txt
    batch.Press(ConsoleHome::Up);batch.Press(ConsoleHome::Accept); // UserFiles
    batch.Press(ConsoleHome::PageUp);batch.Press(ConsoleHome::Accept);
    for(int i=0;i<30 && batch.TransferRunning();++i)batch.Tick();
    assert(!batch.TransferRunning());
    assert(fs::is_directory(batchRoot/"UserFiles"/"Bundle"/"Empty"));
    assert(fs::file_size(batchRoot/"UserFiles"/"Bundle"/"nested.txt")==6);
    assert(fs::file_size(batchRoot/"UserFiles"/"single.txt")==6);
    assert(fs::exists(batchRoot/"Bundle"/"nested.txt"));
    {
        const auto folder=root/"RemoteFixture";
        fs::create_directories(folder/"Games"/"Ação de Verão");
        fs::create_directories(folder/"Games"/"Hidden");
        std::ofstream(folder/"Games"/"Ação de Verão"/"default.xex")<<"fixture";
        const auto hidden=folder/"Games"/"Hidden"/"default.xex";
        std::ofstream(hidden)<<"fixture";
        std::ofstream(folder/"aurorax-profile.txt")<<"H\t"<<hidden.string()<<"\n";
        std::ofstream(folder/"playlist.m3u")<<"#EXTM3U\n#EXTINF:-1 group-title=\"TV Notícias\",São Paulo\nhttps://example.invalid/news.ts\n";
        CloudTv channels(folder.string()+"/");channels.Open();
        assert(channels.RemoteCatalog(0,"noticias sao",0).find("São Paulo")!=std::string::npos);
        const std::string hash(64,'a');
        std::ofstream(folder/"broken.m3u")<<"#EXTINF:-1,Incompleto\n"<<std::string(2500,'x')
            <<"\n#EXTINF:-1,Canal\nhttps://example.invalid/ok.ts\n";
        TvCatalog checked;
        assert(checked.Load((folder/"broken.m3u").string())&&checked.Skipped()==1&&checked.Items().size()==1);
        assert(!checked.Load((folder/"absent.m3u").string())&&checked.Skipped()==1);
        assert(checked.Load((folder/"playlist.m3u").string())&&checked.Skipped()==0);
        std::ofstream catalog(folder/"aurorax-store.tsv"),queue(folder/"infinity360-native-queue.tsv");
        for(int i=0;i<10;++i){
            catalog<<"id"<<i<<"\thomebrew\tAção "<<i<<"\t1\t4\t"<<hash<<"\thttps://example.org/"<<i<<".zip\tTest\n";
            queue<<"id"<<(9-i)<<"\t"<<hash<<"\n";
        }
        queue<<"missing\t"<<hash<<"\n";queue.close();catalog.close();
        ConsoleHome remote(folder.string()+"/",{(folder/"Games").string()});
        remote.Load();remote.LoadRemoteStore();
        using TvRemote::Key;
        auto games=remote.RemoteCatalog({false,Key::Games,0,""});
        assert(games.find("Hidden")==std::string::npos);
        assert(remote.RemoteCatalog({false,Key::Games,0,"verao acao"}).find("Ação de Verão")!=std::string::npos);
        auto shop=remote.RemoteCatalog({false,Key::Store,0,"id8 homebrew acao"});
        assert(shop.find("Ação 8")!=std::string::npos&&shop.find("Ação 9")==std::string::npos);
        const auto first=remote.RemoteCatalog({false,Key::Downloads});
        const auto last=remote.RemoteCatalog({false,Key::Downloads,8,{}});
        assert(first.find("\"queue_total\":10")!=std::string::npos&&first.find("\"next\":8")!=std::string::npos);
        assert(first.find("Ação 9")<first.find("Ação 2")&&first.find("Ação 1")==std::string::npos);
        assert(last.find("\"offset\":8")!=std::string::npos&&last.find("\"next\":null")!=std::string::npos);
        assert(last.find("Ação 1")<last.find("Ação 0")&&last.find("Ação 2")==std::string::npos);
        assert(remote.RemoteCatalog({false,Key::Downloads,56,{}})==last);
        StoreCatalog store(folder.string()+"/");assert(store.Load());
        const auto snapshot=store.ReadDownloads();
        assert(snapshot.summary.unavailable==1&&snapshot.summary.queued==10&&snapshot.summary.remaining==40);
        assert(snapshot.indices==store.NativeQueue()&&snapshot.progress.size()==10);
        assert(store.RemoveNative(store.Items()[9])&&store.RemoveNative(store.Items()[8]));
        remote.LoadRemoteStore();
        const auto shrunk=remote.RemoteCatalog({false,Key::Downloads,8,{}});
        assert(shrunk.find("\"offset\":0")!=std::string::npos&&shrunk.find("\"next\":null")!=std::string::npos);
    }
    const fs::path storeRoot=root/"StoreFixture";
    fs::create_directories(storeRoot);
    const std::string storeHash(64,'a');
    {std::ofstream out(storeRoot/"aurorax-store.tsv");
     out<<"demo\thomebrew\tExample\t1.0\t4\t"<<storeHash<<"\thttps://example.org/demo.zip\tAuthorized fixture\n";}
    LegacyFixtureHome storeMenu(storeRoot.string()+"/",noRoots);storeMenu.Load();
    storeMenu.Press(ConsoleHome::PageDown);storeMenu.Draw(canvas,"20:49");
    storeMenu.Press(ConsoleHome::Accept);storeMenu.Press(ConsoleHome::Accept);
    storeMenu.Press(ConsoleHome::Back); // cancel
    assert(!fs::exists(storeRoot/"aurorax-store-requests.tsv"));
    storeMenu.Press(ConsoleHome::Accept);storeMenu.Press(ConsoleHome::Accept);
    {std::ifstream in(storeRoot/"aurorax-store-requests.tsv");std::string line;
     std::getline(in,line);assert(line=="demo\t"+storeHash);}
    storeMenu.Press(ConsoleHome::Favorite);
    assert(fs::file_size(storeRoot/"aurorax-store-requests.tsv")==0);
    storeMenu.Press(ConsoleHome::Back);storeMenu.Press(ConsoleHome::Back);
    // PT-BR requests require a matching installed extracted XEX.
    const fs::path ptbrRoot=root/"TranslationFixture";
    const fs::path ptbrGame=ptbrRoot/"Games"/"Demo"/"default.xex";
    fs::create_directories(ptbrGame.parent_path());
    {std::ofstream out(ptbrGame,std::ios::binary);
     out.write(reinterpret_cast<const char*>(trainerGameHeader.data()),trainerGameHeader.size());}
    {std::ofstream out(ptbrRoot/"aurorax-store.tsv");
     out<<"ptbr\ttranslation\tTraducao PT-BR\t1\t4\t"<<storeHash
        <<"\thttps://example.org/ptbr.zip\tAuthorized\t4D5307E6\t12345678\t20010002\n";
     out<<"wrong\ttranslation\tOutra versao\t1\t4\t"<<storeHash
        <<"\thttps://example.org/other.zip\tAuthorized\t4D5307E6\t12345678\t20010003\n";}
    LegacyFixtureHome ptbr(ptbrRoot.string()+"/",std::vector<std::string>(1,(ptbrRoot/"Games").string()));
    ptbr.Load();ptbr.Press(ConsoleHome::PageDown);
    for(int i=0;i<7;++i)ptbr.Press(ConsoleHome::Right);
    ptbr.Press(ConsoleHome::Accept);ptbr.Press(ConsoleHome::Accept);ptbr.Press(ConsoleHome::Accept);
    assert(fs::exists(ptbrRoot/"aurorax-store-requests.tsv"));
    ptbr.Press(ConsoleHome::Back);ptbr.Press(ConsoleHome::Down);
    ptbr.Press(ConsoleHome::Accept);ptbr.Press(ConsoleHome::Accept);ptbr.Press(ConsoleHome::Accept);
    {std::ifstream in(ptbrRoot/"aurorax-store-requests.tsv");std::string line;
     std::getline(in,line);assert(line=="ptbr\t"+storeHash);assert(!std::getline(in,line));}
    // Nexus metadata only maps locally verified Title IDs; Aurora has precedence.
    const fs::path nexusRoot=root/"NexusMetadataFixture";
    const fs::path nexusGame=nexusRoot/"Games"/"Demo"/"default.xex";
    fs::create_directories(nexusGame.parent_path());
    {std::ofstream out(nexusGame,std::ios::binary);
     out.write(reinterpret_cast<const char*>(trainerGameHeader.data()),trainerGameHeader.size());}
    {std::ofstream out(nexusRoot/"aurorax-nexus-names.tsv");out<<"4D5307E6\tNexus title\n";}
    {std::ofstream out(nexusRoot/"aurorax-aurora-names.tsv");out<<"4D5307E6\tAurora title\n";}
    {std::ofstream out(nexusRoot/"aurorax-nexus-translation-ids.txt");out<<"4D5307E6\n";}
    LegacyFixtureHome nexusMeta(nexusRoot.string()+"/",std::vector<std::string>(1,(nexusRoot/"Games").string()));
    nexusMeta.Load();nexusMeta.Press(ConsoleHome::Accept);nexusMeta.Press(ConsoleHome::Accept);
    nexusMeta.Draw(canvas,"20:50");
    assert(nexusMeta.Press(ConsoleHome::Accept)==nexusGame.string());
    // Verify BMP byte order and exclusive publication using actual canvas pixels.
    {
        const auto shots=root/"ScreenFixture";
        fs::create_directories(shots/"UserFiles");
        const auto shotRoot=shots.string()+"/";
        FileWorkspace ws(shotRoot);HomeCanvas shot;
        shot.Box(0,0,1280,720,0xff123456u);
        std::vector<unsigned char> bytes;
        assert(DashboardScreenshot::Encode(shot.Pixels(),[&](const unsigned char* p,size_t n){bytes.insert(bytes.end(),p,p+n);return true;}));
        assert(bytes.size()==DashboardScreenshot::FileBytes&&bytes[0]=='B'&&bytes[1]=='M'&&bytes[28]==24);
        assert(bytes[54]==0x56&&bytes[55]==0x34&&bytes[56]==0x12);
        assert(!DashboardScreenshot::Encode(shot.Pixels(),[](const unsigned char*,size_t){return false;}));
#if defined(__linux__)
        const auto first=DashboardScreenshot::Save(shot,ws,shotRoot);
        const auto second=DashboardScreenshot::Save(shot,ws,shotRoot);
        assert(!first.empty()&&!second.empty()&&first!=second);
        assert(fs::file_size(first)==DashboardScreenshot::FileBytes&&fs::file_size(second)==DashboardScreenshot::FileBytes);
        assert(!fs::exists(first+".part")&&!fs::exists(second+".part"));
#endif
    }
    {
        unsigned lang=0;assert(UiLanguage::Parse("2",lang)&&lang==2);
        assert(!UiLanguage::Parse("3",lang)&&lang==2);
        assert(std::string(UiLanguage::Translate(1,"Biblioteca"))=="Library");
        assert(std::string(UiLanguage::Translate(2,"Arquivos"))=="Archivos");
        assert(std::string(UiLanguage::Translate(9,"Biblioteca"))=="Biblioteca");
        assert(std::string(UiLanguage::Translate(1,"game:/Games/Biblioteca/default.xex"))=="game:/Games/Biblioteca/default.xex");
    }
    {
        NotificationCenter center;
        {NotificationCenter social;assert(social.Append("2026-01-01 00:00Z | Sessao Xbox: conta ativa alterada"));
         assert(social.Append("Perfil Xbox: aumento de conquistas reportado"));assert(social.Append("Copia agendada"));
         assert(social.Append("Evento Xbox: lista de mensagens alterada"));
         assert(social.Visible(NotificationCenter::Social).size()==3);}
        const auto path=(root/"notification-test.log").string();
        {std::ofstream out(path);out<<"2026-11-25 21:00Z | FTP iniciado\n";}
        assert(center.Load(path)&&center.UnreadCount()==0);
        assert(center.Append("2026-11-25 21:01Z | Download nativo verificado"));
        assert(center.Append("2026-11-25 21:02Z | Backup recusado"));
        assert(center.UnreadCount()==2&&center.Visible(NotificationCenter::Attention).size()==1);
        assert(center.Mark(center.Visible(NotificationCenter::Unread).front()));
        assert(center.Save(path));
        NotificationCenter restored;assert(restored.Load(path)&&restored.UnreadCount()==1);
        restored.MarkAll();assert(restored.UnreadCount()==0);
        for(unsigned i=0;i<100;++i)assert(restored.Append("Copia agendada"));
        assert(restored.Visible(NotificationCenter::All).size()==64);
        assert(!restored.Append("bad\tdata"));
        {std::ofstream out(path);out<<std::string(32769,'x');}
        assert(!restored.Load(path)&&!restored.Save(path));
    }
    {
        assert(QuickGuide::Valid("01234567")&&!QuickGuide::Valid("11234567")&&!QuickGuide::Valid("01234568"));
        auto draft=std::string(QuickGuide::Default());int selected=0;
        assert(!QuickGuide::Move(draft,selected,-1));assert(QuickGuide::Move(draft,selected,1));
        assert(draft=="10234567"&&selected==1);
        const auto guideRoot=root/"QuickGuideFixture";fs::create_directories(guideRoot);
        const auto dir=guideRoot.string()+"/";
        LegacyFixtureHome guide(dir,{});guide.Load();guide.Press(ConsoleHome::Search);
        assert(guide.QuickGuideOpen()&&!guide.IdleEligible());
        guide.Press(ConsoleHome::GlobalGuide);assert(!guide.QuickGuideOpen());
        guide.Press(ConsoleHome::Accept); // library
        guide.Press(ConsoleHome::Context);assert(guide.ContextOpen());guide.Press(ConsoleHome::Down);guide.Press(ConsoleHome::Accept);assert(!guide.ContextOpen());
        guide.Press(ConsoleHome::Back); // leave search
        guide.Press(ConsoleHome::GlobalGuide);assert(guide.QuickGuideOpen());
        guide.Press(ConsoleHome::Accept);assert(guide.QuickGuideOpen()); // do not switch underlying module
        guide.Press(ConsoleHome::GlobalGuide);assert(!guide.QuickGuideOpen());
        guide.Press(ConsoleHome::Back);guide.Press(ConsoleHome::Search);assert(guide.QuickGuideOpen());
        guide.Press(ConsoleHome::Favorite);guide.Press(ConsoleHome::PageDown);guide.Press(ConsoleHome::Back);
        assert(guide.QuickGuideOrder()=="01234567");
        guide.Press(ConsoleHome::Favorite);guide.Press(ConsoleHome::PageDown);guide.Press(ConsoleHome::Refresh);
        assert(guide.QuickGuideOrder()=="10234567");
        LegacyFixtureHome reloaded(dir,{});reloaded.Load();assert(reloaded.QuickGuideOrder()=="10234567");
        reloaded.Press(ConsoleHome::Search);assert(reloaded.Press(ConsoleHome::Accept).empty()&&!reloaded.QuickGuideOpen());
        std::ofstream(guideRoot/"aurorax-profile.txt")<<"Q\t00000000\n";
        LegacyFixtureHome invalid(dir,{});invalid.Load();assert(invalid.QuickGuideOrder()==QuickGuide::Default());
    }
    assert(std::string(ConsoleStatus::StateLabel(false,0))=="Provider indisponivel");
    assert(std::string(ConsoleStatus::StateLabel(true,0))=="Sem sessao");
    assert(std::string(ConsoleStatus::StateLabel(true,1))=="Sessao local");
    assert(std::string(ConsoleStatus::StateLabel(true,99))=="Estado desconhecido");
    // Each palette preserves opaque alpha, warnings and media pixels.
    {
        assert(HomeCanvas::TextWidth("Guia",18)==HomeCanvas::TextWidth("Gu",18)+HomeCanvas::TextWidth("ia",18));
        HomeCanvas shell;
        shell.Box(0,0,1280,720,0xff010203u);
        shell.PadShell();
        for(int y=240;y<490;++y){
            const auto* line=shell.Pixels()+y*HomeCanvas::Width;
            assert(line[640]!=0xff010203u&&line[640]!=0xff101317u);
            assert(line[400]==line[880]);
        }
        HomeCanvas palette;
        palette.Landscape(10,10,100,90,"Teste");
        std::vector<unsigned> sample(palette.Pixels(),palette.Pixels()+1280*110);
        palette.Landscape(10,10,100,90,"Teste");
        palette.Landscape(-1,10,100,90,"Outro");
        assert(std::equal(sample.begin(),sample.end(),palette.Pixels()));
        palette.Landscape(10,10,100,90,"Outro");
        assert(!std::equal(sample.begin(),sample.end(),palette.Pixels()));
        unsigned accents[HomeCanvas::ThemeCount]={};
        for(unsigned t=0;t<HomeCanvas::ThemeCount;++t){
            palette.SetTheme(t);palette.Box(0,0,1,1,0xff9dec31u);accents[t]=palette.Pixels()[0];
            assert((accents[t]>>24)==255);
            palette.Box(1,0,1,1,0xffb83c28u);assert(palette.Pixels()[1]==0xffb83c28u);
            assert(std::string(HomeCanvas::ThemeName(t)).size()>0);
            for(unsigned k=0;k<t;++k)assert(accents[k]!=accents[t]);
        }
        palette.SetTheme(999);palette.Box(0,0,1,1,0xff9dec31u);assert(palette.Pixels()[0]==0xff9dec31u);
        const unsigned char video[]={0,255,0};palette.SetTheme(4);palette.VideoRgb(video,1,1);
        assert(palette.Pixels()[360*1280+640]==0xff00ff00u);
    }
    {
        HomeCanvas player;const unsigned char rgb[]={220,160,80};player.VideoRgb(rgb,1,1);PlaybackHud hud;hud.Frame(player);hud.Reveal(0);
        const auto before=player.Pixels()[640*1280+640];
        assert(hud.Draw(player,1000,false,"Cloud360","Teste","B Sair",42));const auto shaded=player.Pixels()[640*1280+640];
        assert(shaded!=before);assert(hud.Draw(player,1000,false,"Cloud360","Teste","B Sair",42));assert(player.Pixels()[640*1280+640]==shaded);
        assert(hud.Draw(player,5000000,false,"Cloud360","Teste","B Sair"));assert(player.Pixels()[640*1280+640]==before);
        hud.Toggle(5000000);assert(hud.Visible(10000000,false));hud.Toggle(10000000);assert(!hud.Visible(10000000,false));
        PlaybackGuideOverlay overlay([](HomeCanvas& c,int row){c.Box(0,0,1280,720,0xff000000u+unsigned(row));});
        overlay.Toggle();overlay.Move(1);overlay.Draw(player);assert(player.Pixels()[0]==0xff000001u);
        overlay.Restore(player);assert(player.Pixels()[640*1280+640]==before);overlay.Draw(player);overlay.Toggle();overlay.Restore(player);assert(player.Pixels()[640*1280+640]==before&&!overlay.Active());
        unsigned p=0;assert(GameGrid::Parse("2",p)&&GameGrid::Enabled(p,0));
        assert(!GameGrid::Parse("3",p)&&p==2);
        assert(!GameGrid::Enabled(GameGrid::List,1));
        assert(!GameGrid::Enabled(GameGrid::Auto,0)&&GameGrid::Enabled(GameGrid::Auto,1));
        assert(GameGrid::Move(0,13,1)==1&&GameGrid::Move(5,13,1)==5);
        assert(GameGrid::Move(5,13,3)==11&&GameGrid::Move(11,13,3)==12);
        assert(GameGrid::Move(12,13,2)==6&&GameGrid::Move(12,13,1)==12);
        assert(GameGrid::Move(0,0,3)==0);
    }
    // Layout geometry: each destination is within the TV safe canvas and
    // reachable from every other destination using the directional model.
    {
        for(unsigned style=1;style<DashboardLayout::Count;++style){
            const auto g=DashboardLayout::Get(style);
            for(const auto& a:g.nav)assert(a.x>=0&&a.y>=0&&a.w>0&&a.h>0&&a.x+a.w<=1280&&a.y+a.h<=628);
            for(int start=0;start<DashboardLayout::Slots;++start){
                unsigned visited=1u<<start;
                for(int pass=0;pass<DashboardLayout::Slots;++pass)
                    for(int i=0;i<DashboardLayout::Slots;++i)if(visited&(1u<<i))
                        for(int d=0;d<4;++d)visited|=1u<<DashboardLayout::Move(g,i,d);
                assert(visited==(1u<<DashboardLayout::Slots)-1);
            }
        }
        unsigned mode=0;assert(DashboardLayout::Parse("9",mode)&&mode==9);
        assert(!DashboardLayout::Parse("10",mode)&&mode==9);
    }
    // Clock settings and bounded weather parser: no network dependency.
    {
        ClockWeather::Settings z;assert(ClockWeather::Settings::Parse("-180:1",z));assert(z.Encode()=="-180:1");
        assert(!ClockWeather::Settings::Parse("900:1",z)&&z.offset==-180);
        assert(!ClockWeather::Settings::Parse("-181:1",z));assert(!ClockWeather::Settings::Parse("0:999",z));
        assert(ClockWeather::Zone(-180)=="UTC-03:00");assert(ClockWeather::Time(1704067200,-180)=="21:00");
        assert(ClockWeather::Date(1704067200,-180)=="31/12/2023");
        ClockWeather::Reading wx;assert(ClockWeather::ParseReading(R"({"current":{"temperature_2m":24.2,"weather_code":2,"is_day":1,"time":1704067200}})",1,wx));
        assert(wx.valid&&wx.city==1&&wx.Fresh(1704069000)&&!wx.Fresh(1704075000));
        assert(ClockWeather::ParseReading(R"({"utc_offset_seconds":-10800,"current":{"temperature_2m":24.2,"weather_code":2,"is_day":1,"time":1704067200},"daily":{"time":[1704078000,1704164400],"temperature_2m_min":[18,19],"temperature_2m_max":[28,29],"weather_code":[2,61],"precipitation_probability_max":[null,80]}})",1,wx));
        assert(wx.dayCount==2&&wx.days[0].rain==-1&&wx.days[1].rain==80&&wx.cityOffsetSeconds==-10800);
        assert(ClockWeather::ParseReading(R"({"utc_offset_seconds":0,"current":{"temperature_2m":24.2,"weather_code":2,"is_day":1,"time":1704067200},"daily":{"time":[1704078000],"temperature_2m_min":[29],"temperature_2m_max":[18],"weather_code":[2],"precipitation_probability_max":[80]}})",1,wx)&&wx.dayCount==0);
        assert(!ClockWeather::ParseReading(R"({"current":{"temperature_2m":null,"weather_code":2,"is_day":1,"time":1704067200}})",1,wx));
        assert(!ClockWeather::ParseReading(R"({"current":{"temperature_2m":20,"weather_code":999,"is_day":1,"time":1704067200}})",1,wx));
    }
    {
        DashboardMotion motion;
        motion.Observe(100,1,false,true);assert(!motion.Sample(100,true).redraw);
        motion.Observe(110,2,true,true);const auto start=motion.Sample(110,true);
        assert(start.redraw&&start.focus==0&&start.scene==0);
        const auto mid=motion.Sample(200,true);assert(mid.focus>0&&mid.focus<100&&mid.scene>0&&mid.scene<100);
        assert(motion.Sample(260,true).focus==100);assert(motion.Sample(330,true).scene==100);
        assert(!motion.Sample(331,true).redraw);
        motion.Observe(332,2,false,true,1);
        auto carousel=motion.Sample(332,true);
        assert(carousel.redraw&&carousel.scene==100&&carousel.featured==0);
        motion.Observe(333,2,false,false,1);
        assert(motion.Sample(333,false).redraw&&!motion.Sample(334,false).redraw);
        HomeCanvas slide;
        slide.Box(0,0,1280,720,0xff112233u);
        slide.Box(0,100,100,10,0xffffffffu);
        for(unsigned progress:{0u,50u,100u}){
            slide.SetSceneAnimation(progress);slide.SceneAccent();
            assert(slide.Pixels()[100*1280+5]==0xffffffffu);
            assert(slide.Pixels()[112*1280+5]==0xff112233u);
        }
        slide.DimBackdrop();
        assert(slide.Pixels()[100*1280+99]==slide.Pixels()[100*1280+50]);
        assert(slide.Pixels()[100*1280+100]==slide.Pixels()[100*1280+150]);
        motion.Observe(340,3,true,true);assert(motion.Sample(340,false).focus==100);
        assert(!motion.Sample(341,false).redraw);
        motion.Observe(342,5,true,true);
        motion.Observe(345,6,true,true);
        assert(motion.Sample(345,true).scene==0);
        motion.Observe(350,4,true,true);assert(motion.Sample(349,true).scene==100);
    }
    // Appearance: invalid profile values leave the old preferences intact.
    {
        AppearanceSettings a;
        assert(a.Encode()=="0:1:0"&&a.ShowCover()&&a.ShowBackdrop());
        assert(AppearanceSettings::Parse("2:0:3",a)&&!a.ShowCover()&&!a.ShowBackdrop());
        assert(!AppearanceSettings::Parse("2:3:0",a)&&a.Encode()=="2:0:3");
        assert(a.glass==AppearanceSettings::BalancedGlass&&a.animations==1);
        assert(AppearanceSettings::Parse("2:0:3:0:0",a)&&a.Encode()=="2:0:3:0:0");
        assert(!AppearanceSettings::Parse("2:0:3:4:0",a)&&a.glass==AppearanceSettings::LightGlass);
        assert(!AppearanceSettings::Parse("2:0:3:1:2",a)&&a.animations==0);
        assert(a.Opacity(198)==83);
        assert(AppearanceSettings::Parse("2:0:3",a)&&a.glass==AppearanceSettings::BalancedGlass&&a.animations==1);
        HomeCanvas canvas;canvas.SetAppearance(a,"");canvas.Background();
        assert(canvas.Pixels()[0]==0xff031310u);
        assert(!canvas.WallpaperReady());
        a.background=AppearanceSettings::Solid;canvas.SetAppearance(a,"");canvas.Background();
        assert(canvas.Pixels()[0]==canvas.Pixels()[1280*720-1]);
        a.glass=AppearanceSettings::LightGlass;canvas.SetAppearance(a,"");canvas.Box(0,0,1280,720,0xffeeeeeeu);canvas.Surface(40,40,160,80,0xff172c28u);
        const unsigned light=canvas.Pixels()[80*1280+120];
        a.glass=AppearanceSettings::OpaqueGlass;canvas.SetAppearance(a,"");canvas.Box(0,0,1280,720,0xffeeeeeeu);canvas.Surface(40,40,160,80,0xff172c28u);
        assert(canvas.Pixels()[80*1280+120]==0xff172c28u&&light!=0xff172c28u&&canvas.Pixels()[0]==0xffeeeeeeu);
        // Group surfaces retain more of the underlying background than standard cards.
        a.glass=AppearanceSettings::BalancedGlass;canvas.SetAppearance(a,"");
        canvas.Box(0,0,1280,720,0xffe02010u);canvas.GroupGlass(40,40,160,80);const unsigned group=canvas.Pixels()[80*1280+120];
        canvas.Box(0,0,1280,720,0xffe02010u);canvas.SeriesTile(40,40,160,80,false);const unsigned card=canvas.Pixels()[80*1280+120];
        assert(((group>>16)&255)>((card>>16)&255));
        canvas.Box(0,0,1280,720,0xffe02010u);canvas.GlassBand(0,78);const unsigned band=canvas.Pixels()[30*1280+120];
        assert(((band>>16)&255)>((card>>16)&255));
        // Actual panel interiors must retain different background colors in transparent modes.
        for(unsigned theme=0;theme<HomeCanvas::ThemeCount;++theme){
            canvas.SetTheme(theme);a.glass=AppearanceSettings::BalancedGlass;canvas.SetAppearance(a,"");
            canvas.Box(0,0,1280,720,0xffa03010u);canvas.SeriesTile(40,40,160,80,false);const unsigned red=canvas.Pixels()[80*1280+120];
            canvas.Box(0,0,1280,720,0xff1030a0u);canvas.SeriesTile(40,40,160,80,false);const unsigned blue=canvas.Pixels()[80*1280+120];
            assert(red!=blue&&((red>>16)&255)>((blue>>16)&255));
            a.glass=AppearanceSettings::OpaqueGlass;canvas.SetAppearance(a,"");
            canvas.Box(0,0,1280,720,0xffa03010u);canvas.SeriesTile(40,40,160,80,false);const unsigned opaque=canvas.Pixels()[80*1280+120];
            canvas.Box(0,0,1280,720,0xff1030a0u);canvas.SeriesTile(40,40,160,80,false);assert(canvas.Pixels()[80*1280+120]==opaque);
        }
    }
    // Safe area: zero-copy default and explicit border/scale.
    {
        unsigned p=0;assert(DisplaySafeArea::Parse("10",p)&&p==10);
        assert(!DisplaySafeArea::Parse("11",p)&&p==10);
        assert(!DisplaySafeArea::Parse("-1",p));
        std::vector<unsigned> pixels(1280*720,0xff123456u),buffer;
        assert(DisplaySafeArea::Apply(pixels.data(),0,buffer)==pixels.data());
        assert(DisplaySafeArea::Apply(pixels.data(),10,buffer)==buffer.data());
        assert(buffer[0]==0xff000000u&&buffer[72*1280+128]==0xff123456u);
        assert(buffer[360*1280+640]==0xff123456u&&buffer.back()==0xff000000u);
    }
    {
        // Minimal big-endian XDBF with a title record; malformed counts rejected.
        std::vector<uint8_t> data(84,0);
        auto put=[&](size_t p,uint32_t n){for(unsigned i=0;i<4;++i)data[p+i]=uint8_t(n>>(24-i*8));};
        std::memcpy(data.data(),"XDBF",4);put(4,0x10000);put(8,1);put(12,1);
        data[25]=4;put(30,0x4d5307e6);put(38,42);
        put(42,0x4d5307e6);put(46,10);put(50,3);put(54,1000);put(58,200);
        GpdAchievements::Summary summary;
        assert(GpdAchievements::Dashboard(data,summary)&&summary.titles.size()==1&&summary.earnedScore==200&&summary.earned==3);
        put(50,11);assert(!GpdAchievements::Dashboard(data,summary)&&summary.titles.empty());
        put(50,3);put(38,43);assert(!GpdAchievements::Dashboard(data,summary));
        assert(std::string(UiLanguage::Translate(1,"Desligar console"))=="Shut down console");
        assert(std::string(UiLanguage::Translate(2,"Senha"))=="Contraseña");
        assert(std::string(UiLanguage::Translate(1,"Conquistas Xbox | GPD offline"))=="Xbox achievements | Offline GPD");
        assert(std::string(UiLanguage::Translate(2,"hdd:/Content"))=="hdd:/Content");
        assert(std::string(UiLanguage::Translate(0,"Senha"))=="Senha");
        LaunchStatistics stats;
        assert(stats.Attempt("game:/Games/Test/default.xex",1795570920));
        assert(!stats.Failed("other")&&stats.Failed("game:/Games/Test/default.xex"));
        assert(!stats.Failed("game:/Games/Test/default.xex"));
        assert(stats.Attempt("game:/Games/Test/default.xex",0));
        auto entry=stats.Get("game:/Games/Test/default.xex");
        assert(entry.attempts==2&&entry.failed==1&&entry.last==0);
        std::ostringstream out;stats.Write(out);
        LaunchStatistics restored;const auto line=out.str();
        assert(restored.LoadLine(line.substr(2,line.size()-3)));
        assert(restored.Get("game:/Games/Test/default.xex").attempts==2);
        assert(!restored.LoadLine("1\t2\t0\tbad"));
        assert(!restored.LoadLine("1000001\t0\t0\tbad"));
        assert(!restored.LoadLine("1\t0\t0\tbad\tpath"));
    }
    {
        IdleScreen idle;unsigned minutes=0;
        assert(IdleScreen::Parse("3",minutes)&&minutes==3&&!IdleScreen::Parse("2",minutes));
        assert(IdleScreen::Next(0)==1&&IdleScreen::Next(10)==0);
        assert(!idle.Update(1000,1,true,false));
        assert(!idle.Update(60999,1,true,false));
        assert(idle.Update(61000,1,true,false)&&idle.Active());
        assert(idle.Update(62000,1,true,false)&&idle.Step()==1);
        assert(idle.Update(62001,1,true,true)&&!idle.Active());
        assert(!idle.Update(120000,1,false,false));
        assert(!idle.Update(120001,1,true,false));
        assert(idle.Update(180000,1,true,false)&&idle.Active());
        assert(idle.Update(100,1,true,false)&&!idle.Active());
    }
    {unsigned char smc[16]={0x07,0x80,60,0,70,0,65,0,40};
     auto t=ThermalTelemetry::Decode(smc,sizeof smc);assert(t.state==ThermalTelemetry::Valid&&t.Celsius(0)=="60.5 C");
     assert(t.CompactCelsius(0)=="61 C"&&t.CompactCelsius(5)=="--");
     assert(ThermalTelemetry::HeaderDue(false,0,0)&&!ThermalTelemetry::HeaderDue(true,1000,10999)&&ThermalTelemetry::HeaderDue(true,1000,11000)&&ThermalTelemetry::HeaderDue(true,1000,999));
     smc[3]=0;smc[4]=0;assert(ThermalTelemetry::Decode(smc,sizeof smc).state==ThermalTelemetry::Partial);
     assert(ThermalTelemetry::Decode(smc,8).state==ThermalTelemetry::Invalid);
     smc[0]=0;assert(ThermalTelemetry::Decode(smc,sizeof smc).state==ThermalTelemetry::Invalid);}
    {unsigned char reply[16]={0x07,0,60,0,80,0,65,0,40,73};
      auto sample=ThermalTelemetry::Decode(reply,sizeof reply);
      assert(sample.fanTargetAvailable&&sample.FanTargetLabel()=="73%");
      assert(ThermalAdvisory::Evaluate(sample,0)==ThermalAdvisory::Disabled);
      assert(ThermalAdvisory::Evaluate(sample,80)==ThermalAdvisory::Reached);
      assert(ThermalAdvisory::Evaluate(sample,85)==ThermalAdvisory::Below);
      reply[3]=reply[4]=0;sample=ThermalTelemetry::Decode(reply,sizeof reply);
      assert(ThermalAdvisory::Evaluate(sample,85)==ThermalAdvisory::Incomplete);
      assert(ThermalAdvisory::Evaluate(sample,60)==ThermalAdvisory::Reached);
      reply[9]=101;assert(!ThermalTelemetry::Decode(reply,sizeof reply).fanTargetAvailable);
      reply[9]=0;assert(!ThermalTelemetry::Decode(reply,sizeof reply).fanTargetAvailable);
      reply[0]=0;reply[9]=73;sample=ThermalTelemetry::Decode(reply,sizeof reply);
      assert(!sample.fanTargetAvailable&&ThermalAdvisory::Evaluate(sample,80)==ThermalAdvisory::NoReading);
      assert(ThermalAdvisory::Next(0,1)==60&&ThermalAdvisory::Next(95,1)==0);
      assert(ThermalAdvisory::Next(0,-1)==95&&ThermalAdvisory::Next(60,-1)==0);
      assert(!ThermalAdvisory::Valid(82)&&ThermalAdvisory::Next(82,1)==0);}
    {ThermalHistory history;
      unsigned char smc[16]={0x07,0x80,60,0,70,0,65,0,40};
      history.Add(ThermalTelemetry::Decode(smc,sizeof smc));
      assert(history.attempts==1&&history.valid==1&&history.Min(0)=="60.5 C"&&history.Max(0)=="60.5 C");
      smc[1]=0;smc[2]=55;smc[3]=0;smc[4]=0;smc[6]=80;
      history.Add(ThermalTelemetry::Decode(smc,sizeof smc));
      assert(history.attempts==2&&history.partial==1&&history.Min(0)=="55.0 C"&&history.Max(0)=="60.5 C");
      assert(history.Min(1)=="70.0 C"&&history.Max(2)=="80.0 C");
      smc[0]=0;history.Add(ThermalTelemetry::Decode(smc,sizeof smc));
      assert(history.invalid==1&&history.attempts==3&&history.Min(0)=="55.0 C");
      ThermalTelemetry unsupported;unsupported.state=ThermalTelemetry::Unsupported;history.Add(unsupported);
      assert(history.attempts==3&&history.Min(4)=="--");
      history.attempts=UINT32_MAX;history.Add(ThermalTelemetry::Decode(smc,sizeof smc));
      assert(history.attempts==UINT32_MAX);
      history.Clear();assert(history.attempts==0&&history.Min(0)=="--"&&history.Max(2)=="--");
      smc[0]=0x07;history.Add(ThermalTelemetry::Decode(smc,sizeof smc));
      assert(history.Min(1)=="--"&&history.Min(0)=="55.0 C");}
    {ConsolePower::Confirmation power;
     assert(!ConsolePower::Supported());
     assert(power.Accept(false,false)==ConsolePower::Unavailable&&!power.armed);
     assert(power.Accept(true,true)==ConsolePower::Busy&&!power.armed);
     assert(power.Accept(true,false)==ConsolePower::Armed&&power.armed);
     power.Select(ConsolePower::Reboot);assert(!power.armed);
     assert(power.Accept(true,false)==ConsolePower::Armed);
     assert(power.Accept(true,true)==ConsolePower::Busy&&!power.armed);
     assert(power.Accept(true,false)==ConsolePower::Armed);
     power.Cancel();assert(!power.armed);
     assert(power.Accept(true,false)==ConsolePower::Armed);
     assert(power.Accept(true,false)==ConsolePower::Requested&&!power.armed);
     assert(ConsolePower::Routine(ConsolePower::Shutdown)==5&&ConsolePower::Routine(ConsolePower::Reboot)==6);
     assert(ConsolePower::Invoke(ConsolePower::Shutdown)==ConsolePower::Unavailable);}
    {
        const auto dir=root/"NetworkContext";fs::create_directories(dir);
        std::ofstream(dir/"aurorax-profile.txt")<<"J\t1\nM\t1\n";
        ConsoleHome net(dir.string()+"/",{});net.Load();
        for(int i=0;i<5;++i)net.Press(ConsoleHome::Right);
        net.Press(ConsoleHome::Accept);net.Press(ConsoleHome::Accept);
        net.Press(ConsoleHome::Right);net.Press(ConsoleHome::Accept);
        net.Press(ConsoleHome::Context);assert(net.ContextOpen());
        net.Press(ConsoleHome::Accept);assert(!net.ContextOpen());
        net.Press(ConsoleHome::Context);assert(net.ContextOpen());
        net.Press(ConsoleHome::Back);assert(!net.ContextOpen());
    }
    {const auto req=SmbProbe::Request();
     assert(req.size()==130&&req[3]==126&&req[4]==0xfe&&SmbProbe::U16(req.data()+68)==36);
     assert(SmbProbe::U16(req.data()+70)==5&&SmbProbe::U16(req.data()+112)==0x0311);
     assert(SmbProbe::U32(req.data()+96)==112&&SmbProbe::U16(req.data()+116)==1&&SmbProbe::U16(req.data()+128)==1);
     unsigned char response[132]={0xfe,'S','M','B',64};
     response[16]=1;response[64]=65;response[66]=3;response[68]=2;response[69]=3;
     SmbProbe::Put16(response+120,128);SmbProbe::Put16(response+122,4);
     SmbProbe::Result result;
     assert(SmbProbe::Parse(response,sizeof response,result)==SmbProbe::Negotiated&&result.dialect==0x0302&&result.signingRequired);
     assert(SmbProbe::Parse(response,131,result)==SmbProbe::Failed);
     response[68]=0x11;assert(SmbProbe::Parse(response,sizeof response,result)==SmbProbe::Failed);
     response[8]=0xbb;assert(SmbProbe::Parse(response,64,result)==SmbProbe::Rejected&&result.status==0xbb);
     response[24]=1;assert(SmbProbe::Parse(response,64,result)==SmbProbe::Failed);
     SmbProbe probe;assert(!probe.Start("192.168.1.1","8.8.8.8")&&!probe.Running());
     unsigned char modern[150]={0xfe,'S','M','B',64};
     modern[16]=1;modern[64]=65;modern[66]=3;modern[68]=0x11;modern[69]=3;modern[70]=1;
     modern[120]=128;modern[122]=4;modern[124]=136;
     modern[136]=1;modern[138]=6;modern[144]=1;modern[148]=1;
     assert(SmbProbe::Parse(modern,sizeof modern,result)==SmbProbe::Negotiated&&result.preauthSha512&&result.securityTokenBytes==4);
     assert(SmbProbe::Parse(modern,149,result)==SmbProbe::Failed);
     modern[148]=2;assert(SmbProbe::Parse(modern,sizeof modern,result)==SmbProbe::Failed);
     modern[148]=1;modern[70]=2;assert(SmbProbe::Parse(modern,sizeof modern,result)==SmbProbe::Failed);
     modern[70]=1;modern[124]=128;assert(SmbProbe::Parse(modern,sizeof modern,result)==SmbProbe::Failed);
     modern[124]=136;modern[146]=1;assert(SmbProbe::Parse(modern,sizeof modern,result)==SmbProbe::Failed);
     modern[146]=0;modern[70]=0;assert(SmbProbe::Parse(modern,sizeof modern,result)==SmbProbe::Failed);}
    // Kernel counters remain separate; invalid or unavailable snapshots fail closed.
    const auto mem=SystemTelemetry::FromPages(131072,2048,16384,32768,8192,1024,128,512);
    assert(mem.available&&mem.physical==512ULL*1024*1024&&mem.titleAvailable==128ULL*1024*1024);
    assert(mem.titleHeap==4ULL*1024*1024&&mem.titleStack==512ULL*1024);
    assert(!SystemTelemetry::FromPages(0,0,0,0,0,0,0,0).available);
    assert(!SystemTelemetry::FromPages(100,101,0,0,0,0,0,0).available);
    assert(!SystemTelemetry::Read().available);
    auto video=VideoTelemetry::FromMode(1920,1080,59.94f,0,1,1,1);
    assert(video.available&&video.width==1920&&video.Frequency()=="59.940 Hz"&&video.widescreen&&!video.interlaced);
    video.SetDisplay(1920,1080,1280,720);
    assert(video.displayAvailable&&video.bufferWidth==1280);
    video.SetDisplay(1920,1080,0,0);assert(!video.displayAvailable&&video.bufferWidth==0);
    assert(!VideoTelemetry::FromMode(0,720,60,0,1,1,1).available);
    assert(!VideoTelemetry::FromMode(1280,720,0,0,1,1,1).available);
    assert(!VideoTelemetry::FromMode(1280,720,60,2,1,1,1).available);
    assert(!VideoTelemetry::Read().available);
    // Read-only INI inventory; duplicate slots are ambiguous, not loaded state.
    const fs::path residentRoot=root/"ResidentFixture";
    fs::create_directories(residentRoot);
    const fs::path ini=residentRoot/"launch.ini";
    const std::string iniText="[Paths]\nplugin1=ignored.xex\n[Plugins]\nplugin1 = Hdd1:\\LiveEmulation.xex\nplugin2=\nplugin3=one.xex\nplugin3=two.xex\n[Settings]\nplugin5=ignored.xex\n";
    {std::ofstream out(ini);out<<iniText;}
    std::vector<ResidentPluginSlot> slots;
    assert(readResidentPlugins(ini.string(),slots));
    assert(slots.size()==5 && isLiveEmulationReference(slots[0].path));
    assert(slots[1].path.empty() && slots[2].duplicate && slots[4].path.empty());
    const auto secondIni=residentRoot/"other.ini",badIni=residentRoot/"bad.ini";
    {std::ofstream out(secondIni);out<<"[Plugins]\nplugin1=hdd:/liveemulation.xex\nplugin2=HDD1:\\LIVEEMULATION.XEX\n";}
    {std::ofstream out(badIni);out<<std::string(65537,'x');}
    const auto configs=residentInventory({ini.string(),secondIni.string(),badIni.string(),ini.string(),(residentRoot/"missing.ini").string()});
    assert(configs.size()==3&&configs[0].valid&&configs[1].valid&&!configs[2].valid);
    assert(configs[1].slots[0].repeated&&configs[1].slots[1].repeated);
    assert(!residentConflict(configs,0,0)&&residentConflict(configs,0,1)&&residentConflict(configs,0,2));
    assert(!residentConflict(configs,2,0));
    
    LegacyFixtureHome residentMenu(residentRoot.string()+"/",noRoots);residentMenu.Load();
    residentMenu.Press(ConsoleHome::Right);residentMenu.Press(ConsoleHome::Down);
    residentMenu.Press(ConsoleHome::Right);residentMenu.Press(ConsoleHome::Accept);
    for(int i=0;i<4;++i)residentMenu.Press(ConsoleHome::Right);
    residentMenu.Press(ConsoleHome::Accept);residentMenu.Draw(canvas,"21:00");
    residentMenu.Press(ConsoleHome::PageDown);residentMenu.Draw(canvas,"21:00");
    residentMenu.Press(ConsoleHome::Refresh);
    {std::ifstream in(ini);std::string contents((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());assert(contents==iniText);}
    // Receipts are snapshots bound to the selected catalog hash and size.
    fs::create_directories(storeRoot/"UserFiles"/"Store");
    StoreCatalog receiptCatalog(storeRoot.string()+"/");
    assert(receiptCatalog.Load());
    const StoreItem receiptItem=receiptCatalog.Items()[0];
    const fs::path receiptPath=storeRoot/"UserFiles"/"Store"/"demo.state";
    {std::ofstream out(receiptPath);out<<storeHash<<"\treceiving\t2\n";}
    assert(receiptCatalog.Progress(receiptItem).state==StoreProgress::Receiving);
    assert(receiptCatalog.Progress(receiptItem).received==2);
    {std::ofstream out(receiptPath);out<<storeHash<<"\tverified\t4\n";}
    assert(receiptCatalog.Progress(receiptItem).state==StoreProgress::Unknown);
    {std::ofstream out(storeRoot/"UserFiles"/"Store"/"demo.pkg");out<<"data";}
    assert(receiptCatalog.Progress(receiptItem).state==StoreProgress::Verified);
    {std::ofstream out(receiptPath);out<<std::string(64,'b')<<"\tverified\t4\n";}
    assert(receiptCatalog.Progress(receiptItem).state==StoreProgress::Unknown);
    assert(fs::exists(storeRoot/"infinity360-events.log"));
    {std::ifstream in(storeRoot/"infinity360-events.log");std::string log((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());assert(log.find("Pedido da loja salvo")!=std::string::npos);}
    fs::remove_all(root);
}
