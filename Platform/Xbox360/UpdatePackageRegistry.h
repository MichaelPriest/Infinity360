#pragma once
#include "UpdateInstallPath.h"
#include "BootRecovery.h"
#include <map>
#include <sstream>
#include <stdint.h>
namespace infinity {
typedef std::map<std::string,std::string> UpdatePackageRegistry;
inline std::string packageRegistryChecksum(const std::string& bytes){
    uint32_t hash=2166136261u;
    for(size_t i=0;i<bytes.size();++i){hash^=static_cast<unsigned char>(bytes[i]);hash*=16777619u;}
    const char* hex="0123456789abcdef";
    std::string result(8,'0');
    for(int i=7;i>=0;--i){result[i]=hex[hash&15u];hash>>=4;}
    return result;
}
inline bool decodePackageRegistry(const std::string& bytes,UpdatePackageRegistry& out){
    if(bytes.size()>8192)return false;
    if(bytes.size()<10||bytes[8]!='\n')return false;
    const std::string payload=bytes.substr(9);
    if(bytes.substr(0,8)!=packageRegistryChecksum(payload))return false;
    std::istringstream input(payload);
    std::string line;
    if(!std::getline(input,line)||line!="INFINITY-PACKAGES-3")return false;
    UpdatePackageRegistry result;
    bool complete=false;
    while(std::getline(input,line)){
        if(line=="END-PACKAGES"){complete=true;break;}
        const size_t tab=line.find('\t');
        if(tab==std::string::npos||result.size()>=64)return false;
        const std::string version=line.substr(0,tab),id=line.substr(tab+1);
        if(!BootRecovery::validVersion(version)||!validDashboardPackageId(id)||result.count(version))return false;
        for(UpdatePackageRegistry::const_iterator i=result.begin();i!=result.end();++i)
            if(i->second==id)return false;
        result[version]=id;
    }
    if(!complete||bytes.empty()||bytes.back()!='\n'||input.peek()!=std::char_traits<char>::eof())return false;
    out.swap(result);return true;
}
inline std::string encodePackageRegistry(const UpdatePackageRegistry& registry){
    std::string bytes="INFINITY-PACKAGES-3\n";
    for(UpdatePackageRegistry::const_iterator i=registry.begin();i!=registry.end();++i)
        bytes+=i->first+"\t"+i->second+"\n";
    bytes+="END-PACKAGES\n";
    bytes=packageRegistryChecksum(bytes)+"\n"+bytes;
    UpdatePackageRegistry check;
    return decodePackageRegistry(bytes,check)&&check==registry?bytes:std::string();
}
inline std::string registeredExecutable(const std::string& personal,const UpdatePackageRegistry& registry,const std::string& version){
    if(!BootRecovery::validVersion(version))return "";
    UpdatePackageRegistry::const_iterator i=registry.find(version);
    return i==registry.end()?"":dashboardPackageExecutable(personal,i->second);
}
}
