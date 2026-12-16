#include "UpdatePreferences.h"
#include <cstdlib>
using namespace infinity;
static void check(bool b){if(!b)std::abort();}
int main(){
    std::vector<std::string> allowed={"theme.txt","Theme.txt","launch.ini","../bad","large.txt"};
    std::vector<PreferenceFile> files;
    files.push_back(PreferenceFile("theme.txt",100));
    check(validPreferencePlan(files,allowed));
    files.push_back(PreferenceFile("Theme.txt",100));
    check(!validPreferencePlan(files,allowed));
    files.clear();files.push_back(PreferenceFile("launch.ini",100));
    check(!validPreferencePlan(files,allowed));
    files.clear();files.push_back(PreferenceFile("../bad",100));
    check(!validPreferencePlan(files,allowed));
    files.clear();files.push_back(PreferenceFile("large.txt",1024UL*1024+1));
    check(!validPreferencePlan(files,allowed));
    files.clear();files.push_back(PreferenceFile("unknown.txt",1));
    check(!validPreferencePlan(files,allowed));
}
