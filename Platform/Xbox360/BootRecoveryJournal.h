#pragma once
#include "BootRecoveryRecord.h"
#include <cstdio>
#include <climits>

namespace infinity {
struct BootJournalEntry {
    unsigned long generation;
    BootRecovery state;
    BootJournalEntry() : generation(0) {}
};
inline unsigned long bootChecksum(const std::string& s) {
    unsigned long h = 2166136261UL;
    for (std::string::size_type i=0;i<s.size();++i)
        h = ((h ^ static_cast<unsigned char>(s[i])) * 16777619UL) & 0xffffffffUL;
    return h;
}
inline std::string encodeBootJournal(const BootJournalEntry& e) {
    const std::string record = encodeBootRecord(e.state);
    if (record.empty() || !e.generation || e.generation > 0xffffffffUL) return "";
    char number[32];
    std::sprintf(number, "%lu\n", e.generation);
    const std::string body = std::string(number) + record;
    std::sprintf(number, "%08lx\n", bootChecksum(body));
    return std::string(number) + body;
}
inline bool decodeBootJournal(const std::string& bytes, BootJournalEntry& out) {
    if (bytes.size()>160 || bytes.size()<11 || bytes[8]!='\n') return false;
    const std::string::size_type end = bytes.find('\n',9);
    if (end == std::string::npos || end==9 || end-9>10) return false;
    unsigned long gen=0;
    for (std::string::size_type i=9;i<end;++i) {
        if (bytes[i]<'0' || bytes[i]>'9') return false;
        unsigned long d=bytes[i]-'0';
        if (gen>(0xffffffffUL-d)/10) return false;
        gen=gen*10+d;
    }
    BootJournalEntry next;
    next.generation=gen;
    if (!decodeBootRecord(bytes.substr(end+1),next.state) ||
        encodeBootJournal(next)!=bytes) return false;
    out=next;
    return true;
}
// Returns slot index, or -1 for absent/corrupt/ambiguous state.
inline int selectBootJournal(const std::string& a,const std::string& b,BootJournalEntry& out) {
    BootJournalEntry x,y;
    const bool ax=decodeBootJournal(a,x), by=decodeBootJournal(b,y);
    if (!ax && !by) return -1;
    if (ax && by && x.generation==y.generation && a!=b) return -1;
    if (ax && (!by || x.generation>=y.generation)) {out=x;return 0;}
    out=y;return 1;
}
}
