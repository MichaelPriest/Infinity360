#pragma once
#include <string>
namespace infinity {
inline bool validDashboardPackageId(const std::string& id){
    return id.size()==21&&id.compare(0,9,"infinity-")==0&&
        id.substr(9).find_first_not_of("0123456789abcdef")==std::string::npos;
}
inline std::string dashboardPackageFolder(const std::string& personal,const std::string& id){
    if(personal.empty()||!validDashboardPackageId(id))return "";
    return personal+"/DashboardVersions/"+id;
}
inline std::string dashboardPackageExecutable(const std::string& personal,const std::string& id){
    const std::string folder=dashboardPackageFolder(personal,id);
    return folder.empty()?folder:folder+"/default.xex";
}
}
