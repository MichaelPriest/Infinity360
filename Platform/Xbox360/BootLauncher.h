#pragma once
#include "BootPlatformAdapter.h"
#include "UpdatePackageStorage.h"
#include "UpdateSnapshotSelector.h"
namespace infinity {
// Provision only from a trusted installer after the stable package has
// been verified. Never infer the stable version from directory names.
inline bool provisionBootLauncher(const std::string& install,
                                  const std::string& journal,
                                  const std::string& stable,
                                  BootFlush flush,
                                  BootVerifyExecutable verify) {
    BootPlatformAdapter platform(install,journal,flush,verify,0);
    if (journal.empty() || !platform.executableReady(stable)) return false;
    BootRecovery state;
    state.stable=stable;
    return saveBootStorage(journal,state,flush,true);
}
inline BootResult launchInstalledDashboard(const std::string& install,
                                            const std::string& journal,
                                            BootFlush flush,
                                            BootVerifyExecutable verify,
                                            BootLaunchExecutable execute) {
    if (!flush || !verify || !execute) return BootNoValidExecutable;
    BootPlatformAdapter platform(install,journal,flush,verify,execute);
    return platform.start();
}

// The trusted caller supplies the same immutable snapshot to activation,
// startup and confirmation. No fallback to unregistered paths.
inline BootResult launchRegisteredDashboard(const std::string& personal,
    const std::string& journal,const std::string& snapshot,BootFlush flush,
    BootVerifyExecutable verify,BootLaunchExecutable execute){
    UpdatePackageRegistry registry;
    if(personal.empty()||journal.empty()||!flush||!verify||!execute||
       !readPackageSnapshot(snapshot,registry))return BootNoValidExecutable;
    BootPlatformAdapter platform(personal,journal,registry,flush,verify,execute);
    return platform.start();
}
inline bool confirmRegisteredDashboard(const std::string& personal,
    const std::string& journal,const std::string& snapshot,
    const std::string& runningVersion,BootFlush flush,BootVerifyExecutable verify){
    UpdatePackageRegistry registry;
    if(personal.empty()||journal.empty()||!flush||!verify||
       !readPackageSnapshot(snapshot,registry))return false;
    BootPlatformAdapter platform(personal,journal,registry,flush,verify,0);
    return platform.executableReady(runningVersion)&&platform.confirmRunning(runningVersion);
}

inline BootResult launchDiscoveredDashboard(const std::string& personal,
    const std::string& journal,const std::string& snapshots,BootFlush flush,
    BootVerifyExecutable verify,BootLaunchExecutable execute){
    BootJournalEntry entry;
    UpdatePackageRegistry registry;
    if(personal.empty()||journal.empty()||!flush||!verify||!execute||
       loadBootStorage(journal,entry)<0||
       !discoverCompatibleSnapshot(snapshots,entry.state,registry))
        return BootNoValidExecutable;
    BootPlatformAdapter platform(personal,journal,registry,flush,verify,execute);
    return platform.start();
}
}
