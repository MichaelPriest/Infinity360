#pragma once
#include "UpdatePersistentPaths.h"
#include "FileWorkspace.h"
namespace infinity {
inline bool ensureUpdateDirectory(const FileWorkspace& ws,const std::string& parent,const std::string& name){
    const std::string path=FileWorkspace::Join(parent,name);
    if(ws.CanWrite(path))return true;
    return ws.Create(parent,name)&&ws.CanWrite(path);
}
inline bool provisionUpdateStorage(const FileWorkspace& ws,const std::string& storage,UpdatePersistentPaths& out){
    UpdatePersistentPaths paths;
    if(!managedUpdatePaths(storage,paths))return false;
    if(!ensureUpdateDirectory(ws,storage+":/","Infinity360Files")||
       !ensureUpdateDirectory(ws,paths.personal,"DashboardVersions")||
       !ensureUpdateDirectory(ws,paths.personal,"DashboardRecovery")||
       !ensureUpdateDirectory(ws,paths.journal,"Packages"))return false;
    out=paths;
    return true;
}
}
