#pragma once
#include "HttpsStatus.h"
#include "StoreHostPolicy.h"
#if defined(__XSDK__) && defined(INFINITY_XSDK_HTTPS)
#include <xsdk/kernel.h>
#include "TransferRate.h"
#endif

namespace InfinityHttps {
// The probe uses a single existing service. No coordinates, accounts or cookies.
class InternetProbe {
    std::string label_="Internet: BACK > Testar HTTPS";
#ifdef INFINITY_XSDK_HTTPS
    CURL* easy_=nullptr;
    CURLM* multi_=nullptr;
    bool global_=false,added_=false;
#ifdef __XSDK__
    HANDLE event_=0;
    XNDNS* dns_=nullptr;
    curl_slist* resolved_=nullptr;
    uint64_t started_=0;
    void ReleaseDns(){
        if(event_)NtClose(event_);
        if(dns_)NetDll_XNetDnsRelease(XNCALLER_TITLE,dns_);
        event_=0;dns_=nullptr;
    }
#endif
    void Finish(const std::string& text){
        if(added_)curl_multi_remove_handle(multi_,easy_);
        if(easy_)curl_easy_cleanup(easy_);
        if(multi_)curl_multi_cleanup(multi_);
#ifdef __XSDK__
        ReleaseDns();
        curl_slist_free_all(resolved_);resolved_=nullptr;
#endif
        if(global_)curl_global_cleanup();
        global_=added_=false;easy_=nullptr;multi_=nullptr;label_=text;
    }
public:
    static std::string Result(CURLcode code,long http){
        switch(code){
            case CURLE_OK:
                if(http>=200&&http<=599)return "Open-Meteo: HTTPS OK | HTTP "+std::to_string(http);
                return "Sem resposta HTTP valida";
            case CURLE_COULDNT_RESOLVE_HOST:return "DNS: falha ao resolver api.open-meteo.com";
            case CURLE_COULDNT_CONNECT:return "TCP: sem conexao na porta 443";
            case CURLE_OPERATION_TIMEDOUT:return "HTTPS: tempo esgotado";
            case CURLE_PEER_FAILED_VERIFICATION:return "TLS: confira data e certificado";
            case CURLE_SSL_CACERT_BADFILE:return "TLS: erro ao ler cacert.pem";
            case CURLE_SSL_CONNECT_ERROR:return "TLS: falha na negociacao";
            default:return "Falha libcurl "+std::to_string(int(code));
        }
    }
#endif
public:
    InternetProbe()=default;
    InternetProbe(const InternetProbe&)=delete;
    InternetProbe& operator=(const InternetProbe&)=delete;
    ~InternetProbe(){Cancel();}
    const std::string& Label()const{return label_;}
    bool Running()const{
#ifdef INFINITY_XSDK_HTTPS
        return global_;
#else
        return false;
#endif
    }
    void Cancel(){
#ifdef INFINITY_XSDK_HTTPS
        if(Running())Finish("Teste HTTPS cancelado");
#endif
    }
    void Start(const std::string& root,const Status& status){
        if(Running())return;
#ifdef INFINITY_XSDK_HTTPS
        const char* url="https://api.open-meteo.com/v1/forecast";
        if(!status.https||!status.ssl||!status.ca){label_=status.Label();return;}
        if(!StoreHostPolicy::Allowed(url,root)){label_="Open-Meteo fora da lista permitida";return;}
        global_=curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK;
        if(!global_){label_="Falha ao iniciar libcurl";return;}
        easy_=curl_easy_init();multi_=curl_multi_init();
        if(!easy_||!multi_){Finish("Falha ao iniciar teste HTTPS");return;}
        bool ok=true;
        auto set=[&](CURLoption k,auto v){if(curl_easy_setopt(easy_,k,v)!=CURLE_OK)ok=false;};
        set(CURLOPT_URL,url);set(CURLOPT_NOBODY,1L);
        set(CURLOPT_PROTOCOLS_STR,"https");set(CURLOPT_FOLLOWLOCATION,0L);
        set(CURLOPT_PROXY,"");set(CURLOPT_NETRC,long(CURL_NETRC_IGNORED));
        set(CURLOPT_SSL_VERIFYPEER,1L);set(CURLOPT_SSL_VERIFYHOST,2L);
        set(CURLOPT_SSLVERSION,long(CURL_SSLVERSION_TLSv1_2|CURL_SSLVERSION_MAX_TLSv1_2));
        set(CURLOPT_CAINFO,"game:/cacert.pem");set(CURLOPT_HTTP_VERSION,long(CURL_HTTP_VERSION_1_1));
        set(CURLOPT_CONNECTTIMEOUT,5L);set(CURLOPT_TIMEOUT,8L);
        if(!ok){Finish("Falha na configuracao HTTPS");return;}
#ifdef __XSDK__
        // The SDK's synchronous getaddrinfo can block the menu for 30 seconds.
        started_=TransferRate::Now();
        if(!NT_SUCCESS(NtCreateEvent(&event_,nullptr,NOTIFICATION_EVENT,0))||
           NetDll_XNetDnsLookup(XNCALLER_TITLE,"api.open-meteo.com",event_,&dns_)!=0||!dns_){
            Finish("DNS: consulta indisponivel");return;
        }
        label_="Consultando DNS... B cancela";
#else
        BeginTransfer();
#endif
#else
        (void)root;(void)status;label_="HTTPS ausente nesta build";
#endif
    }
private:
#ifdef INFINITY_XSDK_HTTPS
    void BeginTransfer(){
        if(curl_multi_add_handle(multi_,easy_)!=CURLM_OK){Finish("Falha na configuracao HTTPS");return;}
        added_=true;label_="Testando Open-Meteo... B cancela";
    }
#endif
public:
    bool Tick(){
#ifdef INFINITY_XSDK_HTTPS
        if(!Running())return false;
#ifdef __XSDK__
        if(dns_){
            const int64_t poll=0;
            const auto result=NtWaitForSingleObjectEx(event_,USER_MODE,0,&poll);
            if(result==STATUS_TIMEOUT){
                if(TransferRate::Now()-started_<5000)return false;
                Finish("DNS: tempo esgotado");return true;
            }
            if(result!=0||dns_->status||!dns_->count){Finish(Result(CURLE_COULDNT_RESOLVE_HOST,0));return true;}
            const auto* ip=reinterpret_cast<const unsigned char*>(&dns_->addresses[0]);
            std::string entry="api.open-meteo.com:443:";
            for(int i=0;i<4;++i){if(i)entry+=".";entry+=std::to_string(ip[i]);}
            ReleaseDns();
            resolved_=curl_slist_append(nullptr,entry.c_str());
            if(!resolved_||curl_easy_setopt(easy_,CURLOPT_RESOLVE,resolved_)!=CURLE_OK){
                Finish("DNS: falha ao aplicar endereco");return true;
            }
            BeginTransfer();return true;
        }
#endif
        int active=0,queued=0;
        if(curl_multi_perform(multi_,&active)!=CURLM_OK){Finish("Falha de transporte HTTPS");return true;}
        while(auto* msg=curl_multi_info_read(multi_,&queued)){
            if(msg->msg!=CURLMSG_DONE)continue;
            long http=0;curl_easy_getinfo(easy_,CURLINFO_RESPONSE_CODE,&http);
            Finish(Result(msg->data.result,http));return true;
        }
        if(!active){Finish("Sem resposta HTTPS");return true;}
#endif
        return false;
    }
};
}
