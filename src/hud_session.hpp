#pragma once
#include "projection_trial.hpp"
#include "hud_alert.hpp"
namespace speedcam {
// Monotonic milliseconds. A producer must refresh the whole snapshot,
// including ownership, before publishing it. Missing fields block output.
struct HudSnapshot {
    ProjectionState state;
    unsigned timestamp;
    bool otherAppsIdle, dedicatedSession;
};
// Owns one dedicated session. Caller supplies fresh status and two packed BGRA frames.
template<class Link, class Output> struct HudSession {
    Link& link;
    Output& screen;
    ProjectionTrial timer;
    bool done=false, released=false;
    unsigned ownedHandle=0;
    unsigned sequence=0;
    int ownedSocket=-1;
    bool sameController() const {
        return link.handle==ownedHandle && link.guidance==ownedSocket;
    }
private:
    bool begin(){
        if(!sameController() || link.pending_reply || link.broken_stream)return false;
        bool ok=link.start_guidance();
        ownedHandle=link.handle;
        ownedSocket=link.guidance;
        return ok && ownedSocket>=0 && ownedHandle && ownedHandle!=0xffffffffu;
    }
public:
    FrameChoice last=FrameChoice::Stop;
    AlertSelector selector;
    Alert shown={};
    // Parked, time-limited trial. Candidates must already be filtered by direction and range.
    bool updateAlerts(unsigned now,unsigned elapsed,const HudSnapshot& sample,
                      const Alert* list,unsigned count,AlertCanvas& canvas){
        if(done)return false;
        Alert a=selector.choose(list,count);
        bool changed=a.id!=shown.id || a.metres!=shown.metres ||
                     a.limit!=shown.limit || a.types!=shown.types;
        if(changed && a.id)canvas.render(a);
        shown=a;
        auto frame=a.id?canvas.bgra:nullptr;
        return update(now,elapsed,sample,frame,frame,changed);
    }
    HudSession(Link& l, Output& o):link(l),screen(o){
        // Never take ownership of an existing Guidance controller.
        done=link.guidance>=0 || link.handle || link.pending_reply || link.broken_stream;
    }
    HudSession(const HudSession&)=delete;
    ~HudSession(){close();}
#if defined(SPEEDCAM_PARKED_DEMO) || defined(NBT_CLUSTER_HOST_TEST)
    // Isolated manual test only. No claim of CDS freshness or automatic arbitration.
    bool parkedDemo(unsigned ms, const Alert& a, AlertCanvas& canvas){
        if(done || !a.id || !validTypes(a.types) || a.metres<1 || a.metres>2000 ||
           a.limit<0 || a.limit>299){close();return false;}
        if(!sameController() || link.selected_sink!=Link::HudSink ||
           link.width()!=277 || link.height()!=160)return detachOnly();
        bool change=a.id!=shown.id || a.types!=shown.types ||
                    a.metres!=shown.metres || a.limit!=shown.limit;
        if(change)canvas.render(a);
        shown=a;
        ProjectionState manual={true,0,277,160,true,true,true};
        return tick(ms,manual,canvas.bgra,canvas.bgra,change,true);
    }
#endif
    bool update(unsigned now,unsigned elapsed,const HudSnapshot& sample,
                const unsigned char* front,const unsigned char* road,bool refresh=false){
        if(done)return false;
        const ProjectionState& s=sample.state;
        if(!s.current || now-sample.timestamp>250u || !s.navigationIdle ||
           !sample.otherAppsIdle || !sample.dedicatedSession ||
           s.selection!=0 || s.width!=277 || s.height!=160){
            return detachOnly();
        }
        return tick(elapsed,s,front,road,refresh);
    }
private:
    bool detachOnly(){
        if(done)return false;
        // The factory may already own the same numeric handle.
        // Do not post a blank or send a cancellation to that handle.
        done=true;
        bool hidden=screen.close();
        bool detached=sameController() && link.detach();
        localOnly=true;
        localCleanup=hidden && detached;
        return false;
    }
public:
    bool localOnly=false,localCleanup=false;
    bool close(){
        if(!done){
            done=true;
            bool windowOk=screen.close();
            // Never cancel through a replaced controller or socket.
            bool controlOk=sameController() && link.close();
            released=windowOk && controlOk;
        }
        return released;
    }
#ifndef NBT_CLUSTER_HOST_TEST
private:
#endif
    bool tick(unsigned ms, const ProjectionState& state, const unsigned char* front,
              const unsigned char* road,bool refresh=false,bool manualDemo=false){
        if(done)return false;
        FrameChoice next=timer.step(ms,state);
        if(next==FrameChoice::Stop || !front || !road || !sameController() ||
           !link.pump() || !sameController() ||
           link.selected_sink!=Link::HudSink || link.width()!=277 || link.height()!=160){
            if(sameController() && link.selected_sink!=Link::HudSink)return detachOnly();
            close(); return false;
        }
        if((!manualDemo && next!=last) || refresh){
            if(last==FrameChoice::Stop && (ms!=0 || link.guidance>=0 || link.handle ||
               link.pending_reply || link.broken_stream || !screen.inspect(1) ||
               !begin() ||
               !screen.create())){
                close(); return false;
            }
            screen.metadata_profile=FactoryHudMap;
            screen.inset_width=277; screen.inset_height=160;
            bool first=next==FrameChoice::Front;
            if(!link.pump() || !sameController() || link.selected_sink!=Link::HudSink ||
               link.width()!=277 || link.height()!=160 ||
               !screen.present(first?front:road,++sequence,false)){
                if(sameController() && link.selected_sink!=Link::HudSink)return detachOnly();
                close(); return false;
            }
            last=next;
        }
        return true;
    }
};
}
