#pragma once
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <memory>
struct Config {
    bool enabled=true;
    int warning=500, icon=100, delay=2000, heading=30, lateral=15;
    bool logging=true;
    bool sound=false;
};
typedef std::unique_ptr<FILE,decltype(&fclose)> File;
// Reject truncated lines and embedded NULs, including on the last line.
inline int readLine(FILE* fp,char (&line)[256]){
    int n=0,c;
    while((c=fgetc(fp))!=EOF && c!='\n'){
        if(!c || n==255) return -1;
        line[n++]=char(c);
    }
    line[n]=0;
    return ferror(fp)?-1:(n || c!=EOF);
}
inline bool configure(const char* path, Config& out){
    File fp(fopen(path,"rb"),fclose);
    if(!fp) return false;
    Config tmp;
    const char* names[]={"enabled","warning_distance","icon_only_distance","gps_delay_ms",
        "heading_tolerance","lateral_tolerance","sound_enabled","respect_factory_navigation","logging_enabled"};
    int* values[]={nullptr,&tmp.warning,&tmp.icon,&tmp.delay,&tmp.heading,&tmp.lateral};
    char line[256],key[64],value[32],extra;
    unsigned seen=0;
    int rc;
    while((rc=readLine(fp.get(),line))>0){
        char* p=line+strspn(line," \t\r");
        if(!*p || *p=='#' || *p==';') continue;
        if(sscanf(p,"%63[a-z_] = %31s %c",key,value,&extra)!=2) return false;
        int i=0;
        while(i<9 && strcmp(names[i],key)) ++i;
        if(i==9 || (seen&(1u<<i))) return false;
        seen|=1u<<i;
        if(i>=1 && i<=5){
            if(strlen(value)>4 || strspn(value,"0123456789")!=strlen(value)) return false;
            *values[i]=atoi(value);
        } else {
            bool b=!strcmp(value,"true");
            if(!b && strcmp(value,"false")) return false;
            if(i==7 && !b) return false;
            if(i==6) tmp.sound=b;
            if(i==0) tmp.enabled=b;
            if(i==8) tmp.logging=b;
        }
    }
    if(rc<0 || !seen || tmp.icon>=tmp.warning || tmp.warning>2000 ||
       tmp.delay>3000 || tmp.heading>90 || tmp.lateral<1 || tmp.lateral>100) return false;
    out=tmp;
    return true;
}
