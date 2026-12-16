#include "StoreZipInstaller.h"
#include "DashboardUpdate.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
int main(int argc,char** argv){
    if(argc!=5)return 2;
    namespace fs=std::filesystem;
    const std::string root=std::string(argv[1])+"/";
    StoreItem item{};item.id="fixture";item.category="homebrew";item.rights="synthetic test";item.sha256=argv[2];
    item.bytes=fs::file_size(fs::path(root)/"UserFiles/Store/fixture.pkg");
    FileWorkspace workspace(root);
    const bool expected=std::string(argv[3])=="ok",cancel=std::string(argv[4])=="cancel";
    const bool dashboard=std::string(argv[4])=="dashboard";
    if(dashboard){
        assert(DashboardUpdate::Read(root,item));
        assert(item.category=="dashboard");
    }
    std::string error;
    bool success=StoreInstallPackage(workspace,item,root,[&](unsigned long long done,unsigned long long total){return !cancel||done<total/2;},error);
    if(success!=expected){std::cerr<<error;return 1;}
    StoreCatalog cat(root);
    if(dashboard){
        assert(cat.Installed(item)==expected);
        if(expected){
            const auto installed=fs::path(root)/"UserFiles/DashboardVersions"/item.id;
            const auto always=[](auto,auto){return true;};
            assert(!StoreInstallManaged(workspace,item,root,always,error));
            DashboardLaunchTicket ticket;
            const bool metadata=fs::exists(installed/"VERSION.txt")&&fs::exists(installed/"BUILD-COMMIT.txt");
            assert(StoreVerifyDashboardCandidate(workspace,item,root,"0.0.1",always,ticket,error)==metadata);
            if(metadata){
                assert(ticket.path==(installed/"default.xex").string()&&ticket.sha256.size()==64);
                assert(StoreConfirmDashboardCandidate(workspace,item,root,"0.0.1",ticket,always,error));
                assert(!StoreConfirmDashboardCandidate(workspace,item,root,item.version,ticket,always,error));
                const auto original=ticket;
                auto flip=[](const fs::path& path,std::streamoff at){
                    std::fstream f(path,std::ios::in|std::ios::out|std::ios::binary);
                    f.seekg(at);char b=0;assert(f.get(b));f.seekp(at);f.put(static_cast<char>(b^1));f.close();assert(f);
                };
                const auto verifyFails=[&](){
                    DashboardLaunchTicket rejected=original;
                    assert(!StoreVerifyDashboardCandidate(workspace,item,root,"0.0.1",always,rejected,error));
                    assert(rejected.path.empty()&&rejected.sha256.empty());
                };
                // Same-size corruption anywhere in the executable must fail.
                flip(installed/"default.xex",4097);verifyFails();
                assert(!StoreConfirmDashboardCandidate(workspace,item,root,"0.0.1",original,always,error));
                flip(installed/"default.xex",4097);
                // Immutable assets, identity and receipt must also match.
                for(const auto& path:{installed/"home.tga",installed/"cacert.pem",installed/"VERSION.txt",installed/"BUILD-COMMIT.txt",installed/"infinity-install.txt",installed/"PreferenceBackup/backup-complete.dat"}){
                    flip(path,0);verifyFails();flip(path,0);
                }
                const auto pkg=fs::path(DashboardUpdate::PackagePath(workspace,root,item));
                flip(pkg,100);verifyFails();flip(pkg,100);
                const auto manifest=fs::path(root)/"infinity360-update.tsv";
                flip(manifest,0);verifyFails();
                assert(!StoreConfirmDashboardCandidate(workspace,item,root,"0.0.1",original,always,error));flip(manifest,0);
                auto wrong=original;wrong.path=FileWorkspace::Join(root,"default.xex");
                assert(!StoreConfirmDashboardCandidate(workspace,item,root,"0.0.1",wrong,always,error));
                assert(!StoreVerifyDashboardCandidate(workspace,item,root,"0.0.1",[](auto,auto){return false;},ticket,error));
                assert(StoreVerifyDashboardCandidate(workspace,item,root,"0.0.1",always,ticket,error));
                const auto marker=fs::path(root)/"enable-dashboard-update.txt";
                fs::remove(marker);verifyFails();
                assert(!StoreConfirmDashboardCandidate(workspace,item,root,"0.0.1",ticket,always,error));
                std::ofstream(marker)<<"ENABLE-DASHBOARD-UPDATE\n";
                assert(StoreConfirmDashboardCandidate(workspace,item,root,"0.0.1",ticket,always,error));
            }
        }
        return 0;
    }
    if(expected){
        assert(cat.Installed(item));
        assert(fs::exists(fs::path(root)/"UserFiles/Homebrew/fixture/data/resource.bin"));
        assert(!StoreInstallPackage(workspace,item,root,[](auto,auto){return true;},error));
        const auto installed=fs::path(root)/"UserFiles/Homebrew/fixture";
        std::ofstream(installed/"user-settings.ini")<<"keep me";
        std::string saved;
        assert(cat.ArchiveInstalled(item,saved));assert(!fs::exists(installed));
        assert(fs::exists(fs::path(saved)/"user-settings.ini"));assert(cat.BackupAvailable(item));
        assert(cat.RestoreInstalled(item,error));assert(fs::exists(installed/"user-settings.ini"));
        // Same-size stale catalog is not current when install receipt differs.
        StoreItem newer=item;newer.sha256=std::string(64,'0');
        assert(!cat.Installed(newer));assert(cat.InstalledFolder(newer));
        assert(!StoreInstallManaged(workspace,newer,root,[](auto,auto){return true;},error));
        assert(fs::exists(installed/"user-settings.ini"));
        // Restore an archived version over another active folder, keeping both.
        assert(cat.ArchiveInstalled(item,saved));
        assert(StoreInstallPackage(workspace,item,root,[](auto,auto){return true;},error));
        assert(!fs::exists(installed/"user-settings.ini"));
        assert(cat.RestoreInstalled(item,error));assert(fs::exists(installed/"user-settings.ini"));
        assert(cat.BackupAvailable(item));
        assert(cat.ArchivePackage(item,saved));
        assert(!cat.PackagePresent(item));assert(fs::exists(saved));
    }else assert(!cat.Installed(item));
    for(auto& entry:fs::recursive_directory_iterator(root))assert(entry.path().filename().string().find("AXCOPY-DISC-")!=0);
    return 0;
}
