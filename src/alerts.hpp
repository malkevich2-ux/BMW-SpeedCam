#pragma once
#include <string.h>
namespace speedcam {
enum ControlType { Speed=1, Lane=2, StopLine=4, TrafficLight=8, Passing=16,
                   Video=32, Dummy=64, Mobile=128 };
inline bool validTypes(unsigned t){
    return (t && t<=31) || t==Dummy || t==Video || t==(Video|Passing) ||
           (t>=Mobile && t<=Mobile+31 && (t&Speed));
}
struct Alert {
    unsigned id, types;
    int metres, limit; // zero limit means unknown
};
struct AlertSelector {
    unsigned previous=0;
    Alert choose(const Alert* list,unsigned count){
        Alert best={},held={};
        for(unsigned i=0;list && i<count;i++){
            Alert a=list[i];
            if(!a.id || !validTypes(a.types) || a.metres<1 || a.metres>2000)continue;
            if(!(a.types&Speed) || a.limit<1 || a.limit>299)a.limit=0;
            if(a.id==previous)held=a;
            if(!best.id || a.metres<best.metres ||
               (a.metres==best.metres && a.id<best.id))best=a;
        }
        if(held.id && held.metres<=best.metres+10)best=held;
        previous=best.id;
        return best;
    }
};
}
