#include "release.hpp"
#include <cassert>
#include <stdexcept>
using namespace santos::update;
int main(){
    assert(parseTag("v" SV_VERSION)==installed);
    assert(parseTag("v1.10.0")>parseTag("v1.9.99"));
    for(auto s:{"","1.2.3","v1.2.","v1.02.0","v2.0","v2.0.0rc1","v1.2.3.4","v-1.2.3",
                "v4.5.65536","v99999999999.0.0","v../test","v3.0.1?xyz"}) assert(!parseTag(s));
    assert(allowedCDN(L"https://release-assets.githubusercontent.com/asset?token=A%20B"));
    for(auto s:{L"http://objects.githubusercontent.com/x",L"https://evil.com/test",
                L"https://release-assets.githubusercontent.com.evil/a",L"https://objects.githubusercontent.com@evil/a"})
        assert(!allowedCDN(s));
    std::string data=R"({"tag_name":"v1.10.0","draft":false,"prerelease":false,"assets":[
      {"name":"README.txt"},{"name":"SantosVitals.exe","state":"uploaded","size":610000,
      "browser_download_url":"https://github.com/JalterPlays/Santos-Vitals/releases/download/v1.10.0/SantosVitals.exe",
      "digest":"sha256:aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"}]})";
    auto update=selectRelease(data,{1,9,1});
    assert(update && update->tag=="v1.10.0" && update->size==610000 && update->digest.size()==64);
    assert(!selectRelease(data,{1,10,0}));
    assert(!selectRelease(data,{1,10,1}));
    auto refuse=[](std::string bad){
        try{selectRelease(bad,{1,9,1});assert(false);}catch(const std::exception&){}
    };
    refuse("not JSON");
    auto change=[&](std::string from,std::string to){
        auto bad=data; bad.replace(bad.find(from),from.size(),to); refuse(bad);
    };
    change("false","true");change("prerelease\":false","prerelease\":true");
    change("610000","0");change("610000","33554433");change("610000","610000.8");
    change("download/v1.10.0","download/v1.11.0");change("uploaded","open");
    change("JalterPlays","AnotherOwner");change("SantosVitals.exe","Other.exe");
    change("sha256:","md5:");change("aaaa","zzzz");change("digest","missing");
    change("v1.10.0","v2.0.0-beta");change("https://","http://");
}
