#include "BootProvisioning.h"
#include <filesystem>
#include <cstdlib>
namespace fs=std::filesystem;
using namespace infinity;
static void check(bool ok){if(!ok)std::abort();}
static bool flush(std::FILE* f){return fsync(fileno(f))==0;}
static bool verify(const std::string& p){return fs::is_regular_file(p);}
int main(){
    const auto root=fs::temp_directory_path()/("infinity-provision-"+std::to_string(getpid()));
    check(fs::create_directory(root));
    UpdatePersistentPaths paths;
    paths.personal=root.string();paths.journal=(root/"journal").string();paths.snapshots=(root/"snapshots").string();
    fs::create_directory(paths.journal);fs::create_directory(paths.snapshots);
    const std::string id="infinity-123456789abc";
    const auto exe=dashboardPackageExecutable(paths.personal,id);
    fs::create_directories(fs::path(exe).parent_path());
    {std::FILE* f=std::fopen(exe.c_str(),"wb");check(f!=0);std::fclose(f);}
    check(provisionRegisteredLauncher(paths,"0.3.96",id,flush,verify));
    check(!provisionRegisteredLauncher(paths,"0.3.97",id,flush,verify));
    BootJournalEntry entry;check(loadBootStorage(paths.journal,entry)>=0&&entry.state.stable=="0.3.96");
    fs::remove_all(root);
}
