#include "primary.hpp"
#include "sound_alert.hpp"
#include "menu_state.hpp"
#include "hud_alert.hpp"
#include "most/client.hpp"
#include <unistd.h>
#include <time.h>
#include <pthread.h>
#ifdef SC_ROAD
#include <signal.h>
#ifdef SC_DAILY
bool dailyAlive();
int dailyStep(speedcam::Alert,unsigned,const unsigned char*);
#else
bool roadStep(const speedcam::Alert&,unsigned,const unsigned char*);
int roadEnd();
bool roadParked();
#endif
static volatile sig_atomic_t stopping;
static void stopRoad(int){stopping=1;}
#endif

static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
static nbt::car::CarFix latest;
static uint32_t received;
static bool valid;

static void gps(const nbt::most::View& m,void*){
    // MOST may deliver the same sample to several receivers.
    static unsigned char previous[23];
    static bool seen=false;
    if(m.len==sizeof previous && m.data){
        if(seen && !memcmp(previous,m.data,sizeof previous)) return;
        memcpy(previous,m.data,sizeof previous);
        seen=true;
    } else seen=false;
    nbt::car::CarFix fix={};
    bool ok=seen && nbt::car::decodeCarGps(m.data,m.len,fix) && fix.ext &&
            fix.gpsFix>=3;
    pthread_mutex_lock(&lock);
    latest=fix;
    received=m.rxMs;
    valid=ok;
    pthread_mutex_unlock(&lock);
}

int main(int argc,char** argv){
    using namespace speedcam;
    using namespace nbt::car;
    bool trip=argc==3 && !strcmp(argv[1],"--trip");
#ifdef SC_ROAD
#ifdef SC_DAILY
    if(argc==2 && !strcmp(argv[1],"--wait")){
        while(dailyAlive() && access("worker",F_OK)==0 && access("/fs/ram5/speedcam-stop",F_OK)!=0){
            scmenu::State s={};
            if(scmenu::readState(s) && s.get(scmenu::Master))return 0;
            usleep(500000);
        }
        return 17;
    }
    if(argc!=3 || strcmp(argv[1],"--daily"))return 2;
#else
    if(argc!=3 || strcmp(argv[1],"--road-hud"))return 2;
#endif
    trip=true;
    signal(SIGPIPE,stopRoad);signal(SIGINT,stopRoad);signal(SIGTERM,stopRoad);signal(SIGHUP,stopRoad);
#endif
    bool menu=trip || (argc==3 && !strcmp(argv[1],"--observe-menu"));
    if(trip)setvbuf(stdout,NULL,_IONBF,0);
    if(!menu && ((argc!=3 && argc!=4) || strcmp(argv[1],"--observe"))) return 2;
    Config config;
    if(!configure(argv[argc-1],config)) return 10;
    if(!config.enabled) return 0;
    Database cams;
    if(argc==3){
        if(!loadPrimary(cams))return 4;
        printf("OpenSpeedcam RU rows=%u dummies=0\n",unsigned(cams.rows.size()));
    }else{
        int err=cams.load(argv[2]);
        if(err)return err;
    }
    nbt::most::Client client;
    if(!client.addRoute(kCarGpsFBlock,kCarGpsInst,kCarGpsFkt,
                        nbt::most::kOpStatus,gps,NULL) ||
       !client.start("SpeedCam")) return 8;
    AlertSelector selector;
    SoundAlert sound;
    std::vector<Alert> hits;
    Alert last={};
    bool initial=true;
    static AlertCanvas canvas;
    unsigned start=0,tick=0,frames=0,moving=0;
    for(;;){
        pthread_mutex_lock(&lock);
        CarFix f=latest;
        bool ok=valid;
        uint32_t stamp=received;
        pthread_mutex_unlock(&lock);
        timespec ts;
        if(clock_gettime(CLOCK_MONOTONIC,&ts)) return 9;
        uint32_t now=uint32_t(ts.tv_sec*1000u+ts.tv_nsec/1000000);
        if(!tick)start=now;
        uint32_t elapsed=now-stamp;
#ifdef SC_DAILY
        ++tick;
        if(stopping || !dailyAlive() || access("/fs/ram5/speedcam-stop",F_OK)==0){
            dailyStep({},0,nullptr);
            return 17;
        }
        ok=ok && elapsed<=1500;
        static int fixState=-1;
        if(int(ok)!=fixState){fixState=int(ok);printf("GPS_FRESH=%d\n",fixState);}
#elif defined(SC_ROAD)
        if(stopping || ferror(stdout) || now-start>=900000)return roadEnd();
        ok=ok && elapsed<=1500;
        static bool ready=false;
        if(!ready){
            if(!roadParked() || now-start>90000 || (ok && f.speed>=100)){
                puts("ROAD_BLOCKED check P, CDS, GPS and navigation");
                return roadEnd();
            }
            if(ok){
                scmenu::State s={};
                if(!scmenu::readState(s) || !s.get(scmenu::Master) || !s.get(scmenu::Hud) ||
                   !(s.bits&504u))return roadEnd();
                puts("ROAD_READY stationary GPS, menu, last CDS gear=3 route=0");
                ready=true;
            }
        }
#endif
        if(elapsed>2000){
            pthread_mutex_lock(&lock);
            if(received==stamp) valid=false;
            pthread_mutex_unlock(&lock);
        }
        // Observation only. No projection without independent vehicle status.
        scmenu::State prefs={};
        bool active=!menu || (scmenu::readState(prefs) && prefs.get(scmenu::Master));
#ifdef SC_DAILY
        if(!active)return dailyStep({},0,nullptr);
#else
        if(trip){
            if(now-start>=900000){
                printf("TRIP_END moving_ticks=%u frames=%u\n",moving,frames);
                return moving?0:12;
            }
            if(!(tick++%20))printf("TRIP ms=%u fix=%d fresh=%d speed_cm_s=%d enabled=%d hud=%d\n",
                now-start,int(f.gpsFix),int(ok && elapsed<=2000),int(f.speed),int(active),int(prefs.get(scmenu::Hud)));
            if(ferror(stdout))return 13;
            if(!active || !prefs.get(scmenu::Hud)){
#ifdef SC_ROAD
                return roadEnd();
#else
                return 14;
#endif
            }
        }
#endif
        ok=ok && f.speed>=100 && elapsed<=2000;
        if(ok && active)++moving;
        if(ok && active)cams.find(f,elapsed,config,false,hits);
        else hits.clear();
        if(menu){
            size_t kept=0;
            for(auto h:hits){
                h.types=prefs.filter(h.types);
                if(!(h.types&Speed))h.limit=0;
                if(h.types)hits[kept++]=h;
            }
            hits.resize(kept);
        }
        Alert state=selector.choose(hits.data(),!menu || prefs.get(scmenu::Hud)?hits.size():0);
        auto cue=sound.step(hits,int(f.speed)*36,ok && elapsed<=2000 &&
            elapsed+unsigned(config.delay)<=4000,active && (menu?prefs.get(scmenu::Sound):config.sound));
        if(cue.id && config.logging){
            printf("AUDIO_DRY_RUN id=%u limit=%d speed_cm_s=%d\n",cue.id,cue.limit,int(f.speed));
            fflush(stdout);
        }
        if(config.logging && (initial || state.id!=last.id || state.metres!=last.metres || state.types!=last.types || state.limit!=last.limit)){
            if(trip){
                unsigned pixels=0;
                if(state.id){
                    canvas.render(state);
                    for(unsigned j=3;j<sizeof canvas.bgra;j+=4)if(canvas.bgra[j])++pixels;
                    if(!pixels)return 15;
                    ++frames;
                }
                printf("ms=%u pixels=%u ",now-start,pixels);
            }
            if(!state.id) puts("clear");
            else printf("id=%u types=%u limit=%d metres=%d speed_cm_s=%d\n",
                state.id,state.types,state.limit,state.metres,int(f.speed));
            fflush(stdout);
            last=state;
            initial=false;
        }
#ifdef SC_DAILY
        if(dailyStep(state,stamp,canvas.bgra))return 16;
        usleep(200000);
#elif defined(SC_ROAD)
        if(stopping || ferror(stdout) || !roadStep(state,stamp,canvas.bgra))return roadEnd();
        usleep(100000);
#else
        usleep(250000);
#endif
    }
}
