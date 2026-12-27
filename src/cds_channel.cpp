// Experimental read-only PluginApp. ABI references in CDS_PLUGIN.md.
#include "cds_data.hpp"
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <new>
#include <stdlib.h>
#include <string.h>
namespace bridge {
using namespace sc;
const char path[]="/speedcam-cds";
Channel* channel;
#ifdef SC_DAILY
void pulse(){
    timespec ts={};
    if(channel && !clock_gettime(CLOCK_MONOTONIC,&ts))
        __atomic_store_n(&channel->heartbeat,unsigned(ts.tv_sec)*1000u+unsigned(ts.tv_nsec/1000000),__ATOMIC_RELEASE);
}
#endif
void release(){
    if(!channel)return;
    __atomic_store_n(&channel->version,0u,__ATOMIC_RELEASE);
    munmap(channel,sizeof(Channel));channel=nullptr;
    shm_unlink(path);
}
bool openChannel(){
    int fd=shm_open(path,O_CREAT|O_EXCL|O_RDWR,0600);
    if(fd<0)return false;
    void* p=MAP_FAILED;
    if(ftruncate(fd,sizeof(Channel))==0)
        p=mmap(nullptr,sizeof(Channel),PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);
    close(fd);
    if(p==MAP_FAILED){shm_unlink(path);return false;}
    channel=new(p) Channel{};
    __atomic_store_n(&channel->version,2u,__ATOMIC_RELEASE);
    return true;
}
int publish(unsigned id,const unsigned short* raw){
    if(!channel || id>=Count)return -1;
    timespec ts={};
    bool ok=clock_gettime(CLOCK_MONOTONIC,&ts)==0;
    unsigned now=unsigned(ts.tv_sec)*1000u+unsigned(ts.tv_nsec/1000000);
    __atomic_add_fetch(&channel->sequence,1u,__ATOMIC_ACQ_REL);
    accept(channel->data,id,ok?raw:nullptr,now);
    __atomic_add_fetch(&channel->sequence,1u,__ATOMIC_RELEASE);
    return channel->data.fields[id].value;
}
}
