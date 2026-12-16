#include "UpdatePreferenceBackup.h"
#include <filesystem>
#include <cstdlib>
namespace fs=std::filesystem;
using namespace infinity;
static void check(bool b){if(!b)std::abort();}
int main(){
    const auto root=fs::temp_directory_path()/("infinity-preferences-"+std::to_string(getpid()));
    check(fs::create_directory(root));
    check(fs::create_directory(root/"source"));
    check(fs::create_directory(root/"backup"));
    {std::ofstream f(root/"source"/"profile.txt");f<<"abc";}
    std::vector<PreferenceFile> files{PreferenceFile("profile.txt",3)};
    std::vector<std::string> allowed{"profile.txt"};
    check(!completedPreferenceBackup((root/"backup").string()));
    check(backupPreferences((root/"source").string(),(root/"backup").string(),files,allowed));
    check(completedPreferenceBackup((root/"backup").string()));
    check(!backupPreferences((root/"source").string(),(root/"backup").string(),files,allowed));
    std::ifstream f(root/"backup"/"profile.txt");std::string data;f>>data;check(data=="abc");f.close();
    fs::remove_all(root);
}
