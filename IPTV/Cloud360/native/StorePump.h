#pragma once
#include <curl/curl.h>

// Give the presenter a chance to poll the controller while a server is idle.
// The easy handle, range offset and verified package remain owned by the caller.
namespace StorePump {
template<class Update>
CURLcode Run(CURL* easy,Update update){
    CURLM* multi=curl_multi_init();
    if(!multi)return CURLE_FAILED_INIT;
    CURLcode result=CURLE_FAILED_INIT;
    if(curl_multi_add_handle(multi,easy)==CURLM_OK){
        int running=1;
        while(running){
            if(curl_multi_perform(multi,&running)!=CURLM_OK)break;
            if(!running){
                int left=0;
                while(auto* msg=curl_multi_info_read(multi,&left))
                    if(msg->msg==CURLMSG_DONE&&msg->easy_handle==easy)result=msg->data.result;
                break;
            }
            if(!update()){result=CURLE_ABORTED_BY_CALLBACK;break;}
            int activity=0;
            if(curl_multi_poll(multi,nullptr,0,32,&activity)!=CURLM_OK)break;
        }
        curl_multi_remove_handle(multi,easy);
    }
    curl_multi_cleanup(multi);
    return result;
}
}
