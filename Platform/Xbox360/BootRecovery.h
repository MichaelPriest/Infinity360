#pragma once
#include <string>

namespace infinity {
enum BootAction { BootStable, BootCandidate, BootRecoveryRequired };

// Caller must durably persist each transition before launching a candidate.
// A separate stable launcher must own this state; the candidate cannot
// recover itself if it fails before entering its main function.
struct BootRecovery {
    std::string stable;
    std::string candidate;
    unsigned attempts;
    bool pending;
    BootRecovery() : attempts(0), pending(false) {}

    static bool validVersion(const std::string& v) {
        if (v.empty() || v.size() > 24) return false;
        unsigned dots = 0;
        bool digit = false;
        for (std::string::size_type i = 0; i < v.size(); ++i) {
            if (v[i] >= '0' && v[i] <= '9') digit = true;
            else if (v[i] == '.' && digit) { ++dots; digit = false; }
            else return false;
        }
        return digit && dots == 2;
    }
    bool stage(const std::string& version) {
        if (!validVersion(stable) || !validVersion(version) ||
            version == stable || pending || !candidate.empty()) return false;
        candidate = version;
        attempts = 0;
        return true;
    }
    BootAction begin() {
        if (!validVersion(stable)) return BootRecoveryRequired;
        if (candidate.empty()) return pending ? BootRecoveryRequired : BootStable;
        if (!validVersion(candidate) || candidate == stable) return BootRecoveryRequired;
        // One failed/unconfirmed launch is enough to restore stable.
        if (pending || attempts != 0) {
            candidate.clear();
            pending = false;
            attempts = 0;
            return BootStable;
        }
        attempts = 1;
        pending = true;
        return BootCandidate;
    }
    bool confirm(const std::string& runningVersion) {
        if (!pending || attempts != 1 || !validVersion(candidate) ||
            runningVersion != candidate) return false;
        stable = candidate;
        candidate.clear();
        pending = false;
        attempts = 0;
        return true;
    }
};
}
