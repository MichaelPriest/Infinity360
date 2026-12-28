#include "StoreZipInstaller.h"
#include "StoreInstallPath.h"
#include "StoreLaunchAlias.h"
#include "DashboardUpdate.h"
#include "UpdateDashboardProfile.h"
#include "ContentCatalog.h"
#include "StorageInfo.h"
#include "XexLaunchCheck.h"
#include "miniz.h"
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
namespace fs=std::filesystem;
namespace {
constexpr unsigned long long MaxPackage=512ULL*1024*1024,MaxExpanded=1024ULL*1024*1024;
constexpr size_t Budget=12*1024*1024;
struct Allocation {size_t used=0;};
struct alignas(std::max_align_t) Block {size_t bytes;};
void* allocate(void* opaque,size_t items,size_t size){
    auto& b=*static_cast<Allocation*>(opaque);
    if(size&&items>Budget/size)return nullptr;
    const size_t n=items*size;
    if(n>Budget-b.used)return nullptr;
    auto* p=static_cast<Block*>(std::malloc(sizeof(Block)+n));
    if(!p)return nullptr;p->bytes=n;b.used+=n;return p+1;
}
void release(void* opaque,void* pointer){
    if(!pointer)return;
    auto* p=static_cast<Block*>(pointer)-1;
    static_cast<Allocation*>(opaque)->used-=p->bytes;std::free(p);
}
void* resize(void* opaque,void* pointer,size_t items,size_t size){
    if(!pointer)return allocate(opaque,items,size);
    if(size&&items>Budget/size)return nullptr;
    const size_t n=items*size;
    auto* old=static_cast<Block*>(pointer)-1;
    auto& b=*static_cast<Allocation*>(opaque);
    if(n>Budget-b.used+old->bytes)return nullptr;
    const size_t before=old->bytes;
    auto* p=static_cast<Block*>(std::realloc(old,sizeof(Block)+n));
    if(!p)return nullptr;p->bytes=n;b.used=b.used-before+n;return p+1;
}
struct Reader {
    std::ifstream input;
    unsigned long long size;
};
size_t readAt(void* opaque,mz_uint64 offset,void* buffer,size_t n){
    auto& r=*static_cast<Reader*>(opaque);
    if(offset>r.size||n>r.size-offset)return 0;
    r.input.clear();r.input.seekg(static_cast<std::streamoff>(offset));
    if(!r.input)return 0;
    r.input.read(static_cast<char*>(buffer),static_cast<std::streamsize>(n));
    return static_cast<size_t>(r.input.gcount());
}
struct Archive {
    mz_zip_archive zip{};
    Allocation budget;
    bool opened=false;
    ~Archive(){if(opened)mz_zip_reader_end(&zip);}
    bool Open(Reader& r){
        mz_zip_zero_struct(&zip);zip.m_pRead=readAt;zip.m_pIO_opaque=&r;
        zip.m_pAlloc=allocate;zip.m_pFree=release;zip.m_pRealloc=resize;zip.m_pAlloc_opaque=&budget;
        opened=mz_zip_reader_init(&zip,r.size,0)!=0;return opened;
    }
};
std::string lower(std::string s){
    for(char& ch:s)ch=static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return s;
}
struct Node {std::string name;bool directory;unsigned index;unsigned long long size;};
bool plan(Archive& a,std::map<std::string,Node>& nodes,unsigned long long& expanded,unsigned long long& xexSize,const std::string& launch){
    const unsigned count=mz_zip_reader_get_num_files(&a.zip);
    if(!count||count>4096)return false;
    std::set<std::string> explicitNames;
    for(unsigned i=0;i<count;++i){
        mz_zip_archive_file_stat st{};
        if(!mz_zip_reader_file_stat(&a.zip,i,&st)||st.m_is_encrypted||!st.m_is_supported||
           (st.m_method!=0&&st.m_method!=8))return false;
        const unsigned mode=(st.m_external_attr>>16)&0170000;
        if(mode&&mode!=(st.m_is_directory?0040000u:0100000u))return false;
        if(st.m_external_attr&8u)return false;
        const unsigned len=mz_zip_reader_get_filename(&a.zip,i,nullptr,0);
        if(len<2||len>142)return false;
        char name[142]{};
        if(mz_zip_reader_get_filename(&a.zip,i,name,sizeof name)!=len||std::strlen(name)!=len-1)return false;
        std::string rel(name);
        if(st.m_is_directory&&rel.back()=='/')rel.pop_back();
        if(rel.empty()||rel.size()>140||rel.front()=='/'||rel.back()=='/'||rel.find('\\')!=std::string::npos)return false;
        const std::string key=lower(rel);
        if(!explicitNames.insert(key).second||key=="infinity-install.txt")return false;
        if(st.m_is_directory&&st.m_uncomp_size)return false;
        if(!st.m_is_directory){
            if(st.m_uncomp_size>MaxPackage||st.m_uncomp_size>MaxExpanded-expanded)return false;
            if(key.size()>=4&&key.substr(key.size()-4)==".xex"&&key!=launch)return false;
            if(key==launch){if(rel!=launch||st.m_uncomp_size<4096)return false;xexSize=st.m_uncomp_size;rel="default.xex";}
            expanded+=st.m_uncomp_size;
        }
        size_t begin=0;unsigned depth=0;
        for(;;){
            const size_t slash=rel.find('/',begin);
            const bool last=slash==std::string::npos;
            const std::string part=rel.substr(begin,last?std::string::npos:slash-begin);
            if(++depth>12||!FileWorkspace::ValidName(part))return false;
            // Only ASCII FATX names, independent of the active locale.
            for(unsigned char ch:part)if(ch>=128)return false;
            const std::string prefix=last?rel:rel.substr(0,slash);
            const bool dir=!last||st.m_is_directory;
            const std::string k=lower(prefix);
            auto old=nodes.find(k);
            if(old!=nodes.end()){
                if(old->second.name!=prefix||!old->second.directory||!dir)return false;
            }else{
                if(nodes.size()>=8192)return false;
                nodes.emplace(k,Node{prefix,dir,i,dir?0:st.m_uncomp_size});
            }
            if(last)break;
            begin=slash+1;
        }
    }
    return xexSize>0;
}
using Progress=std::function<bool(unsigned long long,unsigned long long)>;
bool digest(Reader& reader,const StoreItem& item,const Progress& progress,unsigned long long base,unsigned long long total){
    StoreSha256 sha;unsigned char buf[32768];unsigned long long pos=0;
    while(pos<item.bytes){
        const size_t n=static_cast<size_t>(std::min<unsigned long long>(sizeof buf,item.bytes-pos));
        if(readAt(&reader,pos,buf,n)!=n)return false;
        sha.Update(buf,n);pos+=n;
        if(!progress(base+pos,total))return false;
    }
    reader.input.clear();reader.input.seekg(0,std::ios::end);
    return reader.input.tellg()>=0&&static_cast<unsigned long long>(reader.input.tellg())==item.bytes&&sha.Finish()==item.sha256;
}
struct Output {
    int fd;unsigned long long limit,done,base,total;
    const Progress& progress;
};
size_t writeChunk(void* opaque,mz_uint64 offset,const void* data,size_t n){
    auto& o=*static_cast<Output*>(opaque);
    if(offset!=o.done||n>o.limit-o.done)return 0;
    size_t pos=0;auto* bytes=static_cast<const unsigned char*>(data);
    while(pos<n){
        const ssize_t wrote=write(o.fd,bytes+pos,n-pos);
        if(wrote<0&&errno==EINTR)continue;
        if(wrote<=0)return 0;pos+=static_cast<size_t>(wrote);
    }
    o.done+=n;return o.progress(o.base+o.done,o.total)?n:0;
}
bool dashboardPlan(const std::map<std::string,Node>& nodes,unsigned long long expanded,std::string& error){
    const auto required=[&](const char* key,unsigned long long min,unsigned long long max){
        auto it=nodes.find(key);return it!=nodes.end()&&!it->second.directory&&it->second.size>=min&&it->second.size<=max;
    };
    if(expanded>128ULL*1024*1024||!required("home.tga",18,8*1024*1024)||!required("cacert.pem",1024,1024*1024)||
       !required("menupreview/infinity-preview.txt",24,64)){error="Recursos obrigatorios da dashboard ausentes.";return false;}
    for(const auto& entry:nodes){
        const auto& key=entry.first;
        if(key=="version.txt"||key=="build-commit.txt"){
            if(!required(key.c_str(),1,key=="version.txt"?17:41)){error="Metadado da build invalido.";return false;}
            continue;
        }
        if(key=="default.xex"||key=="home.tga"||key=="cacert.pem"||key=="leia-me.txt"||key=="menupreview"||
           key=="menupreview/infinity-preview.txt"||key=="menupreview/userfiles"||key=="licenses"||key.compare(0,9,"licenses/")==0)continue;
        error="Arquivo inesperado no pacote de atualizacao.";return false;
    }
    return true;
}
bool dashboardIdentity(const std::string& folder,const StoreItem& item,const std::map<std::string,Node>& nodes,
    bool requireMetadata,std::string& error){
    auto reject=[&](const char* reason){error=reason;return false;};
    std::ifstream xex(FileWorkspace::Join(folder,"default.xex").c_str(),std::ios::binary);
    if(!XexLaunchCheck::Header(xex))return reject("default.xex invalido.");
    XboxExecutionInfo info{};
    // The standalone preview and the distributed FFmpeg-integrated dashboard
    // have distinct title IDs. Keep diagnostic and hardware-only IDs excluded.
    if(!ContentCatalog::ReadExecutionInfo(FileWorkspace::Join(folder,"default.xex"),info)||
       (info.titleId!=0x494E4633u&&info.titleId!=0x494E4635u))
        return reject("Title ID da dashboard divergente.");
    if(nodes.count("version.txt")!=nodes.count("build-commit.txt")||(requireMetadata&&!nodes.count("version.txt")))
        return reject("Metadados de versao/commit incompletos.");
    if(nodes.count("version.txt")){
        std::ifstream v(FileWorkspace::Join(folder,nodes.at("version.txt").name).c_str());
        std::ifstream c(FileWorkspace::Join(folder,nodes.at("build-commit.txt").name).c_str());
        std::string version,commit,extra;
        if(!std::getline(v,version)||std::getline(v,extra)||version!=item.version||
           !std::getline(c,commit)||std::getline(c,extra)||commit.size()!=40||
           commit.find_first_not_of("0123456789abcdef")!=std::string::npos||
           item.id!="infinity-"+commit.substr(0,12))return reject("Versao ou commit divergente.");
    }
    std::ifstream marker(FileWorkspace::Join(FileWorkspace::Join(folder,"MenuPreview"),"infinity-preview.txt").c_str());
    std::string line,extra;
    if(!std::getline(marker,line)||line!="INFINITY360-XSDK-PREVIEW"||std::getline(marker,extra))
        return reject("Marcador da dashboard invalido.");
    std::ifstream atlas(FileWorkspace::Join(folder,"home.tga").c_str(),std::ios::binary);
    unsigned char header[18];
    if(!atlas.read(reinterpret_cast<char*>(header),18)||header[1]!=0||header[2]!=10||header[16]!=32)
        return reject("Atlas TGA invalido.");
    return true;
}
struct CompareOutput {
    std::ifstream input;
    StoreSha256 sha;
    unsigned long long limit,done,base,total;
    const Progress& progress;
};
size_t compareChunk(void* opaque,mz_uint64 offset,const void* raw,size_t n){
    auto& out=*static_cast<CompareOutput*>(opaque);
    if(offset!=out.done||n>out.limit-out.done)return 0;
    const auto* bytes=static_cast<const unsigned char*>(raw);
    unsigned char buffer[16384];
    size_t pos=0;
    while(pos<n){
        const size_t take=std::min(sizeof buffer,n-pos);
        if(!out.input.read(reinterpret_cast<char*>(buffer),take)||std::memcmp(buffer,bytes+pos,take)!=0)return 0;
        out.sha.Update(buffer,take);pos+=take;
    }
    out.done+=n;
    return out.progress(out.base+out.done,out.total)?n:0;
}
bool compareInstalled(Archive& archive,const FileWorkspace& ws,const std::string& folder,const Node& node,
    unsigned long long base,unsigned long long total,const Progress& progress,std::string& hash){
    const auto path=FileWorkspace::Join(folder,node.name);
    if(!ws.CanReadPersonalFile(path))return false;
    CompareOutput out{std::ifstream(path.c_str(),std::ios::binary|std::ios::ate),StoreSha256(),node.size,0,base,total,progress};
    if(!out.input||out.input.tellg()<0||static_cast<unsigned long long>(out.input.tellg())!=node.size)return false;
    out.input.seekg(0);
    if(!mz_zip_reader_extract_to_callback(&archive.zip,node.index,compareChunk,&out,0)||out.done!=node.size||
       out.input.peek()!=std::char_traits<char>::eof())return false;
    hash=out.sha.Finish();return true;
}
int exclusive(const std::string& path){
    int flags=O_WRONLY|O_CREAT|O_EXCL;
#ifndef __XSDK__
    flags|=O_NOFOLLOW;
#endif
    return open(path.c_str(),flags,0600);
}
}
bool StoreInstallPackage(const FileWorkspace& ws,const StoreItem& item,const std::string& root,
    const Progress& progress,std::string& error){
    error.clear();
    auto reject=[&](const char* reason){error=reason;return false;};
    const bool dashboard=item.category=="dashboard";
    if(!progress)return reject("Operacao sem callback de progresso.");
    if(dashboard&&!DashboardUpdate::MatchesApproval(root,item))
        return reject("Manifesto de atualizacao ausente, alterado ou nao autorizado.");
    const std::string folder=StoreInstallPath::Folder(root,item);
    if(folder.empty()||item.bytes<4||item.bytes>MaxPackage||item.rights.empty()||
       item.sha256.size()!=64||item.sha256.find_first_not_of("0123456789abcdef")!=std::string::npos)
        return reject("Pacote autorizado invalido.");
    const auto personal=StoreStorage::Personal(root,item.storage);
    const auto source=dashboard?DashboardUpdate::PackagePath(ws,root,item):FileWorkspace::Join(FileWorkspace::Join(personal,"Store"),item.id+".pkg");
    if(source.empty()||!ws.CanReadPersonalFile(source))return reject("Pacote local indisponivel.");
    Reader r{std::ifstream(source.c_str(),std::ios::binary|std::ios::ate),item.bytes};
    if(!r.input||r.input.tellg()<0||static_cast<unsigned long long>(r.input.tellg())!=item.bytes)return reject("Tamanho divergente.");
    char magic[4];if(readAt(&r,0,magic,4)!=4)return reject("Pacote ilegivel.");
    if(std::memcmp(magic,"XEX2",4)==0){r.input.close();return StoreInstallXex(ws,item,root,progress,error);}
    if(std::memcmp(magic,"PK\003\004",4)!=0)return reject("Formato permitido: XEX2 ou ZIP.");
    std::ifstream flag(FileWorkspace::Join(root,"enable-store-install.txt").c_str());std::string marker;
    if(!std::getline(flag,marker)||marker!="ENABLE-STORE-INSTALL"||!ws.CanWrite(personal))
        return reject("Instalacao bloqueada: habilite escrita e instalador.");
    Archive a;
    if(!progress(0,1)||!a.Open(r))return reject("ZIP invalido ou limite de memoria.");
    std::map<std::string,Node> nodes;unsigned long long expanded=0,xexSize=0;
    if(!plan(a,nodes,expanded,xexSize,StoreLaunchAlias::Entry(item)))return reject("ZIP recusado: caminhos, duplicatas, tamanho ou executavel principal.");
    if(dashboard&&!dashboardPlan(nodes,expanded,error))return false;
    const unsigned long long total=item.bytes*2+expanded;
    if(!digest(r,item,progress,0,total))return reject("SHA-256 divergente ou cancelado.");
    const auto capacity=StorageInfo::Read(personal);
    if(!capacity.available||capacity.writableBytes<expanded+nodes.size()*65536ULL+(dashboard?32ULL:16ULL)*1024*1024)
        return reject("Espaco livre insuficiente.");
    const std::string category=StoreInstallPath::Category(item),parent=FileWorkspace::Join(personal,category);
    if(!ws.CanWrite(parent)&&!ws.Create(personal,category))return reject("Categoria indisponivel.");
    std::string stage;
    if(!ws.BeginDiscStage(parent,item.id,stage))return reject("Destino ja existe ou indisponivel.");
    std::vector<std::string> made;
    auto fail=[&](const char* reason){
        for(auto i=made.rbegin();i!=made.rend();++i){std::error_code ec;fs::remove(*i,ec);}
        std::error_code ec;fs::remove(stage,ec);error=reason;return false;
    };
    unsigned long long done=item.bytes;
    for(const auto& entry:nodes){
        const auto& node=entry.second;const std::string path=FileWorkspace::Join(stage,node.name);
        if(path.size()>240||!progress(done,total))return fail("Caminho invalido ou cancelado.");
        if(node.directory){
            std::error_code ec;if(!fs::create_directory(path,ec)||ec)return fail("Falha ao criar pasta.");
            made.push_back(path);continue;
        }
        const int fd=exclusive(path);
        if(fd<0)return fail("Falha ao criar arquivo exclusivo.");
        made.push_back(path);Output out{fd,node.size,0,done,total,progress};
        const bool extracted=mz_zip_reader_extract_to_callback(&a.zip,node.index,writeChunk,&out,0)!=0;
        const bool synced=fsync(fd)==0;const bool closed=close(fd)==0;
        if(!extracted||out.done!=node.size||!synced||!closed)return fail("Extracao/CRC/escrita invalida ou cancelada.");
        done+=node.size;
    }
    if(!digest(r,item,progress,done,total))return fail("Pacote alterado durante extracao ou cancelado.");
    if(dashboard){
        std::string reason;
        if(!dashboardIdentity(stage,item,nodes,false,reason))return fail(reason.c_str());
    }else{
        std::ifstream xex(FileWorkspace::Join(stage,"default.xex").c_str(),std::ios::binary);
        if(!XexLaunchCheck::Header(xex))return fail("default.xex invalido.");
    }
    if(dashboard){
        // The old dashboard remains untouched. Copy only the known current
        // profile schema into the fresh candidate and retain a sealed backup.
        if(!progress(total,total))return fail("Atualizacao cancelada antes do backup.");
        const std::string backup=FileWorkspace::Join(stage,"PreferenceBackup");
        const std::string candidateProfile=FileWorkspace::Join(stage,"MenuPreview");
        std::error_code ec;
        if(!fs::create_directory(backup,ec)||ec)return fail("Nao foi possivel criar backup de preferencias.");
        made.push_back(backup);
        for(const auto& name:infinity::dashboardPreferenceNames()){
            made.push_back(FileWorkspace::Join(backup,name));
            made.push_back(FileWorkspace::Join(candidateProfile,name));
        }
        made.push_back(FileWorkspace::Join(backup,"backup-complete.dat"));
        const std::string session=FileWorkspace::Join(candidateProfile,"enable-continuous-session.txt");
        made.push_back(session);
        if(!infinity::preserveDashboardSession(root,candidateProfile)||
           !infinity::backupDashboardProfile(root,backup)||
           !infinity::seedStagedDashboardProfile(backup,candidateProfile))
            return fail("Backup ou migracao de preferencias falhou; versao atual preservada.");
        if(!progress(total,total))return fail("Atualizacao cancelada apos backup.");
    }
    const std::string receipt=FileWorkspace::Join(stage,"infinity-install.txt");
    int fd=exclusive(receipt);
    if(fd<0)return fail("Falha ao criar registro de instalacao.");
    made.push_back(receipt);
    const std::string data=item.sha256+"\t"+std::to_string(xexSize)+"\n";
    const bool saved=write(fd,data.data(),data.size())==static_cast<ssize_t>(data.size());
    const bool synced=fsync(fd)==0;const bool closed=close(fd)==0;
    if(!saved||!synced||!closed)return fail("Falha ao gravar registro.");
    if(dashboard&&!DashboardUpdate::MatchesApproval(root,item))return fail("Manifesto alterado antes da publicacao.");
    if(!ws.PublishDiscStage(parent,stage,item.id))return fail("Falha ao publicar sem sobrescrever.");
    return true;
}

bool StoreInstallManaged(const FileWorkspace& ws,const StoreItem& item,const std::string& root,
    const Progress& progress,std::string& error){
    if(item.category=="dashboard")return StoreInstallPackage(ws,item,root,progress,error);
    StoreCatalog catalog(root);
    if(catalog.Installed(item)){error="Versao atual ja instalada.";return false;}
    std::string saved;
    if(catalog.InstalledFolder(item)){
        // Verify the new package before displacing an existing application.
        const auto source=FileWorkspace::Join(FileWorkspace::Join(StoreStorage::Personal(root,item.storage),"Store"),item.id+".pkg");
        if(!catalog.Staged(item)||!ws.CanReadPersonalFile(source)||item.bytes>MaxPackage){error="Novo pacote indisponivel.";return false;}
        Reader r{std::ifstream(source.c_str(),std::ios::binary),item.bytes};
        if(!r.input||!digest(r,item,progress,0,item.bytes)){error="Novo pacote divergente ou cancelado.";return false;}
        if(!catalog.ArchiveInstalled(item,saved)){error="Backup da versao anterior recusado.";return false;}
    }
    if(StoreInstallPackage(ws,item,root,progress,error))return true;
    if(!saved.empty()){
        // Restore precisely the directory displaced by this update.
        const auto active=StoreInstallPath::Folder(root,item);
        if(ws.MovePersonalExclusive(saved,active,true))error+=" | Versao anterior restaurada.";
        else error+=" | Backup preservado em StoreBackups; restauracao manual.";
    }
    return false;
}

bool StoreVerifyDashboardCandidate(const FileWorkspace& ws,const StoreItem& item,const std::string& root,
    const std::string& runningVersion,const Progress& progress,DashboardLaunchTicket& ticket,std::string& error){
    ticket={};error.clear();
    auto reject=[&](const char* why){error=why;return false;};
    if(!progress||!DashboardUpdate::Approved(root,item,runningVersion))return reject("Manifesto ou versao nao autorizada.");
    const auto folder=StoreInstallPath::Folder(root,item);
    const auto personal=StoreStorage::Personal(root,item.storage);
    if(folder.empty()||personal.empty()||!ws.CanBrowse(folder))return reject("Candidata indisponivel.");
    const auto source=DashboardUpdate::PackagePath(ws,root,item);
    if(source.empty()||!ws.CanReadPersonalFile(source))return reject("Mantenha o pacote ZIP original para verificar a candidata.");
    Reader reader{std::ifstream(source.c_str(),std::ios::binary|std::ios::ate),item.bytes};
    if(!reader.input||reader.input.tellg()<0||static_cast<unsigned long long>(reader.input.tellg())!=item.bytes)
        return reject("Tamanho do pacote divergente.");
    // Authenticate the local approval's SHA-256 before opening the archive.
    if(!digest(reader,item,[&](unsigned long long done,unsigned long long){return progress(done,item.bytes*2+128ULL*1024*1024);},0,item.bytes))return reject("SHA-256 do pacote divergente ou cancelado.");
    Archive archive;
    std::map<std::string,Node> nodes;unsigned long long expanded=0,xexSize=0;
    if(!archive.Open(reader)||!plan(archive,nodes,expanded,xexSize,"default.xex")||
       !dashboardPlan(nodes,expanded,error))return reject("Estrutura do pacote de atualizacao invalida.");
    if(!nodes.count("version.txt")||!nodes.count("build-commit.txt"))
        return reject("Pacote antigo sem identidade de build; abertura direta recusada.");
    const auto receipt=FileWorkspace::Join(folder,"infinity-install.txt");
    std::string recorded;
    if(!ws.CanReadPersonalFile(receipt)||!infinity::PreferenceBackupDetail::readFile(receipt,128,recorded)||
       recorded!=item.sha256+"\t"+std::to_string(xexSize)+"\n")
        return reject("Registro de instalacao divergente.");
    const auto backup=FileWorkspace::Join(folder,"PreferenceBackup");
    if(!ws.CanBrowse(backup)||!infinity::completedPreferenceBackup(backup,infinity::dashboardPreferenceNames()))
        return reject("Backup de preferencias ausente ou corrompido.");
    const auto total=item.bytes*2+expanded;
    unsigned long long done=item.bytes;
    std::string xexHash;
    for(const auto& entry:nodes){
        const auto& node=entry.second;
        if(node.directory)continue;
        std::string hash;
        if(!compareInstalled(archive,ws,folder,node,done,total,progress,hash))
            return reject("Arquivo instalado divergente ou verificacao cancelada.");
        done+=node.size;
        if(entry.first=="default.xex")xexHash=hash;
    }
    // Check the package again after every decompressed byte has been compared.
    if(!digest(reader,item,progress,item.bytes+expanded,total)||!DashboardUpdate::Approved(root,item,runningVersion))
        return reject("Pacote ou manifesto alterado durante verificacao.");
    if(!dashboardIdentity(folder,item,nodes,true,error)||xexHash.size()!=64)return false;
    ticket.path=FileWorkspace::Join(folder,"default.xex");ticket.bytes=xexSize;ticket.sha256=xexHash;
    return true;
}

bool StoreConfirmDashboardCandidate(const FileWorkspace& ws,const StoreItem& item,const std::string& root,
    const std::string& runningVersion,const DashboardLaunchTicket& ticket,const Progress& progress,std::string& error){
    error.clear();
    const auto folder=StoreInstallPath::Folder(root,item);
    if(!progress||folder.empty()||!DashboardUpdate::Approved(root,item,runningVersion)||
       ticket.path!=FileWorkspace::Join(folder,"default.xex")||ticket.bytes<4096||
       ticket.bytes>128ULL*1024*1024||ticket.sha256.size()!=64||
       !ws.CanReadPersonalFile(ticket.path)){error="Identidade da candidata ou permissao alterada.";return false;}
    Reader input{std::ifstream(ticket.path.c_str(),std::ios::binary|std::ios::ate),ticket.bytes};
    StoreItem expected;expected.bytes=ticket.bytes;expected.sha256=ticket.sha256;
    if(!input.input||input.input.tellg()<0||static_cast<unsigned long long>(input.input.tellg())!=ticket.bytes||
       !digest(input,expected,progress,0,ticket.bytes)||!DashboardUpdate::Approved(root,item,runningVersion)){
        error="Executavel alterado ou verificacao cancelada.";return false;
    }
    return true;
}
