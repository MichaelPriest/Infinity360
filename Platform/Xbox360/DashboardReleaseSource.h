#pragma once
#include "DashboardUpdate.h"
namespace DashboardReleaseSource {
inline const char* Api(){return "https://api.github.com/repos/MichaelPriest/Infinity360/releases?per_page=10";}
inline std::string Tag(const StoreItem& item){
    if(item.category!="dashboard"||!DashboardUpdate::ValidId(item.id)||item.version.size()>16||
       !infinity::BootRecovery::validVersion(item.version))return "";
    return "unified-v"+item.version+"-"+item.id.substr(9);
}
inline std::string Asset(const StoreItem& item,bool manifest=false){
    const auto tag=Tag(item);if(tag.empty())return "";
    return "https://github.com/MichaelPriest/Infinity360/releases/download/"+tag+"/"+
        (manifest?"infinity360-update.tsv":"Infinity360-Update-XSDK-"+item.version+".pkg");
}
inline bool PackageOrigin(const StoreItem& item){
    return !item.url.empty()&&item.url==Asset(item)&&item.bytes>=4096&&item.bytes<=64ULL*1024*1024;
}
inline bool Redirect(const std::string& next){
    if(next.size()>4096||next.find_first_of("#\\")!=std::string::npos)return false;
    for(unsigned char c:next)if(c<=32||c>=127)return false;
    return next.compare(0,sizeof("https://release-assets.githubusercontent.com/")-1,"https://release-assets.githubusercontent.com/")==0||
           next.compare(0,sizeof("https://objects.githubusercontent.com/")-1,"https://objects.githubusercontent.com/")==0;
}
}
