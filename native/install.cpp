#define WINVER 0x0A00
#define _WIN32_WINNT 0x0A00
#define NOMINMAX
#include "update.hpp"
#include <bcrypt.h>
#include <sstream>
#include <vector>

namespace santos::update {
namespace {
struct Handle {
    HANDLE h;
    explicit Handle(HANDLE value):h(value){}
    Handle(const Handle&)=delete;
    ~Handle(){if(h && h!=INVALID_HANDLE_VALUE)CloseHandle(h);}
};

std::wstring nonce(){
    unsigned char bytes[16];
    if(BCryptGenRandom(nullptr,bytes,sizeof bytes,BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0)return {};
    std::wstring id;
    for(auto b:bytes){
        id.push_back(L"0123456789abcdef"[b>>4]);
        id.push_back(L"0123456789abcdef"[b&15]);
    }
    return id;
}

std::wstring eventName(const std::wstring& id,const wchar_t* suffix){
    return L"Local\\SantosVitals.Update."+id+suffix;
}

bool correctVersion(const std::wstring& path,Version v){
    DWORD ignored=0;
    auto len=GetFileVersionInfoSizeW(path.c_str(),&ignored);
    if(!len || len>1024*1024)return false;
    std::vector<BYTE> data(len);
    if(!GetFileVersionInfoW(path.c_str(),0,len,data.data()))return false;
    UINT count=0;void* result=nullptr;
    if(!VerQueryValueW(data.data(),L"\\",&result,&count)||count<sizeof(VS_FIXEDFILEINFO))return false;
    auto& f=*static_cast<const VS_FIXEDFILEINFO*>(result);
    if(f.dwSignature!=VS_FFI_SIGNATURE||f.dwFileType!=VFT_APP ||
       f.dwFileVersionMS!=DWORD(MAKELONG(v[1],v[0]))||f.dwFileVersionLS!=DWORD(MAKELONG(0,v[2])))return false;
    return VerQueryValueW(data.data(),L"\\StringFileInfo\\040904B0\\InternalName",&result,&count) &&
           count>0 && std::wstring_view(static_cast<const wchar_t*>(result))==L"SantosVitals";
}

// Re-read under a no-write/no-delete handle and hold it until CreateProcessW returns.
bool verifiedFile(HANDLE file,const Release& release){
    LARGE_INTEGER size{};
    if(!GetFileSizeEx(file,&size)||size.QuadPart!=static_cast<LONGLONG>(release.size))return false;
    std::string bytes(release.size,'\0');
    DWORD read=0;
    if(!ReadFile(file,bytes.data(),DWORD(bytes.size()),&read,nullptr) || read!=bytes.size() ||
       !matches(release,bytes) || bytes.size()<sizeof(IMAGE_DOS_HEADER))return false;
    IMAGE_DOS_HEADER dos{};
    memcpy(&dos,bytes.data(),sizeof dos);
    if(dos.e_magic!=IMAGE_DOS_SIGNATURE || dos.e_lfanew<0 ||
       std::size_t(dos.e_lfanew)+sizeof(IMAGE_NT_HEADERS64)>bytes.size())return false;
    IMAGE_NT_HEADERS64 nt{};
    memcpy(&nt,bytes.data()+dos.e_lfanew,sizeof nt);
    return nt.Signature==IMAGE_NT_SIGNATURE && nt.FileHeader.Machine==IMAGE_FILE_MACHINE_AMD64 &&
           !(nt.FileHeader.Characteristics&IMAGE_FILE_DLL) && nt.OptionalHeader.Magic==IMAGE_NT_OPTIONAL_HDR64_MAGIC;
}

bool startReplacement(const std::wstring& path,const Release& release,std::wstring& args,
                      bool minimized,HANDLE ready,HANDLE proceed){
    PROCESS_INFORMATION pi{};
    STARTUPINFOW si{};
    si.cb=sizeof si;
    si.dwFlags=STARTF_USESHOWWINDOW;
    si.wShowWindow=minimized?SW_SHOWMINNOACTIVE:SW_SHOWNORMAL;
    {
        Handle locked(CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
                                  FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
        if(locked.h==INVALID_HANDLE_VALUE || !verifiedFile(locked.h,release))return false;
        if(!CreateProcessW(path.c_str(),args.data(),nullptr,nullptr,FALSE,0,nullptr,nullptr,&si,&pi))
            return false;
    }
    Handle process(pi.hProcess),thread(pi.hThread);
    HANDLE waitFor[]{process.h,ready};
    return WaitForMultipleObjects(2,waitFor,FALSE,15000)==WAIT_OBJECT_0+1 && SetEvent(proceed);
}

struct Temp {
    std::wstring path;
    bool owned=false;
    ~Temp(){if(owned)DeleteFileW(path.c_str());}
    bool write(const std::string& bytes){
        Handle f(CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));
        if(f.h==INVALID_HANDLE_VALUE)return false;
        owned=true;
        DWORD written=0;
        return WriteFile(f.h,bytes.data(),DWORD(bytes.size()),&written,nullptr) &&
               written==bytes.size() && FlushFileBuffers(f.h);
    }
};
}

Stage install(const Job& job,const Session& session,bool minimized) {
    if(job.stage!=Stage::Ready || !job.release || job.release->version<=installed ||
       !matches(*job.release,job.bytes))return Stage::VerificationFailed;

    wchar_t path[MAX_PATH];
    auto len=GetModuleFileNameW(nullptr,path,MAX_PATH);
    auto id=nonce();
    if(!len||len+42>=MAX_PATH || id.empty())return Stage::SetupFailed;
    const std::wstring self(path,len);
    Temp stage{self+L"."+id+L".part"};
    std::string version=SV_VERSION;
    const auto backup=self+L".v"+std::wstring(version.begin(),version.end())+L"."+id.substr(0,8)+L".bak";
    if(!stage.write(job.bytes))return Stage::SetupFailed;
    // The loader can return the running app's cached version resource for
    // its original path. Inspect this distinct file first, then recheck the
    // same SHA-256 under the final path immediately before launch.
    {
        Handle locked(CreateFileW(stage.path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,
                                   OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
        if(locked.h==INVALID_HANDLE_VALUE || !verifiedFile(locked.h,*job.release) ||
           !correctVersion(stage.path,job.release->version))return Stage::VerificationFailed;
    }
    Handle ready(CreateEventW(nullptr,TRUE,FALSE,eventName(id,L".ready").c_str()));
    if(!ready.h || GetLastError()==ERROR_ALREADY_EXISTS)return Stage::SetupFailed;
    Handle proceed(CreateEventW(nullptr,TRUE,FALSE,eventName(id,L".go").c_str()));
    if(!proceed.h || GetLastError()==ERROR_ALREADY_EXISTS)return Stage::SetupFailed;

    // Only numeric timer values and random event identifiers are exchanged.
    // No scripts, helper executables, caller-selected paths or elevated privileges.
    std::wstring args=L"\""+self+L"\" --after-update "+id+L" "+std::to_wstring(int(session.state));
    for(auto& timer:session.timers)
        args+=L" "+std::to_wstring(session.running()?timer.deadline:timer.left);

    // A running image can be renamed on Windows. Both renames stay on the same
    // volume and must never overwrite another file. Keep a versioned backup.
    if(!MoveFileExW(self.c_str(),backup.c_str(),MOVEFILE_WRITE_THROUGH))return Stage::SetupFailed;
    if(MoveFileExW(stage.path.c_str(),self.c_str(),MOVEFILE_WRITE_THROUGH)){
        stage.owned=false;
        try{
            if(startReplacement(self,*job.release,args,minimized,ready.h,proceed.h))return Stage::Ready;
        }catch(...){ /* Always attempt rollback before returning. */ }
        if(!MoveFileExW(self.c_str(),stage.path.c_str(),MOVEFILE_WRITE_THROUGH))return Stage::RestoreFailed;
        stage.owned=true;
    }
    return MoveFileExW(backup.c_str(),self.c_str(),MOVEFILE_WRITE_THROUGH)?Stage::RolledBack:Stage::RestoreFailed;
}

Handoff::~Handoff(){
    if(ready)CloseHandle(ready);
    if(proceed)CloseHandle(proceed);
}

bool Handoff::load(const wchar_t* args,Session& session){
    std::wistringstream in(args);
    std::wstring flag,id,extra;
    int state=-1;
    Ms times[2]{};
    if(!(in>>flag>>id>>state>>times[0]>>times[1]) || in>>extra || flag!=L"--after-update" ||
       id.size()!=32 || id.find_first_not_of(L"0123456789abcdef")!=std::wstring::npos ||
       state<0 || state>2)return false;
    ready=OpenEventW(EVENT_MODIFY_STATE,FALSE,eventName(id,L".ready").c_str());
    proceed=OpenEventW(SYNCHRONIZE,FALSE,eventName(id,L".go").c_str());
    if(!ready || !proceed)return false;
    if(session.any())session.state=static_cast<Session::State>(state);
    auto now=GetTickCount64();
    for(int i=0;i<2;i++){
        auto& timer=session.timers[i];
        if(!timer.enabled)continue;
        if(session.running()){
            timer.deadline=std::min(times[i],now+timer.duration());
            timer.left=timer.deadline>now?timer.deadline-now:0;
        }else if(session.state==Session::State::Paused){
            timer.left=std::clamp<Ms>(times[i],1,timer.duration());
        }
    }
    return true;
}

bool Handoff::confirm(){
    return ready && proceed && SetEvent(ready) && WaitForSingleObject(proceed,20000)==WAIT_OBJECT_0;
}
}
