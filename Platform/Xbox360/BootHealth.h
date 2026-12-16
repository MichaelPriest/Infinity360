#pragma once
#include "BootLauncher.h"
namespace infinity {
class BootHealth {
    unsigned frames_;
    bool attempted_;
    unsigned retries_;
    unsigned retryFrames_;
public:
    BootHealth():frames_(0),attempted_(false),retries_(0),retryFrames_(0){}
    bool framePresented(){
        if(attempted_)return false;
        if(++frames_<(retryFrames_?retryFrames_:120))return false;
        attempted_=true;return true;
    }
    // Explicit opt-in after a failed durable confirmation; at most three retries.
    bool retryAfterFailure(){
        if(!attempted_ || retries_>=3)return false;
        ++retries_; attempted_=false; frames_=0; retryFrames_=120;
        return true;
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
