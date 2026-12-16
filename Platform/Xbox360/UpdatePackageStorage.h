#pragma once
#include "UpdatePackageRegistry.h"
#include "BootRecoveryStorage.h"
namespace infinity {
// Immutable snapshots: caller chooses a fresh trusted path and serializes writers.
// Publish the snapshot reference only after successful durable write.
inline bool readPackageSnapshot(const std::string& path,UpdatePackageRegistry& out){
    std::FILE* f=std::fopen(path.c_str(),"rb");if(!f)return false;
    char buf[8193];size_t n=std::fread(buf,1,sizeof(buf),f);
    bool ok=!std::ferror(f)&&n<sizeof(buf);
    if(std::fclose(f)!=0)ok=false;
    return ok&&decodePackageRegistry(std::string(buf,n),out);
}
inline bool writePackageSnapshot(const std::string& path,const UpdatePackageRegistry& registry,BootFlush flush){
    if(path.empty()||!flush)return false;
    const std::string bytes=encodePackageRegistry(registry);if(bytes.empty())return false;
    std::FILE* existing=std::fopen(path.c_str(),"rb");
    if(existing){std::fclose(existing);return false;}
    // Trusted directory and single writer required; this is not exclusive creation.
    std::FILE* f=std::fopen(path.c_str(),"wb");if(!f)return false;
    bool ok=std::fwrite(bytes.data(),1,bytes.size(),f)==bytes.size();
    if(ok)ok=std::fflush(f)==0;
    if(ok)ok=flush(f);
    if(std::fclose(f)!=0)ok=false;
    UpdatePackageRegistry check;
    return ok&&readPackageSnapshot(path,check)&&check==registry;
}
}
