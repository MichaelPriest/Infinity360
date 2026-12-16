#pragma once
#include "BootRecoveryJournal.h"
#include <cstdio>

namespace infinity {
// Platform adapter must flush file data to the physical device.
// Returning false prevents candidate launch.
typedef bool (*BootFlush)(std::FILE*);
inline std::string readBootSlot(const std::string& path) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return "";
    char data[161];
    const size_t n = std::fread(data,1,sizeof(data),f);
    const bool ok = !std::ferror(f) && n < sizeof(data);
    std::fclose(f);
    return ok ? std::string(data,n) : std::string();
}
inline int loadBootStorage(const std::string& root, BootJournalEntry& out) {
    return selectBootJournal(readBootSlot(root+"/boot-a.dat"),
                             readBootSlot(root+"/boot-b.dat"),out);
}
// Single writer only. Initialization is explicit; corrupt existing journals
// must not be silently replaced with a new candidate state.
inline bool saveBootStorage(const std::string& root, const BootRecovery& state,
                            BootFlush flush, bool initialize = false) {
    if (!flush || !validBootRecord(state)) return false;
    BootJournalEntry previous, next;
    const std::string a=root+"/boot-a.dat", b=root+"/boot-b.dat";
    const int slot=loadBootStorage(root,previous);
    if (slot<0) {
        if (!initialize || state.pending || !state.candidate.empty()) return false;
        std::FILE* probe=std::fopen(a.c_str(),"rb");
        if (probe) {std::fclose(probe);return false;}
        probe=std::fopen(b.c_str(),"rb");
        if (probe) {std::fclose(probe);return false;}
    }
    if (previous.generation>=0xffffffffUL) return false;
    next.generation=previous.generation+1;
    next.state=state;
    const std::string bytes=encodeBootJournal(next);
    if (bytes.empty()) return false;
    const std::string target=slot==0?b:a;
    std::FILE* f=std::fopen(target.c_str(),"wb");
    if (!f) return false;
    bool ok=std::fwrite(bytes.data(),1,bytes.size(),f)==bytes.size();
    if (ok) ok=std::fflush(f)==0;
    if (ok) ok=flush(f);
    if (std::fclose(f)!=0) ok=false;
    return ok && readBootSlot(target)==bytes;
}
}
