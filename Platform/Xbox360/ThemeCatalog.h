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
    bool Load(const std::string& path,ResolveBase resolve){
        Manifest m;return Manifest::Load(path,m)&&Add(m,resolve);
    }
    const std::vector<Entry>& Entries()const{return entries_;}
private:
    std::vector<Entry> entries_;
};
}
