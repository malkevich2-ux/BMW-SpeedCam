#pragma once
#include "alerts.hpp"
#include <vector>
#include <algorithm>
namespace speedcam {
// Input is the complete set of in-range candidates, independent of HUD focus.
class SoundAlert {
    std::vector<unsigned> latched;
    AlertSelector speedTarget;
public:
    // Speed in thousandths of km/h. An unavailable fix is not a zone exit.
    Alert step(const std::vector<Alert>& hits,int milliKph,bool fresh,bool enabled){
        if(!fresh || milliKph<0 || milliKph>350000)return {};
        Alert best={},held={};
        std::vector<unsigned> keep;
        for(const auto& a:hits){
            if(!a.id || !validTypes(a.types) || !(a.types&Speed) || a.limit<1 ||
               a.limit>299 || a.metres<1 || a.metres>2000)continue;
            if(milliKph>(a.limit+15)*1000 &&
               std::find(latched.begin(),latched.end(),a.id)!=latched.end())keep.push_back(a.id);
            if(a.id==speedTarget.previous)held=a;
            if(!best.id || a.metres<best.metres ||
               (a.metres==best.metres && a.id<best.id))best=a;
        }
        latched.swap(keep);
        Alert options[]={best,held};
        Alert a=speedTarget.choose(options,2);
        if(!enabled || !a.id || milliKph<(a.limit+18)*1000 ||
           std::find(latched.begin(),latched.end(),a.id)!=latched.end())return {};
        latched.push_back(a.id);
        return a;
    }
};
}
