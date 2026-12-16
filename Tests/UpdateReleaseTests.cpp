#include "DashboardRelease.h"
#include <cstdlib>
using namespace DashboardRelease;
static void check(bool ok){if(!ok)std::abort();}
static std::string hash(const std::string& data){StoreSha256 sha;sha.Update(reinterpret_cast<const unsigned char*>(data.data()),data.size());return sha.Finish();}
static StoreItem sample(const std::string& version,const std::string& suffix="0123456789ab"){
    StoreItem item;check(DashboardUpdate::Parse("infinity-"+suffix+"\t"+version+"\t4096\t"+std::string(64,'a')+"\n",item));
    item.url=DashboardReleaseSource::Asset(item);return item;
}
static std::string manifest(const StoreItem& item){return item.id+"\t"+item.version+"\t"+std::to_string(item.bytes)+"\t"+item.sha256+"\n";}
static std::string asset(const StoreItem& item,bool m){
    const auto data=manifest(item);
    return "{\"name\":\""+(m?"infinity360-update.tsv":"Infinity360-Update-XSDK-"+item.version+".pkg")+
        "\",\"state\":\"uploaded\",\"size\":"+std::to_string(m?data.size():item.bytes)+
        ",\"digest\":\"sha256:"+(m?hash(data):item.sha256)+"\",\"browser_download_url\":\""+
        DashboardReleaseSource::Asset(item,m)+"\"}";
}
static std::string release(const StoreItem& item,bool draft=false){
    return "{\"tag_name\":\""+DashboardReleaseSource::Tag(item)+"\",\"draft\":"+(draft?"true":"false")+
        ",\"prerelease\":true,\"assets\":["+asset(item,false)+","+asset(item,true)+"]}";
}
int main(){
    const auto a=sample("0.3.99"),b=sample("0.3.100"),c=sample("0.4.0");
    Offer offer;
    check(Select("["+release(a)+","+release(c,true)+","+release(b)+"]","0.3.98",offer));
    check(DashboardUpdate::SameRelease(offer.item,b)&&VerifyManifest(offer,manifest(b)));
    check(!VerifyManifest(offer,manifest(a)));
    auto modified=manifest(b);modified.back()='x';check(!VerifyManifest(offer,modified));
    check(!Select("["+release(b)+"]","0.3.100",offer));
    check(!Select("["+release(a)+","+release(sample("0.3.99","111111111111"))+"]","0.3.98",offer));
    check(!Select("["+release(a)+"] trailing","0.3.98",offer));
    auto bad=release(a);bad.replace(bad.find("sha256:"),7,"sha512:");
    check(!Select("["+bad+"]","0.3.98",offer));
    bad=release(a);bad.replace(bad.find("https://github.com"),18,"https://evil.test/");
    check(!Select("["+bad+"]","0.3.98",offer));
    check(!Select("[{\"tag_name\":\""+DashboardReleaseSource::Tag(a)+"\",\"draft\":false,\"assets\":["+asset(a,false)+"]}]","0.3.98",offer));
    check(!Select("[{\"tag_name\":\""+DashboardReleaseSource::Tag(a)+"\",\"draft\":false,\"assets\":["+asset(a,false)+","+asset(a,true)+","+asset(a,true)+"]}]","0.3.98",offer));
    check(DashboardReleaseSource::PackageOrigin(a));
    auto invalid=a;invalid.url+="?extra";check(!DashboardReleaseSource::PackageOrigin(invalid));
    check(DashboardReleaseSource::Redirect("https://release-assets.githubusercontent.com/github-production-release-asset-2e65be/123?token=abc"));
    check(DashboardReleaseSource::Redirect("https://objects.githubusercontent.com/abc"));
    check(!DashboardReleaseSource::Redirect("https://objects.githubusercontent.com:8443/abc"));
    check(!DashboardReleaseSource::Redirect("https://objects.githubusercontent.com.evil.test/abc"));
    check(!DashboardReleaseSource::Redirect("https://objects.githubusercontent.com/abc#fragment"));
    check(!DashboardReleaseSource::Redirect("http://objects.githubusercontent.com/abc"));
    check(!DashboardReleaseSource::Redirect("https://objects.githubusercontent.com/\\evil"));
}
