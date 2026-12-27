#include "nbte_plugin.hpp"
#include "cds_data.hpp"
#ifdef SC_MENU
#include "menu_ui.hpp"
#ifdef SC_DAILY
#include "daily_plugin.hpp"
#endif
#endif
extern "C" int speedcamPublishFrames();
extern "C" int speedcamReleaseFrames();
namespace bridge {
bool openChannel();
void release();
int publish(unsigned,const unsigned short*);
}
namespace {
using namespace sc;
nbte::Timer timer;
unsigned tokens[Count]={Gear,Route}, seen[Count], registered;
bool receive(void* token,const bmw::BasicString<unsigned short>& text){
    if(!nbte::app() || !token)return false;
    unsigned i=*static_cast<unsigned*>(token);
    if(i>=registered)return false;
    int value=bridge::publish(i,text.raw());
    if(seen[i]<4){
        ++seen[i];
        nbte::log("CDS %s value=%d",names[i],value);
    }
    return true;
}
void subscribe(){
    auto* app=nbte::app();
    if(!app || registered)return;
    for(unsigned i=0;i<Count;++i){
        bmw::BasicString<char> key(names[i]);
        bmw::CdsDelegate d;
        d.object=tokens+i;
        d.stub=&receive;
        registered=i+1;
        app->cdsAddPropertyChangedEventHandler(key,0,d);
    }
}
bool start(bmw::PluginApp* app){
    if(!bridge::openChannel())return false;
    if(!speedcamPublishFrames()){bridge::release();return false;}
    nbte::log("HUD frames ready");
#ifdef SC_MENU
    scmenu::init(app);
#endif
    for(auto& n:seen)n=0;
    timer.start(app,1500,&subscribe);
#ifdef SC_DAILY
    beat();
    nbte::log("Daily supervisor pid=%d",dailySpawn());
#endif
    return true;
}
void finalize(bmw::PluginApp* app){
#ifdef SC_DAILY
    heartbeat.stop();
#endif
#ifdef SC_MENU
    scmenu::finish(app);
#endif
    timer.stop();
    while(registered){
        bmw::BasicString<char> key(names[--registered]);
        app->cdsRemovePropertyChangedEventHandler(key);
    }
    speedcamReleaseFrames();
    bridge::release();
}
}
NBTE_PLUGIN("SpeedCam",&start,&finalize)

#include "hud_render.hpp"
// Called only by the standalone RAM test. No HMI thread or display access.
extern "C" __attribute__((visibility("default")))
unsigned speedcamFrame(unsigned id){
    if(id>2)return 0;
    draw(id==1?0:22,id==2?30:22);
    unsigned pixels=0;
    for(unsigned j=3;j<sizeof packed;j+=4)if(packed[j])++pixels;
    return pixels;
}
