#pragma once
#include "DashboardReleaseSource.h"
#include "StoreSha256.h"
#include <map>
#include <vector>
#define JSMN_STATIC
#define JSMN_STRICT
#include "third_party/jsmn/jsmn.h"

namespace DashboardRelease {
struct Offer { StoreItem item; unsigned long long manifestBytes=0; std::string manifestHash; };
inline bool Digest(const std::string& value){return value.size()==64&&value.find_first_not_of("0123456789abcdef")==std::string::npos;}
inline std::string Raw(const std::string& json,const jsmntok_t& t){return json.substr(t.start,t.end-t.start);}
inline int End(const std::vector<jsmntok_t>& tokens,int i,int n){
    const auto end=tokens[i].end;while(++i<n&&tokens[i].start<end){}return i;
}
inline bool Fields(const std::string& json,const std::vector<jsmntok_t>& tokens,int i,int n,std::map<std::string,int>& fields){
    if(tokens[i].type!=JSMN_OBJECT)return false;
    const int end=End(tokens,i,n);
    for(++i;i<end;){
        if(tokens[i].type!=JSMN_STRING||i+1>=end)return false;
        const auto key=Raw(json,tokens[i++]);
        if(!fields.emplace(key,i).second)return false;
        i=End(tokens,i,end);
    }
    return i==end;
}
inline std::string Value(const std::string& data,const std::vector<jsmntok_t>& t,const std::map<std::string,int>& f,const char* key,jsmntype_t type){
    const auto it=f.find(key);return it!=f.end()&&t[it->second].type==type?Raw(data,t[it->second]):"";
}
inline bool Number(const std::string& value,unsigned long long& size){
    size=0;if(value.empty()||value.size()>9||value.find_first_not_of("0123456789")!=std::string::npos)return false;
    for(char c:value)size=size*10+c-'0';
    return size>0;
}
// Only accept official published unified releases with both assets and API digests.
inline bool Select(const std::string& json,const std::string& running,Offer& offer){
    offer={};if(json.empty()||json.size()>512*1024||json.find('\0')!=std::string::npos)return false;
    std::vector<jsmntok_t> t(32768);jsmn_parser p;jsmn_init(&p);
    const int n=jsmn_parse(&p,json.data(),json.size(),t.data(),t.size());
    if(n<1||t[0].type!=JSMN_ARRAY||t[0].size>10||End(t,0,n)!=n||
       json.find_first_not_of(" \t\r\n",t[0].end)!=std::string::npos)return false;
    bool ambiguous=false;
    for(int i=1;i<n;i=End(t,i,n)){
        std::map<std::string,int> f;
        if(!Fields(json,t,i,n,f))return false;
        const auto tag=Value(json,t,f,"tag_name",JSMN_STRING);
        if(tag.compare(0,9,"unified-v")!=0||tag.size()<25||tag[tag.size()-13]!='-'||
           Value(json,t,f,"draft",JSMN_PRIMITIVE)!="false")continue;
        Offer candidate;auto& item=candidate.item;
        item.category="dashboard";item.version=tag.substr(9,tag.size()-22);
        item.id="infinity-"+tag.substr(tag.size()-12);
        if(DashboardReleaseSource::Tag(item)!=tag||!infinity::newerVersion(item.version,running))continue;
        const auto a=f.find("assets");if(a==f.end()||t[a->second].type!=JSMN_ARRAY||t[a->second].size>64)continue;
        unsigned pkg=0,manifest=0;bool invalid=false;
        for(int j=a->second+1,end=End(t,a->second,n);j<end;j=End(t,j,end)){
            std::map<std::string,int> fields;if(!Fields(json,t,j,end,fields))return false;
            const auto name=Value(json,t,fields,"name",JSMN_STRING);
            const bool m=name=="infinity360-update.tsv";
            if(!m&&name!="Infinity360-Update-XSDK-"+item.version+".pkg")continue;
            if(m)++manifest;else ++pkg;
            const auto url=Value(json,t,fields,"browser_download_url",JSMN_STRING);
            auto digest=Value(json,t,fields,"digest",JSMN_STRING);
            unsigned long long bytes=0;
            if(url!=DashboardReleaseSource::Asset(item,m)||Value(json,t,fields,"state",JSMN_STRING)!="uploaded"||
               !Number(Value(json,t,fields,"size",JSMN_PRIMITIVE),bytes)||digest.compare(0,7,"sha256:")!=0||
               !Digest(digest.substr(7))){invalid=true;break;}
            if(m){candidate.manifestBytes=bytes;candidate.manifestHash=digest.substr(7);}
            else{item.bytes=bytes;item.sha256=digest.substr(7);item.url=url;}
        }
        if(invalid||pkg!=1||manifest!=1||candidate.manifestBytes>256||!DashboardReleaseSource::PackageOrigin(item))continue;
        item.name="INFINITY 360 "+item.version;item.rights="Official Infinity360 GitHub release";
        if(offer.item.id.empty()||infinity::newerVersion(item.version,offer.item.version)){offer=candidate;ambiguous=false;}
        else if(!infinity::newerVersion(offer.item.version,item.version)&&(!DashboardUpdate::SameRelease(item,offer.item)||
                candidate.manifestBytes!=offer.manifestBytes||candidate.manifestHash!=offer.manifestHash))ambiguous=true;
    }
    if(ambiguous||offer.item.id.empty()){offer={};return false;}return true;
}
inline bool VerifyManifest(const Offer& offer,const std::string& data){
    if(data.size()!=offer.manifestBytes||!DashboardReleaseSource::PackageOrigin(offer.item))return false;
    StoreSha256 hash;hash.Update(reinterpret_cast<const unsigned char*>(data.data()),data.size());
    StoreItem parsed;return hash.Finish()==offer.manifestHash&&DashboardUpdate::Parse(data,parsed)&&DashboardUpdate::SameRelease(parsed,offer.item);
}
}
