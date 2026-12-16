#pragma once
#include "StoreZipInstaller.h"
#include "StoreStorage.h"
#include "UpdateInstalledPackage.h"
#include "UpdateCoordinator.h"
#include "BootPlatformAdapter.h"
#include "UpdateActivation.h"
#include "UpdatePersistentStorage.h"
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

enum ManagedUpdateResult { ManagedRejected, ManagedInstallFailed, ManagedUnregistered, ManagedNotActivated, ManagedStaged };
inline ManagedUpdateResult installPublishAndStageDashboard(
    const FileWorkspace& ws,const StoreItem& item,const std::string& root,
    const std::string& journal,const std::string& snapshots,
    const std::string& runningVersion,BootFlush flush,BootVerifyExecutable verify,
    const std::function<bool(unsigned long long,unsigned long long)>& progress,
    std::string& error){
    UpdatePersistentPaths paths;
    if(!managedUpdatePaths(item.storage,paths)||journal!=paths.journal||snapshots!=paths.snapshots){
        error="Atualizacao gerenciada requer volume persistente configurado.";return ManagedRejected;
    }
    if(!progress||item.category!="dashboard"||!newerVersion(item.version,runningVersion)||!validDashboardPackageId(item.id)){
        error="Pacote de atualizacao invalido.";return ManagedRejected;
    }
    if(!provisionUpdateStorage(ws,item.storage,paths)){
        error="Nao foi possivel preparar diretorios de recuperacao.";return ManagedRejected;
    }
    BootJournalEntry entry;
    UpdatePackageRegistry previous,result;
    if(!flush||!verify||loadBootStorage(journal,entry)<0||
       entry.state.stable!=runningVersion||entry.state.pending||!entry.state.candidate.empty()||
       !discoverCompatibleSnapshot(snapshots,entry.state,previous)){
        error="Estado de inicializacao indisponivel ou ocupado.";return ManagedRejected;
    }
    const std::string personal=StoreStorage::Personal(root,item.storage);
    BootPlatformAdapter platform(personal,journal,previous,flush,verify,0);
    if(!platform.executableReady(runningVersion)){
        error="Versao estavel indisponivel.";return ManagedRejected;
    }
    std::string published;
    const ZipRegistrationResult installed=installAndPublishDashboard(ws,item,root,runningVersion,
        previous,snapshots,verify,progress,result,published,error);
    if(installed==ZipRejected)return ManagedRejected;
    if(installed==ZipInstallFailed)return ManagedInstallFailed;
    if(installed==ZipInstalledUnregistered)return ManagedUnregistered;
    if(!activateRegisteredUpdate(personal,journal,published,item.version,flush,verify)){
        error="Atualizacao registrada, mas nao ativada.";return ManagedNotActivated;
    }
    return ManagedStaged;
}
}
