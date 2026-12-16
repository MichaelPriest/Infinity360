#pragma once
#include "BootPlatformAdapter.h"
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
}
