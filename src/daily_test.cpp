#define SC_DAILY
#define main originalTrials
#include "road_test.cpp"
#undef main
int main(){
    Guard g;
    unsigned char pixel=0;
    for(int n=0;n<100;n++){
        Link l;Screen screen;
        speedcam::RoadSession<Link,Screen,Guard> session(l,screen,g);
        g.t+=1800000;
        assert(session.step({},0,nullptr) && !session.target);
        speedcam::Alert a={1,1,500,60};
        for(int i=0;i<400;i++){
            g.t+=200;
            a.metres--;
            assert(session.step(a,g.t,&pixel));
        }
        a.id=2;
        assert(session.step(a,g.t,&pixel) && screen.sent==401);
        assert(session.step(a,g.t,&pixel) && screen.sent==401);
        if(n%3==0)assert(!session.step({},0,nullptr));
        if(n%3==1)assert(!session.step(a,g.t-1501,&pixel));
        if(n%3==2){g.on=false;assert(!session.step(a,g.t,&pixel));g.on=true;}
        assert(session.released && l.closed==1 && screen.closed==1);
    }
    puts("PASS 100 simulated sessions, 40100 frames, idle gaps, GPS loss, toggles, same-distance handover");
}
