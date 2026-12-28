#pragma once
#include "timer.hpp"
#include <sstream>
#include <string>

namespace santos::update {
// Only share numeric timer data. The installer authenticates the matching
// instance through two named events before applying this temporary state.
inline std::wstring snapshot(const Session& session){
    std::wostringstream out;
    out<<int(session.state);
    for(auto& timer:session.timers)
        out<<L' '<<(session.running()?timer.deadline:timer.left);
    out<<L" 2 "<<session.elapsed<<L' '<<session.activeSince;
    for(int i=0;i<2;i++){
        auto& t=session.timers[i];
        out<<L' '<<session.consumed[i]<<L' '<<t.span<<L' '<<t.snoozed<<L' '<<t.recentUntil;
    }
    return out.str();
}
inline bool restoreSnapshot(std::wistream& in,Session& session,Ms now){
    int state=-1;
    Ms times[2]{};
    if(!(in>>state>>times[0]>>times[1])||state<0||state>2)return false;
    Session restored=session;
    restored.activeSince=now;
    std::wstring extra;
    // v1.2 through v1.4 supplied only state and the two times.
    if(in>>extra){
        if(extra!=L"2" || !(in>>restored.elapsed>>restored.activeSince) ||
           restored.activeSince>now || restored.elapsed>now)return false;
        for(int i=0;i<2;i++){
            auto& t=restored.timers[i];
            if(!(in>>restored.consumed[i]>>t.span>>t.snoozed>>t.recentUntil) ||
               !t.span || t.span>maxCycle || t.recentUntil>now+minute)return false;
        }
        if(in>>extra)return false;
    }
    if(restored.any())restored.state=static_cast<Session::State>(state);
    for(int i=0;i<2;i++){
        auto& timer=restored.timers[i];
        if(!timer.enabled)continue;
        if(restored.running()){
            timer.deadline=std::min(times[i],now+timer.span);
            timer.left=timer.deadline>now?timer.deadline-now:0;
        }else if(restored.state==Session::State::Paused){
            timer.left=std::clamp<Ms>(times[i],1,timer.span);
        }
    }
    session=restored;
    return true;
}
}
