#pragma once
#include "DashboardReleaseSource.h"
#if !defined(_WIN32) && !defined(_XBOX)
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#endif
namespace DashboardOnlineApproval {
// Called only after hashing the original, selected package. The index is not
// an authenticity proof: installers independently rehash the package again.
inline bool Save(const FileWorkspace& ws,const std::string& root,const StoreItem& item){
#if !defined(_WIN32) && !defined(_XBOX)
    if(!DashboardReleaseSource::PackageOrigin(item)||!DashboardUpdate::Enabled(root))return false;
    const auto path=DashboardUpdate::OnlinePath(root,item.storage);
    const auto personal=StoreStorage::Personal(root,item.storage);
    const auto folder=FileWorkspace::Join(personal,"Store");
    if(path.empty()||!ws.CanWrite(folder))return false;
    const auto backup=path+".bak";
    StoreItem previous;
    if(DashboardUpdate::ReadOnline(root,item.storage,previous)){
        if(DashboardUpdate::SameRelease(previous,item))return true;
        if(!infinity::newerVersion(item.version,previous.version))return false;
    }
    const std::string data=item.id+"\t"+item.version+"\t"+std::to_string(item.bytes)+"\t"+item.sha256+"\n";
    StoreItem parsed;if(!DashboardUpdate::Parse(data,parsed)||!DashboardUpdate::SameRelease(parsed,item))return false;
    std::string stage;int fd=-1;
    for(unsigned n=0;n<32;++n){
        stage=path+".stage-"+std::to_string(n);
        int flags=O_WRONLY|O_CREAT|O_EXCL;
#ifndef __XSDK__
        flags|=O_NOFOLLOW;
#endif
        fd=open(stage.c_str(),flags,0600);if(fd>=0)break;
        if(errno!=EEXIST)return false;
    }
    if(fd<0)return false;
    size_t at=0;
    while(at<data.size()){
        const auto written=write(fd,data.data()+at,data.size()-at);
        if(written<0&&errno==EINTR)continue;
        if(written<=0)break;
        at+=static_cast<size_t>(written);
    }
    const bool flushed=at==data.size()&&fsync(fd)==0;
    const bool closed=close(fd)==0;
    const auto discard=[&](){if(ws.CanReadPersonalFile(stage))std::remove(stage.c_str());};
    if(!flushed||!closed||!DashboardUpdate::Enabled(root)){discard();return false;}
    if(fileExists(path)){
        // Never replace an unrecognized local index or follow a link.
        if(!ws.CanReadPersonalFile(path)||!DashboardUpdate::ReadPath(path,previous)||
           !infinity::newerVersion(item.version,previous.version)){discard();return false;}
        if(fileExists(backup)&&(!ws.CanReadPersonalFile(backup)||std::remove(backup.c_str())!=0)){
            discard();return false;
        }
        if(!ws.MovePersonalExclusive(path,backup,false)){discard();return false;}
    }
    if(!ws.MovePersonalExclusive(stage,path,false)){
        if(!fileExists(path)&&ws.CanReadPersonalFile(backup))ws.MovePersonalExclusive(backup,path,false);
        discard();return false;
    }
    StoreItem current;
    if(!DashboardUpdate::ReadOnline(root,item.storage,current)||!DashboardUpdate::SameRelease(current,item))return false;
    if(ws.CanReadPersonalFile(backup))std::remove(backup.c_str());
    return true;
#else
    (void)ws;(void)root;(void)item;return false;
#endif
}
}
