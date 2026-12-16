#pragma once
#include "BootManager.h"
#include "UpdatePackageRegistry.h"
namespace infinity {
typedef bool (*BootVerifyExecutable)(const std::string&);
typedef bool (*BootLaunchExecutable)(const std::string&);
class BootPlatformAdapter : public BootPlatform {
    std::string installRoot, journalRoot;
    UpdatePackageRegistry packages;
    bool registeredMode;
    BootFlush flush;
    BootVerifyExecutable verify;
    BootLaunchExecutable execute;
public:
    BootPlatformAdapter(const std::string& install, const std::string& journal,
                        BootFlush sync, BootVerifyExecutable check,
                        BootLaunchExecutable launch)
        : installRoot(install), journalRoot(journal), registeredMode(false), flush(sync),
          verify(check), execute(launch) {}
    BootPlatformAdapter(const std::string& personal, const std::string& journal,
                        const UpdatePackageRegistry& registry, BootFlush sync,
                        BootVerifyExecutable check, BootLaunchExecutable launch)
        : installRoot(personal), journalRoot(journal), packages(registry),
          registeredMode(true), flush(sync), verify(check), execute(launch) {}
    std::string executablePath(const std::string& version) const {
        if (installRoot.empty() || !BootRecovery::validVersion(version)) return "";
        if (registeredMode) return registeredExecutable(installRoot,packages,version);
        return installRoot+"/versions/"+version+"/default.xex";
    }
    bool executableReady(const std::string& version) {
        const std::string path=executablePath(version);
        return !path.empty() && verify && verify(path);
    }
    bool persist(const BootRecovery& state) {
        return !journalRoot.empty() && saveBootStorage(journalRoot,state,flush);
    }
    bool launch(const std::string& version) {
        return execute && executableReady(version) && execute(executablePath(version));
    }
    BootResult start() {
        BootJournalEntry entry;
        if (journalRoot.empty() || loadBootStorage(journalRoot,entry)<0)
            return BootNoValidExecutable;
        return runBootManager(entry.state,*this);
    }
    bool confirmRunning(const std::string& version) {
        BootJournalEntry entry;
        return !journalRoot.empty() && loadBootStorage(journalRoot,entry)>=0 &&
            confirmBootManager(entry.state,version,*this);
    }
};
}
