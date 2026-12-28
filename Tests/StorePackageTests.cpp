#include "StoreSourceDirectory.h"
#include "StoreHostPolicy.h"
#include "StorePackage.h"
#include "DashboardOnlineApproval.h"
#include "StoreLaunchAlias.h"
#include "StoreStorage.h"
#include "StoreDownloadHistory.h"
#include "TransferRate.h"
#include "DiscInstaller.h"
#include <cassert>
#include <filesystem>
#include <fstream>
namespace fs=std::filesystem;
int main(int argc,char** argv){
    if(argc==2){
        const auto src=fs::path(argv[1])/"Platform/Xbox360/StoreDefaults";
        const auto destination=fs::temp_directory_path()/"infinity-store-defaults-test";
        fs::remove_all(destination);fs::create_directories(destination/"StoreCatalogs");
        for(const auto* name:{"aurorax-store.tsv","infinity360-providers.tsv","infinity360-store-hosts.txt"})
            fs::copy_file(src/name,destination/name);
        for(const auto& entry:fs::directory_iterator(src/"Catalogs"))
            fs::copy_file(entry.path(),destination/"StoreCatalogs"/entry.path().filename());
        StoreCatalog packaged(destination.string()+"/");
        assert(packaged.Load()&&packaged.ProvidersValid()&&packaged.Providers().size()==3&&packaged.Items().size()==12);
        for(const auto& p:packaged.Providers())assert(p.cached&&p.bundled&&p.items>0);
        for(const auto& i:packaged.Items())assert(StoreHostPolicy::Allowed(i.url,destination.string()+"/"));
        fs::remove_all(destination);
    }
    {
        StoreItem item{};item.id="swanstation";item.category="emulator";item.sha256="9eae76effddb10a1c1b4c7e5f852b64018842b01eea7c00a3c31c993a51a0d25";
        assert(StoreLaunchAlias::Entry(item)=="swanstation.xex");
        item.provider="remote";assert(StoreLaunchAlias::Entry(item)=="default.xex");
        item.provider.clear();item.sha256[0]='0';assert(StoreLaunchAlias::Entry(item)=="default.xex");
    }
    TransferRate rate;
    assert(rate.Sample(500,4500,100)); // resume at 500 bytes
    assert(rate.BytesPerSecond()==0);
    assert(!rate.Sample(1000,4500,500));
    assert(rate.Sample(1500,4500,1100));
    assert(rate.BytesPerSecond()==1000&&rate.RemainingSeconds(1500,4500)==3);
    assert(rate.Sample(1500,4500,2100)&&rate.BytesPerSecond()==0);
    assert(rate.Sample(0,4500,3100)&&rate.BytesPerSecond()==0);
    assert(rate.Sample(1000,4500,4100)&&rate.BytesPerSecond()==1000);
    assert(rate.Sample(1000,9000,4200)&&rate.BytesPerSecond()==0);
    rate.Reset();assert(rate.BytesPerSecond()==0);

    StoreSha256 empty;assert(empty.Finish()=="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    StoreSha256 abc;abc.Update((const unsigned char*)"a",1);abc.Update((const unsigned char*)"bc",2);
    const std::string digest="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
    assert(abc.Finish()==digest);
    StoreSha256 million;std::string block(1000,'a');
    for(int i=0;i<1000;++i)million.Update((const unsigned char*)block.data(),block.size());
    assert(million.Finish()=="cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
    fs::path root=fs::temp_directory_path()/"infinity-store-package-test";
    fs::remove_all(root);fs::create_directories(root);
    std::string base=root.string()+"/";
    FileWorkspace workspace(base);StorePackage out(workspace);
    StoreItem item;item.id="demo";item.bytes=3;item.sha256=digest;item.url="https://example.org/demo";
    assert(!StoreNativeSource(item,base));
    {std::ofstream f(root/"infinity360-store-hosts.txt");f<<"example.org\n";}
    assert(StoreNativeSource(item,base));
    {std::ofstream hosts(root/"infinity360-store-hosts.txt",std::ios::app);hosts<<"github.com\nrelease-assets.githubusercontent.com\nobjects.githubusercontent.com\n";}
    const std::string release="https://github.com/owner/app/releases/download/v1/app.zip";
    assert(StoreHostPolicy::ReleaseRedirect(release,"https://release-assets.githubusercontent.com/a?sig=1",base));
    assert(!StoreHostPolicy::ReleaseRedirect(release,"https://example.org/a",base));
    assert(!StoreHostPolicy::ReleaseRedirect(release,"http://release-assets.githubusercontent.com/a",base));
    assert(!StoreHostPolicy::ReleaseRedirect("https://github.com/owner/app","https://release-assets.githubusercontent.com/a",base));
    item.url="https://other.example/demo";assert(!StoreNativeSource(item,base));
    std::ofstream(root/"infinity360-store-network.txt")<<"OPEN\r\n";
    assert(StoreNativeSource(item,base));
    assert(StoreHostPolicy::Allowed("https://cdn.example:8443/a",base));
    assert(!StoreHostPolicy::Allowed("http://cdn.example/a",base));
    assert(!StoreHostPolicy::Allowed("https://cdn.example/a#x",base));
    assert(!StoreHostPolicy::Allowed("https://cdn.example:99999/a",base));
    assert(!StoreHostPolicy::ReleaseRedirect(release,"https://other.example/a",base));
    std::ofstream(root/"infinity360-store-network.txt")<<"RESTRICTED";
    assert(!StoreNativeSource(item,base));
    assert(out.Begin(item,base));assert(out.Write((const unsigned char*)"bad",3));assert(!out.Finish());
    assert(!fs::exists(root/"UserFiles/Store/demo.pkg"));
    assert(out.Begin(item,base));assert(out.Write((const unsigned char*)"abc",3));assert(out.Finish());
    assert(fs::file_size(root/"UserFiles/Store/demo.pkg")==3);
    StoreCatalog cat(base);assert(cat.Progress(item).state==StoreProgress::NativeVerified);
    assert(!cat.Requested(item));assert(cat.ListedDownload(item));
    StoreItem unknown=item;unknown.id="unknown";assert(!cat.ListedDownload(unknown));
    assert(cat.Load()==false); // missing catalog, but requests storage is initialized
    fs::create_directories(root/"Andromeda");
    {std::ofstream f(root/"Andromeda/Xbox360Games.txt");f<<"NEXUS_CATALOG_V3\n0|123|12345678|Example title\n0|124|12345678|Duplicate\n";}
    {StoreCatalog imported(base);assert(imported.Load());assert(imported.Items().size()==1);assert(imported.Items()[0].titleId==0x12345678);assert(imported.Items()[0].url.empty());assert(!imported.QueueNative(imported.Items()[0]));}
    {std::ofstream f(root/"Andromeda/GodGames.txt");f<<"NEXUS_GOD_V1\n1|12345678|Duplicate across formats\n2|12345679|GOD title\n";}
    {std::ofstream f(root/"Andromeda/ClassicGames.txt");f<<"NEXUS_CLASSIC_ISO_V1\n1234567890ABCDEF|Classic title|123|ignored|ignored|ignored\n";}
    {std::ofstream f(root/"Andromeda/Games.txt");f<<"NEXUS_GAMES_V1\n1234567A|Game title|ignored|ignored|ignored\n";}
    {StoreCatalog imported(base);assert(imported.Load());assert(imported.Items().size()==4);for(const auto& e:imported.Items())assert(e.url.empty()&&e.sha256.empty());}
    fs::remove_all(root/"Andromeda");
    assert(cat.Request(unknown));assert(cat.ListedDownload(unknown));
    assert(cat.Cancel(unknown));assert(!cat.ListedDownload(unknown));
    assert(!out.Begin(item,base));
    item.id="cancel";assert(out.Begin(item,base));assert(out.Write((const unsigned char*)"a",1));out.Cancel();
    assert(!fs::exists(root/"UserFiles/Store/cancel.pkg"));
    item.id="race";assert(out.Begin(item,base));assert(out.Write((const unsigned char*)"abc",3));
    {std::ofstream f(root/"UserFiles/Store/race.pkg");f<<"original";}
    assert(!out.Finish());assert(fs::file_size(root/"UserFiles/Store/race.pkg")==8);
    for(auto& entry:fs::directory_iterator(root/"UserFiles/Store"))assert(entry.path().extension()!=".part");
#ifndef _WIN32
    item.id="resume";
    {StorePackage first(workspace);assert(first.Begin(item,base,true));assert(first.Write((const unsigned char*)"a",1));assert(first.Pause());}
    assert(cat.Progress(item).state==StoreProgress::NativePaused);
    assert(cat.Progress(item).received==1);assert(cat.ListedDownload(item));
    {StorePackage resumed(workspace);assert(resumed.Begin(item,base,true));assert(resumed.Done()==1);assert(resumed.Write((const unsigned char*)"bc",2));assert(resumed.Finish());}
    assert(cat.Progress(item).state==StoreProgress::NativeVerified);
    item.id="resume-bad";
    {StorePackage first(workspace);assert(first.Begin(item,base,true));assert(first.Write((const unsigned char*)"x",1));assert(first.Pause());}
    {StorePackage resumed(workspace);assert(resumed.Begin(item,base,true));assert(resumed.Write((const unsigned char*)"bc",2));assert(!resumed.Finish());}
    assert(!cat.Staged(item));assert(!cat.ListedDownload(item));
    item.id="discard";
    {StorePackage first(workspace);assert(first.Begin(item,base,true));assert(first.Write((const unsigned char*)"a",1));assert(first.Pause());}
    assert(cat.DiscardPartial(item));assert(!cat.ListedDownload(item));
#endif
    // The native queue is independent of the PC request queue, ordered and
    // keyed by exact catalog identity. Reload does not auto-start downloads.
    StoreItem one=item;one.id="first";one.url="https://example.org/first";
    StoreItem two=one;two.id="second";
    {std::ofstream catalog(root/"aurorax-store.tsv");
     for(const auto& q:{one,two})catalog<<q.id<<"\thomebrew\tTest\t1\t3\t"<<q.sha256<<"\t"<<q.url<<"\tfixture\n";}
    assert(cat.Load());assert(cat.QueueNative(two));assert(cat.QueueNative(one));assert(cat.QueueNative(two));
    assert(!cat.Requested(two));assert(cat.ListedDownload(two));
    StoreCatalog reloaded(base);assert(reloaded.Load());
    assert(reloaded.Storage().empty());assert(!reloaded.SelectStorage("../escape"));assert(!reloaded.SelectStorage("usb0"));
    assert(StoreStorage::Queue(base,"usb0")!=StoreStorage::Queue(base,"hdd"));
    StoreItem wrongVolume=one;wrongVolume.storage="usb0";assert(!reloaded.QueueNative(wrongVolume)&&!reloaded.NativeQueued(wrongVolume));assert(!reloaded.Staged(wrongVolume));
    auto ordered=reloaded.NativeQueue();assert(ordered.size()==2);
    assert(reloaded.Items()[ordered[0]].id=="second");
    assert(reloaded.Items()[ordered[1]].id=="first");
    auto summary=reloaded.QueueSummary();assert(summary.queued==2&&summary.remaining==6&&summary.unavailable==0);
    assert(reloaded.PrioritizeNative(one));assert(reloaded.PrioritizeNative(one));
    assert(!reloaded.PrioritizeNative(item)); // unrelated identity
    StoreCatalog prioritized(base);assert(prioritized.Load());
    ordered=prioritized.NativeQueue();assert(ordered.size()==2&&prioritized.Items()[ordered[0]].id=="first");
    assert(reloaded.Load());
    assert(reloaded.RemoveNative(two));assert(!reloaded.NativeQueued(two));assert(reloaded.NativeQueued(one));
    StoreItem changed=one;changed.sha256=std::string(64,'f');assert(!reloaded.NativeQueued(changed));
    {std::ofstream broken(root/"infinity360-native-queue.tsv");broken<<"malformed\n";}
    assert(reloaded.Load());assert(!reloaded.NativeQueueValid());assert(!reloaded.QueueNative(two));assert(!reloaded.PrioritizeNative(two));
#ifndef _WIN32
    // Synthetic structural XEX fixture: no executable payload, never launched.
    std::string fixture(8192,'\0');
    fixture.replace(0,4,"XEX2");fixture[10]=16;fixture[19]=32;
    StoreItem app=one;app.id="installer";app.category="homebrew";app.bytes=fixture.size();app.rights="test fixture";
    StoreSha256 appHash;appHash.Update(reinterpret_cast<const unsigned char*>(fixture.data()),fixture.size());app.sha256=appHash.Finish();
    {std::ofstream file(root/"UserFiles/Store/installer.pkg",std::ios::binary);file.write(fixture.data(),fixture.size());}
    const auto go=[](unsigned long long,unsigned long long){return true;};
    std::string error;
    assert(!StoreInstallXex(workspace,app,base,go,error));
    {std::ofstream flag(root/"enable-store-install.txt");flag<<"ENABLE-STORE-INSTALL\n";}
    auto denied=app;denied.category="game";assert(!StoreInstallXex(workspace,denied,base,go,error));
    auto wrong=app;wrong.sha256=std::string(64,'0');assert(!StoreInstallXex(workspace,wrong,base,go,error));
    assert(!cat.Installed(app));
    assert(!StoreInstallXex(workspace,app,base,[](unsigned long long,unsigned long long){return false;},error));
    assert(!cat.Installed(app));
    assert(StoreInstallXex(workspace,app,base,go,error));assert(cat.Installed(app));
    assert(!StoreInstallXex(workspace,app,base,go,error));
    assert(fs::file_size(root/"UserFiles/Homebrew/installer/default.xex")==app.bytes);
    assert(fs::exists(root/"UserFiles/Store/installer.pkg"));
#endif
#if defined(__linux__) && !defined(__XSDK__)
    // Host fixture for the exposed DVD filesystem. Never uses a real game.
    fs::create_directories(root/"disc"/"data");
    auto put=[&](size_t at,unsigned value){for(int i=3;i>=0;--i){fixture[at+i]=static_cast<char>(value&255);value>>=8;}};
    put(20,1);put(24,0x00040006);put(28,64);put(64,0x11223344);put(76,0x494E4635);
    fixture[82]=1;fixture[83]=1;
    {std::ofstream file(root/"disc/default.xex",std::ios::binary);file.write(fixture.data(),fixture.size());}
    std::ofstream(root/"disc/data/resource.bin",std::ios::binary)<<"disc fixture";
    std::string installed;
    assert(!InstallDiscFiles(workspace,base,(root/"disc").string(),base,go,installed,error));
    {std::ofstream marker(root/"enable-dvd-install.txt");marker<<"ENABLE-DVD-INSTALL\n";}
    assert(!InstallDiscFiles(workspace,base,(root/"disc").string(),base,[](unsigned long long,unsigned long long){return false;},installed,error));
    unsigned scans=0;
    assert(!InstallDiscFiles(workspace,base,(root/"disc").string(),base,[&](unsigned long long,unsigned long long){return ++scans<3;},installed,error));
    XboxExecutionInfo expected{};
    assert(ContentCatalog::ReadExecutionInfo((root/"disc/default.xex").string(),expected));
    XboxExecutionInfo wrongDisc=expected;wrongDisc.discNumber=2;
    assert(!DiscIdentity::Same(expected,wrongDisc));
    assert(!InstallDiscFiles(workspace,base,(root/"disc").string(),base,go,installed,error,&wrongDisc));
    assert(InstallDiscFiles(workspace,base,(root/"disc").string(),base,go,installed,error,&expected));
    assert(fs::file_size(fs::path(installed)/"default.xex")==fixture.size());
    assert(fs::file_size(fs::path(installed)/"data/resource.bin")==12);
    assert(!InstallDiscFiles(workspace,base,(root/"disc").string(),base,go,installed,error));
#endif
    // Isolate the new provider scenario from the deliberately malformed queue fixture.
    fs::remove(root/"infinity360-native-queue.tsv");
    fs::remove(root/"infinity360-native-queue.tsv.bak");
    // Pinned remote snapshots: exact digest, namespace, offline reload, tamper detection.
    const std::string catalogRow="demo\thomebrew\tRemote Demo\t1\t3\t"+digest+"\thttps://example.org/demo\tAuthorized fixture\n";
    StoreSha256 pin;pin.Update(reinterpret_cast<const unsigned char*>(catalogRow.data()),catalogRow.size());
    const std::string pinned=pin.Finish();
    {std::ofstream config(root/"infinity360-providers.tsv");
     config<<"test\tTest provider\thttps://example.org:8443/catalog.tsv\t"<<catalogRow.size()<<"\t"<<pinned<<"\n";}
    StoreCatalog remote(base);assert(remote.Load());assert(remote.Providers().size()==1);
    StoreProvider provider=remote.Providers()[0];assert(!provider.cached);
    const auto sources=StoreSourceDirectory::Rows(remote.Providers());
    assert(sources.size()==7&&sources[0].id=="*"&&sources[1].id.empty());
    assert(sources[3].id=="series360"&&sources[3].provider==-1&&sources[6].id=="test"&&sources[6].provider==0);
    std::string providerError;
    assert(!remote.ImportProvider(provider,catalogRow+"x",providerError));
    assert(remote.ImportProvider(provider,catalogRow,providerError));
    assert(remote.Providers()[0].cached&&remote.Providers()[0].items==1);
    StoreItem entry=remote.Items().back();assert(entry.id=="test-demo"&&entry.provider=="test");
    assert(StoreSourceDirectory::Matches("*",entry)&&StoreSourceDirectory::Matches("test",entry));
    assert(!StoreSourceDirectory::Matches("",entry)&&!StoreSourceDirectory::Matches("andromeda",entry));
    assert(!remote.Request(entry));assert(remote.QueueNative(entry));
    StoreCatalog offline(base);assert(offline.Load());assert(offline.Providers()[0].cached);
    {std::ofstream corrupt(root/"UserFiles/StoreCatalogs/test.tsv");corrupt<<catalogRow<<"x";}
    assert(offline.Load());assert(!offline.Providers()[0].cached);
    assert(offline.ImportProvider(provider,catalogRow,providerError));
    {std::ofstream revoke(root/"infinity360-providers.tsv");revoke<<"# removed\n";}
    assert(!offline.ImportProvider(provider,catalogRow,providerError));
    assert(offline.Load());assert(offline.Providers().empty());
    assert(offline.OrphanNativeCount()==1);assert(offline.PruneOrphanNative());assert(offline.OrphanNativeCount()==0);
    assert(offline.Load());assert(offline.OrphanNativeCount()==0);
    // Review ticket binds both the import and existing config; detach preserves cache.
    const auto import=root/"UserFiles/StoreCatalogs/providers-import.tsv";
    const auto writeImport=[&](const std::string& name){
        std::ofstream f(import);f<<"test\t"<<name<<"\thttps://example.org/catalog.tsv\t"<<catalogRow.size()<<"\t"<<pinned<<"\n";
    };
    writeImport("Reviewed source");std::vector<StoreProvider> review;std::string ticket;
    assert(offline.PreviewProviders(review,ticket,providerError)&&review.size()==1&&ticket.size()==64);
    writeImport("Modified source");
    assert(!offline.ConfirmProviders(ticket,providerError));
    writeImport("Reviewed source");assert(offline.PreviewProviders(review,ticket,providerError));
    assert(offline.ConfirmProviders(ticket,providerError));assert(offline.Providers().size()==1&&offline.Providers()[0].cached);
    const auto detach=offline.Providers()[0];
    assert(offline.DetachProvider(detach,providerError));assert(offline.Providers().empty());
    assert(fs::exists(root/"UserFiles/StoreCatalogs/test.tsv"));assert(!offline.DetachProvider(detach,providerError));
    {std::ofstream f(import);f<<"bad\tInsecure\thttp://example.org/catalog.tsv\t1\t"<<pinned<<"\n";}
    assert(!offline.PreviewProviders(review,ticket,providerError));
    // Factory snapshots are recognized offline, but never bypass personal revocation or pins.
    {
        const auto isolated=root/"bundled";fs::create_directories(isolated/"StoreCatalogs");
        fs::create_directories(isolated/"UserFiles/StoreCatalogs");
        const auto bundledBase=isolated.string()+"/";
        {std::ofstream config(isolated/"infinity360-providers.tsv");
         config<<"test\tPackaged fixture\thttps://example.org/catalog.tsv\t"<<catalogRow.size()<<"\t"<<pinned<<"\n";}
        {std::ofstream seed(isolated/"StoreCatalogs/test.tsv",std::ios::binary);seed<<catalogRow;}
        StoreCatalog shipped(bundledBase);assert(shipped.Load()&&shipped.Providers().size()==1);
        assert(shipped.Providers()[0].cached&&shipped.Providers()[0].bundled&&shipped.Items().size()==1);
        assert(shipped.Items()[0].id=="test-demo"&&StoreSourceDirectory::Matches("test",shipped.Items()[0]));
        {std::ofstream badSeed(isolated/"StoreCatalogs/test.tsv",std::ios::app);badSeed<<"x";}
        assert(shipped.Load()&&!shipped.Providers()[0].cached&&shipped.Items().empty());
        {std::ofstream seed(isolated/"StoreCatalogs/test.tsv",std::ios::binary|std::ios::trunc);seed<<catalogRow;}
        assert(shipped.Load()&&shipped.Providers()[0].bundled);
        assert(shipped.ImportProvider(shipped.Providers()[0],catalogRow,providerError));
        assert(!shipped.Providers()[0].bundled&&shipped.Providers()[0].cached);
        {std::ofstream badCache(isolated/"UserFiles/StoreCatalogs/test.tsv",std::ios::app);badCache<<"x";}
        assert(shipped.Load()&&shipped.Providers()[0].bundled);
        assert(shipped.DetachProvider(shipped.Providers()[0],providerError));
        assert(shipped.Providers().empty()&&shipped.Items().empty());
        assert(fs::exists(isolated/"StoreCatalogs/test.tsv"));
        // Without a user import, a deliberate review restores the packaged catalog.
        assert(shipped.PreviewProviders(review,ticket,providerError)&&review.size()==1);
        assert(shipped.ConfirmProviders(ticket,providerError)&&shipped.Providers()[0].bundled);
        {std::ofstream config(isolated/"UserFiles/StoreCatalogs/providers-config.tsv");
         config<<"test\tChanged pin\thttps://example.org/catalog.tsv\t"<<catalogRow.size()<<"\t"<<std::string(64,'a')<<"\n";}
        assert(shipped.Load()&&!shipped.Providers()[0].cached&&shipped.Items().empty());
        // An invalid explicitly supplied import must not silently restore the factory catalog.
        {std::ofstream invalid(isolated/"UserFiles/StoreCatalogs/providers-import.tsv");invalid<<"invalid";}
        assert(!shipped.PreviewProviders(review,ticket,providerError));
    }
    // Durable history including local destination, paused, failed and verified.
    std::vector<StoreDownloadHistory::Entry> attempts={{"Demo","",true,"verified"},{"Demo","hdd",false,"paused"},{"Offline","",false,"failed"}},loaded;
    assert(StoreDownloadHistory::Save(base,attempts));
    assert(StoreDownloadHistory::Load(base,loaded)&&loaded.size()==3&&loaded[1].status=="paused"&&loaded[2].name=="Offline");
    assert(!StoreDownloadHistory::Save(base,{{"bad\nline","",false,"failed"}}));
    {std::ofstream corrupt(StoreDownloadHistory::Path(base),std::ios::app);corrupt<<"bad\n";}
    assert(!StoreDownloadHistory::Load(base,loaded)&&loaded.empty());

#if defined(__linux__)
    // A release must be official and explicitly enabled; online approval is
    // separate from the manual manifest and durable across UI reload/backup.
    StoreItem dashboard;
    const std::string releaseBytes(4096,'z');StoreSha256 releaseHash;
    releaseHash.Update(reinterpret_cast<const unsigned char*>(releaseBytes.data()),releaseBytes.size());
    const auto releaseDigest=releaseHash.Finish();
    const std::string manual="infinity-0123456789ab\t0.3.99\t4096\t"+releaseDigest+"\n";
    assert(DashboardUpdate::Parse(manual,dashboard));
    dashboard.url=DashboardReleaseSource::Asset(dashboard);
    assert(!out.Begin(dashboard,base,true));
    std::ofstream(root/"enable-dashboard-update.txt")<<"ENABLE-DASHBOARD-UPDATE\n";
    auto invalid=dashboard;invalid.url="https://other.example/file.pkg";
    assert(!out.Begin(invalid,base,true));
    assert(out.Begin(dashboard,base,true));
    assert(out.Write(reinterpret_cast<const unsigned char*>(releaseBytes.data()),2048));
    assert(out.Pause());
    assert(out.Begin(dashboard,base,true)&&out.Done()==2048);
    assert(out.Write(reinterpret_cast<const unsigned char*>(releaseBytes.data()+2048),2048)&&out.Finish());
    assert(!DashboardUpdate::MatchesApproval(base,dashboard));
    assert(DashboardOnlineApproval::Save(workspace,base,dashboard));
    assert(DashboardUpdate::MatchesApproval(base,dashboard));
    const auto approval=DashboardUpdate::OnlinePath(base,"");
    std::ofstream(root/"infinity360-update.tsv")<<manual;
    auto newer=dashboard;newer.id="infinity-123456789abc";newer.version="0.3.100";newer.url=DashboardReleaseSource::Asset(newer);
    assert(out.Begin(newer,base,true)&&out.Write(reinterpret_cast<const unsigned char*>(releaseBytes.data()),4096)&&out.Finish());
    assert(DashboardOnlineApproval::Save(workspace,base,newer));
    assert(!DashboardOnlineApproval::Save(workspace,base,dashboard));
    StoreItem read;assert(DashboardUpdate::Read(base,read)&&DashboardUpdate::SameRelease(dashboard,read));
    assert(DashboardUpdate::ReadOnline(base,"",read)&&DashboardUpdate::SameRelease(newer,read));
    fs::rename(approval,approval+".bak"); // interruption between renames
    assert(DashboardUpdate::ReadOnline(base,"",read)&&DashboardUpdate::SameRelease(newer,read));
    assert(DashboardUpdate::MatchesApproval(base,newer));
    fs::remove(root/"enable-dashboard-update.txt");
    assert(!DashboardUpdate::MatchesApproval(base,newer));
#endif
    fs::remove_all(root);
}
