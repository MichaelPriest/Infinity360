#include "BootProvisioning.h"
#include <filesystem>
#include <cstdlib>
namespace fs=std::filesystem;
using namespace infinity;
static void check(bool b){if(!b)std::abort();}
static std::string launched;
static bool flush(std::FILE* f){return fsync(fileno(f))==0;}
static bool failFlush(std::FILE*){return false;}
static bool verify(const std::string& p){return fs::is_regular_file(p);}
static bool execute(const std::string& p){launched=p;return true;}
static void touch(const std::string& path){
    fs::create_directories(fs::path(path).parent_path());
    std::FILE* f=std::fopen(path.c_str(),"wb");check(f!=nullptr);check(std::fclose(f)==0);
}
int main(){
    const auto root=fs::temp_directory_path()/("infinity-discovered-"+std::to_string(getpid()));
    check(fs::create_directory(root));
    UpdatePersistentPaths paths{root.string(),(root/"journal").string(),(root/"snapshots").string()};
    fs::create_directory(paths.journal);fs::create_directory(paths.snapshots);
    const std::string stable="0.3.96",candidate="0.3.97",sid="infinity-123456789abc",cid="infinity-abcdef123456";
    const std::string stableExe=dashboardPackageExecutable(paths.personal,sid);
    touch(stableExe);
    UpdatePackageRegistry registry{{stable,sid}};
    std::string existing;
    check(publishPackageSnapshot(paths.snapshots,registry,existing));
    // Interrupted provisioning reuses the snapshot.
    check(provisionRegisteredLauncher(paths,stable,sid,flush,verify));
    check(!fs::exists(paths.snapshots+"/packages-01.dat"));
    BootRecovery state;state.stable=stable;check(state.stage(candidate));
    check(saveBootStorage(paths.journal,state,flush));
    // Missing candidate mapping must roll back to the durable stable mapping.
    check(launchDiscoveredDashboard(paths.personal,paths.journal,paths.snapshots,flush,verify,execute)==BootLaunched);
    check(launched==stableExe);
    BootJournalEntry entry;check(loadBootStorage(paths.journal,entry)>=0&&entry.state.candidate.empty()&&!entry.state.pending);
    // A failed persist must not launch anything.
    check(saveBootStorage(paths.journal,state,flush));launched.clear();
    check(launchDiscoveredDashboard(paths.personal,paths.journal,paths.snapshots,failFlush,verify,execute)==BootPersistenceFailed);
    check(launched.empty());
    // Exact executable identity is required for confirming a candidate.
    registry[candidate]=cid;
    std::string candidateSnapshot;check(publishPackageSnapshot(paths.snapshots,registry,candidateSnapshot));
    const std::string candidateExe=dashboardPackageExecutable(paths.personal,cid);touch(candidateExe);
    check(saveBootStorage(paths.journal,state,flush));
    launched.clear();
    check(launchDiscoveredDashboard(paths.personal,paths.journal,paths.snapshots,flush,verify,execute)==BootLaunched);
    check(launched==candidateExe);launched.clear();
    check(!confirmDiscoveredAtPath(paths.personal,paths.journal,paths.snapshots,candidate,stableExe,flush,verify));
    check(!confirmDiscoveredAtPath(paths.personal,paths.journal,paths.snapshots,stable,candidateExe,flush,verify));
    check(confirmDiscoveredAtPath(paths.personal,paths.journal,paths.snapshots,candidate,candidateExe,flush,verify));
    check(loadBootStorage(paths.journal,entry)>=0&&entry.state.stable==candidate&&!entry.state.pending);
    // Re-create the prior stable/candidate state for conflict testing.
    check(saveBootStorage(paths.journal,state,flush));
    // A conflicting stable mapping in another snapshot is never silently ignored.
    UpdatePackageRegistry conflict{{stable,"infinity-111111111111"},{candidate,cid}};
    std::string published;check(publishPackageSnapshot(paths.snapshots,conflict,published));
    check(launchDiscoveredDashboard(paths.personal,paths.journal,paths.snapshots,flush,verify,execute)==BootNoValidExecutable);
    check(launched.empty());
    fs::remove_all(root);
}
