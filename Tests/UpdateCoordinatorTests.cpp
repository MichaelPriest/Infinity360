#include "UpdateCoordinator.h"
#include <cstdlib>
using namespace infinity;
static void check(bool b){if(!b)std::abort();}
struct Provider:UpdateProvider{
    int fail,calls;
    Provider():fail(0),calls(0){}
    bool authenticate(const UpdateRelease&){++calls;return fail!=1;}
    bool downloadAndVerify(const UpdateRelease&){++calls;return fail!=2;}
    bool backupPreferences(){++calls;return fail!=3;}
    bool installNewDirectory(const UpdateRelease&){++calls;return fail!=4;}
};
struct Boot:BootPlatform{
    bool writable;int writes;BootRecovery saved;
    Boot():writable(true),writes(0){}
    bool executableReady(const std::string&){return true;}
    bool persist(const BootRecovery& s){++writes;if(!writable)return false;saved=s;return true;}
    bool launch(const std::string&){return false;}
};
int main(){
    BootRecovery s;s.stable="0.3.96";
    UpdateRelease r;r.version="0.4.0";r.sha256=std::string(64,'a');r.bytes=4096;r.channel=AlphaChannel;
    Provider p;Boot b;
    check(prepareUpdate(r,s,StableChannel,p,b)==UpdateRejected&&p.calls==0);
    check(!newerVersion("0.03.096","0.3.96"));
    check(!newerVersion("0.3.95","0.3.96"));
    check(newerVersion("0.3.100","0.3.99"));
    const UpdateResult errors[]={UpdateAuthenticationFailed,UpdateDownloadFailed,UpdateBackupFailed,UpdateInstallFailed};
    for(int i=1;i<=4;++i){p.fail=i;p.calls=0;check(prepareUpdate(r,s,AlphaChannel,p,b)==errors[i-1]);check(p.calls==i&&b.writes==0);}
    p.fail=0;b.writable=false;
    check(prepareUpdate(r,s,AlphaChannel,p,b)==UpdateStateFailed);
    b.writable=true;
    check(prepareUpdate(r,s,AlphaChannel,p,b)==UpdateStaged);
    check(b.saved.stable==s.stable&&b.saved.candidate==r.version&&!b.saved.pending);
    check(prepareUpdate(r,b.saved,AlphaChannel,p,b)==UpdateRejected);
}
