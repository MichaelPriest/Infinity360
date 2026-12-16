#pragma once
#include "StorePackage.h"
// XEX or bounded ZIP package containing exactly one root default.xex.
bool StoreInstallPackage(const FileWorkspace& workspace,const StoreItem& item,const std::string& root,
    const std::function<bool(unsigned long long,unsigned long long)>& progress,std::string& error);

// A confirmed update preserves the complete old application, restores it on
// a failed install when possible, and never deletes archived versions.
bool StoreInstallManaged(const FileWorkspace& workspace,const StoreItem& item,const std::string& root,
    const std::function<bool(unsigned long long,unsigned long long)>& progress,std::string& error);

// A direct-launch ticket is produced only by revalidating the original
// locally approved ZIP and comparing every immutable installed member.
struct DashboardLaunchTicket {
    std::string path,sha256;
    unsigned long long bytes=0;
};
bool StoreVerifyDashboardCandidate(const FileWorkspace& workspace,const StoreItem& item,const std::string& root,
    const std::string& runningVersion,const std::function<bool(unsigned long long,unsigned long long)>& progress,
    DashboardLaunchTicket& ticket,std::string& error);
// Rehash the exact executable immediately before handing off to the loader.
bool StoreConfirmDashboardCandidate(const FileWorkspace& workspace,const StoreItem& item,const std::string& root,
    const std::string& runningVersion,const DashboardLaunchTicket& ticket,
    const std::function<bool(unsigned long long,unsigned long long)>& progress,std::string& error);
