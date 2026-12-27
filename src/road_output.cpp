#include "hud_session.cpp"
#include "road_session.hpp"
#include "menu_state.hpp"
#include "cds_data.hpp"
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
struct RoadGuard {
    const volatile sc::Channel* channel=nullptr;
    unsigned now(){return millis();}
    bool idle(){
        if(!channel){
            int fd=shm_open("/speedcam-cds",O_RDONLY,0);
            if(fd<0)return false;
            struct stat st={};
            void* p=MAP_FAILED;
            if(!fstat(fd,&st) && st.st_size==sizeof(sc::Channel))
                p=mmap(nullptr,sizeof(sc::Channel),PROT_READ,MAP_SHARED,fd,0);
            ::close(fd);
            if(p==MAP_FAILED)return false;
            channel=static_cast<const volatile sc::Channel*>(p);
        }
        // CDS is event-driven. Veto nonzero or unknown guidance, not proof of ownership.
        unsigned seq=__atomic_load_n(&channel->sequence,__ATOMIC_ACQUIRE);
        auto& r=channel->data.fields[sc::Route];
        bool idle=!(seq&1) && r.serial && r.value==0;
#ifdef SC_DAILY
        idle=idle && now()-__atomic_load_n(&channel->heartbeat,__ATOMIC_ACQUIRE)<5000u;
#else
        idle=idle && now()-r.at<1800000u;
#endif
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        return idle && seq==__atomic_load_n(&channel->sequence,__ATOMIC_RELAXED) &&
               __atomic_load_n(&channel->version,__ATOMIC_ACQUIRE)==2;
    }
    bool allowed(const speedcam::Alert& a){
        scmenu::State s={};
        return scmenu::readState(s) && s.get(scmenu::Hud) && s.filter(a.types)==a.types;
    }
    bool connect(SpeedCamControl& l){
        end_time=millis()+30000;
        return connectHudOnly(l);
    }
    void configure(ScreenOutput& s){
        s.metadata_profile=FactoryHudMap;s.inset_width=277;s.inset_height=160;
    }
};
struct RoadOutput {
    SpeedCamControl link={};
    ScreenOutput screen={};
    RoadGuard guard;
    speedcam::RoadSession<SpeedCamControl,ScreenOutput,RoadGuard> session;
    RoadOutput():session(link,screen,guard){link.control=link.udp=link.guidance=-1;}
};
#ifdef SC_DAILY
#include <new>
static RoadOutput road;
bool dailyAlive(){
    road.guard.idle();
    auto c=road.guard.channel;
    return c && __atomic_load_n(&c->version,__ATOMIC_ACQUIRE)==2 &&
        millis()-__atomic_load_n(&c->heartbeat,__ATOMIC_ACQUIRE)<5000u;
}
int dailyStep(speedcam::Alert a,unsigned stamp,const unsigned char* frame){
    auto& s=road.session;
    if(!s.target && (!a.id || !road.guard.idle()))return 0;
    end_time=millis()+10000;
    if(!s.target && !road.guard.allowed(a))return 0;
    if(s.step(a,stamp,frame))return 0;
    bool failed=s.target && (!s.released || (a.id && millis()-stamp<=1500 && road.guard.allowed(a)));
    printf("HUD_END posts=%u released=%d local=%d\n",road.screen.posts,int(s.released),int(s.local));
    auto c=road.guard.channel;
    bool blocked=!s.target || failed;
    road.~RoadOutput();
    new(&road) RoadOutput();
    road.guard.channel=c;
    return blocked?16:0;
}
#else
static RoadOutput road;
bool roadParked(){
    if(!road.guard.idle())return false;
    auto& g=road.guard.channel->data.fields[sc::Gear];
    return g.serial && g.value==3 && road.guard.now()-g.at<1800000u;
}
bool roadStep(const speedcam::Alert& a,unsigned stamp,const unsigned char* frame){
    unsigned before=road.session.posts;
    bool ok=road.session.step(a,stamp,frame);
    if(ok && !before && road.session.posts==1)puts("ROAD_FIRST_FRAME");
    return ok;
}
int roadEnd(){
    auto& s=road.session;
    s.stop();
    printf("ROAD_END posts=%u released=%d local=%d\n",road.screen.posts,int(s.released),int(s.local));
    return s.released && road.screen.posts?0:16;
}
#endif
