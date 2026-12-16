#include "UpdateSnapshotPublisher.h"
#include <filesystem>
#include <cstdlib>
namespace fs=std::filesystem;
using namespace infinity;
static void check(bool ok){if(!ok)std::abort();}
int main(){
    const auto root=fs::temp_directory_path()/("infinity-snapshot-"+std::to_string(getpid()));
    check(fs::create_directory(root));
    UpdatePackageRegistry registry,out;
    registry["0.3.96"]="infinity-123456789abc";
    std::string first,second;
    check(publishPackageSnapshot(root.string(),registry,first));
    BootRecovery state;state.stable="0.3.96";
    check(discoverCompatibleSnapshot(root.string(),state,out)&&out==registry);
    registry["0.3.97"]="infinity-abcdef123456";
    check(publishPackageSnapshot(root.string(),registry,second)&&first!=second);
    check(state.stage("0.3.97"));
    check(discoverCompatibleSnapshot(root.string(),state,out)&&out==registry);
    fs::remove_all(root);
}
