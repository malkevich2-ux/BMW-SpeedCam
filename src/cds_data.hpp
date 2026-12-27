#pragma once
namespace sc {
enum Signal { Gear, Route, Count };
static const char* const names[Count]={"driving.gear","navigation.guidanceStatus"};
struct Sample { int value; unsigned at; unsigned serial; };
struct Data { Sample fields[Count]; };
#ifdef SC_DAILY
struct Channel { unsigned version, sequence; Data data; unsigned heartbeat; };
#else
struct Channel { unsigned version, sequence; Data data; };
static_assert(sizeof(Channel)==32,"CDS layout");
#endif
inline void spaces(const unsigned short*& s){
    while(*s==32 || *s==9 || *s==10 || *s==13)++s;
}
inline bool token(const unsigned short*& s,unsigned c){
    spaces(s);
    if(*s!=c)return false;
    ++s;return true;
}
// Accept only a complete, single-field numeric CDS object. Unknown = -1.
inline int decode(unsigned id,const unsigned short* raw){
    if(!raw || id>=Count)return -1;
    unsigned short buf[96];
    unsigned n=0;
    for(;n<96;++n)if(!(buf[n]=raw[n]))break;
    if(n==96)return -1;
    const unsigned short* s=buf;
    const char* key=names[id];
    while(*key++!='.'){}
    if(!token(s,'{') || !token(s,'"'))return -1;
    while(*key)if(*s++!=unsigned(*key++))return -1;
    if(*s!='"')return -1;
    ++s;
    if(!token(s,':'))return -1;
    spaces(s);
    if(*s<'0'||*s>'9')return -1;
    int v=*s++-'0';
    if(*s>='0' && *s<='9'){
        if(!v)return -1;
        v=v*10+*s++-'0';
    }
    if(!token(s,'}'))return -1;
    spaces(s);
    return *s || v>15 || (id==Gear && v==0) ? -1:v;
}
inline void accept(Data& d,unsigned id,const unsigned short* raw,unsigned now){
    if(id>=Count)return;
    Sample& f=d.fields[id];
    f.value=decode(id,raw);f.at=now;
    if(!++f.serial)++f.serial;
}
// Necessary conditions only. Neither Check Control nor ownership is inferred.
inline bool parkedAndIdle(const Data& d,unsigned now){
    for(unsigned i=0;i<Count;++i){
        const Sample& f=d.fields[i];
        if(!f.serial || now-f.at>250 || f.value!=(i==Gear?3:0))return false;
    }
    return true;
}
}
