#pragma once
#include "UpdateInstallPath.h"
#include "BootRecovery.h"
#include <map>
#include <sstream>
namespace infinity {
typedef std::map<std::string,std::string> UpdatePackageRegistry;
inline bool decodePackageRegistry(const std::string& bytes,UpdatePackageRegistry& out){
    if(bytes.size()>8192)return false;
    std::istringstream input(bytes);
    std::string line;
    if(!std::getline(input,line)||line!="INFINITY-PACKAGES-2")return false;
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
    std::string bytes="INFINITY-PACKAGES-2\n";
    for(UpdatePackageRegistry::const_iterator i=registry.begin();i!=registry.end();++i)
        bytes+=i->first+"\t"+i->second+"\n";
    bytes+="END-PACKAGES\n";
    UpdatePackageRegistry check;
    return decodePackageRegistry(bytes,check)&&check==registry?bytes:std::string();
}
inline std::string registeredExecutable(const std::string& personal,const UpdatePackageRegistry& registry,const std::string& version){
    if(!BootRecovery::validVersion(version))return "";
    UpdatePackageRegistry::const_iterator i=registry.find(version);
    return i==registry.end()?"":dashboardPackageExecutable(personal,i->second);
}
}
