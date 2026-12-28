#include "release.hpp"
#include <algorithm>
#include <stdexcept>
#include <nlohmann/json.hpp>

namespace santos::update {
namespace {
[[noreturn]] void invalid(){throw std::invalid_argument("Invalid GitHub release");}
nlohmann::json parseJson(std::string_view body){
    using nlohmann::json;
    return json::parse(body.begin(),body.end(),[](int depth,json::parse_event_t,json&){
        if(depth>32)invalid();
        return true;
    });
}
void readDigest(Release& release,const nlohmann::json& file){
    if(!file.at("size").is_number_unsigned())invalid();
    auto size=file.at("size").get<std::uint64_t>();
    auto digest=file.at("digest").get<std::string>();
    if(size<1024 || size>maxAsset || digest.size()!=71 || digest.compare(0,7,"sha256:")!=0 ||
       digest.find_first_not_of("0123456789abcdef",7)!=std::string::npos)invalid();
    release.digest=digest.substr(7);
    release.size=static_cast<std::size_t>(size);
}
}

void readManifest(Release& release,std::string_view data){
    const auto file=parseJson(data);
    if(file.at("tag")!=release.tag || file.at("name")!="SantosVitals.exe")invalid();
    readDigest(release,file);
}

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
    const auto data=parseJson(body);
    if(data.at("draft")!=false || data.at("prerelease")!=false) invalid();
    std::string tag=data.at("tag_name").get<std::string>();
    auto v=parseTag(tag);
    if(!v) invalid();
    if(*v<=current) return {};
    auto& assets=data.at("assets");
    if(!assets.is_array()) invalid();
    // A release without attachments must point to an immutable Git commit.
    // Never read a mutable branch, or take a download URL from release notes.
    if(assets.empty()){
        auto commit=data.at("target_commitish").get<std::string>();
        if(commit.size()!=40 || commit.find_first_not_of("0123456789abcdef")!=std::string::npos)invalid();
        auto base="https://raw.githubusercontent.com/"+std::string(repository)+"/"+commit+"/windows/";
        return Release{*v,tag,base+"SantosVitals.exe","",0,base+"manifest.json"};
    }
    std::string expected="https://github.com/"+std::string(repository)+"/releases/download/"+tag+"/SantosVitals.exe";
    std::optional<Release> result;
    for(const auto& file:assets){
        if(file.at("name")!="SantosVitals.exe") continue;
        if(result || file.at("state")!="uploaded" || file.at("browser_download_url")!=expected) invalid();
        result=Release{*v,tag,expected,"",0};
        readDigest(*result,file);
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
