#pragma once
#include "config.hpp"
#include "speedcam.hpp"
#include "alerts.hpp"
#include "car/gps.hpp"
#include <algorithm>
#include <vector>
namespace speedcam {
struct Camera {
    double lat,lon,heading;
    unsigned id;
    unsigned short range;
    unsigned char types;
    unsigned short limit;
};
struct Database {
    std::vector<Camera> rows;
    static bool field(char*& p,unsigned max,unsigned& value){
        if(*p<'0'||*p>'9')return false;
        value=0;
        do{
            unsigned digit=*p++-'0';
            if(value>max/10 || (value==max/10 && digit>max%10))return false;
            value=value*10+digit;
        }while(*p>='0' && *p<='9');
        return true;
    }
    int load(const char* path){
        File db(fopen(path,"rb"),fclose);
        if(!db)return 3;
        std::vector<Camera> next;
        char line[256];
        int rc,format=0;
        while((rc=readLine(db.get(),line))>0){
            Camera t={};
            char* p=line;
            double* coords[]={&t.lat,&t.lon,&t.heading};
            for(int i=0;i<3;i++){
                if(i && *p++!=',')return 4;
                char* end;
                *coords[i]=strtod(p,&end);
                if(p==end)return 4;
                p=end;
            }
            if(!(fabs(t.lat)<89 && fabs(t.lon)<=180 &&
               (t.heading==-1 || (t.heading>=0 && t.heading<360))) ||
               next.size()>=250000)return 4;
            int columns=*p==','?7:3;
            if(format && format!=columns)return 4;
            format=columns;
            unsigned types=Speed,limit=0,range=0;
            t.id=unsigned(next.size()+1);
            if(columns==7){
                ++p;
                if(!field(p,0xffffffffu,t.id)||!t.id||*p++!=','||
                   !field(p,255,types)||!validTypes(types)||*p++!=','||
                   !field(p,299,limit)||(limit && !(types&Speed))||*p++!=','||
                   !field(p,2000,range))return 4;
            }
            if(p[strspn(p," \t\r")])return 4;
            t.types=types;t.limit=limit;t.range=range;
            next.push_back(t);
        }
        if(rc<0 || next.empty())return 5;
        if(format==7){
            std::sort(next.begin(),next.end(),[](const Camera&a,const Camera&b){return a.id<b.id;});
            for(size_t i=1;i<next.size();i++)if(next[i].id==next[i-1].id)return 4;
        }
        std::sort(next.begin(),next.end(),[](const Camera&a,const Camera&b){return a.lat<b.lat;});
        rows.swap(next);
        return 0;
    }
    void find(const nbt::car::CarFix& f,unsigned elapsed,const Config& c,bool nav,
              std::vector<Alert>& hits) const {
        hits.clear();
        if(!c.enabled || nav || !f.ext || (!f.lat_e7 && !f.lon_e7) ||
           f.speed<100 || f.gpsFix<3 || elapsed>2000 || elapsed+unsigned(c.delay)>4000)return;
        double age=(elapsed+c.delay)*.001,kph=f.speed*.036;
        double lat=f.lat_e7/1e7,lon=f.lon_e7/1e7;
        double course=nbt::car::headingToBearingE6(f.heading)/1e6;
        double span=(c.warning+age*kph/3.6+c.lateral+1)/111195.;
        auto it=std::lower_bound(rows.begin(),rows.end(),lat-span,
            [](const Camera& t,double x){return t.lat<x;});
        for(;it!=rows.end() && it->lat<=lat+span;++it){
            int range=it->range && it->range<c.warning?it->range:c.warning;
            int d=distanceConfigured(lat,lon,course,kph,age,true,nav,it->lat,it->lon,
                it->heading,range,c.heading,c.lateral);
            if(d>0)hits.push_back(Alert{it->id,it->types,d,it->limit});
        }
    }
    int detect(const nbt::car::CarFix& f,unsigned elapsed,const Config& c,bool nav) const {
        std::vector<Alert> hits;
        find(f,elapsed,c,nav,hits);
        AlertSelector selector;
        int d=selector.choose(hits.data(),hits.size()).metres;
        return !d?-1:d<=c.icon?0:d;
    }
};
}
