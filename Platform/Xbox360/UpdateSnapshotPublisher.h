#pragma once
#include "UpdateSnapshotSelector.h"
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
namespace infinity {
// Single trusted writer. Never recycle a slot, including a torn write.
inline bool publishPackageSnapshot(const std::string& root,
    const UpdatePackageRegistry& registry,std::string& published){
    const std::string bytes=encodePackageRegistry(registry);
    if(bytes.empty()||root.empty())return false;
    const std::vector<std::string> paths=packageSnapshotPaths(root);
    for(size_t i=0;i<paths.size();++i){
        int flags=O_WRONLY|O_CREAT|O_EXCL;
#ifndef __XSDK__
        flags|=O_NOFOLLOW;
#endif
        int fd=open(paths[i].c_str(),flags,0600);
        if(fd<0){if(errno==EEXIST)continue;return false;}
        size_t pos=0;
        while(pos<bytes.size()){
            ssize_t n=write(fd,bytes.data()+pos,bytes.size()-pos);
            if(n<0&&errno==EINTR)continue;
            if(n<=0)break;
            pos+=static_cast<size_t>(n);
        }
        const bool synced=pos==bytes.size()&&fsync(fd)==0;
        const bool closed=close(fd)==0;
        UpdatePackageRegistry check;
        if(!synced||!closed||!readPackageSnapshot(paths[i],check)||check!=registry)return false;
        published=paths[i];return true;
    }
    return false;
}
}
