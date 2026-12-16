#include "CloudTv.h"
#include "TvRemoteCatalog.h"
#include "InfinityIcons.h"
#include "ControllerButtons.h"
#include "GameScanner.h"
#include "SavedFile.h"
#include "MediaUrl.h"
#include "Modules/IPTV/SourcePolicy.h"
#ifdef __XSDK__
#include "XsdkPaths.h"
#endif
#include <algorithm>
#include <ctime>
#include <set>
#include <map>
#include <sstream>

namespace {
const char* const tabs[]={"Todos","TV ao vivo","Filmes","Séries","Animes","Desenhos","Favoritos","Fontes","Histórico"};
const unsigned Ink=0xffeff6eeu, Soft=0xffb1c8bbu, Lime=0xffa7ed48u, Panel=0xff153127u, Edge=0xff365344u;
const size_t PageSize=5;
const char letters[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
std::string searchText(const std::string& text) {
    std::string result;result.reserve(text.size());
    for(size_t i=0;i<text.size();++i) {
        unsigned char c=static_cast<unsigned char>(text[i]);
        if(c==0xc3 && i+1<text.size()) {
            const unsigned char mark=static_cast<unsigned char>(text[++i])&0x1f;
            if(mark<=5) c='a';else if(mark==7) c='c';else if(mark<=11 && mark>=8) c='e';
            else if(mark>=12 && mark<=15) c='i';else if(mark==17) c='n';
            else if(mark>=18 && mark<=22) c='o';else if(mark>=25 && mark<=28) c='u';
            else c='?';
        }
        result+=c>='A' && c<='Z' ? char(c-'A'+'a') : char(c);
    }
    return result;
}
std::string countText(size_t n) { std::ostringstream s;s<<n;return s.str(); }
std::string localTime(int64_t timestamp) {
    time_t t=static_cast<time_t>(timestamp);const struct tm* local=std::localtime(&t);
    char text[16];return local && std::strftime(text,sizeof text,"%H:%M",local) ? text : "--:--";
}
void tile(HomeCanvas& c,int x,int y,int w,int h,bool focused) {
    if(w<12||h<12)c.Surface(x,y,w,h,Panel,4);else c.SeriesTile(x,y,w,h,focused,focused?215:184);
}
void filesIn(const std::string& dir,const std::string& prefix,std::vector<std::string>& found,unsigned depth=0,unsigned* remaining=nullptr) {
    if(found.size()>=512||(remaining&&!*remaining))return;
    if(remaining)--*remaining;
    std::vector<FolderEntry> items;if(!ReadFolder(dir+prefix,items)) return;
    const char slash=dir.find('\\')!=std::string::npos?'\\':'/';
    for(const auto& item:items){
        if(found.size()>=512)break;
        if(item.name.empty()||item.name=="."||item.name==".."||item.name.find_first_of("/\\:")!=std::string::npos)continue;
        if(item.directory){
            if(depth&&remaining&&*remaining)filesIn(dir,prefix+item.name+slash,found,depth-1,remaining);
        }else if(tvEndsWith(item.name,".m3u")||tvEndsWith(item.name,".m3u8"))found.push_back(prefix+item.name);
    }
}
void moveRow(size_t& row,size_t size,MenuKey key) {
    if(!size) {row=0;return;}
    const size_t step=(key==MenuPageUp || key==MenuPageDown)?PageSize:1;
    if(key==MenuUp || key==MenuPageUp) row=row>=step?row-step:0;
    if(key==MenuDown || key==MenuPageDown) row=std::min(row+step,size-1);
}
std::string movieTarget(const std::string& playlist,const std::string& uri,const std::string& root) {
#ifdef INFINITY_XSDK_HTTPS
    if(!InfinityIptv::NetworkAllowed(uri,root))return "";
#else
    (void)root;
#endif
    MediaUrl url;
    if(url.Parse(uri)) {
#ifdef INFINITY_MENU_FFMPEG
        const auto target=url.target.substr(0,url.target.find('?'));
        if(uri.find('#')==std::string::npos&&(tvEndsWith(target,".ts")||tvEndsWith(target,".m3u8")||tvEndsWith(target,".mp4")))return uri;
#endif
        return url.NeedsConverter() ? "" : uri;
    }
#ifdef __XSDK__
    if(tvEndsWith(uri,".mpg")||tvEndsWith(uri,".mpeg")||tvEndsWith(uri,".ps")
#ifdef INFINITY_MENU_FFMPEG
       ||tvEndsWith(uri,".mp4")||tvEndsWith(uri,".ts")
#endif
    ){
        std::string path=uri;
        if(path.find(':')==std::string::npos){
            const auto slash=playlist.find_last_of("/\\");
            if(path.empty()||path[0]=='/'||path[0]=='\\'||slash==std::string::npos)return "";
            path=playlist.substr(0,slash+1)+path;
        }
        return XsdkPaths::Normalize(path);
    }
#endif
    return tvLocalMovie(playlist,uri);
}
std::string playbackHint(const std::string& uri,const std::string& root) {
#ifdef INFINITY_XSDK_HTTPS
    if(!InfinityIptv::NetworkAllowed(uri,root))return "Servidor não autorizado. Configure a fonte IPTV.";
#else
    (void)root;
#endif
    MediaUrl url;
    if(url.Parse(uri) && url.NeedsConverter()) return "Use a lista do conversor Cloud360 para este formato.";
    if(tvLower(uri.substr(0,12))=="brazucaplay:") return "Fonte externa sem integração autorizada. Use uma URL de mídia compatível.";
    return "Fonte incompatível com o player do console.";
}
std::string protocol(const TvItem& item,const std::string& source) {
    if(!tvLocalMovie(source,item.uri).empty()) return "Arquivo WMV no dispositivo";
    const CloudFormat f=cloud_format(item.uri.c_str());
    if(f!=CLOUD_UNKNOWN) return std::string("Fonte de rede  /  ")+cloud_format_label(f);
    const size_t colon=item.uri.find(':');
    if(colon==std::string::npos) return "Arquivo local";
    const std::string scheme=tvLower(item.uri.substr(0,colon));
    if(scheme=="brazucaplay") return "Referência do Nexus";
    if(scheme=="game" || scheme=="hdd1" || scheme=="usb0" || scheme=="usb1") return "Arquivo local";
    return "Referência de catálogo";
}
struct EpisodeOrder {
    const std::vector<TvItem>& items;
    explicit EpisodeOrder(const std::vector<TvItem>& data):items(data) {}
    bool operator()(size_t a,size_t b) const {
        TvEpisode left,right;tvEpisode(items[a].name,left);tvEpisode(items[b].name,right);
        return left.episode<right.episode;
    }
};
}
CloudTv::CloudTv(const std::string& dir):dir_(dir),row_(0),episodeRow_(0),season_(0),detail_(0),
    tab_(TvAll),view_(Browse),behindDetails_(Browse),behindEpisodes_(Browse),guideOffset_(0),letter_(0) {favorites_.count=0;}
void CloudTv::Discover() {
    sources_.clear();filesIn(dir_,"",sources_);
    const char slash=(dir_.find('\\')!=std::string::npos)?'\\':'/';
    unsigned remaining=128;
    for(const char* folder:{"Listas","Andromeda","IPTV","Nexus","Series360","Cinema"})
        filesIn(dir_,std::string(folder)+slash,sources_,3,&remaining);
    std::sort(sources_.begin(),sources_.end());
    sources_.erase(std::unique(sources_.begin(),sources_.end()),sources_.end());
}
bool CloudTv::Load(const std::string& source) {
    if(source.empty() || !catalog_.Load(dir_+source)) {
        notice_="Não foi possível abrir a lista. Confira o dispositivo e as fontes.";return false;
    }
    lastLive_=activeLive_=static_cast<size_t>(-1);groupFilter_.clear();groups_.clear();
    source_=source; const size_t dot=source.find_last_of('.');
    const std::string paired=source.substr(0,dot)+".xml";
    const TvGuide::Status state=guide_.Load(dir_+(fileExists(dir_+paired)?paired:"guide.xml"));
    notice_.clear();
    if(catalog_.Limited()) notice_="Catálogo parcial. O limite de itens ou de memória foi atingido.";
    else if(state==TvGuide::Invalid) notice_="A lista foi carregada. Confira a sintaxe do XMLTV.";
    else if(state==TvGuide::Limited) notice_="Guia parcial. Foram lidos os primeiros 65.536 programas.";
    else if(!Count()) notice_="A lista está vazia ou não contém entradas EXTINF.";
    else if(InfinityIptv::ExternalReferences(catalog_.Items())) notice_=countText(Count())+" itens; "+countText(InfinityIptv::ExternalReferences(catalog_.Items()))+" referências externas sem integração.";
    return true;
}
void CloudTv::Open() {
    row_=0;tab_=TvAll;view_=Browse;pending_.clear();notice_.clear();query_.clear();groupFilter_.clear();groups_.clear();guideOffset_=0;
    LoadHistory();
    favorites_.count=0;cloud_favorites_load(&favorites_,savedFile(dir_+"favorites.txt").c_str());
    Discover();
    std::string chosen;std::ifstream in(savedFile(dir_+"cloud360-source.txt").c_str());std::getline(in,chosen);
    if(!chosen.empty() && chosen[chosen.size()-1]=='\r') chosen.erase(chosen.size()-1);
    if(std::find(sources_.begin(),sources_.end(),chosen)==sources_.end()) {
        chosen="";
        for(size_t i=0;i<sources_.size();++i) if(tvLower(sources_[i])=="playlist.m3u") chosen=sources_[i];
        if(chosen.empty() && !sources_.empty()) chosen=sources_.front();
    }
    // Entering again must not expose an old catalogue from a disconnected device.
    if(!Load(chosen)) {
        catalog_=TvCatalog();guide_=TvGuide();source_.clear();
        if(sources_.empty()) notice_="Copie listas M3U/M3U8 autorizadas para Listas e pressione Y.";
    }
    Filter();
}
void CloudTv::LoadHistory(){
    if(historyDirty_){if(!SaveHistory())return;historyDirty_=false;}
    history_.clear();
    std::ifstream in(savedFile(dir_+"cloud360-history.txt").c_str());
    char line[32];
    for(unsigned lines=0;lines<64&&in.getline(line,sizeof line);++lines){
        std::istringstream row(line);uint64_t id=0;char extra;
        if(row>>id&&id&&!(row>>extra)&&std::find(history_.begin(),history_.end(),id)==history_.end())history_.push_back(id);
    }
}
void CloudTv::RecordPlayed(){
    if(view_!=Details||detail_>=Count())return;
    if(catalog_.Items()[detail_].category==TvLive&&activeLive_!=detail_){lastLive_=activeLive_;activeLive_=detail_;}
    const uint64_t id=catalog_.Items()[detail_].id;
    if(!id||(!history_.empty()&&history_.front()==id))return;
    history_.erase(std::remove(history_.begin(),history_.end(),id),history_.end());
    history_.insert(history_.begin(),id);if(history_.size()>64)history_.resize(64);
    historyDirty_=true;
}
bool CloudTv::SaveHistory()const{
    const std::string file=dir_+"cloud360-history.txt";
    std::ofstream out((file+".tmp").c_str());
    for(auto value:history_)out<<value<<"\n";
    out.close();return bool(out)&&replaceSavedFile(file);
}
std::string CloudTv::RemoteCatalog(unsigned offset,const std::string& query,int64_t now)const{
    const auto& items=catalog_.Items();
    return TvRemote::CatalogPage(items.size(),offset,[&](size_t i)->std::string{
        const auto& item=items[i];
        if(item.category!=TvLive||(!TvRemote::Matches(item.name,query)&&!TvRemote::Matches(item.group,query)))return "";
        const auto& schedule=guide_.For(item.channel,item.name);
        const auto* current=TvGuide::Current(schedule,now);
        const auto* next=TvGuide::Next(schedule,now);
        return "{\"id\":\""+std::to_string(item.id)+"\",\"name\":"+TvRemote::Quote(item.name,40)+",\"group\":"+TvRemote::Quote(item.group,40)+
            ",\"current\":"+TvRemote::Quote(current?current->title:"")+",\"next\":"+TvRemote::Quote(next?next->title:"")+
            ",\"favorite\":"+(cloud_favorite_has_id(&favorites_,item.id)?"true":"false")+"}";
    });
}
void CloudTv::OpenGroups(){
    groups_.clear();groupRow_=0;
    // Count groups from the current category, independent of text search.
    std::map<std::string,size_t> counts;
    std::set<uint64_t> marked;
    if(tab_==TvFavorites)marked.insert(favorites_.ids,favorites_.ids+favorites_.count);
    if(tab_==TvHistory)marked.insert(history_.begin(),history_.end());
    size_t total=0;
    for(const auto& item:catalog_.Items()){
        if((tab_==TvFavorites||tab_==TvHistory)?!marked.count(item.id):tab_!=TvAll&&item.category!=tab_)continue;
        ++total;
        if(item.group.empty())continue;
        auto it=counts.find(item.group);
        if(it!=counts.end())++it->second;
        else if(counts.size()<512)counts.emplace(item.group,1);
    }
    groups_.push_back({"",total});
    for(const auto& item:counts){if(item.first==groupFilter_)groupRow_=groups_.size();groups_.push_back({item.first,item.second});}
    view_=Groups;
}
void CloudTv::DrawGroups(HomeCanvas& c)const{
    c.TextFit(45,78,"Grupos do catalogo",38,Ink,1160);
    c.TextFit(46,130,"Combine um grupo com a busca e a categoria atuais.",20,Soft,1160);
    const size_t base=groupRow_/PageSize*PageSize;
    for(size_t i=base;i<groups_.size()&&i<base+PageSize;++i){
        const int y=177+int(i-base)*82;tile(c,46,y,1188,70,i==groupRow_);
        c.TextFit(64,y+16,groups_[i].name.empty()?"Todos os grupos":groups_[i].name,25,Ink,900);
        c.TextFit(1010,y+20,countText(groups_[i].count)+" itens",20,Lime,196);
    }
    c.TextFit(46,603,countText(groupRow_+1)+" / "+countText(groups_.size()),18,Soft,1180);
    c.Footer();InfinityButtons::Strip(c,46,675,"A Aplicar | B Cancelar | LB/RB Pagina | X Todos",18,Ink,1180);
}
void CloudTv::Filter() {
    rows_.clear();std::set<std::string> shows;
    const std::vector<TvItem>& items=catalog_.Items();
    const std::string needle=searchText(query_);
    if(tab_!=TvSources) {
        std::set<uint64_t> marked;
        if(tab_==TvFavorites) marked.insert(favorites_.ids,favorites_.ids+favorites_.count);
        if(tab_==TvHistory)marked.insert(history_.begin(),history_.end());
        for(size_t i=0;i<items.size();++i) {
            if((tab_==TvFavorites||tab_==TvHistory) ? marked.count(items[i].id)==0 : tab_!=TvAll && items[i].category!=tab_) continue;
            if(!groupFilter_.empty()&&items[i].group!=groupFilter_)continue;
            if(!needle.empty() && searchText(items[i].name).find(needle)==std::string::npos &&
               searchText(items[i].group).find(needle)==std::string::npos) continue;
            if(tab_==TvSeries || tab_==TvAnime || tab_==TvCartoon) {
                TvEpisode ep;
                if(tvEpisode(items[i].name,ep) && !shows.insert(tvLower(ep.show)).second) continue;
            }
            rows_.push_back(i);
        }
        if(tab_==TvHistory)std::stable_sort(rows_.begin(),rows_.end(),[&](size_t a,size_t b){return std::find(history_.begin(),history_.end(),items[a].id)<std::find(history_.begin(),history_.end(),items[b].id);});
    }
    const size_t count=tab_==TvSources?sources_.size():rows_.size();
    if(row_>=count) row_=count?count-1:0;
}
void CloudTv::OpenItem(size_t index) {
    detail_=index;const TvItem& item=catalog_.Items()[index];TvEpisode ep;
    if((item.category==TvSeries || item.category==TvAnime || item.category==TvCartoon) && tvEpisode(item.name,ep)) {
        show_=ep.show;const std::string showKey=tvLower(show_);std::set<unsigned> seasons;
        for(size_t i=0;i<Count();++i) {
            const TvItem& other=catalog_.Items()[i];
            if(other.category==item.category && tvEpisode(other.name,ep) && tvLower(ep.show)==showKey) seasons.insert(ep.season);
        }
        seasons_.assign(seasons.begin(),seasons.end());season_=0;episodeRow_=0;behindEpisodes_=view_;
        const bool specific=tab_==TvAll || tab_==TvFavorites || tab_==TvHistory || !query_.empty();
        if(specific && tvEpisode(item.name,ep))
            season_=std::find(seasons_.begin(),seasons_.end(),ep.season)-seasons_.begin();
        view_=Episodes;CollectEpisodes();
        if(specific) episodeRow_=std::find(episodes_.begin(),episodes_.end(),index)-episodes_.begin();
    } else {behindDetails_=view_;view_=Details;}
}
void CloudTv::CollectEpisodes() {
    episodes_.clear();const std::vector<TvItem>& items=catalog_.Items();
    const std::string key=tvLower(show_);const TvCategory cat=items[detail_].category;
    for(size_t i=0;i<items.size();++i) {
        TvEpisode ep;
        if(items[i].category==cat && tvEpisode(items[i].name,ep) && ep.season==seasons_[season_] && tvLower(ep.show)==key)
            episodes_.push_back(i);
    }
    std::stable_sort(episodes_.begin(),episodes_.end(),EpisodeOrder(items));
}
void CloudTv::Toggle(size_t index,bool refresh) {
    if(cloud_favorite_toggle_id(&favorites_,catalog_.Items()[index].id)<0) {notice_="Limite de favoritos atingido.";return;}
    const std::string file=dir_+"favorites.txt";
    if(cloud_favorites_save(&favorites_,(file+".tmp").c_str())!=0 || !replaceSavedFile(file))
        notice_="Favorito desta sessão. Falha ao gravar no dispositivo.";
    if(refresh&&tab_==TvFavorites) {view_=Browse;Filter();}
}
TvPlaybackInfo CloudTv::PlayingInfo(int64_t now)const{
    TvPlaybackInfo info;
    if(view_!=Details||detail_>=Count())return info;
    const auto& item=catalog_.Items()[detail_];
    if(item.category!=TvLive)return info;
    info.channel=item.name;info.group=item.group;
    info.favorite=cloud_favorite_has_id(&favorites_,item.id)!=0;
    const auto& schedule=guide_.For(item.channel,item.name);
    const auto* current=TvGuide::Current(schedule,now);
    const auto* next=TvGuide::Next(schedule,now);
    info.programme=current?current->title:"Sem programacao atual";
    if(current&&current->stop>current->start&&now>=current->start&&now<current->stop){
        const double fraction=double(now-current->start)/double(current->stop-current->start);
        info.progress=std::max(0,std::min(100,int(fraction*100.0)));
    }
    if(next)info.next=localTime(next->start)+" "+next->title;
    return info;
}
void CloudTv::TogglePlayingFavorite(){
    if(view_==Details&&detail_<Count()&&catalog_.Items()[detail_].category==TvLive)Toggle(detail_,false);
}
void CloudTv::FinishPlayback(){
    if(historyDirty_&&SaveHistory())historyDirty_=false;
    if(tab_!=TvFavorites&&tab_!=TvHistory)return;
    Filter();
    if(view_==Details){
        const auto it=std::find(rows_.begin(),rows_.end(),detail_);
        if(it!=rows_.end())row_=static_cast<size_t>(it-rows_.begin());
        else if(behindDetails_!=Episodes)view_=Browse;
    }
}
std::string CloudTv::TakeMovie() {std::string path;path.swap(pending_);return path;}
bool CloudTv::CanZap()const{
    return view_==Details&&detail_<Count()&&catalog_.Items()[detail_].category==TvLive&&
        std::find(rows_.begin(),rows_.end(),detail_)!=rows_.end()&&rows_.size()>1;
}
std::string CloudTv::Zap(int direction,const std::function<bool(const std::string&)>& supported){
    if(!CanZap()||direction<-1||direction>1)return "";
    const auto& items=catalog_.Items();
    auto target=[&](size_t index){
        if(index>=items.size()||index==detail_||items[index].category!=TvLive)return std::string{};
        const auto path=movieTarget(dir_+source_,items[index].uri,dir_);
        MediaUrl url;
        return url.Parse(path)&&(!supported||supported(path))?path:std::string{};
    };
    const auto pos=std::find(rows_.begin(),rows_.end(),detail_);
    const size_t start=static_cast<size_t>(pos-rows_.begin());
    size_t selected=start;std::string path;
    if(!direction){
        const auto it=std::find(rows_.begin(),rows_.end(),lastLive_);
        if(it==rows_.end())return "";
        selected=static_cast<size_t>(it-rows_.begin());path=target(rows_[selected]);
    }else{
        for(size_t i=1;i<rows_.size();++i){
            selected=(start+(direction>0?i:rows_.size()-i))%rows_.size();
            path=target(rows_[selected]);if(!path.empty())break;
        }
    }
    if(path.empty())return "";
    detail_=rows_[selected];row_=selected;return path;
}
std::vector<TvChannelChoice> CloudTv::ChannelChoices(const std::function<bool(const std::string&)>& supported)const{
    std::vector<TvChannelChoice> choices;
    if(!CanZap())return choices;
    const auto& items=catalog_.Items();
    const size_t current=static_cast<size_t>(std::find(rows_.begin(),rows_.end(),detail_)-rows_.begin());
    // Bounded window around the current channel. Never copy source URLs.
    const size_t begin=current>64?current-64:0,end=std::min(rows_.size(),current+65);
    for(size_t i=begin;i<end;++i){
        const auto& item=items[rows_[i]];
        MediaUrl url;if(item.category!=TvLive||!url.Parse(item.uri))continue;
        const auto target=url.target.substr(0,url.target.find('?'));
        if(!(tvEndsWith(target,".ts")||tvEndsWith(target,".m3u8")||tvEndsWith(target,".mp4")||!url.NeedsConverter()))continue;
        if(supported&&!supported(item.uri))continue;
        choices.push_back({i,item.name,item.group,rows_[i]==detail_});
    }
    return choices;
}
std::string CloudTv::ChooseChannel(size_t row,const std::function<bool(const std::string&)>& supported){
    if(!CanZap()||row>=rows_.size()||rows_[row]==detail_)return "";
    const auto& item=catalog_.Items()[rows_[row]];
    if(item.category!=TvLive)return "";
    const auto path=movieTarget(dir_+source_,item.uri,dir_);
    MediaUrl url;if(!url.Parse(path)||(supported&&!supported(path)))return "";
    detail_=rows_[row];row_=row;return path;
}
std::string CloudTv::ChooseRemoteChannel(const std::string& id,const std::function<bool(const std::string&)>& supported){
    if(view_!=Details||detail_>=Count()||catalog_.Items()[detail_].category!=TvLive||!supported)return "";
    const auto& items=catalog_.Items();size_t target=items.size();
    for(size_t i=0;i<items.size();++i)if(items[i].category==TvLive&&items[i].id&&std::to_string(items[i].id)==id){
        if(target!=items.size())return ""; // ambiguous ID, require a fresh selection
        target=i;
    }
    if(target==items.size()||target==detail_)return "";
    const auto path=movieTarget(dir_+source_,items[target].uri,dir_);
    MediaUrl url;if(!url.Parse(path)||!supported(path))return "";
    auto it=std::find(rows_.begin(),rows_.end(),target);
    if(it==rows_.end()){
        tab_=TvLive;query_.clear();groupFilter_.clear();view_=Browse;row_=0;Filter();
        it=std::find(rows_.begin(),rows_.end(),target);
        if(it==rows_.end())return "";
        behindDetails_=Browse;view_=Details;
    }
    detail_=target;row_=static_cast<size_t>(it-rows_.begin());return path;
}
std::vector<unsigned char> CloudTv::PlayingLogo()const{
    if(view_!=Details||detail_>=Count()||catalog_.Items()[detail_].category!=TvLive)return {};
    return LogoAt(detail_);
}
std::vector<unsigned char> CloudTv::LogoAt(size_t index)const{
    if(index>=Count())return {};
    const std::string slash=dir_.find('\\')!=std::string::npos?"\\":"/";
    const auto dot=source_.find_last_of('.');
    const auto file=countText(index)+".rgba";
    auto read=[&](const std::string& path){
        std::vector<unsigned char> rgba(128*72*4);
        std::ifstream in(path.c_str(),std::ios::binary);
        if(!in.read(reinterpret_cast<char*>(rgba.data()),rgba.size())||in.peek()!=std::char_traits<char>::eof())rgba.clear();
        return rgba;
    };
    auto rgba=read(dir_+source_.substr(0,dot)+".logos"+slash+file);
    if(rgba.empty()&&tvLower(source_)=="playlist.m3u")rgba=read(dir_+"logos"+slash+file);
    return rgba;
}
std::string CloudTv::RemoteLogo(const std::string& id)const{
    const auto& items=catalog_.Items();size_t found=items.size();
    for(size_t i=0;i<items.size();++i)if(items[i].category==TvLive&&items[i].id&&std::to_string(items[i].id)==id){
        if(found!=items.size())return "{\"available\":false}";found=i;
    }
    if(found==items.size())return "{\"available\":false}";
    const auto rgba=LogoAt(found);
    if(rgba.size()!=128u*72u*4u)return "{\"available\":false}";
    const char* hex="0123456789abcdef";
    std::string out="{\"available\":true,\"w\":32,\"h\":18,\"rgba\":\"";
    for(unsigned y=0;y<18;++y)for(unsigned x=0;x<32;++x){
        const size_t off=(y*4*128+x*4)*4;
        for(unsigned k=0;k<4;++k){const auto b=rgba[off+k];out+=hex[b>>4];out+=hex[b&15];}
    }
    return out+"\"}";
}
void CloudTv::DrawSettings(HomeCanvas& c)const{
    const auto audio=TvPreferences::LoadAudio(dir_);
    const auto cap=TvPreferences::Cap(dir_);
    const std::string names[]={"Volume inicial","Mudo inicial","Teto HLS","Entrada 1080p experimental"};
    const std::string values[]={countText(audio.volume)+"%",audio.muted?"Ativado":"Desativado",cap?countText(cap/1000)+" kbps":"Arquivo invalido - ajuste o teto",TvPreferences::FullHd(dir_)?"Ativada":"Desativada"};
    c.TextFit(45,78,"Configuracoes IPTV",38,Ink,1160);
    c.TextFit(45,135,"Alteracoes salvas por opcao. Full HD nao garante saida 1080p.",20,Soft,1160);
    for(size_t i=0;i<4;++i){const int y=180+int(i)*94;tile(c,46,y,1188,80,i==settingsRow_);
        c.TextFit(68,y+15,names[i],24,Ink,700);c.TextFit(800,y+19,values[i],21,Lime,410);}
    if(!notice_.empty())c.TextFit(48,580,notice_,18,Lime,1160);
    c.Footer();InfinityButtons::Strip(c,46,675,"Cima/Baixo Opcao | Esq/Dir Alterar | A Alternar | B Voltar",18,Ink,1180);
}
void CloudTv::SettingsKey(MenuKey key){
    if(key==MenuBack){view_=Browse;return;}
    if(key==MenuUp||key==MenuDown){moveRow(settingsRow_,4,key);return;}
    if(key!=MenuLeft&&key!=MenuRight&&key!=MenuAccept)return;
    const int delta=key==MenuLeft?-1:1;bool saved=false;
    auto audio=TvPreferences::LoadAudio(dir_);
    if(settingsRow_==0){audio.volume=std::max(0,std::min(100,audio.volume+delta*10));saved=TvPreferences::SaveAudio(dir_,audio);}
    else if(settingsRow_==1){audio.muted=!audio.muted;saved=TvPreferences::SaveAudio(dir_,audio);}
    else if(settingsRow_==2){
        const unsigned caps[]={100000,250000,500000,800000,1000000,1500000,2000000,3000000,4000000};
        unsigned cap=TvPreferences::Cap(dir_);if(!cap)cap=2000000;
        const auto end=caps+sizeof caps/sizeof caps[0];auto it=delta>0?std::upper_bound(caps,end,cap):std::lower_bound(caps,end,cap);
        if(delta<0&&it!=caps)--it;else if(it==end)--it;
        saved=TvPreferences::Write(dir_+"infinity360-iptv-bitrate.txt",std::to_string(*it));
    }else saved=TvPreferences::Write(dir_+"enable-iptv-1080p.txt",TvPreferences::FullHd(dir_)?"DISABLED":"ENABLE-IPTV-1080P");
    notice_=saved?"Configuracao salva.":"Falha ao salvar configuracao.";
}
bool CloudTv::Press(MenuKey key) {
    notice_.clear();
    if(view_==Settings){SettingsKey(key);return true;}
    if(key==MenuSettings&&CanSettings()){settingsRow_=0;view_=Settings;return true;}
    if(view_==ClearHistory){
        if(key==MenuAccept){const auto old=history_;history_.clear();if(!SaveHistory()){history_=old;notice_="Falha ao limpar historico no dispositivo.";}else {historyDirty_=false;notice_="Historico limpo.";}view_=Browse;row_=0;Filter();}
        else if(key==MenuBack)view_=Browse;
        return true;
    }
    if(view_==Groups){
        if(key==MenuBack){view_=Browse;return true;}
        moveRow(groupRow_,groups_.size(),key);
        if(key==MenuAccept||key==MenuFavorite){groupFilter_=key==MenuFavorite?std::string{}:groups_[groupRow_].name;row_=0;view_=Browse;Filter();}
        return true;
    }
    if(key==MenuGroups&&CanSearch()){OpenGroups();return true;}
    if(key==MenuClearHistory&&CanClearHistory()){view_=ClearHistory;return true;}
    if(view_==Search) {SearchKey(key);return true;}
    if(key==MenuSearch && view_==Browse && tab_!=TvSources) {
        edit_=query_;letter_=0;view_=Search;return true;
    }
    if(key==MenuBack) {
        if(view_==Browse) return false;
        if(view_==Details) view_=behindDetails_;
        else if(view_==Episodes) view_=behindEpisodes_;
        else view_=Browse;
        return true;
    }
    if(view_==Browse&&tab_==TvSources&&key==MenuFavorite){
        const bool open=InfinityIptv::OpenMode(dir_);
        const std::string file=dir_+"infinity360-iptv-network.txt";
        std::ofstream out((file+".tmp").c_str(),std::ios::binary);out<<(open?"RESTRICTED\n":"OPEN\n");out.close();
        if(!out||!replaceSavedFile(file))notice_="Falha ao salvar modo de rede IPTV.";
        else notice_=open?"IPTV: modo restrito.":"IPTV: modo livre. HTTP sem criptografia; use fontes confiáveis.";
        return true;
    }
    if(key==MenuRefresh) {
        const TvCategory last=tab_;const std::string query=query_,group=groupFilter_,source=source_;Open();tab_=last;query_=query;if(source==source_)groupFilter_=group;Filter();return true;
    }
    if(key==MenuGuide && (view_==Browse || view_==Guide)) {
        if(view_==Guide) view_=Browse;
        else {if(tab_!=TvLive){row_=0;groupFilter_.clear();}tab_=TvLive;view_=Guide;guideOffset_=0;Filter();}
        return true;
    }
    if(view_==Details) {
        if(key==MenuFavorite) Toggle(detail_);
        if(key==MenuAccept) {
            pending_=movieTarget(dir_+source_,catalog_.Items()[detail_].uri,dir_);
            if(pending_.empty()) notice_=playbackHint(catalog_.Items()[detail_].uri,dir_);
        }
        return true;
    }
    if(view_==Episodes) {
        if(key==MenuLeft || key==MenuRight) {
            season_=(season_+(key==MenuLeft?seasons_.size()-1:1))%seasons_.size();
            episodeRow_=0;CollectEpisodes();
        } else if(!episodes_.empty()) {
            moveRow(episodeRow_,episodes_.size(),key);
            if(key==MenuAccept) {detail_=episodes_[episodeRow_];behindDetails_=Episodes;view_=Details;}
            if(key==MenuFavorite) Toggle(episodes_[episodeRow_]);
        }
        return true;
    }
    if(key==MenuLeft || key==MenuRight) {
        if(view_==Guide) guideOffset_=std::max(-24,std::min(48,guideOffset_+(key==MenuLeft?-1:1)));
        else {tab_=static_cast<TvCategory>((tab_+(key==MenuLeft?TvTabCount-1:1))%TvTabCount);row_=0;groupFilter_.clear();Filter();}
        return true;
    }
    const size_t count=tab_==TvSources?sources_.size():rows_.size();
    if(!count) return true;
    moveRow(row_,count,key);
    if(tab_==TvSources) {
        if(key==MenuAccept && Load(sources_[row_])) {
            const std::string file=dir_+"cloud360-source.txt";
            std::ofstream out((file+".tmp").c_str());out<<source_<<"\n";out.close();
            if(!out || !replaceSavedFile(file)) notice_="Lista ativa nesta sessão. Falha ao salvar a escolha.";
            tab_=TvAll;row_=0;Filter();
        }
    } else if(key==MenuFavorite) Toggle(rows_[row_]);
    else if(key==MenuAccept) OpenItem(rows_[row_]);
    return true;
}

void CloudTv::DrawArt(HomeCanvas& c,size_t index,int x,int y,int w,int h) const {
    const std::string slash=dir_.find('\\')!=std::string::npos?"\\":"/";
    const size_t dot=source_.find_last_of('.');
    const std::string file=countText(index)+".rgba";
    const std::string pack=dir_+source_.substr(0,dot)+".logos"+slash+file;
    c.Surface(x,y,w,h,0xff0c2821u,6);
    const int aw=std::min(w,h*16/9),ah=aw*9/16,ax=x+(w-aw)/2,ay=y+(h-ah)/2;
    if(c.Logo(pack,ax,ay,aw,ah)) return;
    if(tvLower(source_)=="playlist.m3u" && c.Logo(dir_+"logos"+slash+file,ax,ay,aw,ah)) return;
    const TvItem& item=catalog_.Items()[index];
    if(item.category==TvLive) {
        InfinityIcons::Draw(c,3,x+(w-60)/2,y+(h-60)/2,60,Soft);
        return;
    }
    // A filmstrip marks entries whose playlist does not supply an offline cover.
    const int fw=std::min(w-30,2*h),fh=std::min(h-20,fw/2),fx=x+(w-fw)/2,fy=y+(h-fh)/2;
    c.Box(fx,fy,fw,fh,0xff31533du,7);
    for(int i=12;i<fw-10;i+=23) {
        c.Box(fx+i,fy+5,13,7,0xff0c2119u,2);c.Box(fx+i,fy+fh-12,13,7,0xff0c2119u,2);
    }
    c.Box(fx+12,fy+18,fw-24,fh-36,0xff193928u,4);
    c.Text(fx+28,fy+fh/2-20,c.Tr(tabs[item.category]),31,Lime,fw-52);
}
void CloudTv::DrawList(HomeCanvas& c,int64_t now) const {
    const bool picking=tab_==TvSources;
    c.Text(44,76,picking?c.Tr("Fontes de conteúdo"):tab_==TvAll?"Cloud360 IPTV":tab_==TvLive?c.Tr("TV ao vivo"):
           tab_==TvFavorites?"Favoritos":tab_==TvHistory?"Histórico":"Cinema",40,Ink,750);
    const size_t total=picking?sources_.size():rows_.size();
    if(!query_.empty() && !picking) c.Text(723,98,"Busca  "+query_,17,Lime,215);
    c.Text(944,98,countText(total)+(picking?" listas":" itens"),19,Soft,280);
    for(int i=0;i<TvTabCount;++i) {
        const int x=45+i*132;
        tile(c,x,146,125,42,i==tab_);
        c.TextFit(x+8,152,c.Tr(tabs[i]),18,i==tab_?Ink:Soft,109);
    }
    if(!total) {
        c.Text(58,250,picking?c.Tr("Nenhuma lista encontrada."):c.Tr("Nenhum item nesta seção."),26,Soft,1130);
        if(picking)c.Text(58,300,"Listas, IPTV, Nexus, Series360, Cinema e Andromeda.",19,Soft,1100);
        return;
    }
    const size_t first=row_/PageSize*PageSize;
    for(size_t i=first;i<total && i<first+PageSize;++i) {
        const int y=210+int(i-first)*78;tile(c,46,y,559,70,i==row_);
        std::string label,subtitle;
        if(picking) {label=sources_[i];subtitle=label==source_?"Lista ativa":"Lista local";}
        else {
            const TvItem& item=catalog_.Items()[rows_[i]];
            label=item.name;subtitle=item.group;
            TvEpisode ep;
            if((tab_==TvSeries || tab_==TvAnime || tab_==TvCartoon) && tvEpisode(label,ep)) label=ep.show;
            if(item.category==TvLive) {
                const TvProgramme* current=TvGuide::Current(guide_.For(item.channel,item.name),now);
                if(current) subtitle=current->title;
            }
            if(cloud_favorite_has_id(&favorites_,item.id)) subtitle="*  "+subtitle;
        }
        c.Text(62,y+4,label,23,Ink,520);c.Text(63,y+38,subtitle,16,Soft,510);
    }
    tile(c,624,210,610,385,false);
    if(picking) {
        c.Text(649,238,c.Tr("Lista selecionada"),29,Ink,554);
        c.Text(649,302,sources_[row_],23,Lime,552);
        c.Text(649,373,InfinityIptv::OpenMode(dir_)?"Rede: Livre (X alterna)":"Rede: Restrita (X alterna)",20,Soft,552);
        c.Text(649,429,"Guia XMLTV",21,Ink,550);
        c.TextFit(649,471,sources_[row_]==source_?(guide_.State()==TvGuide::Ready?"XMLTV carregado":guide_.State()==TvGuide::Limited?"XMLTV parcial":guide_.State()==TvGuide::Invalid?"XMLTV invalido":"XMLTV ausente"):"Selecione a lista para verificar o XMLTV.",19,Soft,552);
        if(sources_[row_]==source_)c.TextFit(649,515,countText(Count())+" itens na lista ativa",19,Lime,552);
    } else {
        const size_t index=rows_[row_];const TvItem& item=catalog_.Items()[index];
        DrawArt(c,index,636,221,585,202);
        c.Text(650,434,item.group,17,Lime,551);
        c.Text(650,463,item.name,28,Ink,550);
        if(item.category==TvLive) {
            const TvGuide::Schedule& list=guide_.For(item.channel,item.name);
            const TvProgramme* on=TvGuide::Current(list,now);
            const TvProgramme* next=TvGuide::Next(list,now);
            c.Text(650,516,on?"Agora   "+on->title:"Agora   Sem programação",18,Soft,551);
            c.Text(650,553,next?"A seguir   "+localTime(next->start)+"   "+next->title:"A seguir   Sem programação",17,Soft,548);
        } else c.Text(650,535,protocol(item,dir_+source_),19,Soft,550);
    }
    c.TextFit(48,602,countText(row_+1)+" / "+countText(total)+(groupFilter_.empty()?"":" | Grupo: "+groupFilter_),15,Soft,1150);
}
void CloudTv::DrawGuide(HomeCanvas& c,int64_t now) const {
    c.Text(45,78,c.IsDefinitive()?"Infinity Media | EPG":c.Tr("Guia de programação"),40,Ink,720);
    const int left=310,w=920;
    const int64_t first=now-now%1800+int64_t(guideOffset_)*1800,end=first+5400;
    c.Text(49,162,c.Tr("Canal"),21,Lime,245);
    for(int j=0;j<3;++j) c.Text(left+j*w/3,162,localTime(first+1800*j),20,Soft,250);
    if(rows_.empty()) {c.Text(50,260,"Nenhum canal de TV nesta lista.",25,Soft,1100);return;}
    const size_t base=row_/PageSize*PageSize;
    for(size_t i=base;i<rows_.size() && i<base+PageSize;++i) {
        const TvItem& item=catalog_.Items()[rows_[i]];const int y=213+int(i-base)*76;
        tile(c,45,y,253,67,i==row_);c.Text(57,y+14,item.name,20,Ink,227);
        c.Surface(left,y,w,67,Panel,4);
        const TvGuide::Schedule& list=guide_.For(item.channel,item.name);
        bool painted=false;
        for(size_t j=0;j<list.size() && list[j].start<end;++j) {
            const TvProgramme& prog=list[j];if(prog.stop<=first) continue;
            int x=int((std::max(first,prog.start)-first)*w/5400);
            int stop=int((std::min(end,prog.stop)-first)*w/5400);
            if(stop-x<3) continue;
            tile(c,left+x,y,stop-x-1,67,i==row_ && prog.start<=now && now<prog.stop);
            if(stop-x>35) c.Text(left+x+7,y+15,prog.title,18,Ink,stop-x-14);
            painted=true;
        }
        if(!painted)c.Text(left+15,y+17,c.Tr("Sem programação"),18,Soft,w-30);
    }
    if(now>=first && now<end)c.Box(left+int((now-first)*w/5400),202,2,int(std::min(PageSize,rows_.size()-base))*76,Lime);
    c.Text(47,601,"Esquerda e direita mudam o horário em 30 minutos.",16,Soft,1160);
}
void CloudTv::DrawDetails(HomeCanvas& c,int64_t now) const {
    const TvItem& item=catalog_.Items()[detail_];
    c.Text(45,80,item.category==TvLive?c.Tr("Detalhes do canal"):c.Tr("Detalhes de mídia"),38,Ink,1130);
    tile(c,45,171,1190,393,false);DrawArt(c,detail_,60,194,460,259);
    c.Text(550,195,item.group,19,Lime,655);c.Text(550,238,item.name,30,Ink,650);
    c.Text(550,303,protocol(item,dir_+source_),20,Soft,655);
    if(item.category==TvLive) {
        const TvGuide::Schedule& list=guide_.For(item.channel,item.name);
        const TvProgramme* on=TvGuide::Current(list,now);const TvProgramme* next=TvGuide::Next(list,now);
        c.Text(550,353,on?"Agora   "+on->title:"Agora   Sem programação",19,Ink,651);
        if(next)c.Text(550,398,"A seguir   "+localTime(next->start)+"   "+next->title,18,Soft,650);
    }
    if(!movieTarget(dir_+source_,item.uri,dir_).empty()) {
        c.Box(550,470,212,52,Lime,6);c.Text(570,480,c.Tr("Reproduzir"),21,0xff0c190fu,181);
    } else c.Text(550,467,playbackHint(item.uri,dir_),18,Soft,650);
}
void CloudTv::DrawEpisodes(HomeCanvas& c) const {
    c.Text(45,78,c.Tr("Temporadas e episódios"),39,Ink,1160);
    tile(c,45,171,416,417,false);DrawArt(c,detail_,60,190,386,217);
    c.Text(63,427,c.Tr("Série"),17,Lime,370);c.Text(63,461,show_,27,Ink,370);
    c.Text(487,169,"Temporada "+countText(seasons_[season_]),25,Lime,713);
    const size_t base=episodeRow_/PageSize*PageSize;
    for(size_t i=base;i<episodes_.size() && i<base+PageSize;++i) {
        const TvItem& item=catalog_.Items()[episodes_[i]];TvEpisode ep;tvEpisode(item.name,ep);
        int y=221+int(i-base)*71;tile(c,483,y,750,62,i==episodeRow_);
        c.Text(497,y+13,countText(ep.episode),20,Lime,47);c.Text(556,y+11,item.name,20,Ink,660);
    }
    c.Text(488,591,"Esquerda e direita mudam a temporada.",17,Soft,705);
}
void CloudTv::Draw(HomeCanvas& c,int64_t now,bool modern) const {
    if(view_==Search) {DrawSearch(c);return;}
    if(view_==Groups){DrawGroups(c);return;}
    if(view_==Settings){DrawSettings(c);return;}
    if(view_==ClearHistory){
        c.GroupGlass(160,224,960,230);c.TextFit(190,255,"Limpar historico IPTV?",32,Ink,900);
        c.TextFit(190,315,"Remove apenas os registros recentes. Favoritos e listas sao preservados.",20,Soft,900);
        InfinityButtons::Strip(c,190,391,"A Confirmar | B Cancelar",20,Ink,900);return;
    }
    if(view_==Guide) DrawGuide(c,now);
    else if(view_==Episodes) DrawEpisodes(c);
    else if(view_==Details) DrawDetails(c,now);
    else if(modern) DrawModernList(c,now);
    else DrawList(c,now);
    if(!notice_.empty()) {
        c.NoticeSurface(44,626,1191,35);c.Text(57,629,notice_,18,Lime,1160);
    }
    c.Footer();
    const bool playable=view_==Details && !movieTarget(dir_+source_,catalog_.Items()[detail_].uri,dir_).empty();
    if(view_!=Details||playable){InfinityButtons::Draw(c,InfinityButtons::A,44,675,24);c.TextFit(77,673,view_==Details?c.Tr("Reproduzir"):c.Tr("Selecionar"),18,Ink,150);}
    InfinityButtons::Draw(c,InfinityButtons::B,240,675,24);c.TextFit(273,673,c.Tr("Voltar"),18,Ink,104);
    if(tab_!=TvSources)InfinityButtons::Hint(c,InfinityButtons::X,390,675,22,c.Tr("Favorito"),120,Ink);
    else if(view_==Browse)InfinityButtons::Hint(c,InfinityButtons::X,390,675,22,InfinityIptv::OpenMode(dir_)?"Livre":"Restrito",145,Ink);
    InfinityButtons::Hint(c,InfinityButtons::Y,567,675,22,c.Tr("Atualizar"),125,Ink);
    if(view_!=Details && view_!=Episodes)InfinityButtons::Hint(c,InfinityButtons::Start,764,675,22,c.Tr("Guia"),105,Ink);
    if(view_!=Details){InfinityButtons::Draw(c,InfinityButtons::LB,908,675,22);InfinityButtons::Hint(c,InfinityButtons::RB,943,675,22,c.Tr("Página"),80,Ink);}
    if(view_==Browse)InfinityButtons::Hint(c,InfinityButtons::Back,1092,675,22,c.Tr("Opcoes"),120,Ink);
}
void CloudTv::SearchKey(MenuKey key) {
    if(key==MenuBack) {view_=Browse;return;}
    if(key==MenuRefresh || key==MenuGuide || (key==MenuAccept && letter_==39)) {
        query_=edit_;row_=0;view_=Browse;Filter();return;
    }
    if(key==MenuFavorite || (key==MenuAccept && letter_==37)) {
        if(!edit_.empty()) edit_.erase(edit_.size()-1);
        return;
    }
    if(key==MenuAccept) {
        if(letter_==38) edit_.clear();
        else if(edit_.size()<32) edit_+=letter_==36?' ':letters[letter_];
    }
    if(key==MenuLeft && letter_%6>0) --letter_;
    if(key==MenuRight && letter_%6<5 && letter_<39) ++letter_;
    if(key==MenuUp && letter_>=6) letter_-=6;
    if(key==MenuDown && letter_<36) letter_=std::min(letter_+6,39);
}
void CloudTv::DrawSearch(HomeCanvas& c) const {
    c.Text(46,77,c.Tr("Buscar no catálogo"),38,Ink,1160);
    tile(c,48,147,1168,55,false);
    c.Text(66,155,edit_.empty()?c.Tr("Digite o nome ou a categoria"):edit_,23,edit_.empty()?Soft:Ink,1120);
    const char* actions[]={"Espaço","Apagar","Limpar","Buscar"};
    for(int i=0;i<40;++i) {
        int x=48+(i%6)*196,y=220+(i/6)*56;tile(c,x,y,183,49,i==letter_);
        c.Text(x+15,y+8,i<36?std::string(1,letters[i]):c.Tr(actions[i-36]),20,i==letter_?Lime:Ink,155);
    }
    c.Footer();
    InfinityButtons::Hint(c,InfinityButtons::A,44,675,22,c.Tr("Selecionar"),165,Lime);InfinityButtons::Hint(c,InfinityButtons::B,260,675,22,c.Tr("Cancelar"),165,Ink);
    InfinityButtons::Hint(c,InfinityButtons::X,482,675,22,c.Tr("Apagar"),165,Ink);InfinityButtons::Hint(c,InfinityButtons::Y,706,675,22,c.Tr("Buscar"),165,Ink);
}

void CloudTv::DrawModernList(HomeCanvas& c,int64_t now) const {
    const bool picking=tab_==TvSources;
    const size_t total=picking?sources_.size():rows_.size();
    InfinityIcons::Draw(c,3,46,91,32,Ink);c.TextFit(91,76,c.IsDefinitive()?"Infinity Media | Cloud360":"Cloud360 IPTV",38,Ink,695);
    c.TextFit(830,94,countText(total)+" "+c.Tr(picking?"listas":"itens"),20,Lime,400);
    c.GroupGlass(45,141,264,447);
    const int icons[]={2,3,52,53,54,54,21,48,3};
    for(int i=0;i<TvTabCount;++i){
        const int y=151+i*48;tile(c,54,y,246,42,i==tab_);
        if(c.IsDefinitive()&&i==tab_)c.Box(58,y+7,3,28,Lime,1);
        InfinityIcons::Draw(c,icons[i],65,y+11,24,i==tab_?Lime:Ink);
        c.TextFit(101,y+12,c.Tr(tabs[i]),19,Ink,187);
    }
    c.TextFit(326,145,!groupFilter_.empty()&&!picking?"Grupo: "+groupFilter_+(query_.empty()?"":" | Busca: "+query_):!query_.empty()&&!picking?c.Tr("Busca")+std::string(": ")+query_:source_.empty()?c.Tr("Nenhuma lista encontrada."):source_,19,Soft,901);
    if(!total){
        tile(c,325,186,910,402,false);
        c.TextFit(345,240,c.Tr("Nenhum item nesta seção."),26,Ink,865);
        c.TextFit(345,288,"Fontes: escolha um arquivo M3U autorizado na pasta Listas.",20,Soft,865);
        c.TextFit(345,332,"Esq/Dir: categorias | Y Atualizar",18,Lime,865);return;
    }
    const size_t first=row_/PageSize*PageSize;
    for(size_t i=first;i<total&&i<first+PageSize;++i){
        const int y=186+int(i-first)*79;
        tile(c,325,y,423,71,i==row_);
        if(c.IsDefinitive()&&i==row_)c.Box(329,y+8,3,55,Lime,1);
        c.Surface(336,y+11,45,45,0xff102923u,5);
        std::string name,sub;
        if(picking){name=sources_[i];sub=name==source_?"Lista ativa":"Lista local";InfinityIcons::Draw(c,48,345,y+20,27,i==row_?Lime:Soft);}
        else{const auto& item=catalog_.Items()[rows_[i]];name=item.name;TvEpisode ep;
            if((tab_==TvSeries||tab_==TvAnime||tab_==TvCartoon)&&tvEpisode(name,ep))name=ep.show;
            sub=(cloud_favorite_has_id(&favorites_,item.id)?"* ":"")+item.group;
            c.TextFit(342,y+24,countText(i+1),18,i==row_?Lime:Soft,34);}
        c.TextFit(392,y+9,name,22,Ink,341);c.TextFit(392,y+40,sub,16,Soft,341);
    }
    tile(c,760,186,475,387,false);
    if(picking){
        c.TextFit(778,206,c.Tr("Lista selecionada"),27,Ink,438);
        c.TextFit(778,257,sources_[row_],20,Lime,438);
        c.TextFit(778,316,InfinityIptv::OpenMode(dir_)?"Rede: Livre (X alterna)":"Rede: Restrita (X alterna)",18,Soft,438);
        c.TextFit(778,363,"Guia XMLTV",21,Ink,438);
        c.TextFit(778,401,sources_[row_]==source_?(guide_.State()==TvGuide::Ready?"XMLTV carregado":guide_.State()==TvGuide::Limited?"XMLTV parcial":guide_.State()==TvGuide::Invalid?"XMLTV invalido":"XMLTV ausente"):"Selecione a lista para verificar o XMLTV.",17,Soft,438);
        if(sources_[row_]==source_)c.TextFit(778,445,countText(Count())+" itens na lista ativa",19,Lime,438);
    }else{
        const size_t index=rows_[row_];const auto& item=catalog_.Items()[index];
        DrawArt(c,index,772,198,451,179);
        c.TextFit(778,392,item.group,17,Lime,438);c.TextFit(778,419,item.name,26,Ink,438);
        if(item.category==TvLive){const auto& schedule=guide_.For(item.channel,item.name);
            const auto* on=TvGuide::Current(schedule,now);const auto* next=TvGuide::Next(schedule,now);
            c.TextFit(778,464,on?"Agora: "+on->title:"Agora: sem programação",18,Soft,438);
            c.TextFit(778,492,next?"A seguir: "+localTime(next->start)+" "+next->title:"A seguir: sem programação",16,Soft,438);
        }else c.TextFit(778,474,protocol(item,dir_+source_),18,Soft,438);
        InfinityButtons::Hint(c,InfinityButtons::A,778,529,23,c.Tr("Detalhes"),235,Lime);
    }
    c.TextFit(45,599,"Esq/Dir: categorias",17,Soft,260);
    c.TextFit(326,599,countText(row_+1)+" / "+countText(total),17,Lime,415);
    c.TextFit(760,599,"L3: Guia rapido",17,Soft,475);
}
