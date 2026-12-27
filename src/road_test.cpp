#include <assert.h>
#include <stdio.h>
#include "road_session.hpp"
struct Link {
 enum {HudSink=2};
 int guidance=-1,selected_sink=2,closed=0,detached=0;
 unsigned handle=0;
 bool broken_stream=false,pending_reply=false,healthy=true;
 int width(){return 277;} int height(){return 160;}
 bool start_guidance(){guidance=5;handle=17;return true;}
 bool pump(){return healthy;}
 bool close(){++closed;return true;} bool detach(){++detached;return true;}
};
struct Screen {
 int sent=0,closed=0;
 bool inspect(int){return true;} bool create(){return true;}
 bool present(const unsigned char*,unsigned,bool){++sent;return true;}
 bool close(){++closed;return true;}
};
struct Guard {
 unsigned t=30000;bool route=false,on=true;
 unsigned now(){return t;}bool idle(){return !route;}
 bool allowed(speedcam::Alert){return on;}
 bool connect(Link&){return true;}void configure(Screen&){}
};
int main(){
 for(int i=0;i<12;i++){
    Link l;Screen s;Guard g;
    speedcam::RoadSession<Link,Screen,Guard> r(l,s,g);
    unsigned char pixel=0;
    speedcam::Alert a={42,1,180,60};
    assert(r.step({},0,nullptr) && !s.sent);
    if(i==10)g.route=true;
    if(i==11)l.handle=8;
    if(i>=10){assert(!r.step(a,g.t,&pixel) && !s.sent && !l.closed);continue;}
    assert(r.step(a,g.t,&pixel) && r.step(a,g.t,&pixel) && s.sent==1);
    a.metres=160;
    assert(r.step(a,g.t,&pixel) && s.sent==2);
    unsigned stamp=g.t;
    switch(i){
      case 0:a={};break;
      case 1:a.id++;break;
      case 2:stamp-=1501;break;
      case 3:g.on=false;break;
      case 4:g.t+=20000;stamp=g.t;break;
      case 5:l.healthy=false;break;
      case 6:a.types=64;break;
      case 7:g.route=true;break;
      case 8:l.selected_sink=1;break;
      case 9:l.handle++;break;
    }
    assert(!r.step(a,stamp,&pixel) && !r.step(a,g.t,&pixel));
    assert(s.sent==2 && s.closed==1 && l.closed==(i<7) && l.detached==(i>=7));
 }
 puts("PASS 12 HUD scenarios");
 return 0;
}

