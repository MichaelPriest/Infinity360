#pragma once
#include "StoreZipInstaller.h"
#include "StoreStorage.h"
#include "UpdateInstalledPackage.h"
#include "UpdateCoordinator.h"
#include "BootPlatformAdapter.h"
namespace infinity {
enum ZipRegistrationResult { ZipRejected, ZipInstallFailed, ZipInstalledUnregistered, ZipRegistered };
// Explicit opt-in entry point. Does not change autoboot or activate a candidate.
inline ZipRegistrationResult installAndRegisterDashboard(
    const FileWorkspace& ws,const StoreItem& item,const std::string& root,
    const std::string& runningVersion,const UpdatePackageRegistry& previous,
    const std::string& snapshot,BootFlush flush,BootVerifyExecutable verify,
    const std::function<bool(unsigned long long,unsigned long long)>& progress,
    UpdatePackageRegistry& result,std::string& error){
    error.clear();
    const std::string personal=StoreStorage::Personal(root,item.storage);
    if(item.category!="dashboard"||!newerVersion(item.version,runningVersion)||
       !validDashboardPackageId(item.id)||previous.count(item.version)||
       personal.empty()||snapshot.empty()||!flush||!verify||!progress){
        error="Registro de atualizacao invalido.";return ZipRejected;
    }
    if(!StoreInstallPackage(ws,item,root,progress,error))return ZipInstallFailed;
    if(!registerInstalledPackage(item,personal,previous,snapshot,flush,verify,result)){
        error="Pacote instalado; registro nao publicado. Versao ativa preservada.";
        return ZipInstalledUnregistered;
    }
    return ZipRegistered;
}

inline ZipRegistrationResult installAndPublishDashboard(
    const FileWorkspace& ws,const StoreItem& item,const std::string& root,
    const std::string& runningVersion,const UpdatePackageRegistry& previous,
    const std::string& snapshots,BootVerifyExecutable verify,
    const std::function<bool(unsigned long long,unsigned long long)>& progress,
    UpdatePackageRegistry& result,std::string& published,std::string& error){
    error.clear();
    const std::string personal=StoreStorage::Personal(root,item.storage);
    if(item.category!="dashboard"||!newerVersion(item.version,runningVersion)||
       !validDashboardPackageId(item.id)||previous.count(item.version)||
       personal.empty()||snapshots.empty()||!verify||!progress){
        error="Registro de atualizacao invalido.";return ZipRejected;
    }
    if(!StoreInstallPackage(ws,item,root,progress,error))return ZipInstallFailed;
    if(!publishInstalledPackage(item,personal,previous,snapshots,verify,result,published)){
        error="Pacote instalado; publicacao falhou. Versao ativa preservada.";
        return ZipInstalledUnregistered;
    }
    return ZipRegistered;
}
}
