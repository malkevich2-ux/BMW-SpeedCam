#pragma once
#include "menu_state.hpp"
namespace scmenu {
static State current;
static unsigned index[Count];
static void refresh(bmw::PluginApp* app,bool ok){
    for(unsigned i=0;i<Count;i++)app->updateModel(Model+i,current.get(i));
    app->updateModel(Status,!ok?"Save failed":current.get(Master)?"SpeedCam ON":"SpeedCam OFF");
}
static bool selected(void* token,const bmw::Parcel&){
    auto app=nbte::app();
    if(!app || !token)return false;
    unsigned i=*static_cast<unsigned*>(token);
    State next=current;
    if(!next.toggle(i))return false;
    bool ok=writeState(next);
    if(ok)current=next;
    refresh(app,ok);
    nbte::log("MENU action=%u bits=%u saved=%d",Action+i,current.bits,int(ok));
    return true;
}
static void init(bmw::PluginApp* app){
    current=defaults();
    bool ok=readState(current) || writeState(current);
    for(unsigned i=0;i<Count;i++){
        index[i]=i;
        bmw::ActionDelegate d;
        d.object=&index[i];d.stub=&selected;
        app->addHandler(Action+i,d);
    }
    refresh(app,ok);
    nbte::log("MENU ready bits=%u store=%d",current.bits,int(ok));
}
static void finish(bmw::PluginApp* app){
    for(unsigned i=0;i<Count;i++)app->removeHandler(Action+i);
}
}
