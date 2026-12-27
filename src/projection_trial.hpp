#pragma once
namespace speedcam {
enum class FrameChoice { Stop, Front, Road };
struct ProjectionState {
    bool current;
    int selection, width, height;
    bool parked, navigationIdle, warningsClear;
};
class ProjectionTrial {
    bool stopped=false;
    unsigned last=0;
public:
    FrameChoice step(unsigned elapsedMs, const ProjectionState &s) {
        if(stopped || elapsedMs<last || elapsedMs>=20000 || !s.current ||
           s.selection!=0 || s.width!=277 || s.height!=160 ||
           !s.parked || !s.navigationIdle || !s.warningsClear){
            stopped=true;
            return FrameChoice::Stop;
        }
        last=elapsedMs;
        return elapsedMs<10000 ? FrameChoice::Front : FrameChoice::Road;
    }
};
}
