#pragma once
#include "BootPlatformAdapter.h"
#include "UpdatePackageStorage.h"
#include "UpdateCoordinator.h"
namespace infinity {
// Caller must ensure the launcher uses this same snapshot and journal,
// and serialize activation with all other boot state writers.
inline bool activateRegisteredUpdate(const std::string& personal,
    const std::string& journal,const std::string& snapshot,
    const std::string& version,BootFlush flush,BootVerifyExecutable verify){
    if(personal.empty()||journal.empty()||!flush||!verify)return false;
    UpdatePackageRegistry registry;
    BootJournalEntry entry;
    if(!readPackageSnapshot(snapshot,registry)||loadBootStorage(journal,entry)<0)return false;
    if(!newerVersion(version,entry.state.stable))return false;
    BootPlatformAdapter platform(personal,journal,registry,flush,verify,0);
    if(!platform.executableReady(entry.state.stable)||!platform.executableReady(version))return false;
    BootRecovery next=entry.state;
    if(!next.stage(version))return false;
    return platform.persist(next);
}
}
