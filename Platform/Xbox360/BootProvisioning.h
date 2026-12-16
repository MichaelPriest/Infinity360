#pragma once
#include "BootLauncher.h"
#include "UpdateSnapshotPublisher.h"
namespace infinity {
 // Explicit trusted provisioning; never replace an existing journal.
inline bool provisionRegisteredLauncher(const UpdatePersistentPaths& paths,
    const std::string& stable,const std::string& packageId,
    BootFlush flush,BootVerifyExecutable verify){
    if(paths.personal.empty()||paths.journal.empty()||paths.snapshots.empty()||
       !flush||!verify||!BootRecovery::validVersion(stable)||
       !validDashboardPackageId(packageId))return false;
    BootJournalEntry existing;
    if(loadBootStorage(paths.journal,existing)>=0||
       !readBootSlot(paths.journal+"/boot-a.dat").empty()||
       !readBootSlot(paths.journal+"/boot-b.dat").empty())return false;
    UpdatePackageRegistry registry;
    registry[stable]=packageId;
    BootPlatformAdapter platform(paths.personal,paths.journal,registry,flush,verify,0);
    if(!platform.executableReady(stable))return false;
    BootRecovery state;state.stable=stable;
    UpdatePackageRegistry previous;
    const SnapshotStatus status=inspectPackageSnapshots(packageSnapshotPaths(paths.snapshots),state,previous);
    // Retry after publication but before journal initialization without consuming
    // another slot. Never bootstrap from an unexpected existing registry.
    if(status==SnapshotReady){if(previous!=registry)return false;}
    else if(status==SnapshotUnavailable){
        std::string published;
        if(!publishPackageSnapshot(paths.snapshots,registry,published))return false;
    }else return false;
    return saveBootStorage(paths.journal,state,flush,true);
}
}
