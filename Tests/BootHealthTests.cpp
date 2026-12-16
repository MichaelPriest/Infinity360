#include "BootHealth.h"
#include <cstdlib>
int main(){
    infinity::BootHealth health;
    for(unsigned i=0;i<119;++i)if(health.framePresented())std::abort();
    if(!health.framePresented())std::abort();
    for(unsigned i=0;i<120;++i)if(health.framePresented())std::abort();
}
