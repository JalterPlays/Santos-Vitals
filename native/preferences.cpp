#include "preferences.hpp"
#include <nlohmann/json.hpp>
#include <codecvt>
#include <locale>

namespace santos {
using json=nlohmann::json;
namespace {
std::string utf8(const std::wstring& s){
    return std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>>().to_bytes(s);
}
std::wstring wide(const std::string& s){
    return std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>>().from_bytes(s);
}
}
std::string Preferences::encode() const{
    json j={{"schema",1},{"current",current},{"volume",volume},{"alertCorner",alertCorner},
        {"alertSize",alertSize},{"alertDuration",alertDuration},{"alertOpacity",alertOpacity},
        {"hudCorner",hudCorner},{"hudStyle",hudStyle},{"hudOpacity",hudOpacity},{"hudSize",hudSize},
        {"hud",hud},{"minTray",minTray},{"closeTray",closeTray},{"hotkeys",hotkeys},{"tone",tone},
        {"checkOnLaunch",checkOnLaunch},
        {"wav",{utf8(wav[0]),utf8(wav[1])}}};
    if(hudPosition.custom())j["hudPosition"]={{"display",utf8(hudPosition.display)},
        {"x",hudPosition.x},{"y",hudPosition.y}};
    for(auto& p:profiles)j["profiles"].push_back({{"name",utf8(p.name)},{"minutes",p.minutes},{"enabled",p.enabled}});
    for(auto k:keys)j["keys"].push_back({k.mods,k.key});
    return j.dump(2);
}
bool Preferences::decode(const std::string& text){
    // Parse into a separate object so incomplete files cannot half-apply settings.
    if(text.empty() || text.size()>65536)return false;
    try {
        auto j=json::parse(text,[](int depth,json::parse_event_t,json&){
            if(depth>10)throw std::invalid_argument("Settings too deeply nested");
            return true;
        });
        if(j.at("schema")!=1)return false;
        Preferences p;
        auto items=j.at("profiles");
        if(!items.is_array()||items.empty()||items.size()>profileLimit)return false;
        p.profiles.clear();
        for(auto& item:items){
            Profile server;
            server.name=wide(item.at("name").get<std::string>());
            if(server.name.empty()||server.name.size()>24 || server.name.find_first_of(L"\r\n\t")!=std::wstring::npos ||
                server.name.find(wchar_t(0))!=std::wstring::npos)return false;
            item.at("minutes").get_to(server.minutes);
            item.at("enabled").get_to(server.enabled);
            for(int m:server.minutes)if(m<1||m>maxMinutes)return false;
            p.profiles.push_back(server);
        }
        p.current=j.value("current",0);
        if(p.current<0 || size_t(p.current)>=p.profiles.size())return false;
        auto number=[&](const char* key,int& target,int lo,int hi){
            target=std::clamp(j.value(key,target),lo,hi);
        };
        number("volume",p.volume,1,100);
        number("alertCorner",p.alertCorner,0,3);number("alertSize",p.alertSize,75,150);
        number("alertDuration",p.alertDuration,3,30);number("alertOpacity",p.alertOpacity,40,100);
        number("hudCorner",p.hudCorner,0,3);number("hudSize",p.hudSize,75,150);
        number("hudStyle",p.hudStyle,0,1);number("hudOpacity",p.hudOpacity,40,100);
        p.hud=j.value("hud",false);
        p.checkOnLaunch=j.value("checkOnLaunch",true);
        // A missing or stale placement should never cost a user their profiles.
        const auto pos=j.find("hudPosition");
        if(pos!=j.end()&&pos->is_object()&&pos->contains("display")&&pos->at("display").is_string()
            &&pos->contains("x")&&pos->at("x").is_number()&&pos->contains("y")&&pos->at("y").is_number()){
            auto display=wide(pos->at("display").get<std::string>());
            double x=pos->at("x"),y=pos->at("y");
            if(display.size()<32&&display.find(wchar_t(0))==std::wstring::npos&&x>=0&&x<=1&&y>=0&&y<=1)
                p.hudPosition={display,x,y};
        }
        p.minTray=j.value("minTray",true);p.closeTray=j.value("closeTray",false);
        p.hotkeys=j.value("hotkeys",false);
        for(int i=0;i<2;i++){
            p.tone[i]=std::clamp(j.at("tone").at(i).get<int>(),0,toneCount);
            p.wav[i]=wide(j.at("wav").at(i).get<std::string>());
            if(p.wav[i].size()>260||p.wav[i].find(wchar_t(0))!=std::wstring::npos)return false;
        }
        for(int i=0;i<hotkeyCount;i++){
            auto key=j.at("keys").at(i);
            Shortcut k{key.at(0).get<unsigned>(),key.at(1).get<unsigned>()};
            if(!supportedKey(k))return false;
            for(int n=0;n<i;n++)if(p.keys[n]==k)return false;
            p.keys[i]=k;
        }
        *this=std::move(p);
        return true;
    }catch(...){return false;}
}
}
