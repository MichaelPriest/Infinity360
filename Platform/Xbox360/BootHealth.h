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
    if(!managedUpdatePaths(storage,paths))return false;
    return confirmDiscoveredAtPath(paths.personal,paths.journal,paths.snapshots,
        running,actualExecutable,flush,verify);
}
}
