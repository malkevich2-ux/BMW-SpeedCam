#pragma once
namespace speedcam {
struct Run { unsigned short icon,row,x,length; };
static const Run masks[]={
#include "hud_runs.inc"
};
struct FramePacket {
    unsigned ready, width, height, count;
    Run runs[sizeof masks/sizeof(Run)];
};
static const unsigned readyVersion=0x53430101;
static const char framePath[]="/speedcam-hud-frames-v1";
inline void packFrames(FramePacket& p){
    p.width=277;p.height=160;p.count=sizeof masks/sizeof(Run);
    memcpy(p.runs,masks,sizeof masks);
    __atomic_store_n(&p.ready,readyVersion,__ATOMIC_RELEASE);
}
struct IconPair {
    unsigned char data[2][620*313*4];
    bool unpack(const FramePacket& p){
        if(__atomic_load_n(&p.ready,__ATOMIC_ACQUIRE)!=readyVersion ||
           p.width!=277 || p.height!=160 || p.count!=sizeof masks/sizeof(Run) ||
           memcmp(p.runs,masks,sizeof masks))return false;
        memset(data,0,sizeof data);
        for(auto r:p.runs){
            unsigned char* q=data[r.icon]+4*(620*r.row+r.x);
            for(unsigned i=0;i<r.length;i++){
                *q++=67;*q++=173;*q++=255;*q++=255;
            }
        }
        return __atomic_load_n(&p.ready,__ATOMIC_ACQUIRE)==readyVersion;
    }
};
}
