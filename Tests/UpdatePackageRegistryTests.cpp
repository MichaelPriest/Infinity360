#include "UpdatePackageRegistry.h"
#include <cstdlib>
using namespace infinity;
static void check(bool ok){if(!ok)std::abort();}
int main(){
    UpdatePackageRegistry r,decoded;
    r["0.3.96"]="infinity-123456789abc";
    r["0.4.0"]="infinity-abcdef123456";
    check(decodePackageRegistry(encodePackageRegistry(r),decoded)&&decoded==r);
    check(registeredExecutable("Hdd:/UserFiles",r,"0.4.0")=="Hdd:/UserFiles/DashboardVersions/infinity-abcdef123456/default.xex");
    check(registeredExecutable("Hdd:/UserFiles",r,"0.5.0").empty());
    check(!decodePackageRegistry("INFINITY-PACKAGES-1\n0.4.0\t../bad\n",decoded)&&decoded==r);
    check(!decodePackageRegistry("INFINITY-PACKAGES-1\n0.4.0\tinfinity-abcdef123456\n0.4.0\tinfinity-123456789abc\n",decoded));
    const std::string framed=encodePackageRegistry(r);
    for(size_t n=0;n<framed.size();++n)
        check(!decodePackageRegistry(framed.substr(0,n),decoded)&&decoded==r);
    check(!decodePackageRegistry(framed+"extra\n",decoded)&&decoded==r);
    for(size_t n=0;n<framed.size();++n){
        std::string damaged=framed;damaged[n]^=1;
        check(!decodePackageRegistry(damaged,decoded)&&decoded==r);
    }
    const std::string invalid="INFINITY-PACKAGES-3\n0.4.0\t../bad\nEND-PACKAGES\n";
    check(!decodePackageRegistry(packageRegistryChecksum(invalid)+"\n"+invalid,decoded)&&decoded==r);
    check(!decodePackageRegistry("INFINITY-PACKAGES-2\n0.4.0\t../bad\nEND-PACKAGES\n",decoded));
    check(!decodePackageRegistry("INFINITY-PACKAGES-2\n0.4.0\tinfinity-abcdef123456\n0.4.0\tinfinity-123456789abc\nEND-PACKAGES\n",decoded));
    r["0.5.0"]=r["0.4.0"];check(encodePackageRegistry(r).empty());
}
