#include "DashboardUpdate.h"
#include <cstdlib>
using namespace DashboardUpdate;
static void check(bool ok){if(!ok)std::abort();}
int main(){
    Consent consent;
    check(consent.Press(Action::Install)==Action::None);
    check(consent.Confirming()==Action::Install);
    check(consent.Press(Action::Launch)==Action::None);
    check(consent.Confirming()==Action::None);
    check(consent.Press(Action::Launch)==Action::None);
    check(consent.Press(Action::Launch)==Action::Launch);
    check(consent.Confirming()==Action::None);
    check(consent.Press(Action::Install)==Action::None);
    consent.Cancel();
    check(consent.Press(Action::Install)==Action::None);
    check(consent.Press(Action::None)==Action::None);
    check(consent.Confirming()==Action::None);
    check(consent.Press(Action::Download)==Action::None);
    check(consent.Press(Action::Install)==Action::None);
    check(consent.Press(Action::Download)==Action::None);
    check(consent.Press(Action::Download)==Action::Download);
    StoreItem a,b;
    check(Parse("infinity-0123456789ab\t0.3.98\t4096\t"+std::string(64,'a')+"\n",a));
    b=a;b.storage="usb0";check(SameRelease(a,b));
    b.version="0.3.99";check(!SameRelease(a,b));
    b=a;b.sha256[0]='b';check(!SameRelease(a,b));
    b=a;b.category="homebrew";check(!SameRelease(a,b));
}
