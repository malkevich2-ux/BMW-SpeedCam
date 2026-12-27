#pragma once
#include "database.hpp"
#ifndef SC_LOCAL_DB
#include "primary_meta.hpp"
#endif
namespace speedcam {
#if !defined(PRIMARY_HOST) && !defined(SC_LOCAL_DB)
asm(".pushsection .rodata\n.balign 4\n.global osc_data\nosc_data:\n.incbin \"primary.bin\"\n.global osc_end\nosc_end:\n.popsection\n");
extern "C" const unsigned char osc_data[],osc_end[];
#endif
inline bool decodeRows(Database& db,const unsigned char* data,size_t length,unsigned count,unsigned expected){
    if(!data || !count || count>250000 || length!=count*18u)return false;
    unsigned crc=~0u;
    for(size_t i=0;i<length;i++){
        crc^=data[i];
        for(int b=0;b<8;b++)crc=(crc>>1)^((crc&1)?0xedb88320u:0);
    }
    if(~crc!=expected)return false;
    std::vector<Camera> rows;
    rows.reserve(count);
    for(unsigned i=0;i<count;i++){
        auto p=data+18*i;
        int32_t lat,lon;
        int16_t h;
        Camera c={};
        memcpy(&lat,p,4);memcpy(&lon,p+4,4);memcpy(&c.id,p+8,4);
        memcpy(&h,p+12,2);memcpy(&c.range,p+14,2);
        c.lat=lat/1e7;c.lon=lon/1e7;c.heading=h;c.types=p[16];c.limit=p[17];
        if(!c.id || !validTypes(c.types) || (c.types&Dummy) || (c.limit && !(c.types&Speed)) ||
           h< -1 || h>=360 || c.range>2000 || fabs(c.lat)>=89 || fabs(c.lon)>180 ||
           (i && rows.back().lat>c.lat))return false;
        rows.push_back(c);
    }
    db.rows.swap(rows);
    return true;
}
#ifdef SC_LOCAL_DB
inline bool loadPrimary(Database& db){
    File fp(fopen("cameras.bin","rb"),fclose);
    unsigned header[3]={};
    if(!fp || fread(header,1,12,fp.get())!=12 || memcmp(header,"SC01",4) ||
       !header[1] || header[1]>250000)return false;
    std::vector<unsigned char> data(header[1]*18u);
    return fread(data.data(),1,data.size(),fp.get())==data.size() &&
        fgetc(fp.get())==EOF && !ferror(fp.get()) &&
        decodeRows(db,data.data(),data.size(),header[1],header[2]);
}
#else
inline bool loadPrimaryData(Database& db,const unsigned char* data,size_t length){
    return decodeRows(db,data,length,OSC_ROWS,OSC_CRC);
}
#ifndef PRIMARY_HOST
inline bool loadPrimary(Database& db){
    return loadPrimaryData(db,osc_data,uintptr_t(osc_end)-uintptr_t(osc_data));
}
#endif
#endif
// Synthetic fixes, real records. Require the actual selector to choose each expected ID.
inline bool primarySlides(const Database& db, Alert* slides){
    const unsigned wanted[]={Speed,Lane,StopLine|TrafficLight,TrafficLight,Passing|Speed,
                             Speed|StopLine|TrafficLight,Video,Mobile|Speed};
    Config cfg;
    cfg.delay=0;
    std::vector<Alert> candidates;
    AlertSelector selector;
    for(unsigned n=0;n<8;n++){
        bool found=false;
        for(const auto& c:db.rows){
            if(c.types!=wanted[n] || c.heading<0 || (c.range && c.range<200))continue;
            double rad=0.017453292519943295;
            nbt::car::CarFix f={};
            f.ext=true;f.gpsFix=4;f.speed=2000;
            f.heading=(256-int(c.heading*256/360+0.5))%256;
            double bearing=nbt::car::headingToBearingE6(f.heading)/1e6*rad;
            double dist=180-15*n;
            f.lat_e7=int((c.lat-dist*cos(bearing)/111195)*1e7);
            f.lon_e7=int((c.lon-dist*sin(bearing)/(111195*cos(c.lat*rad)))*1e7);
            db.find(f,0,cfg,false,candidates);
            Alert a=selector.choose(candidates.data(),candidates.size());
            if(a.id!=c.id || fabs(a.metres-dist)>1)continue;
            slides[n]=a;found=true;break;
        }
        if(!found)return false;
    }
    return true;
}
}
