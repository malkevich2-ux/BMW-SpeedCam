#pragma once
#include "alerts.hpp"
namespace speedcam {
// One encounter per invocation. Never acquire a replacement session.
template<class Link,class Screen,class Guard> struct RoadSession {
    Link& link; Screen& screen; Guard& guard;
    unsigned target=0,start=0,handle=0,posts=0;
    int socket=-1;
    Alert shown={};
    bool ended=false,local=false,released=false;
    RoadSession(Link& l,Screen& s,Guard& g):link(l),screen(s),guard(g){}
    ~RoadSession(){if(target && !ended)stop();}
    bool own()const{
        return link.handle==handle && link.guidance==socket &&
            link.selected_sink==Link::HudSink && link.width()==277 && link.height()==160;
    }
    bool stop(){
        if(ended)return false;
        ended=true;
        if(!target)return false;
        bool hidden=screen.close();
        local=!own() || !guard.idle() || link.broken_stream;
        bool closed=local?link.detach():link.close();
        released=hidden && closed && !local;
        return false;
    }
    bool step(const Alert& a,unsigned stamp,const unsigned char* pixels){
        if(ended)return false;
        if(!guard.idle())return stop();
        if(!a.id)return target?stop():true;
        if(!pixels || !validTypes(a.types) || (a.types&Dummy) ||
           a.metres<1 || a.metres>500 || a.limit<0 || a.limit>299 ||
           guard.now()-stamp>1500 || !guard.allowed(a))return stop();
        if(!target){
            start=guard.now();
            if(link.guidance!=-1 || link.handle || link.pending_reply || link.broken_stream ||
               !guard.connect(link))return stop();
            target=a.id;
            if(!own() || !screen.inspect(1) || !link.pump() || !own() ||
               !guard.idle() || !guard.allowed(a) || guard.now()-stamp>1500)return stop();
            bool ok=link.start_guidance();
            handle=link.handle;socket=link.guidance;
            if(!ok || !handle || handle==~0u || socket<0 || !screen.create())return stop();
            guard.configure(screen);
        }
        #ifdef SC_DAILY
        target=a.id;
        #else
        if(a.id!=target || guard.now()-start>=20000)return stop();
        #endif
        if(!own() ||
           !link.pump() || !own() || !guard.idle() || !guard.allowed(a) ||
           guard.now()-stamp>1500)return stop();
        #ifndef SC_DAILY
        if(guard.now()-start>=20000)return stop();
        #endif
        if(!posts || shown.id!=a.id || shown.types!=a.types || shown.limit!=a.limit || shown.metres!=a.metres){
            if(!screen.present(pixels,++posts,false))return stop();
            shown=a;
        }
        return true;
    }
};
}
