#pragma once
#include "BootManager.h"
namespace infinity {
enum UpdateChannel { StableChannel, BetaChannel, AlphaChannel };
struct UpdateRelease {
    std::string version, sha256;
    unsigned long long bytes;
    UpdateChannel channel;
    UpdateRelease():bytes(0),channel(AlphaChannel){}
};
inline bool versionParts(const std::string& v,unsigned long (&p)[3]) {
    if(!BootRecovery::validVersion(v))return false;
    unsigned j=0;p[0]=p[1]=p[2]=0;
    for(size_t i=0;i<v.size();++i){
        if(v[i]=='.'){++j;continue;}
        unsigned d=v[i]-'0';
        if(p[j]>(999999UL-d)/10)return false;
        p[j]=p[j]*10+d;
    }
    return true;
}
inline bool newerVersion(const std::string& v,const std::string& stable){
    unsigned long a[3],b[3];
    if(!versionParts(v,a)||!versionParts(stable,b))return false;
    for(unsigned i=0;i<3;++i)if(a[i]!=b[i])return a[i]>b[i];
    return false;
}
inline bool eligibleRelease(const UpdateRelease& r,const BootRecovery& s,UpdateChannel allowed){
    return validBootRecord(s)&&!s.pending&&s.candidate.empty()&&
        allowed>=StableChannel&&allowed<=AlphaChannel&&r.channel>=StableChannel&&r.channel<=allowed&&
        newerVersion(r.version,s.stable)&&r.sha256.size()==64&&
        r.sha256.find_first_not_of("0123456789abcdef")==std::string::npos&&
        r.bytes>=4096&&r.bytes<=64ULL*1024*1024;
}
struct UpdateProvider {
    virtual ~UpdateProvider(){}
    virtual bool authenticate(const UpdateRelease&)=0;
    virtual bool downloadAndVerify(const UpdateRelease&)=0;
    virtual bool backupPreferences()=0;
    virtual bool installNewDirectory(const UpdateRelease&)=0;
};
enum UpdateResult { UpdateStaged,UpdateRejected,UpdateAuthenticationFailed,
    UpdateDownloadFailed,UpdateBackupFailed,UpdateInstallFailed,UpdateStateFailed };
inline UpdateResult prepareUpdate(const UpdateRelease& r,BootRecovery s,
        UpdateChannel allowed,UpdateProvider& p,BootPlatform& boot){
    if(!eligibleRelease(r,s,allowed)||!boot.executableReady(s.stable))return UpdateRejected;
    if(!p.authenticate(r))return UpdateAuthenticationFailed;
    if(!p.downloadAndVerify(r))return UpdateDownloadFailed;
    if(!p.backupPreferences())return UpdateBackupFailed;
    if(!p.installNewDirectory(r)||!boot.executableReady(r.version))return UpdateInstallFailed;
    if(!s.stage(r.version)||!boot.persist(s))return UpdateStateFailed;
    return UpdateStaged;
}
}
