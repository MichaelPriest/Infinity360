#pragma once
#include <string>
#include <map>
namespace InfinityThemes {
struct Manifest {
    std::string id,name,base;
    static bool ValidId(const std::string& s){
        if(s.empty()||s.size()>64||s[0]=='.'||s.back()=='.'||s.find("..")!=std::string::npos)return false;
        for(char c:s)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='.'||c=='-'))return false;
        return true;
    }
    static bool Parse(const std::string& input,Manifest& output){
        if(input.empty()||input.size()>4096)return false;
        std::map<std::string,std::string> fields;
        size_t pos=0;
        while(pos<input.size()){
            size_t end=input.find('\n',pos);
            if(end==std::string::npos)end=input.size();
            std::string line=input.substr(pos,end-pos);
            pos=end+1;
            if(!line.empty()&&line.back()=='\r')line.pop_back();
            if(line.empty())continue;
            size_t eq=line.find('=');
            if(eq==std::string::npos)return false;
            std::string key=line.substr(0,eq),value=line.substr(eq+1);
            if(key!="format"&&key!="id"&&key!="name"&&key!="base")return false;
            if(value.empty()||value.size()>96||fields.count(key))return false;
            for(unsigned char c:value)if(c<32||c==127)return false;
            fields[key]=value;
        }
        if(fields.size()!=4||fields["format"]!="1"||!ValidId(fields["id"])||!ValidId(fields["base"]))return false;
        Manifest candidate;candidate.id=fields["id"];candidate.name=fields["name"];candidate.base=fields["base"];
        output=candidate;return true;
    }
};
}
