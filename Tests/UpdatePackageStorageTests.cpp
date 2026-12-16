#include "UpdatePackageStorage.h"
#include <filesystem>
#include <cstdlib>
#include <chrono>
using namespace infinity;
static void check(bool ok){if(!ok)std::abort();}
static bool syncOk(std::FILE*){return true;}
static bool syncFail(std::FILE*){return false;}
int main(){
    namespace fs=std::filesystem;
    const auto root=fs::temp_directory_path()/("infinity-registry-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    check(fs::create_directory(root));
    const auto path=(root/"packages.dat").string();
    UpdatePackageRegistry r,out;
    r["0.3.96"]="infinity-123456789abc";
    check(!readPackageSnapshot(path,out));
    check(writePackageSnapshot(path,r,syncOk));
    check(readPackageSnapshot(path,out)&&out==r);
    r["0.4.0"]="infinity-abcdef123456";
    check(!writePackageSnapshot(path,r,syncOk));
    check(!writePackageSnapshot((root/"failed.dat").string(),r,syncFail));
    check(readPackageSnapshot(path,out)&&out.size()==1);
    fs::remove_all(root);
}
