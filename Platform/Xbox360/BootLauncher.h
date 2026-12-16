#pragma once
#include "BootPlatformAdapter.h"
#include "UpdatePackageStorage.h"
#include "UpdateSnapshotSelector.h"
#include "UpdatePersistentPaths.h"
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

inline BootResult launchDiscoveredDashboard(const std::string& personal,
    const std::string& journal,const std::string& snapshots,BootFlush flush,
    BootVerifyExecutable verify,BootLaunchExecutable execute){
    BootJournalEntry entry;
    UpdatePackageRegistry registry;
    if(personal.empty()||journal.empty()||!flush||!verify||!execute||
       loadBootStorage(journal,entry)<0)return BootNoValidExecutable;
    const SnapshotStatus status=inspectPackageSnapshots(packageSnapshotPaths(snapshots),entry.state,registry);
    if(status!=SnapshotReady&&status!=SnapshotCandidateMissing)return BootNoValidExecutable;
    // BootManager verifies stable, durably discards a missing candidate,
    // and launches stable. Conflicting mappings never get this fallback.
    BootPlatformAdapter platform(personal,journal,registry,flush,verify,execute);
    return runBootManager(entry.state,platform);
}
// Confirm only after actual startup checks, using the independently resolved
// identity of the running executable. A version string alone is not proof.
inline bool confirmDiscoveredAtPath(const std::string& personal,const std::string& journal,
    const std::string& snapshots,const std::string& runningVersion,const std::string& actualExecutable,
    BootFlush flush,BootVerifyExecutable verify){
    BootJournalEntry entry;
    UpdatePackageRegistry registry;
    if(personal.empty()||journal.empty()||!flush||!verify||
       loadBootStorage(journal,entry)<0||!entry.state.pending||
       entry.state.candidate!=runningVersion||
       !discoverCompatibleSnapshot(snapshots,entry.state,registry))return false;
    const std::string expected=registeredExecutable(personal,registry,runningVersion);
    if(expected.empty()||actualExecutable!=expected)return false;
    BootPlatformAdapter platform(personal,journal,registry,flush,verify,0);
    return confirmBootManager(entry.state,runningVersion,platform);
}
inline BootResult launchPersistentDashboard(const std::string& storage,
    BootFlush flush,BootVerifyExecutable verify,BootLaunchExecutable execute){
    UpdatePersistentPaths paths;
    if(!managedUpdatePaths(storage,paths))return BootNoValidExecutable;
    return launchDiscoveredDashboard(paths.personal,paths.journal,paths.snapshots,flush,verify,execute);
}
}
