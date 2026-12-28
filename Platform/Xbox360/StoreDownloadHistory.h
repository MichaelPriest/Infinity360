#pragma once
#include "StoreStorage.h"
#include "SavedFile.h"
#include <sstream>
#include <vector>
namespace StoreDownloadHistory {
constexpr size_t Limit=64,MaxFile=64*1024;
struct Entry {std::string name,storage;bool success=false;std::string status;};
inline bool Text(const std::string& s,size_t limit){
    if(s.empty()||s.size()>limit)return false;
    for(unsigned char c:s)if(c<32||c==127)return false;return true;
}
inline std::string Path(const std::string& root){return FileWorkspace::Join(StoreStorage::Personal(root,""),"StoreDownloads.tsv");}
inline bool Valid(const Entry& e){
    return Text(e.name,96)&&StoreStorage::Valid(e.storage)&&(e.status=="verified"||e.status=="paused"||e.status=="failed")&&e.success==(e.status=="verified");
}
inline const char* Label(const Entry& e){return e.success?"Verificado":e.status=="paused"?"Pausado":"Falhou";}
inline bool Load(const std::string& root,std::vector<Entry>& entries){
    entries.clear();const auto path=savedFile(Path(root));if(!fileExists(path))return true;
    FileWorkspace ws(root);if(!ws.CanReadPersonalFile(path))return false;
    std::ifstream in(path.c_str(),std::ios::binary|std::ios::ate);
    if(!in||in.tellg()<0||in.tellg()>static_cast<std::streamoff>(MaxFile))return false;
    in.seekg(0);std::string line;std::vector<Entry> parsed;
    while(std::getline(in,line)){
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        const auto a=line.find('\t'),b=a==std::string::npos?a:line.find('\t',a+1);
        if(a==std::string::npos||b==std::string::npos||parsed.size()>=Limit)return false;
        Entry e{line.substr(b+1),line.substr(a+1,b-a-1),line.substr(0,a)=="verified",line.substr(0,a)};
        if(!Valid(e))return false;parsed.push_back(e);
    }
    if(in.bad())return false;entries.swap(parsed);return true;
}
inline bool Save(const std::string& root,const std::vector<Entry>& entries){
    if(entries.size()>Limit)return false;
    FileWorkspace ws(root);if(!ws.CanWrite(StoreStorage::Personal(root,"")))return false;
    for(const auto& e:entries)if(!Valid(e))return false;
    const auto path=Path(root);std::ofstream out((path+".tmp").c_str(),std::ios::binary|std::ios::trunc);
    for(const auto& e:entries)out<<e.status<<"\t"<<e.storage<<"\t"<<e.name<<"\n";
    out.close();return out&&replaceSavedFile(path);
}
}
