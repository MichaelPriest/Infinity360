#pragma once
#include "StoreCatalog.h"
#include "BootRecovery.h"
#include "UpdateCoordinator.h"
#include "UpdateInstallPath.h"
#include "FileWorkspace.h"
#include "StoreStorage.h"
#include "SavedFile.h"
#include <fstream>
#include <sstream>
namespace DashboardUpdate {
inline bool ValidId(const std::string& id){
    return infinity::validDashboardPackageId(id);
}
inline bool Parse(const std::string& data,StoreItem& out){
    out={};if(data.empty()||data.size()>256||data.find('\0')!=std::string::npos)return false;
    std::istringstream in(data);std::string line,extra;
    if(!std::getline(in,line)||std::getline(in,extra))return false;
    if(!line.empty()&&line.back()=='\r')line.pop_back();
    if(line.empty()||line.back()=='\t')return false;
    std::istringstream fields(line);std::string id,version,bytes,digest;
    if(!std::getline(fields,id,'\t')||!std::getline(fields,version,'\t')||!std::getline(fields,bytes,'\t')||!std::getline(fields,digest,'\t')||std::getline(fields,extra,'\t'))return false;
    if(!ValidId(id)||version.size()>16||!infinity::BootRecovery::validVersion(version)||
       bytes.empty()||bytes.size()>9||bytes.find_first_not_of("0123456789")!=std::string::npos||
       digest.size()!=64||digest.find_first_not_of("0123456789abcdef")!=std::string::npos)return false;
    unsigned long long size=0;for(char c:bytes)size=size*10+c-'0';
    if(size<4096||size>64ULL*1024*1024)return false;
    out.id=id;out.name="INFINITY 360 "+version;out.version=version;out.category="dashboard";out.sha256=digest;
    out.bytes=size;out.rights="Manually approved INFINITY 360 release";return true;
}
inline bool ReadPath(const std::string& path,StoreItem& out){
    out={};
    std::ifstream input(path.c_str(),std::ios::binary|std::ios::ate);
    if(!input||input.tellg()<1||input.tellg()>256)return false;
    std::string data(static_cast<size_t>(input.tellg()),'\0');input.seekg(0);
    return bool(input.read(&data[0],data.size()))&&Parse(data,out);
}
inline bool Read(const std::string& root,StoreItem& out){
    out={};FileWorkspace ws(root);
    const auto path=FileWorkspace::Join(root,"infinity360-update.tsv");
    return ws.CanReadFile(path)&&ReadPath(path,out);
}
inline std::string OnlinePath(const std::string& root,const std::string& storage){
    const auto personal=StoreStorage::Personal(root,storage);
    return personal.empty()?"":FileWorkspace::Join(FileWorkspace::Join(personal,"Store"),"infinity360-online-update.tsv");
}
inline bool ReadOnline(const std::string& root,const std::string& storage,StoreItem& out){
    out={};FileWorkspace ws(root);const auto base=OnlinePath(root,storage);
    if(base.empty())return false;
    const auto path=savedFile(base);
    return ws.CanReadPersonalFile(path)&&ReadPath(path,out);
}
inline bool Enabled(const std::string& root){
    std::ifstream flag(FileWorkspace::Join(root,"enable-dashboard-update.txt").c_str());
    std::string line;return bool(std::getline(flag,line))&&line=="ENABLE-DASHBOARD-UPDATE";
}
// Storage is an explicit local choice; the manifest never names a raw path.
inline bool SameRelease(const StoreItem& a,const StoreItem& b){
    return a.category=="dashboard"&&b.category=="dashboard"&&a.id==b.id&&
        a.version==b.version&&a.bytes==b.bytes&&a.sha256==b.sha256;
}
inline bool MatchesApproval(const std::string& root,const StoreItem& item){
    StoreItem current;
    return Enabled(root)&&((Read(root,current)&&SameRelease(current,item))||
        (ReadOnline(root,item.storage,current)&&SameRelease(current,item)));
}
inline bool Approved(const std::string& root,const StoreItem& item,const std::string& runningVersion){
    return MatchesApproval(root,item)&&infinity::newerVersion(item.version,runningVersion);
}
// Resolve only two fixed names in the explicitly chosen personal Store
// directory. Keep existing ID-based files compatible; never accept a raw path.
inline std::string PackagePath(const FileWorkspace& ws,const std::string& root,const StoreItem& item){
    if(item.category!="dashboard"||!ValidId(item.id)||!infinity::BootRecovery::validVersion(item.version)||
       item.version.size()>16||!StoreStorage::Valid(item.storage))return "";
    const auto personal=StoreStorage::Personal(root,item.storage);
    if(personal.empty())return "";
    const auto store=FileWorkspace::Join(personal,"Store");
    const auto byId=FileWorkspace::Join(store,item.id+".pkg");
    if(ws.CanReadPersonalFile(byId))return byId;
    const auto release=FileWorkspace::Join(store,"Infinity360-Update-XSDK-"+item.version+".pkg");
    return ws.CanReadPersonalFile(release)?release:std::string();
}
// Local two-press confirmation. A changed candidate state invalidates rather
// than repurposes consent (install must not become launch on the second A).
enum class Action { None, Download, Install, Launch };
class Consent {
    Action confirm_=Action::None;
public:
    void Cancel(){confirm_=Action::None;}
    Action Confirming()const{return confirm_;}
    Action Press(Action choice){
        if(choice==Action::None){Cancel();return Action::None;}
        if(confirm_==Action::None){confirm_=choice;return Action::None;}
        const Action accepted=confirm_==choice?choice:Action::None;
        Cancel();return accepted;
    }
};
}
