#include "BootLauncher.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include <unistd.h>
#include <sys/stat.h>
#include <cstdio>
namespace {
bool flushFile(std::FILE* file){return file&&fsync(fileno(file))==0;}
bool verifyExecutable(const std::string& path){
    struct stat info{};
    if(stat(path.c_str(),&info)!=0||!S_ISREG(info.st_mode)||info.st_size<4096)return false;
    std::FILE* f=std::fopen(path.c_str(),"rb");if(!f)return false;
    char magic[4];const bool ok=std::fread(magic,1,4,f)==4&&std::string(magic,4)=="XEX2";
    return std::fclose(f)==0&&ok;
}
bool execute(const std::string& path){
    if(!verifyExecutable(path))return false;
    (void)xsdk_launch(path.c_str(),nullptr,0);
    return false; // Successful launch never returns.
}
}
int main(){
    const std::string volume=infinity::readBootSlot("game:/recovery-volume.txt");
    if(volume!="hdd\n"&&volume!="usb0\n"&&volume!="usb1\n"&&volume!="usb2\n"){
        xsdk_log_write("Recovery launcher: invalid or missing explicit volume");return 1;
    }
    const auto result=infinity::launchPersistentDashboard(volume.substr(0,volume.size()-1),flushFile,verifyExecutable,execute);
    xsdk_log_write("Recovery launcher returned: %d",static_cast<int>(result));
    return 2;
}
