#pragma once
#include "hud_position.hpp"
#include "timer.hpp"
#include <string>
#include <vector>

namespace santos {
struct Profile {
    std::wstring name=L"Default";
    std::array<int,2> minutes{initialMinutes,initialMinutes};
    std::array<bool,2> enabled{true,true};
};
constexpr size_t profileLimit=8;
constexpr int toneCount=4;
constexpr int hotkeyCount=7;
struct Shortcut {
    unsigned mods=3,key=0; // MOD_CONTROL | MOD_ALT
    bool operator==(const Shortcut& other)const{return mods==other.mods && key==other.key;}
};
constexpr std::array<Shortcut,hotkeyCount> defaultKeysRP{{
    {3,'F'},{3,'D'},{3,'B'},{3,'5'},{3,'0'},{3,'P'},{3,'H'}
}};
struct Preferences {
    std::vector<Profile> profiles{Profile{}};
    int current=0;
    std::array<int,2> tone{0,1};
    std::array<std::wstring,2> wav{};
    int volume=75,alertCorner=3,alertSize=100,alertDuration=8,alertOpacity=100;
    int hudCorner=1,hudStyle=0,hudOpacity=85,hudSize=100;
    HudPosition hudPosition;
    bool checkOnLaunch=true;
    bool hud=false,minTray=true,closeTray=false,hotkeys=false;
    std::array<Shortcut,hotkeyCount> keys=defaultKeysRP;

    Profile& active(){return profiles.at(current);}
    void remember(const Session& s){
        for(int i=0;i<2;i++){
            active().minutes[i]=s.timers[i].defaultMinutes;
            active().enabled[i]=s.timers[i].enabled;
        }
    }
    void apply(Session& s,bool restart=true){
        for(int i=0;i<2;i++){
            s.timers[i].defaultMinutes=active().minutes[i];
            if(restart)s.timers[i].enabled=active().enabled[i];
        }
        if(restart)s.reset();
    }
    std::string encode() const;
    bool decode(const std::string& text);
};
inline bool supportedKey(Shortcut k){
    // No unmodified game keys, OS shortcuts or the debugger-reserved F12.
    return (k.mods&3) && !(k.mods&~7u) &&
        ((k.key>='0'&&k.key<='9')||(k.key>='A'&&k.key<='Z')||(k.key>=112&&k.key<=122));
}
}
