#pragma once
#include "UpdatePackageStorage.h"
#include "UpdateSnapshotPublisher.h"
#include "StoreCatalog.h"
namespace infinity {
// Only call after successful installation and independent executable verification.
// A snapshot is not an activation record; the launcher must explicitly select it.
inline bool registerInstalledPackage(const StoreItem& item,
        const std::string& personal,const UpdatePackageRegistry& previous,
        const std::string& snapshot,BootFlush flush,
        bool (*verify)(const std::string&),UpdatePackageRegistry& result){
    if(item.category!="dashboard"||!BootRecovery::validVersion(item.version)||
       !validDashboardPackageId(item.id)||!verify||
       item.sha256.size()!=64||item.sha256.find_first_not_of("0123456789abcdef")!=std::string::npos)
        return false;
    const std::string executable=dashboardPackageExecutable(personal,item.id);
    if(executable.empty()||!verify(executable))return false;
    UpdatePackageRegistry next=previous;
    if(next.count(item.version))return false;
    next[item.version]=item.id;
    if(!writePackageSnapshot(snapshot,next,flush))return false;
    result.swap(next);return true;
}

inline bool publishInstalledPackage(const StoreItem& item,const std::string& personal,
    const UpdatePackageRegistry& previous,const std::string& root,
    bool (*verify)(const std::string&),UpdatePackageRegistry& result,std::string& published){
    if(item.category!="dashboard"||!BootRecovery::validVersion(item.version)||
       !validDashboardPackageId(item.id)||!verify||previous.count(item.version)||
       item.sha256.size()!=64||item.sha256.find_first_not_of("0123456789abcdef")!=std::string::npos)return false;
    const std::string executable=dashboardPackageExecutable(personal,item.id);
    if(executable.empty()||!verify(executable))return false;
    UpdatePackageRegistry next=previous;
    next[item.version]=item.id;
    if(!publishPackageSnapshot(root,next,published))return false;
    result.swap(next);return true;
}
}
