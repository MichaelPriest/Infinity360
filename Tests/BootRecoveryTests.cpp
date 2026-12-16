#include "BootRecovery.h"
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
    return 0;
}
