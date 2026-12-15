#define CLOUD360_READER_HOST_TEST
#include "../native/XsdkRemoteReader.h"
#include <cassert>
using namespace XsdkMpeg;
int main(int argc,char** argv){
    assert(argc==3);
    TransferIssue issue;
    for(auto code:{CURLE_SSL_CONNECT_ERROR,CURLE_PEER_FAILED_VERIFICATION,CURLE_SSL_CACERT_BADFILE,CURLE_ABORTED_BY_CALLBACK}){
        issue.Response(0,code);
        assert(issue.message&&!issue.temporary);
    }
    for(auto code:{CURLE_OPERATION_TIMEDOUT,CURLE_PARTIAL_FILE,CURLE_RECV_ERROR,CURLE_COULDNT_RESOLVE_HOST}){
        issue.Response(0,code);
        assert(issue.RetryLive(true,true,true)&&!issue.RetryLive(false,true,true));
        assert(!issue.RetryLive(true,false,true)&&!issue.RetryLive(true,true,false));
    }
    {
        RemoteReader reader;
        reader.ReportTo(issue);
        assert(reader.Open(std::string(argv[1])+"/drop.ts",argv[2],true));
        unsigned char data[188];
        int n;
        do {n=reader.Read(data,sizeof data);} while(n>0);
        assert(n<0&&issue.message&&issue.RetryLive(true,true,true));
    }
    for(int status:{401,403,404,429,302,503,200}){
        RemoteReader reader;
        reader.ReportTo(issue);
        const auto address=std::string(argv[1])+"/"+std::to_string(status)+".ts?token=SECRET";
        assert(reader.Open(address,argv[2],true));
        unsigned char data[188];
        int n=reader.Read(data,sizeof data);
        if(status==200){
            assert(n>0&&!issue.message);
            while(n>0)n=reader.Read(data,sizeof data);
            assert(!n&&!issue.message);
        }else{
            assert(n<0&&issue.message&&!std::strstr(issue.message,"SECRET"));
            assert(issue.temporary==(status==503));
            if(status>=400&&status<500)assert(std::strstr(issue.message,std::to_string(status).c_str()));
        }
    }
}
