#include "UpdatePreferenceBackup.h"
#include <filesystem>
#include <fstream>
#include <cstdlib>
namespace fs=std::filesystem;
using namespace infinity;
static void check(bool b){if(!b)std::abort();}
static void put(const fs::path& p,const std::string& s){std::ofstream f(p,std::ios::binary);f<<s;check(bool(f));}
int main(){
    const auto root=fs::temp_directory_path()/("infinity-preferences-"+std::to_string(getpid()));
    check(fs::create_directory(root));
    const auto src=root/"source",backup=root/"backup",restored=root/"restored";
    check(fs::create_directory(src));check(fs::create_directory(backup));
    put(src/"profile.txt","abc");put(src/"empty.txt","");put(src/"private.txt","secret");
    std::vector<PreferenceFile> files{{"profile.txt",3},{"empty.txt",0}};
    std::vector<std::string> allowed{"profile.txt","empty.txt"};
    check(!completedPreferenceBackup(backup.string(),allowed));
    check(backupPreferences(src.string(),backup.string(),files,allowed));
    check(completedPreferenceBackup(backup.string(),allowed));
    check(!backupPreferences(src.string(),backup.string(),files,allowed));
    check(!completedPreferenceBackup(backup.string(),{"profile.txt"}));
    check(restorePreferences(backup.string(),restored.string(),allowed));
    check(fs::file_size(restored/"empty.txt")==0);
    check(!fs::exists(restored/"private.txt"));
    check(!restorePreferences(backup.string(),restored.string(),allowed));
    std::ifstream f(restored/"profile.txt");std::string data;f>>data;check(data=="abc");f.close();
    put(backup/"profile.txt","xyz");
    check(!completedPreferenceBackup(backup.string(),allowed));
    check(!restorePreferences(backup.string(),(root/"bad").string(),allowed));
    check(!fs::exists(root/"bad"));
    put(backup/"profile.txt","abc");
    check(completedPreferenceBackup(backup.string(),allowed));
    fs::remove(backup/"profile.txt");fs::create_symlink(src/"profile.txt",backup/"profile.txt");
    check(!completedPreferenceBackup(backup.string(),allowed));
    fs::remove(backup/"profile.txt");put(backup/"profile.txt","abc");
    put(backup/"backup-complete.dat","INFINITY-BACKUP-1\n");
    check(!completedPreferenceBackup(backup.string(),allowed));
    fs::create_directory(root/"other");
    fs::create_symlink(src/"profile.txt",src/"link.txt");
    check(!backupPreferences(src.string(),(root/"other").string(),{{"link.txt",3}},{"link.txt"}));
    check(!backupPreferences(src.string(),(root/"other").string(),{{"private.txt",6}},allowed));
    fs::remove_all(root);
}
