#pragma once
#include <string>
namespace infinity {
struct UpdatePersistentPaths {
    std::string personal,journal,snapshots;
};
inline bool managedUpdatePaths(const std::string& storage,UpdatePersistentPaths& out){
    if(storage!="hdd"&&storage!="usb0"&&storage!="usb1"&&storage!="usb2")return false;
    UpdatePersistentPaths paths;
    paths.personal=storage+":/Infinity360Files";
    paths.journal=paths.personal+"/DashboardRecovery";
    paths.snapshots=paths.journal+"/Packages";
    out=paths;
    return true;
}
}
