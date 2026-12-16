#pragma once
#include "BootRecovery.h"
#include <sstream>

namespace infinity {
// Storage adapter must commit this record durably before launching.
inline bool validBootRecord(const BootRecovery& b) {
    if (!BootRecovery::validVersion(b.stable)) return false;
    if (!b.candidate.empty() &&
        (!BootRecovery::validVersion(b.candidate) || b.candidate == b.stable)) return false;
    if (b.pending) return !b.candidate.empty() && b.attempts == 1;
    return b.attempts == 0;
}
inline std::string encodeBootRecord(const BootRecovery& b) {
    if (!validBootRecord(b)) return "";
    return std::string("INFINITY-BOOT-1\n") + b.stable + "\n" +
        b.candidate + "\n" + (b.pending ? "1\n" : "0\n");
}
inline bool decodeBootRecord(const std::string& bytes, BootRecovery& out) {
    if (bytes.size() > 128) return false;
    std::istringstream in(bytes);
    std::string magic, stable, candidate, pending;
    if (!std::getline(in, magic) || magic != "INFINITY-BOOT-1" ||
        !std::getline(in, stable) || !std::getline(in, candidate) ||
        !std::getline(in, pending) || (pending != "0" && pending != "1")) return false;
    BootRecovery next;
    next.stable = stable;
    next.candidate = candidate;
    next.pending = pending == "1";
    next.attempts = next.pending ? 1 : 0;
    if (!validBootRecord(next) || encodeBootRecord(next) != bytes) return false;
    out = next;
    return true;
}
}
