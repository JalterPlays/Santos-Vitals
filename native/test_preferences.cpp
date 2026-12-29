#include "preferences.hpp"
#include <cassert>
#include <nlohmann/json.hpp>
using namespace santos;
int main(){
    Session s;
    Preferences p;
    p.profiles.push_back({L"City de Montréal",{43,11},{false,true}});
    p.current=1;p.hud=true;p.hotkeys=true;p.volume=25;p.hudStyle=1;p.alertCorner=2;
    p.keys[3]={2,116};
    p.tone[1]=4;p.wav[1]=L"C:\\Sons\\cloche.wav";
    Preferences copy;
    assert(p.checkOnLaunch&&!p.hudPosition.custom());
    p.checkOnLaunch=false;
    p.hudPosition={L"\\\\.\\DISPLAY2",.125,.95};
    assert(copy.decode(p.encode()));
    assert(!copy.checkOnLaunch&&copy.hudPosition.display==p.hudPosition.display);
    assert(copy.hudPosition.x==.125&&copy.hudPosition.y==.95);
    auto legacy=nlohmann::json::parse(p.encode());
    legacy.erase("hudPosition");legacy.erase("checkOnLaunch");
    assert(copy.decode(legacy.dump())&&copy.checkOnLaunch&&!copy.hudPosition.custom());
    for(auto bad:{"null","[]","{}","1",R"({"display":"X","x":4,"y":0})",
                  R"({"display":"X","x":false,"y":0})",R"({"display":"X","x":0,"y":-1})"}){
        legacy["hudPosition"]=nlohmann::json::parse(bad);
        assert(copy.decode(legacy.dump())&&!copy.hudPosition.custom());
    }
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

    // Pixel-exact restoration, including a screen to the left of the primary.
    for(auto axis:{HudAxis{-1920,1920,254},HudAxis{40,1040,88},HudAxis{0,132,132}}){
        for(int px=axis.origin;px<=axis.origin+axis.travel();px++)
            assert(axis.place(axis.offset(px))==px);
        assert(axis.drag(-10000,.3)==axis.origin);
        assert(axis.drag(10000,.7)==axis.origin+axis.travel());
    }
    const HudAxis small{0,1440,254},large{1440,2160,381};
    assert(small.drag(591,.5)==464);
    assert(large.place(small.offset(small.travel()))==3219);
    assert(large.drag(2000,.5)==1809);
}
