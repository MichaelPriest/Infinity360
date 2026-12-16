#pragma once
#include "UpdatePreferences.h"
#include "StoreSha256.h"
#include <sstream>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <sys/stat.h>
#include <cstdio>

namespace infinity {
namespace PreferenceBackupDetail {
const unsigned long ManifestLimit=8192;
inline std::string join(const std::string& root,const std::string& name){
    return root.empty()?name:root+(root.back()=='/'?"":"/")+name;
}
inline std::string digest(const std::string& bytes){
    StoreSha256 sha;sha.Update(reinterpret_cast<const unsigned char*>(bytes.data()),bytes.size());return sha.Finish();
}
inline bool directory(const std::string& path){
    struct stat info{};
#ifdef __XSDK__
    return stat(path.c_str(),&info)==0&&S_ISDIR(info.st_mode);
#else
    return lstat(path.c_str(),&info)==0&&S_ISDIR(info.st_mode);
#endif
}
inline bool readFile(const std::string& path,unsigned long max,std::string& out){
    int flags=O_RDONLY;
#ifndef __XSDK__
    flags|=O_NOFOLLOW|O_NONBLOCK;
#endif
    const int fd=open(path.c_str(),flags);
    if(fd<0)return false;
    struct stat info{};
    if(fstat(fd,&info)!=0||!S_ISREG(info.st_mode)||info.st_size<0||
       static_cast<unsigned long long>(info.st_size)>max){close(fd);return false;}
    std::string bytes(static_cast<size_t>(info.st_size),'\0');
    size_t pos=0;
    while(pos<bytes.size()){
        const ssize_t n=read(fd,&bytes[pos],bytes.size()-pos);
        if(n<0&&errno==EINTR)continue;
        if(n<=0)break;
        pos+=static_cast<size_t>(n);
    }
    char extra;ssize_t tail;
    do{tail=read(fd,&extra,1);}while(tail<0&&errno==EINTR);
    const bool closed=close(fd)==0;
    if(pos!=bytes.size()||tail!=0||!closed)return false;
    out.swap(bytes);return true;
}
inline bool writeNew(const std::string& path,const std::string& bytes){
    int flags=O_WRONLY|O_CREAT|O_EXCL;
#ifndef __XSDK__
    flags|=O_NOFOLLOW;
#endif
    const int fd=open(path.c_str(),flags,0600);
    if(fd<0)return false;
    size_t pos=0;
    while(pos<bytes.size()){
        const ssize_t n=write(fd,bytes.data()+pos,bytes.size()-pos);
        if(n<0&&errno==EINTR)continue;
        if(n<=0)break;
        pos+=static_cast<size_t>(n);
    }
    const bool synced=pos==bytes.size()&&fsync(fd)==0;
    const bool closed=close(fd)==0;
    std::string check;
    return synced&&closed&&readFile(path,static_cast<unsigned long>(bytes.size()),check)&&check==bytes;
}
inline std::string manifestLine(const PreferenceFile& item,const std::string& hash){
    char size[24];std::sprintf(size,"%lu",item.bytes);
    return item.name+"\t"+size+"\t"+hash+"\n";
}
inline bool writeBackup(const std::string& destination,
    const std::vector<PreferenceFile>& files,const std::vector<std::string>& allowed,
    const std::vector<std::string>& data){
    if(!directory(destination)||files.size()!=data.size()||!validPreferencePlan(files,allowed))return false;
    struct stat marker{};
    const std::string path=join(destination,"backup-complete.dat");
#ifdef __XSDK__
    if(stat(path.c_str(),&marker)==0||errno!=ENOENT)return false;
#else
    if(lstat(path.c_str(),&marker)==0||errno!=ENOENT)return false;
#endif
    std::string body="INFINITY-BACKUP-2\n";
    for(size_t i=0;i<files.size();++i){
        if(data[i].size()!=files[i].bytes||!writeNew(join(destination,files[i].name),data[i]))return false;
        body+=manifestLine(files[i],digest(data[i]));
    }
    body+="END-BACKUP\n";
    return writeNew(path,digest(body)+"\n"+body);
}
struct Entry {
    PreferenceFile file;
    std::string hash;
    Entry(const PreferenceFile& f,const std::string& h):file(f),hash(h){}
};
inline bool loadManifest(const std::string& root,const std::vector<std::string>& allowed,
    std::vector<Entry>& entries,std::string& sealed){
    if(!directory(root)||!readFile(join(root,"backup-complete.dat"),ManifestLimit,sealed)||
       sealed.size()<65||sealed[64]!='\n')return false;
    const std::string body=sealed.substr(65);
    if(digest(body)!=sealed.substr(0,64))return false;
    std::istringstream in(body);
    std::string line,canonical="INFINITY-BACKUP-2\n";
    if(!std::getline(in,line)||line!="INFINITY-BACKUP-2")return false;
    std::vector<PreferenceFile> plan;
    while(std::getline(in,line)&&line!="END-BACKUP"){
        if(plan.size()>=64)return false;
        const size_t a=line.find('\t');
        if(a==std::string::npos)return false;
        const size_t b=line.find('\t',a+1);
        if(b==std::string::npos)return false;
        const std::string name=line.substr(0,a),size=line.substr(a+1,b-a-1),hash=line.substr(b+1);
        if(size.empty()||size.size()>7||size.find_first_not_of("0123456789")!=std::string::npos||
           hash.size()!=64||hash.find_first_not_of("0123456789abcdef")!=std::string::npos)return false;
        unsigned long length=0;for(char c:size)length=length*10+static_cast<unsigned long>(c-'0');
        PreferenceFile item(name,length);
        plan.push_back(item);entries.emplace_back(item,hash);canonical+=manifestLine(item,hash);
    }
    canonical+="END-BACKUP\n";
    return canonical==body&&validPreferencePlan(plan,allowed);
}
inline bool readEntry(const std::string& root,const Entry& e,std::string& bytes){
    return readFile(join(root,e.file.name),e.file.bytes,bytes)&&bytes.size()==e.file.bytes&&digest(bytes)==e.hash;
}
} // namespace PreferenceBackupDetail

// Source and destination are trusted, distinct directories. Serialize profile
// saves with this operation. Never copy an arbitrary file or overwrite a backup.
inline bool backupPreferences(const std::string& source,const std::string& destination,
    const std::vector<PreferenceFile>& files,const std::vector<std::string>& allowed){
    using namespace PreferenceBackupDetail;
    if(source.empty()||destination.empty()||source==destination||!directory(source)||
       !directory(destination)||!validPreferencePlan(files,allowed))return false;
    std::vector<std::string> data(files.size());
    for(size_t i=0;i<files.size();++i)
        if(!readFile(join(source,files[i].name),files[i].bytes,data[i])||data[i].size()!=files[i].bytes)return false;
    return writeBackup(destination,files,allowed,data);
}
// A completion marker is no longer sufficient: verify every listed byte.
inline bool completedPreferenceBackup(const std::string& destination,const std::vector<std::string>& allowed){
    using namespace PreferenceBackupDetail;
    std::vector<Entry> entries;std::string sealed;
    if(!loadManifest(destination,allowed,entries,sealed))return false;
    for(const auto& e:entries){std::string bytes;if(!readEntry(destination,e,bytes))return false;}
    return true;
}
// Restore only into a NEW directory; never overwrite a stable profile or an
// existing candidate. A failed partial restore is not reusable as a profile.
inline bool restorePreferences(const std::string& backup,const std::string& destination,
    const std::vector<std::string>& allowed){
    using namespace PreferenceBackupDetail;
    std::vector<Entry> entries;std::string sealed;
    if(destination.empty()||!loadManifest(backup,allowed,entries,sealed))return false;
    // Validate everything before creating the destination (bounded to 8 MiB).
    std::vector<std::string> data(entries.size());
    for(size_t i=0;i<entries.size();++i)if(!readEntry(backup,entries[i],data[i]))return false;
    if(mkdir(destination.c_str(),0700)!=0)return false;
    for(size_t i=0;i<entries.size();++i)
        if(!writeNew(join(destination,entries[i].file.name),data[i]))return false;
    return writeNew(join(destination,"restore-complete.dat"),sealed);
}
} // namespace infinity
