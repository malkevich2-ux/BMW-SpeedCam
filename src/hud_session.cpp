#define SPEEDCAM_HUD_ONLY
#include "cluster/video/native/control.hpp"
#include "cluster/video/native/native_screen.hpp"
using namespace kombi::pip::screen;
#include "hud_session.hpp"
struct SpeedCamControl : Control {
    bool detach(){
        bool ok=true;
        if(guidance>=0 && ::close(guidance)!=0)ok=false;
        if(control>=0 && ::close(control)!=0)ok=false;
        if(udp>=0 && ::close(udp)!=0)ok=false;
        guidance=control=udp=-1;
        selected_sink=UnknownSink;
        broken_stream=true; // terminal state, never recycle this connection
        return ok;
    }
};
template struct speedcam::HudSession<SpeedCamControl,ScreenOutput>;
// Use only with a fresh dedicated Control initialized with descriptors -1.
bool connectHudOnly(Control& link){
    if(link.control!=-1 || link.udp!=-1 || link.guidance!=-1 || link.handle ||
       link.pending_reply || link.broken_stream || link.selected_sink!=Control::UnknownSink)
        return false;
    link.rpc_session=1;
    link.map_profile=nbt::cluster::MapG30;
    if(link.connect_sink() && link.selected_sink==Control::HudSink)return true;
    link.close();
    return false;
}
