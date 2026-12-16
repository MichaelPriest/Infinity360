#pragma once
#include "UpdatePackageStorage.h"
#include "BootRecoveryRecord.h"
#include <vector>
namespace infinity {
// Merge every valid snapshot containing the current stable version. Older
// stable-only snapshots must agree with newer snapshots about package identity.
enum SnapshotStatus { SnapshotReady, SnapshotCandidateMissing, SnapshotUnavailable, SnapshotConflict };
inline SnapshotStatus inspectPackageSnapshots(const std::vector<std::string>& paths,
    const BootRecovery& state,UpdatePackageRegistry& out){
    if(!validBootRecord(state)||paths.empty()||paths.size()>64)return SnapshotUnavailable;
    UpdatePackageRegistry merged;
    for(size_t i=0;i<paths.size();++i){
        UpdatePackageRegistry candidate;
        if(!readPackageSnapshot(paths[i],candidate)||!candidate.count(state.stable))continue;
        for(UpdatePackageRegistry::const_iterator p=candidate.begin();p!=candidate.end();++p){
            UpdatePackageRegistry::const_iterator old=merged.find(p->first);
            if(old!=merged.end()&&old->second!=p->second)return SnapshotConflict;
            merged[p->first]=p->second;
        }
    }
    if(!merged.count(state.stable))return SnapshotUnavailable;
    if(encodePackageRegistry(merged).empty())return SnapshotConflict;
    const bool missing=!state.candidate.empty()&&!merged.count(state.candidate);
    out.swap(merged);
    return missing?SnapshotCandidateMissing:SnapshotReady;
}
inline bool selectCompatibleSnapshot(const std::vector<std::string>& paths,
    const BootRecovery& state,UpdatePackageRegistry& out){
    UpdatePackageRegistry selected;
    if(inspectPackageSnapshots(paths,state,selected)!=SnapshotReady)return false;
    out.swap(selected);return true;
}

// Fixed slots avoid unbounded directory enumeration on the console.
inline std::vector<std::string> packageSnapshotPaths(const std::string& root){
    std::vector<std::string> paths;
    if(root.empty())return paths;
    for(unsigned i=0;i<64;++i){
        char name[32];
        std::sprintf(name,"/packages-%02u.dat",i);
        paths.push_back(root+name);
    }
    return paths;
}
inline bool discoverCompatibleSnapshot(const std::string& root,
    const BootRecovery& state,UpdatePackageRegistry& out){
    return selectCompatibleSnapshot(packageSnapshotPaths(root),state,out);
}
}
