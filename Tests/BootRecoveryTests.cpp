#include "BootRecoveryRecord.h"
#include <cstdlib>
using namespace infinity;
static void check(bool ok) { if (!ok) std::abort(); }
int main() {
    BootRecovery b;
    check(b.begin() == BootRecoveryRequired);
    b.stable = "0.3.96";
    check(b.begin() == BootStable);
    check(!b.stage("../bad"));
    check(!b.stage("0.3.96"));
    check(b.stage("0.3.97"));
    check(!b.stage("0.3.98"));
    check(b.begin() == BootCandidate);
    check(!b.confirm("0.3.98"));
    check(b.begin() == BootStable);
    check(b.stable == "0.3.96" && b.candidate.empty());
    check(b.stage("0.3.97"));
    check(b.begin() == BootCandidate);
    check(b.confirm("0.3.97"));
    check(b.stable == "0.3.97" && b.begin() == BootStable);
    b.candidate = "bad";
    check(b.begin() == BootRecoveryRequired);
    BootRecovery staged;
    staged.stable = "0.3.96";
    check(staged.stage("0.3.97"));
    check(staged.begin() == BootCandidate);
    const std::string record = encodeBootRecord(staged);
    BootRecovery restarted;
    check(decodeBootRecord(record, restarted));
    check(restarted.pending && restarted.attempts == 1);
    check(restarted.begin() == BootStable);
    check(restarted.stable == "0.3.96");
    check(!decodeBootRecord(record + "extra", restarted));
    check(!decodeBootRecord("INFINITY-BOOT-1\n0.3.96\n\n1\n", restarted));
    check(!decodeBootRecord(record.substr(0, record.size()-1), restarted));
    check(restarted.stable == "0.3.96" && !restarted.pending);
    return 0;
}
