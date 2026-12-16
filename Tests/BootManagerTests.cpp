#include "BootManager.h"
#include <cstdlib>
#include <vector>
using namespace infinity;
static void check(bool b) { if (!b) std::abort(); }
struct Mock : BootPlatform {
    bool writable, candidateReady, candidateLaunch;
    BootRecovery saved;
    std::vector<std::string> launched;
    Mock():writable(true),candidateReady(true),candidateLaunch(true){}
    bool executableReady(const std::string& v) {
        return v=="0.3.96" || (v=="0.3.97" && candidateReady);
    }
    bool persist(const BootRecovery& s) {
        if (!writable) return false;
        saved=s; return true;
    }
    bool launch(const std::string& v) {
        launched.push_back(v);
        return v=="0.3.96" || candidateLaunch;
    }
};
int main() {
    BootRecovery stable;stable.stable="0.3.96";
    Mock readOnly;readOnly.writable=false;
    check(runBootManager(stable,readOnly)==BootLaunched&&readOnly.launched.back()=="0.3.96");
    BootRecovery s; s.stable="0.3.96"; check(s.stage("0.3.97"));
    Mock p;
    p.writable=false;
    check(runBootManager(s,p)==BootPersistenceFailed && p.launched.empty());
    p.writable=true;
    check(runBootManager(s,p)==BootLaunched && p.saved.pending);
    check(p.launched.back()=="0.3.97");
    check(runBootManager(p.saved,p)==BootLaunched && p.launched.back()=="0.3.96");
    p.candidateLaunch=false;
    check(runBootManager(s,p)==BootLaunched && p.launched.back()=="0.3.96");
    p.candidateReady=false;
    check(runBootManager(s,p)==BootLaunched && !p.saved.pending);
    p.candidateReady=true; p.candidateLaunch=true;
    check(runBootManager(s,p)==BootLaunched);
    check(!confirmBootManager(p.saved,"0.3.96",p));
    check(confirmBootManager(p.saved,"0.3.97",p));
    check(p.saved.stable=="0.3.97" && !p.saved.pending);
}
