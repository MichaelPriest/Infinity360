#include "UpdateDashboardProfile.h"
#include <filesystem>
#include <fstream>
#include <cstdlib>
namespace fs=std::filesystem;
using namespace infinity;
static void check(bool ok){if(!ok)std::abort();}
static void put(const fs::path& path,const std::string& data){std::ofstream f(path);f<<data;check(bool(f));}
static std::string get(const fs::path& path){std::ifstream f(path);return {std::istreambuf_iterator<char>(f),{}};}
int main(){
    const auto root=fs::temp_directory_path()/("infinity-profile-"+std::to_string(getpid()));
    const auto source=root/"source",backup=root/"backup",stage=root/"stage";
    check(fs::create_directories(source));check(fs::create_directory(backup));check(fs::create_directory(stage));
    put(source/"aurorax-profile.txt","T\t1\n");
    put(source/"aurorax-collections.txt.bak","Collection");
    put(source/"enable-file-writes.txt","ENABLE-FILE-WRITES");
    put(source/"credentials.txt","not exported");
    put(stage/"infinity-preview.txt","marker");
    check(preserveDashboardSession(source.string(),stage.string()));
    check(!fs::exists(stage/"enable-continuous-session.txt"));
    put(source/"enable-continuous-session.txt","ENABLE-CONTINUOUS-SESSION\n");
    check(preserveDashboardSession(source.string(),stage.string()));
    check(get(stage/"enable-continuous-session.txt")=="ENABLE-CONTINUOUS-SESSION\n");
    check(!preserveDashboardSession(source.string(),stage.string()));
    check(backupDashboardProfile(source.string(),backup.string()));
    check(completedPreferenceBackup(backup.string(),dashboardPreferenceNames()));
    check(seedStagedDashboardProfile(backup.string(),stage.string()));
    check(get(stage/"aurorax-profile.txt")=="T\t1\n");
    check(get(stage/"aurorax-collections.txt")=="Collection");
    check(get(stage/"infinity-preview.txt")=="marker");
    check(!fs::exists(stage/"credentials.txt")&&!fs::exists(stage/"enable-file-writes.txt"));
    check(!seedStagedDashboardProfile(backup.string(),stage.string()));
    check(get(source/"aurorax-profile.txt")=="T\t1\n");
    fs::create_directory(root/"bad");fs::remove(source/"aurorax-profile.txt");
    fs::create_symlink(stage/"aurorax-profile.txt",source/"aurorax-profile.txt");
    check(!backupDashboardProfile(source.string(),(root/"bad").string()));
    fs::remove_all(root);
}
