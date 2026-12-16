#include "BootPlatformAdapter.h"
#include <cstdlib>
using namespace infinity;
static void check(bool ok){if(!ok)std::abort();}
static std::string last;
static bool verify(const std::string& p){last=p;return true;}
static bool execute(const std::string& p){last=p;return true;}
int main(){
    BootPlatformAdapter adapter("Hdd:/Infinity360","Hdd:/Infinity360/state",0,verify,execute);
    check(adapter.executablePath("0.3.96")=="Hdd:/Infinity360/versions/0.3.96/default.xex");
    check(adapter.executablePath("../default").empty());
    check(!adapter.launch("0.3.96/other"));
    check(adapter.launch("0.3.96"));
    check(last=="Hdd:/Infinity360/versions/0.3.96/default.xex");
    BootRecovery s;s.stable="0.3.96";
    check(!adapter.persist(s));
    BootPlatformAdapter disabled("","",0,0,0);
    check(!disabled.executableReady("0.3.96"));
    check(disabled.start()==BootNoValidExecutable);
}
