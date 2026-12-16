#pragma once
#include "BootRecoveryStorage.h"
namespace infinity {
// The independent launcher supplies trusted version-directory resolution,
// executable validation, durable persistence and XEX launch adapters.
struct BootPlatform {
    virtual ~BootPlatform() {}
    virtual bool executableReady(const std::string& version)=0;
    virtual bool persist(const BootRecovery& state)=0;
    virtual bool launch(const std::string& version)=0;
};
enum BootResult { BootLaunched, BootNoValidExecutable, BootPersistenceFailed, BootLaunchFailed };
inline BootResult runBootManager(BootRecovery state, BootPlatform& platform) {
    if (!validBootRecord(state)) return BootNoValidExecutable;
    if (!platform.executableReady(state.stable)) return BootNoValidExecutable;
    if(state.candidate.empty())return platform.launch(state.stable)?BootLaunched:BootLaunchFailed;
    const BootAction action=state.begin();
    if (action==BootRecoveryRequired) return BootNoValidExecutable;
    if (action==BootCandidate && !platform.executableReady(state.candidate)) {
        state.begin(); // discard the unconfirmed candidate
    }
    if (!platform.persist(state)) return BootPersistenceFailed;
    if (state.pending) {
        if (platform.launch(state.candidate)) return BootLaunched;
        state.begin();
        if (!platform.persist(state)) return BootPersistenceFailed;
    }
    return platform.launch(state.stable) ? BootLaunched : BootLaunchFailed;
}
// Call only after the candidate has completed its actual startup checks.
inline bool confirmBootManager(BootRecovery state, const std::string& running,
                               BootPlatform& platform) {
    return validBootRecord(state) && state.confirm(running) &&
        platform.executableReady(running) && platform.persist(state);
}
}
