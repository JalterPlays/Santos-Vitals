#include "release.hpp"
#include <algorithm>
#include <stdexcept>
#include <nlohmann/json.hpp>

namespace santos::update {
std::optional<Version> parseTag(std::string_view s){
    // Accept only canonical vMAJOR.MINOR.PATCH tags fitting Windows version fields.
    if(s.empty() || s.front()!='v') return {};
    std::size_t k=1;
    Version v{};
    for(unsigned i=0;i<v.size();++i){
        if(i && (k==s.size() || s[k++]!='.')) return {};
        auto start=k;
        while(k<s.size() && s[k]>='0' && s[k]<='9'){
            v[i]=10*v[i]+(s[k++]-'0');
            if(v[i]>65535) return {};
        }
        if(k==start || (k-start>1 && s[start]=='0')) return {};
    }
    if(k!=s.size()) return {};
    return v;
}

std::optional<Release> selectRelease(std::string_view body, Version current){
    using nlohmann::json;
    auto invalid=[](){throw std::invalid_argument("Invalid GitHub release");};
    const auto data=json::parse(body.begin(),body.end(),[](int depth, json::parse_event_t, json&){
        if(depth>32) throw std::invalid_argument("Excessive metadata nesting");
        return true;
    });
    if(data.at("draft")!=false || data.at("prerelease")!=false) invalid();
    std::string tag=data.at("tag_name").get<std::string>();
    auto v=parseTag(tag);
    if(!v) invalid();
    if(*v<=current) return {};
    auto& assets=data.at("assets");
    if(!assets.is_array()) invalid();
    std::string expected="https://github.com/"+std::string(repository)+"/releases/download/"+tag+"/SantosVitals.exe";
    std::optional<Release> result;
    for(const auto& file:assets){
        if(file.at("name")!="SantosVitals.exe") continue;
        if(result || file.at("state")!="uploaded" || file.at("browser_download_url")!=expected) invalid();
        if(!file.at("size").is_number_unsigned()) invalid();
        auto size=file.at("size").get<std::uint64_t>();
        auto digest=file.at("digest").get<std::string>();
        if(size<1024 || size>maxAsset || digest.size()!=71 || digest.compare(0,7,"sha256:")!=0 ||
           digest.find_first_not_of("0123456789abcdef",7)!=std::string::npos) invalid();
        result=Release{*v,tag,expected,digest.substr(7),static_cast<std::size_t>(size)};
    }
    if(!result) invalid();
    return result;
}

bool allowedCDN(std::wstring_view url){
    for(auto prefix:{L"https://release-assets.githubusercontent.com/",
                     L"https://objects.githubusercontent.com/",
                     L"https://github-releases.githubusercontent.com/"}){
        if(url.find(prefix)==0 && std::all_of(url.begin(),url.end(),[](wchar_t c){
            return c>32 && c<127 && c!=L'\\' && c!=L'#';
        })) return true;
    }
    return false;
}
}
