#define WINVER 0x0A00
#define _WIN32_WINNT 0x0A00
#define NOMINMAX
#include "update.hpp"
#include <winhttp.h>
#include <bcrypt.h>
#include <array>
#include <vector>

namespace santos::update {
namespace {
struct Internet {
    HINTERNET h;
    explicit Internet(HINTERNET value):h(value){ if(!h)throw Stage::Offline; }
    Internet(const Internet&)=delete;
    ~Internet(){WinHttpCloseHandle(h);}
};

std::string get(HINTERNET session,std::wstring url,bool metadata,std::size_t limit){
    // The caller supplies a fixed API URL or an exact URL checked in selectRelease.
    // Do not follow repo renames, downgrade TLS, send credentials or follow arbitrary redirects.
    const auto start=GetTickCount64();
    for(int redirects=0;redirects<4;++redirects){
        if(GetTickCount64()-start>60000)throw Stage::Offline;
        auto slash=url.find(L'/',8);
        if(slash==std::wstring::npos||url.find(L"https://")!=0)throw Stage::InvalidRelease;
        auto server=url.substr(8,slash-8);
        Internet conn(WinHttpConnect(session,server.c_str(),INTERNET_DEFAULT_HTTPS_PORT,0));
        Internet req(WinHttpOpenRequest(conn.h,L"GET",url.c_str()+slash,nullptr,
                                       WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,
                                       WINHTTP_FLAG_SECURE|WINHTTP_FLAG_REFRESH|WINHTTP_FLAG_ESCAPE_DISABLE));
        DWORD disable=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;
        if(!WinHttpSetOption(req.h,WINHTTP_OPTION_DISABLE_FEATURE,&disable,sizeof disable))throw Stage::Offline;
        auto headers=metadata?L"Accept: application/vnd.github+json\r\nX-GitHub-Api-Version: 2022-11-28\r\n":
                              L"Accept: application/octet-stream\r\n";
        if(!WinHttpSendRequest(req.h,headers,(DWORD)-1L,nullptr,0,0,0) ||
           !WinHttpReceiveResponse(req.h,nullptr))throw Stage::Offline;
        DWORD code=0,n=sizeof code;
        if(!WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
                                nullptr,&code,&n,nullptr))throw Stage::Offline;
        if(code==404)throw Stage::Unavailable;
        if(code==429||code==403)throw Stage::RateLimit;
        if(!metadata && (code==301||code==302||code==303||code==307||code==308)){
            std::vector<wchar_t> location(8192);
            DWORD len=DWORD(location.size()*sizeof(wchar_t));
            if(!WinHttpQueryHeaders(req.h,WINHTTP_QUERY_LOCATION,nullptr,location.data(),&len,nullptr))
                throw Stage::InvalidRelease;
            url.assign(location.data(),len/sizeof(wchar_t));
            if(!allowedCDN(url))throw Stage::InvalidRelease;
            continue;
        }
        if(code!=200)throw Stage::Offline;
        std::string body;
        if(!metadata)body.reserve(limit);
        char buf[32768];DWORD read=0;
        for(;;){
            if(GetTickCount64()-start>60000 || !WinHttpReadData(req.h,buf,sizeof buf,&read))throw Stage::Offline;
            if(!read)break;
            if(read>limit-body.size())throw Stage::VerificationFailed;
            body.append(buf,read);
        }
        return body;
    }
    throw Stage::InvalidRelease;
}
}

bool matches(const Release& release,const std::string& bytes){
    if(bytes.size()!=release.size || bytes.size()>maxAsset || release.digest.size()!=64)return false;
    BCRYPT_ALG_HANDLE sha=nullptr;
    if(BCryptOpenAlgorithmProvider(&sha,BCRYPT_SHA256_ALGORITHM,nullptr,0)!=0)return false;
    std::array<unsigned char,32> hash{};
    auto status=BCryptHash(sha,nullptr,0,reinterpret_cast<PUCHAR>(const_cast<char*>(bytes.data())),
                            static_cast<ULONG>(bytes.size()),hash.data(),ULONG(hash.size()));
    BCryptCloseAlgorithmProvider(sha,0);
    if(status!=0)return false;
    constexpr char digits[]="0123456789abcdef";
    for(std::size_t i=0;i<hash.size();++i)
        if(release.digest[2*i]!=digits[hash[i]>>4] || release.digest[2*i+1]!=digits[hash[i]&15])return false;
    return true;
}

void fetch(Job& job) noexcept {
    try{
        std::string agent="SantosVitals/" SV_VERSION;
        WINHTTP_PROXY_INFO config{};
        bool fixed=WinHttpGetDefaultProxyConfiguration(&config) && config.dwAccessType==WINHTTP_ACCESS_TYPE_NAMED_PROXY;
        GlobalFree(config.lpszProxy);
        GlobalFree(config.lpszProxyBypass);
        DWORD mode=fixed?WINHTTP_ACCESS_TYPE_DEFAULT_PROXY:WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY;
        Internet net(WinHttpOpen(std::wstring(agent.begin(),agent.end()).c_str(),mode,
                                WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0));
        if(!WinHttpSetTimeouts(net.h,6000,8000,12000,15000))throw Stage::Offline;
        auto api=std::string("https://api.github.com/repos/")+repository+"/releases/latest";
        auto metadata=get(net.h,std::wstring(api.begin(),api.end()),true,1024*1024);
        job.release=selectRelease(metadata);
        if(!job.release){job.stage=Stage::Current;return;}
        auto& r=*job.release;
        if(!r.manifestUrl.empty()){
            auto manifest=get(net.h,std::wstring(r.manifestUrl.begin(),r.manifestUrl.end()),true,4096);
            readManifest(r,manifest);
        }
        job.stage=Stage::Downloading;
        job.bytes=get(net.h,std::wstring(r.url.begin(),r.url.end()),false,r.size);
        job.stage=Stage::Verifying;
        job.stage=matches(r,job.bytes)?Stage::Ready:Stage::VerificationFailed;
    }catch(Stage s){job.stage=s;}
    catch(...){job.stage=Stage::InvalidRelease;}
}
}
