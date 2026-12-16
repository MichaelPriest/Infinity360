#pragma once
#include "ThemeManifest.h"
#include <vector>
namespace InfinityThemes {
class Catalog {
public:
    enum { MaxPackages=64 };
    typedef bool (*ResolveBase)(const std::string&,unsigned&);
    bool Add(const Manifest& m,ResolveBase resolve){
        unsigned renderer=0;
        if(!resolve||!Manifest::ValidId(m.id)||!Manifest::ValidId(m.base)||m.name.empty()||m.name.size()>96||!resolve(m.base,renderer))return false;
        if(entries_.size()>=MaxPackages||Find(m.id))return false;
        Entry e;e.manifest=m;e.renderer=renderer;entries_.push_back(e);return true;
    }
    struct Entry { Manifest manifest; unsigned renderer; };
    const Entry* Find(const std::string& id)const{
        for(const auto& e:entries_)if(e.manifest.id==id)return &e;
        return nullptr;
    }
    bool Resolve(const std::string& id,ResolveBase builtin,unsigned& renderer)const{
        if(builtin&&builtin(id,renderer))return true;
        const Entry* entry=Find(id);
        if(!entry)return false;
        renderer=entry->renderer;return true;
    }
    bool Load(const std::string& path,ResolveBase resolve){
        Manifest m;return Manifest::Load(path,m)&&Add(m,resolve);
    }
    unsigned LoadInstalled(const std::string& root,ResolveBase resolve){
        if(root.empty()||!resolve)return 0;
        std::ifstream in((root+"/installed.txt").c_str(),std::ios::binary);
        if(!in)return 0;
        char buffer[8193];in.read(buffer,sizeof(buffer));
        const std::streamsize n=in.gcount();
        if(in.bad()||n<=0||n>8192)return 0;
        return LoadIndex(root,std::string(buffer,static_cast<size_t>(n)),resolve);
    }
    // Index entries are package directory IDs, never arbitrary paths.
    unsigned LoadIndex(const std::string& root,const std::string& index,ResolveBase resolve){
        if(index.size()>8192||root.empty())return 0;
        unsigned loaded=0;
        size_t pos=0;
        while(pos<index.size()&&entries_.size()<MaxPackages){
            size_t end=index.find('\n',pos);
            if(end==std::string::npos)end=index.size();
            std::string id=index.substr(pos,end-pos);pos=end+1;
            if(!id.empty()&&id.back()=='\r')id.pop_back();
            if(!Manifest::ValidId(id)||Find(id))continue;
            Manifest m;
            if(Manifest::Load(root+"/"+id+"/theme.ini",m)&&m.id==id&&Add(m,resolve))++loaded;
        }
        return loaded;
    }
    const std::vector<Entry>& Entries()const{return entries_;}
private:
    std::vector<Entry> entries_;
};
}
