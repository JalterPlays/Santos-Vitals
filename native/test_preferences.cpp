#include "preferences.hpp"
#include <cassert>
using namespace santos;
int main(){
    Session s;
    Preferences p;
    p.profiles.push_back({L"City de Montréal",{43,11},{false,true}});
    p.current=1;p.hud=true;p.hotkeys=true;p.volume=25;p.hudStyle=1;p.alertCorner=2;
    p.keys[3]={2,116};
    p.tone[1]=4;p.wav[1]=L"C:\\Sons\\cloche.wav";
    Preferences copy;
    assert(copy.decode(p.encode()));
    assert(copy.hud && copy.hotkeys && copy.current==1 && copy.volume==25);
    assert(copy.keys[3]==p.keys[3] && copy.tone[1]==4 && copy.wav[1]==p.wav[1]);
    assert(copy.active().name==p.active().name && copy.hudStyle==1 && copy.alertCorner==2);
    copy.apply(s);
    assert(s.timers[0].minutes==43 && s.timers[1].minutes==11 && !s.timers[0].enabled);
    s.timers[1].defaultMinutes=90;
    copy.remember(s);
    copy.current=0; copy.apply(s);
    assert(s.timers[0].enabled && s.timers[1].minutes==120);
    copy.current=1; copy.apply(s);
    assert(s.timers[1].minutes==90);
    assert(!copy.decode("{}") && !copy.decode(std::string(66000,'x')));
    p.keys[0]=p.keys[1];assert(!copy.decode(p.encode()));
    p.keys=defaultKeysRP;p.profiles[0].minutes[1]=0;assert(!copy.decode(p.encode()));
    p.profiles.clear();assert(!copy.decode(p.encode()));
    assert(copy.current==1 && copy.active().minutes[1]==90);
    assert(!supportedKey({0,'F'}) && !supportedKey({4,'K'}) && !supportedKey({1,123}));
}
