#pragma once
#include "UpdatePreferenceBackup.h"
#include <utility>

namespace infinity {
// Explicit current ConsoleHome schema. No enable flags, network credentials,
// playlists, binaries, temporary files, or arbitrary paths are migrated.
inline std::vector<std::string> dashboardPreferenceNames(){
    return {"aurorax-profile.txt","aurorax-collections.txt","aurorax-scanpaths-ui.txt",
        "infinity360-package-paths.txt","infinity360-package-paths-disabled.txt",
        "infinity360-scan-depths.txt","infinity360-scanpaths-disabled.txt"};
}
namespace DashboardProfileDetail {
// Use the .bak only when the primary is genuinely absent (SavedFile semantics).
// An unreadable, oversized or non-regular primary must fail closed.
inline int regularState(const std::string& path){
    struct stat info{};
#ifdef __XSDK__
    const int result=stat(path.c_str(),&info);
#else
    const int result=lstat(path.c_str(),&info);
#endif
    if(result!=0)return errno==ENOENT?0:-1;
    return S_ISREG(info.st_mode)?1:-1;
}
}
inline bool backupDashboardProfile(const std::string& source,const std::string& destination){
    using namespace PreferenceBackupDetail;
    if(!directory(source)||!directory(destination)||source==destination)return false;
    const auto allowed=dashboardPreferenceNames();
    std::vector<PreferenceFile> plan;
    std::vector<std::string> data;
    unsigned long total=0;
    for(const auto& name:allowed){
        std::string path=join(source,name);
        int state=DashboardProfileDetail::regularState(path);
        if(state==0){path+=".bak";state=DashboardProfileDetail::regularState(path);}
        if(state<0)return false;
        if(state==0)continue;
        std::string bytes;
        if(!readFile(path,1024UL*1024,bytes))return false;
        total+=static_cast<unsigned long>(bytes.size());if(total>8UL*1024*1024)return false;
        plan.emplace_back(name,static_cast<unsigned long>(bytes.size()));
        data.push_back(std::move(bytes));
    }
    return writeBackup(destination,plan,allowed,data);
}
// Only use on a NEW, unpublished ZIP staging directory. Existing package
// resources are preserved; collisions in preferences reject the whole install.
inline bool seedStagedDashboardProfile(const std::string& backup,const std::string& stage){
    using namespace PreferenceBackupDetail;
    if(!directory(stage)||backup==stage)return false;
    std::vector<Entry> entries;std::string sealed;
    const auto allowed=dashboardPreferenceNames();
    if(!loadManifest(backup,allowed,entries,sealed))return false;
    std::vector<std::string> data(entries.size());
    for(size_t i=0;i<entries.size();++i){
        if(!readEntry(backup,entries[i],data[i])||
           DashboardProfileDetail::regularState(join(stage,entries[i].file.name))!=0)return false;
    }
    for(size_t i=0;i<entries.size();++i)
        if(!writeNew(join(stage,entries[i].file.name),data[i]))return false;
    return true;
}
// Session duration is a non-privileged setting. Preserve only an already
// enabled continuous session, never copy another enable-* marker.
inline bool preserveDashboardSession(const std::string& source,const std::string& stage){
    using namespace PreferenceBackupDetail;
    if(!directory(source)||!directory(stage)||source==stage)return false;
    const auto path=join(source,"enable-continuous-session.txt");
    const int state=DashboardProfileDetail::regularState(path);
    if(state==0)return true;
    std::string bytes;
    if(state<0||!readFile(path,64,bytes))return false;
    if(bytes!="ENABLE-CONTINUOUS-SESSION\n"&&bytes!="ENABLE-CONTINUOUS-SESSION")return true;
    return writeNew(join(stage,"enable-continuous-session.txt"),"ENABLE-CONTINUOUS-SESSION\n");
}
}
