#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include "hud_frames.hpp"
using namespace speedcam;
#ifdef SC_PLUGIN
static FramePacket* owned;
extern "C" __attribute__((visibility("default"))) int speedcamPublishFrames(){
    if(owned)return 0;
    int fd=shm_open(framePath,O_EXCL|O_CREAT|O_RDWR,0600);
    if(fd<0)return 0;
    void* p=MAP_FAILED;
    if(ftruncate(fd,sizeof(FramePacket))==0)
        p=mmap(nullptr,sizeof(FramePacket),PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);
    close(fd);
    if(p==MAP_FAILED){shm_unlink(framePath);return 0;}
    owned=static_cast<FramePacket*>(p);
    packFrames(*owned);
    return 1;
}
extern "C" __attribute__((visibility("default"))) int speedcamReleaseFrames(){
    if(!owned)return 0;
    __atomic_store_n(&owned->ready,0u,__ATOMIC_RELEASE);
    int rc=munmap(owned,sizeof(FramePacket));
    owned=nullptr;
    return shm_unlink(framePath)==0 && !rc;
}
#else
extern "C" int readSpeedCamFrames(IconPair* pair){
    int fd=shm_open(framePath,O_RDONLY,0);
    if(fd<0)return 0;
    struct stat st={};
    void* p=MAP_FAILED;
    if(!fstat(fd,&st) && st.st_size==sizeof(FramePacket))
        p=mmap(nullptr,sizeof(FramePacket),PROT_READ,MAP_SHARED,fd,0);
    close(fd);
    if(p==MAP_FAILED)return 0;
    FramePacket copy={};
    const FramePacket* src=static_cast<const FramePacket*>(p);
    if(__atomic_load_n(&src->ready,__ATOMIC_ACQUIRE)==readyVersion)
        memcpy(&copy,src,sizeof copy);
    bool ok=pair->unpack(copy) && __atomic_load_n(&src->ready,__ATOMIC_ACQUIRE)==readyVersion;
    munmap(p,sizeof(FramePacket));
    return ok;
}
#endif
