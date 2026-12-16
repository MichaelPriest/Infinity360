#include "UpdatePersistentPaths.h"
#include <cstdlib>
using namespace infinity;
static void check(bool ok){if(!ok)std::abort();}
int main(){
    UpdatePersistentPaths p;
    check(managedUpdatePaths("hdd",p));
    check(p.personal=="hdd:/Infinity360Files");
    check(p.journal==p.personal+"/DashboardRecovery");
    check(p.snapshots==p.journal+"/Packages");
    check(!managedUpdatePaths("game",p)&&p.personal=="hdd:/Infinity360Files");
    check(!managedUpdatePaths("",p));
    check(!managedUpdatePaths("../usb0",p));
    check(managedUpdatePaths("usb0",p)&&p.personal=="usb0:/Infinity360Files");
    check(managedUpdatePaths("usb1",p));
    check(managedUpdatePaths("usb2",p));
    check(!managedUpdatePaths("usb3",p));
}
