#include "../Platform/Xbox360/ThemeManifest.h"
#include "../Platform/Xbox360/ThemeCatalog.h"
#include <cassert>
static bool Resolve(const std::string& id,unsigned& renderer){if(id!="infinity.definitive")return false;renderer=7;return true;}
int main(){
    using InfinityThemes::Manifest;
    Manifest m;
    const std::string valid="format=1\nid=infinity.definitive\nname=Infinity Definitive\nbase=infinity.definitive\n";
    assert(Manifest::Parse(valid,m));
    assert(m.id=="infinity.definitive");
    assert(!Manifest::Parse(valid+"id=duplicate\n",m));
    assert(!Manifest::Parse(valid+"script=run\n",m));
    assert(!Manifest::Parse("format=1\nid=../bad\nname=Bad\nbase=infinity.green\n",m));
    assert(!Manifest::Parse(std::string(4097,'x'),m));
    assert(!Manifest::Parse("format=2\nid=test\nname=Test\nbase=infinity.green\n",m));
    assert(m.id=="infinity.definitive");
    InfinityThemes::Catalog catalog;
    assert(catalog.Add(m,Resolve));
    assert(catalog.Find(m.id)&&catalog.Find(m.id)->renderer==7);
    assert(!catalog.Add(m,Resolve));
    Manifest unsupported=m;unsupported.id="custom.test";unsupported.base="unknown.renderer";
    assert(!catalog.Add(unsupported,Resolve));
    assert(catalog.Entries().size()==1);
    for(unsigned i=1;i<64;++i){Manifest next=m;next.id="custom."+std::to_string(i);assert(catalog.Add(next,Resolve));}
    Manifest extra=m;extra.id="custom.extra";assert(!catalog.Add(extra,Resolve));
    assert(catalog.Entries().size()==64);
    return 0;
}
