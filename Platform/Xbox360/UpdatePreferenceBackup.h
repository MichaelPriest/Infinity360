#pragma once
#include "UpdatePreferences.h"
#include <fstream>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
namespace infinity {
inline bool backupPreferences(const std::string& source,const std::string& destination,
    const std::vector<PreferenceFile>& files,const std::vector<std::string>& allowed){
    if(source.empty()||destination.empty()||source==destination||!validPreferencePlan(files,allowed))return false;
    for(size_t i=0;i<files.size();++i){
        const PreferenceFile& item=files[i];
        std::ifstream input((source+"/"+item.name).c_str(),std::ios::binary|std::ios::ate);
        if(!input||input.tellg()!=static_cast<std::streamoff>(item.bytes))return false;
        std::string bytes(item.bytes,'\0');input.seekg(0);
        if(!bytes.empty()&&!input.read(&bytes[0],bytes.size()))return false;
        if(input.peek()!=std::char_traits<char>::eof())return false;
        int flags=O_WRONLY|O_CREAT|O_EXCL;
#ifndef __XSDK__
        flags|=O_NOFOLLOW;
#endif
        const std::string path=destination+"/"+item.name;
        int fd=open(path.c_str(),flags,0600);if(fd<0)return false;
        size_t pos=0;
        while(pos<bytes.size()){
            ssize_t n=write(fd,bytes.data()+pos,bytes.size()-pos);
            if(n<0&&errno==EINTR)continue;
            if(n<=0)break;
            pos+=static_cast<size_t>(n);
        }
        const bool synced=pos==bytes.size()&&fsync(fd)==0;
        const bool closed=close(fd)==0;
        if(!synced||!closed)return false;
        std::ifstream check(path.c_str(),std::ios::binary|std::ios::ate);
        if(!check||check.tellg()!=static_cast<std::streamoff>(bytes.size()))return false;
        std::string copy(bytes.size(),'\0');check.seekg(0);
        if(!copy.empty()&&!check.read(&copy[0],copy.size()))return false;
        if(copy!=bytes)return false;
    }
    const std::string marker=destination+"/backup-complete.dat";
    const std::string token="INFINITY-BACKUP-1\n";
    int fd=open(marker.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);
    if(fd<0)return false;
    const bool written=write(fd,token.data(),token.size())==static_cast<ssize_t>(token.size());
    const bool synced=written&&fsync(fd)==0;
    const bool closed=close(fd)==0;
    return synced&&closed;
}
inline bool completedPreferenceBackup(const std::string& destination){
    std::ifstream input((destination+"/backup-complete.dat").c_str(),std::ios::binary);
    const std::string token="INFINITY-BACKUP-1\n";
    char bytes[32];
    return input.read(bytes,token.size())&&std::string(bytes,token.size())==token&&
        input.peek()==std::char_traits<char>::eof();
}
}
