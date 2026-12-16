#pragma once
#include <string>
#include <vector>
namespace infinity {
struct PreferenceFile {
    std::string name;
    unsigned long bytes;
    PreferenceFile(const std::string& n,unsigned long b):name(n),bytes(b){}
};
inline bool safePreferenceName(const std::string& n){
    if(n.empty()||n.size()>42||n=="."||n==".."||n[0]=='.')return false;
    for(size_t i=0;i<n.size();++i){
        char c=n[i];
        if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'))return false;
    }
    return true;
}
inline std::string preferenceKey(std::string n){
    for(size_t i=0;i<n.size();++i)if(n[i]>='A'&&n[i]<='Z')n[i]=char(n[i]-'A'+'a');
    return n;
}
// Allowlist must be supplied by the dashboard from its actual preference schema.
// Never recursively copy arbitrary files, credentials, binaries or launch.ini.
inline bool validPreferencePlan(const std::vector<PreferenceFile>& files,
                                const std::vector<std::string>& allowed){
    if(files.size()>64)return false;
    unsigned long total=0;
    for(size_t i=0;i<files.size();++i){
        const PreferenceFile& f=files[i];
        if(!safePreferenceName(f.name)||f.bytes>1024UL*1024)return false;
        const std::string key=preferenceKey(f.name);
        if(key=="launch.ini"||key=="backup-complete.dat"||key=="restore-complete.dat"||key=="default.xex"||key.find(".xex")!=std::string::npos)return false;
        bool approved=false;
        for(size_t j=0;j<allowed.size();++j)if(f.name==allowed[j])approved=true;
        if(!approved)return false;
        for(size_t j=0;j<i;++j)if(key==preferenceKey(files[j].name))return false;
        total+=f.bytes;if(total>8UL*1024*1024)return false;
    }
    return true;
}
}
