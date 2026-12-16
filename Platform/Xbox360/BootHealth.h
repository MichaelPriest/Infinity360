#pragma once
#include "BootLauncher.h"
namespace infinity {
class BootHealth {
    unsigned frames_;
    bool attempted_;
public:
    BootHealth():frames_(0),attempted_(false){}
    bool framePresented(){
        if(attempted_)return false;
        if(++frames_<120)return false;
        attempted_=true;return true;
    }
};
inline bool confirmCandidateAtPath(const std::string& storage,const std::string& running,
    const std::string& actualExecutable,BootFlush flush,BootVerifyExecutable verify){
    UpdatePersistentPaths paths;
    BootJournalEntry entry;
    UpdatePackageRegistry registry;
    if(!managedUpdatePaths(storage,paths)||!flush||!verify||
       loadBootStorage(paths.journal,entry)<0||!entry.state.pending||
       entry.state.candidate!=running||
       !discoverCompatibleSnapshot(paths.snapshots,entry.state,registry))return false;
    const std::string expected=registeredExecutable(paths.personal,registry,running);
    if(expected.empty()||expected!=actualExecutable)return false;
    BootPlatformAdapter platform(paths.personal,paths.journal,registry,flush,verify,0);
    return confirmBootManager(entry.state,running,platform);
}
}
