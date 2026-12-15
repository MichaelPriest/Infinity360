#pragma once
#ifndef CLOUD360_READER_HOST_TEST
#include "XsdkPad.h"
#include "xsdk/xam.h"
#endif
#include "MpegPlayback.h"
#include "StoreHostPolicy.h"
#include "Modules/IPTV/SourcePolicy.h"

#include <curl/curl.h>
#include <chrono>
#include <algorithm>
#include <cstring>
#include <cstdio>
#include <vector>
namespace XsdkMpeg {
#ifdef CLOUD360_READER_HOST_TEST
inline bool RemoteCancelled(){return false;}
#else
inline bool RemoteCancelled(){INPUT_STATE input{};return InfinityPad::ReadPlayback(&input)==ERROR_SUCCESS&&(input.gamepad.buttons&(INPUT_GAMEPAD_B|INPUT_GAMEPAD_BACK));}
#endif
// Keep only static messages. Never include an address, token or server response.
struct TransferIssue {
    const char* message=nullptr;
    bool temporary=false;
    void Set(const char* text,bool retry=false){message=text;temporary=retry;}
    void Response(long status,CURLcode code){
        if(code==CURLE_ABORTED_BY_CALLBACK)Set("Reproducao cancelada.");
        else if(status==401)Set("HTTP 401: confira o acesso da conta IPTV.");
        else if(status==403)Set("HTTP 403: acesso recusado pelo provedor IPTV.");
        else if(status==404)Set("HTTP 404: recurso IPTV nao encontrado.");
        else if(status==429)Set("HTTP 429: limite de acessos. Aguarde antes de tentar.");
        else if(status>=300&&status<400)Set("Redirecionamento HTTP recusado. Use a URL final.");
        else if(status==408||status==500||status==502||status==503||status==504)
            Set("Servidor IPTV temporariamente indisponivel.",true);
        else if(status>=400)Set("Solicitacao HTTP recusada pelo servidor.");
        else if(code==CURLE_OPERATION_TIMEDOUT)Set("Tempo limite de rede IPTV.",true);
        else if(code==CURLE_PEER_FAILED_VERIFICATION)Set("Certificado HTTPS recusado; confira data/hora e CA.");
        else if(code==CURLE_SSL_CONNECT_ERROR)Set("Falha no handshake TLS; confira servidor e relogio.");
        else if(code==CURLE_SSL_CACERT_BADFILE)Set("CA cacert.pem ausente ou invalida.");
        else if(code==CURLE_COULDNT_RESOLVE_HOST)Set("Falha DNS do servidor IPTV.",true);
        else if(code==CURLE_COULDNT_CONNECT)Set("Falha de conexao ao servidor IPTV.",true);
        else Set("Falha de transporte IPTV.",code==CURLE_RECV_ERROR||code==CURLE_PARTIAL_FILE||code==CURLE_GOT_NOTHING);
    }
    bool RetryLive(bool played,bool live,bool transport)const{
        return temporary&&played&&live&&transport;
    }
};
// Cooperative pull reader. The presenter may advance the transfer without waiting for bytes.
// One 128 KiB bounded buffer per reader; no worker thread or extra segment allocation.
class RemoteReader:public MediaReader {
    CURL* easy_=nullptr;CURLM* multi_=nullptr;bool global_=false,added_=false,paused_=false,ended_=false,failed_=false;
    std::vector<unsigned char> buffer_;
    static constexpr size_t Capacity=128*1024;
    size_t read_=0,used_=0,peak_=0;
    bool Advance(){
        if(ended_||failed_)return !failed_;
        if(RemoteCancelled()){error_="Reproducao cancelada.";failed_=true;return false;}
        if(paused_){
            if(Capacity-used_<32768)return true;
            paused_=false;if(curl_easy_pause(easy_,CURLPAUSE_CONT)!=CURLE_OK){failed_=true;error_="Falha ao retomar buffer IPTV.";return false;}
        }
        int running=0;if(curl_multi_perform(multi_,&running)!=CURLM_OK){failed_=true;error_="Falha de transporte IPTV.";return false;}
        int left=0;while(auto* msg=curl_multi_info_read(multi_,&left)){
            if(msg->msg==CURLMSG_DONE){
                ended_=true;
                long status=0;curl_easy_getinfo(easy_,CURLINFO_RESPONSE_CODE,&status);
                failed_=msg->data.result!=CURLE_OK||status!=200;
                if(failed_){
                    issue_.Response(status,msg->data.result);
                    error_=issue_.message;
                }
            }
        }
        return !failed_;
    }
    TransferIssue issue_;
    TransferIssue* report_=nullptr;
    const char* error_="Falha ao iniciar rede IPTV.";
    static size_t Body(char* p,size_t s,size_t n,void* opaque){
        auto& self=*static_cast<RemoteReader*>(opaque);
        if(s!=1||n>32768)return 0;
        long status=0;curl_easy_getinfo(self.easy_,CURLINFO_RESPONSE_CODE,&status);
        if(status!=200)return 0;
        if(n>Capacity-self.used_){self.paused_=true;return CURL_WRITEFUNC_PAUSE;}
        if(!n)return 0;
        if(self.buffer_.empty())self.buffer_.resize(Capacity);
        const size_t tail=(self.read_+self.used_)%Capacity;
        const size_t first=std::min(n,Capacity-tail);
        std::memcpy(self.buffer_.data()+tail,p,first);
        if(n>first)std::memcpy(self.buffer_.data(),p+first,n-first);
        self.used_+=n;
        self.peak_=std::max(self.peak_,self.used_);
        return n;
    }
    static int Progress(void*,curl_off_t,curl_off_t,curl_off_t,curl_off_t){return RemoteCancelled()?1:0;}
public:
    void ReportTo(TransferIssue& report){report_=&report;}
    const char* Error()const{return error_;}
    size_t Buffered()const{return used_;}
    size_t Peak()const{return peak_;}
    bool Prefetch(){return added_&&Advance();}
    ~RemoteReader(){
        if(added_)curl_multi_remove_handle(multi_,easy_);
        if(easy_)curl_easy_cleanup(easy_);
        if(multi_)curl_multi_cleanup(multi_);
        if(global_)curl_global_cleanup();
    }
    bool Open(const std::string& address,const std::string& root,bool transportStream=false,bool playlist=false,bool mp4=false,bool fragment=false){
        MediaUrl url;
        error_="Endereco IPTV invalido.";
        if(!url.Parse(address)||address.find('#')!=std::string::npos)return false;
        error_="Formato remoto nao suportado.";
        const auto extPath=StoreHostPolicy::lower(url.target.substr(0,url.target.find('?')));
        const bool isFragment=extPath.size()>=4&&extPath.substr(extPath.size()-4)==".m4s";
        if(isFragment&&!fragment)return false;
        if(fragment&&!isFragment)return false;
        if(url.NeedsConverter()){
            const auto path=StoreHostPolicy::lower(url.target.substr(0,url.target.find('?')));
            if(!(transportStream&&path.size()>=3&&path.substr(path.size()-3)==".ts")&&!(playlist&&path.size()>=5&&path.substr(path.size()-5)==".m3u8")&&!(mp4&&path.size()>=4&&path.substr(path.size()-4)==".mp4"))return false;
        }
        error_="Servidor IPTV bloqueado pelo modo restrito.";
        if(!InfinityIptv::NetworkAllowed(address,root))return false;
        if(url.secure){
            error_="Certificado cacert.pem ausente ou invalido.";
            std::ifstream ca("game:/cacert.pem",std::ios::binary|std::ios::ate);if(!ca||ca.tellg()<1024||ca.tellg()>1024*1024)return false;
        }
        error_="Falha ao inicializar libcurl IPTV.";
        if(curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK)return false;global_=true;
        easy_=curl_easy_init();multi_=curl_multi_init();if(!easy_||!multi_)return false;
        bool ok=true;
        #define SET(k,v) do{if(curl_easy_setopt(easy_,k,v)!=CURLE_OK){ok=false;error_="Configuracao libcurl recusada: " #k;}}while(0)
        SET(CURLOPT_URL,address.c_str());SET(CURLOPT_PROTOCOLS_STR,url.secure?"https":"http");SET(CURLOPT_FOLLOWLOCATION,0L);
        if(url.secure){SET(CURLOPT_SSL_VERIFYPEER,1L);SET(CURLOPT_SSL_VERIFYHOST,2L);SET(CURLOPT_SSLVERSION,long(CURL_SSLVERSION_TLSv1_2|CURL_SSLVERSION_MAX_TLSv1_2));}
        if(url.secure){SET(CURLOPT_CAINFO,"game:/cacert.pem");}SET(CURLOPT_PROXY,"");SET(CURLOPT_NETRC,long(CURL_NETRC_IGNORED));
        SET(CURLOPT_CONNECTTIMEOUT,15L);SET(CURLOPT_LOW_SPEED_LIMIT,1024L);SET(CURLOPT_LOW_SPEED_TIME,15L);
        SET(CURLOPT_HTTP_VERSION,long(CURL_HTTP_VERSION_1_1));SET(CURLOPT_FAILONERROR,1L);
        SET(CURLOPT_WRITEFUNCTION,Body);SET(CURLOPT_WRITEDATA,this);SET(CURLOPT_XFERINFOFUNCTION,Progress);SET(CURLOPT_NOPROGRESS,0L);
        #undef SET
        if(!ok)return false;error_="Falha ao registrar transferencia IPTV.";added_=curl_multi_add_handle(multi_,easy_)==CURLM_OK;return added_;
    }
    int Read(unsigned char* data,unsigned cap) override{
        const int count=Pull(data,cap);
        // Report only consumed reads, never speculative prefetch failures.
        if(report_){
            if(count>=0)*report_=TransferIssue{};
            else if(issue_.message)*report_=issue_;
            else report_->Set(error_);
        }
        return count;
    }
private:
    int Pull(unsigned char* data,unsigned cap){
        if(!data||!cap||!added_)return -1;
        const auto start=std::chrono::steady_clock::now();
        while(!used_&&!ended_&&!failed_){
            if(RemoteCancelled()){error_="Reproducao cancelada.";return -1;}
            if(std::chrono::steady_clock::now()-start>std::chrono::seconds(15)){error_="Tempo limite de leitura IPTV.";issue_.Set(error_,true);failed_=true;return -1;}
            if(!Advance()&&!used_)return -1;
            if(!used_&&!ended_){int activity=0;if(curl_multi_poll(multi_,nullptr,0,50,&activity)!=CURLM_OK){error_="Falha ao aguardar rede IPTV.";return -1;}}
        }
        if(RemoteCancelled()){issue_.Set("Reproducao cancelada.");return -1;}
        // Deliver all received bytes before reporting a truncated stream.
        if(!used_)return failed_?-1:0;
        const size_t n=std::min<size_t>(cap,used_),first=std::min(n,Capacity-read_);
        std::memcpy(data,buffer_.data()+read_,first);
        if(n>first)std::memcpy(data+first,buffer_.data(),n-first);
        read_=(read_+n)%Capacity;
        used_-=n;
        return static_cast<int>(n);
    }
};
}
