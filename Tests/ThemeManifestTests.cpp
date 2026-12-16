#include "../Platform/Xbox360/ThemeManifest.h"
#include <cassert>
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
    return 0;
}
