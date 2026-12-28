#pragma once
// Windows-only storage and sound playback for the desktop UI.
Preferences prefs;
std::wstring prefPath;
bool settingsWarning=false;
chime::Bytes playing;
std::array<chime::Samples,2> samples;
constexpr const wchar_t* toneNames[]={L"Glass bell",L"Water drop",L"Wood tap",L"Bright ping",L"Custom WAV"};
constexpr const wchar_t* corners[]={L"Top left",L"Top right",L"Bottom left",L"Bottom right"};

chime::Bytes readLocal(const std::wstring& path,DWORD limit){
    HANDLE file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
                            FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(file==INVALID_HANDLE_VALUE)return {};
    LARGE_INTEGER size{};
    chime::Bytes data;
    if(GetFileType(file)==FILE_TYPE_DISK && GetFileSizeEx(file,&size) && size.QuadPart>0 && size.QuadPart<=limit){
        DWORD n=0;
        data.resize(size_t(size.QuadPart));
        if(!ReadFile(file,data.data(),DWORD(data.size()),&n,nullptr)||n!=data.size())data.clear();
    }
    CloseHandle(file);
    return data;
}
void loadPreferences(){
    prefs.remember(session); // Seed the first server from the v1.4 INI file.
    if(!settings[0])return;
    prefPath=std::wstring(settings);
    prefPath.resize(prefPath.find_last_of(L'\\')+1);
    prefPath+=L"profiles.json";
    if(GetFileAttributesW(prefPath.c_str())==INVALID_FILE_ATTRIBUTES)return;
    auto bytes=readLocal(prefPath,65536);
    if(!prefs.decode(std::string(bytes.begin(),bytes.end()))){settingsWarning=true;return;}
    prefs.apply(session,false);
    for(int i=0;i<2;i++)session.timers[i].enabled=prefs.active().enabled[i];
    legacyIntervals=false;
}
bool storePreferences(){
    if(prefPath.empty())return false;
    std::string data;
    try{data=prefs.encode();}catch(...){return false;}
    std::wstring temp=prefPath+L".tmp."+std::to_wstring(GetCurrentProcessId());
    HANDLE f=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)return false;
    DWORD count=0;
    bool ok=WriteFile(f,data.data(),DWORD(data.size()),&count,nullptr)&&count==data.size()&&FlushFileBuffers(f);
    CloseHandle(f);
    if(ok && MoveFileExW(temp.c_str(),prefPath.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
    DeleteFileW(temp.c_str());return false;
}
chime::Samples builtin(int index){
    const int ids[]={113,120,121,122};
    auto r=FindResourceW(instance,MAKEINTRESOURCEW(ids[index]),L"WAVE");
    if(!r)return {};
    auto data=static_cast<const unsigned char*>(LockResource(LoadResource(instance,r)));
    return chime::decode(data,SizeofResource(instance,r));
}
chime::Samples customSound(const std::wstring& file){
    if(file.size()<4 || file[1]!=L':' || file[2]!=L'\\' || file.find(L':',2)!=std::wstring::npos ||
       _wcsicmp(PathFindExtensionW(file.c_str()),L".wav")!=0)return {};
    const auto drive=GetDriveTypeW(file.substr(0,3).c_str());
    if(drive!=DRIVE_FIXED&&drive!=DRIVE_REMOVABLE)return {};
    auto data=readLocal(file,1048576);
    return chime::decode(data.data(),data.size());
}
bool loadTone(int i){
    bool custom=prefs.tone[i]==toneCount;
    samples[i]=custom?customSound(prefs.wav[i]):builtin(prefs.tone[i]);
    if(!samples[i].empty())return true;
    samples[i]=builtin(i);
    return false;
}
void stopSound(){
    PlaySoundW(nullptr,nullptr,0);
    playing.clear();
}
bool playAlert(int mask){
    stopSound();
    const chime::Samples none;
    playing=chime::mix(mask&1?samples[0]:none,mask&2?samples[1]:none,prefs.volume);
    // Keep the memory alive until SND_ASYNC finishes or we stop playback.
    return !playing.empty()&&PlaySoundW(reinterpret_cast<LPCWSTR>(playing.data()),nullptr,
        SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
}
