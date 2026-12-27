#pragma once
namespace scmenu {
enum {Master=0,Hud=1,Sound=2,FirstType=3,MobileOption=9,Count=10,
      Action=17420,Model=17440,Status=17460};
struct State {
    unsigned bits;
    bool get(unsigned i)const{return i<Count && (bits&(1u<<i));}
    bool toggle(unsigned i){
        if(i>=Count)return false;
        bits^=1u<<i;
        return true;
    }
    unsigned encode()const{
        return 0x53100000u | ((bits^1023u)<<10) | bits;
    }
    bool decode(unsigned word){
        State temp={word&1023u};
        if(temp.encode()!=word)return false;
        bits=temp.bits;
        return true;
    }
    unsigned filter(unsigned types)const{
        if(!get(Master) || (types&64) || ((types&128)&&!get(MobileOption)))return 0;
        unsigned visible=types & ((bits>>FirstType)&63u);
        if((types&128) && (visible&1))visible|=128;
        return visible;
    }
};
// Disabled until the owner turns it on. HUD and camera categories preselected.
inline State defaults(){return State{1018u};}
bool readState(State&);
bool writeState(State);
}
