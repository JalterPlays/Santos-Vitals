#define WINVER 0x0A00
#define _WIN32_WINNT 0x0A00
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <shlobj.h>
#include <shellscalingapi.h>
#include <gdiplus.h>
#include <dwmapi.h>
#include <mmsystem.h>
#include <cmath>
#include <cwchar>
#include <thread>
#include "update.hpp"
#include "timer.hpp"

using namespace santos;
using namespace Gdiplus;

namespace {
constexpr wchar_t mainClass[] = L"SantosVitals.Desktop.10", alertClass[] = L"SantosVitals.Alert.10";
constexpr int W=624, H=641, PopW=346, PopH=96;
constexpr DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
enum Control {FoodOn=1,FoodDown,FoodEdit,FoodUp,DrinkOn,DrinkDown,DrinkEdit,DrinkUp,
              Start,Reset,Chime,Popup,Test,Check,Count};
constexpr int bg=0x111122, card=0x222138, edge=0x423f5e, ink=0xfff4dc, muted=0xbfbad6,
              mint=0x80e8c2, orange=0xffb576, blue=0x82dafe, accent=0xe0d7fc, well=0x151529;
constexpr int baseX(int i) { return 24+296*i; }
struct Box { int x,y,w,h; };
struct ControlInfo { Box box; const wchar_t* name; };
constexpr ControlInfo info[Count] = {
    {{},L""},
    {{240,169,46,26},L"Food reminders"},{{47,368,36,32},L"Decrease food interval"},
    {{112,370,54,28},L"Food minutes"},{{245,368,36,32},L"Increase food interval"},
    {{536,169,46,26},L"Drink reminders"},{{343,368,36,32},L"Decrease drink interval"},
    {{408,370,54,28},L"Drink minutes"},{{541,368,36,32},L"Increase drink interval"},
    {{24,442,416,56},L"Start session"},{{454,442,146,56},L"Reset"},
    {{134,531,44,24},L"Chime"},{{302,531,44,24},L"Pop-up"},
    {{386,524,196,38},L"Test reminder"},
    {{404,588,196,38},L"Check for updates"}
};
HINSTANCE instance;
HWND mainWin, toast, controls[Count]{};
HICON art[2];
HBITMAP sky;
HFONT editFont;
HBRUSH editBrush;
HANDLE fontResource;
Session session;
std::shared_ptr<update::Job> checking;
update::Stage lastStage=update::Stage::Checking;
const wchar_t* updateMessage=nullptr;
int messageColor=muted;
const std::wstring versionLabel=[](){
    std::string label="Santos Vitals  v" SV_VERSION;
    return std::wstring(label.begin(),label.end());
}();
bool soundOn=true, popupOn=true;
int toastMask, hoverId;
double zoom=1, toastZoom=1;
wchar_t settings[MAX_PATH]{};
Ms now() { return GetTickCount64(); }
int px(double v, double z=zoom) {return int(std::lround(v*z));}
COLORREF rgb(int v) {return RGB((v>>16)&255, (v>>8)&255, v&255);}
int brighten(int c) {return ((std::min(255,(c>>16)+12))<<16) |
    (std::min(255,((c>>8)&255)+12)<<8) | std::min(255,(c&255)+12);}
RECT rect(Box b,double z=zoom) {return {px(b.x,z),px(b.y,z),px(b.x+b.w,z),px(b.y+b.h,z)};}
bool edit(int id) {return id==FoodEdit || id==DrinkEdit;}

void saveSettings();
void loadSettings(){
    if (SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA|CSIDL_FLAG_CREATE, nullptr, SHGFP_TYPE_CURRENT, settings)!=S_OK ||
        wcslen(settings)>MAX_PATH-30){settings[0]=0;return;}
    wchar_t legacy[MAX_PATH]{};
    wcscpy(legacy,settings);
    wcscat(legacy,L"\\CampTimer\\settings.ini");
    wcscat(settings,L"\\SantosVitals");
    if(!CreateDirectoryW(settings,nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS){settings[0]=0;return;}
    wcscat(settings,L"\\settings.ini");
    // Read only the known settings, and never change the older app's file.
    bool migrate=GetFileAttributesW(settings)==INVALID_FILE_ATTRIBUTES &&
        GetFileAttributesW(legacy)!=INVALID_FILE_ATTRIBUTES;
    const wchar_t* source=migrate?legacy:settings;
    auto get=[source](const wchar_t* key,int def) {return (int)GetPrivateProfileIntW(L"Reminders",key,def,source);};
    session.setMinutes(0,get(L"FoodMinutes",30),0);
    session.setMinutes(1,get(L"DrinkMinutes",15),0);
    session.timers[0].enabled=get(L"Food",1)!=0;
    session.timers[1].enabled=get(L"Drink",1)!=0;
    soundOn=get(L"Chime",1)!=0;
    popupOn=get(L"Popup",1)!=0;
    if(!soundOn&&!popupOn) popupOn=true;
    if(migrate)saveSettings();
}
void saveSettings(){
    if(!settings[0]) return;
    auto put=[](const wchar_t* key,int n) {
        wchar_t value[16]; swprintf(value,16,L"%d",n);
        WritePrivateProfileStringW(L"Reminders",key,value,settings);
    };
    put(L"FoodMinutes",session.timers[0].minutes);
    put(L"DrinkMinutes",session.timers[1].minutes);
    put(L"Food",session.timers[0].enabled);
    put(L"Drink",session.timers[1].enabled);
    put(L"Chime",soundOn); put(L"Popup",popupOn);
}

// Double-buffer each surface, including the owner-drawn controls.
struct Surface {
    HDC target,dc;
    HBITMAP bmp;
    HGDIOBJ old;
    int w,h;
    double z;
    Surface(HDC dest,int width,int height,double factor=zoom):target(dest),w(width),h(height),z(factor){
        dc=CreateCompatibleDC(target);
        bmp=CreateCompatibleBitmap(target,w,h);
        old=SelectObject(dc,bmp);
        SetBkMode(dc,TRANSPARENT);
    }
    ~Surface(){
        BitBlt(target,0,0,w,h,dc,0,0,SRCCOPY);
        SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
    }
    void fill(int color){
        RECT r{0,0,w,h};
        SetDCBrushColor(dc,rgb(color));FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
    }
    void box(float x,float y,float width,float height,float radius,int color,int line=0){
        Graphics g(dc); g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.ScaleTransform((float)z,(float)z);
        GraphicsPath p;
        float d=radius*2;
        p.AddArc(x,y,d,d,180,90);p.AddArc(x+width-d,y,d,d,270,90);
        p.AddArc(x+width-d,y+height-d,d,d,0,90);p.AddArc(x,y+height-d,d,d,90,90);p.CloseFigure();
        SolidBrush brush(Color(0xff000000u|color));
        g.FillPath(&brush,&p);
        if(line){Pen pen(Color(0xff000000u|line),1.25f);g.DrawPath(&pen,&p);}
    }
    void text(const wchar_t* str,Box b,int size,int color,bool pixel=false,int align=DT_CENTER,bool bold=false){
        HFONT f=CreateFontW(-px(size,z),0,0,0,bold?FW_SEMIBOLD:FW_NORMAL,FALSE,FALSE,FALSE,
            DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,
            pixel&&fontResource?L"Jersey 10":L"Segoe UI");
        auto prev=SelectObject(dc,f);
        SetTextColor(dc,rgb(color));
        RECT r=rect(b,z);
        DrawTextW(dc,str,-1,&r,align|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
        SelectObject(dc,prev);DeleteObject(f);
    }
    void sprite(int i,int x,int y,int size){
        DrawIconEx(dc,px(x,z),px(y,z),art[i],px(size,z),px(size,z),0,nullptr,DI_NORMAL);
    }
    void triangle(float x,float y,float size,int col){
        Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);g.ScaleTransform((float)z,(float)z);
        SolidBrush b(Color(0xff000000u|col));
        PointF pts[]={{x,y},{x+size*.85f,y+size/2},{x,y+size}};
        g.FillPolygon(&b,pts,3);
    }
};
const wchar_t* actionLabel(){
    if(!session.any()) return L"Enable a reminder";
    if(session.running()) return L"Pause session";
    return session.state==Session::State::Ready?L"Start session":L"Resume session";
}
bool checked(int id) {
    if(id==FoodOn||id==DrinkOn)return session.timers[id==DrinkOn].enabled;
    return id==Chime?soundOn:popupOn;
}
void paintButton(const DRAWITEMSTRUCT& item){
    int id=(int)item.CtlID;
    auto [x,y,w,h]=info[id].box;
    Surface s(item.hDC,item.rcItem.right,item.rcItem.bottom);
    bool step=id==FoodDown||id==FoodUp||id==DrinkDown||id==DrinkUp;
    bool hot=hoverId==id, pressed=item.itemState&ODS_SELECTED;
    int offset=pressed?2:0;
    auto color=[&](int c){return hot&&!pressed?brighten(c):c;};
    s.fill(step?well:((id==Start||id==Reset)?bg:card));
    if(id==Start||id==Reset){
        bool start=id==Start, active=start&&session.any();
        int fg=active?0x10262a:(start?muted:ink);
        s.box(1,5,w-2,h-6,10,active?0x388977:0x080816);
        s.box(1,1+offset,w-2,h-6,10,color(active?mint:0x37344f));
        s.text(start?actionLabel():L"Reset",{active?13:0,offset,w,h-5},30,fg,true);
        if(active){
            int iconX=session.state==Session::State::Paused?101:116;
            if(session.running()){
                s.box(iconX,18+offset,5,16,1,fg); s.box(iconX+9,18+offset,5,16,1,fg);
            }else s.triangle(iconX,18+offset,16,fg);
        }
    }else if(step){
        s.box(1,1+offset,w-2,h-2-offset,6,color(0x393751));
        s.box(11,15+offset,14,2,1,ink);
        if(id==FoodUp||id==DrinkUp)s.box(17,9+offset,2,14,1,ink);
    }else if(id==Check){
        s.fill(bg);
        s.box(1,1+offset,w-2,h-3-offset,8,checking?card:color(0x1c3037),checking?edge:0x416a68);
        const wchar_t* label=!checking?info[Check].name:
            (lastStage==update::Stage::Downloading?L"Downloading...":
             lastStage==update::Stage::Verifying?L"Verifying...":
             lastStage==update::Stage::Ready?L"Installing...":L"Checking...");
        s.text(label,{0,offset,w,h-1},15,checking?muted:mint,false,DT_CENTER,true);
    }else if(id==Test){
        s.box(1,1+offset,w-2,h-3-offset,8,color(0x37304f),0x635881);
        s.triangle(30,13+offset,12,accent);
        s.text(L"Test reminder",{14,offset,w,h-1},15,accent,false,DT_CENTER,true);
    }else{
        bool on=checked(id);
        s.box(1,1,w-2,h-2,(h-2)/2,color(on?mint:0x58556f));
        s.box(on?w-h+4:4,4,h-8,h-8,(h-8)/2,on?0x122b32:0xf8f7ff);
    }
    if((item.itemState&ODS_FOCUS)&&!(item.itemState&ODS_NOFOCUSRECT)){
        RECT r{2,2,s.w-2,s.h-2};DrawFocusRect(s.dc,&r);
    }
}
void paintMain(Surface& s){
    s.fill(bg);
    HDC source=CreateCompatibleDC(s.dc);
    auto previous=SelectObject(source,sky);
    SetStretchBltMode(s.dc,COLORONCOLOR);
    StretchBlt(s.dc,0,0,s.w,px(172),source,0,0,312,86,SRCCOPY);
    SelectObject(source,previous);DeleteDC(source);
    s.text(L"Santos Vitals",{0,18,W,84},76,0x261837,true);
    s.text(L"Santos Vitals",{0,15,W,84},76,0x975377,true);
    s.text(L"Santos Vitals",{0,11,W,84},76,ink,true);
    for(int x=-1;x<=1;x++)for(int y=-1;y<=2;y++)
        s.text(L"Food & drink reminders for GTA RP",{x,87+y,W,32},23,0x37203f,true);
    s.text(L"Food & drink reminders for GTA RP",{0,87,W,32},23,0xfff4e6,true);
    for(int i=0;i<2;i++){
        int x=baseX(i), tint=i?blue:orange;
        const auto& t=session.timers[i];
        s.box(x,159,280,269,15,0x090914);
        s.box(x,154,280,269,15,card,t.enabled?(i?0x4d7092:0x895c54):edge);
        s.text(i?L"Drink":L"Food",{x+19,159,170,44},34,t.enabled?tint:muted,true,DT_LEFT);
        s.sprite(i,x+100,205,80);
        wchar_t value[16];
        swprintf(value,16,L"%02d:%02d",t.seconds()/60,t.seconds()%60);
        s.text(t.enabled?value:L"Off",{x,273,280,59},56,t.enabled?ink:muted,true);
        s.text(L"Remind every",{x,328,280,26},14,muted);
        s.box(x+18,362,244,44,9,well,GetFocus()==controls[i?DrinkEdit:FoodEdit]?mint:edge);
        s.text(L"min",{x+149,363,65,42},16,accent,false,DT_LEFT);
    }
    s.box(24,513,576,60,12,card,edge);
    s.text(L"Chime",{46,513,80,60},16,ink,false,DT_LEFT,true);
    s.text(L"Pop-up",{211,513,86,60},16,ink,false,DT_LEFT,true);
    s.text(versionLabel.c_str(),{26,581,375,25},15,accent,false,DT_LEFT,true);
    s.text(updateMessage?updateMessage:session.running()?L"Reminders stay active while minimized.":
        (session.state==Session::State::Paused?L"Paused. Resume to continue your countdowns.":
        L"Set your intervals, then start your session."),{26,604,375,23},14,messageColor,false,DT_LEFT);
}
void paintToast(Surface& s){
    s.fill(bg);
    s.box(1,1,PopW-2,PopH-2,12,card,toastMask==1?orange:toastMask==2?blue:mint);
    if(toastMask==3){s.sprite(0,12,14,52);s.sprite(1,37,36,48);}
    else s.sprite(toastMask-1,18,19,60);
    s.text(L"Santos Vitals",{94,11,236,30},15,muted,false,DT_LEFT,true);
    s.text(toastMask==1?L"Time to eat!":toastMask==2?L"Time to drink!":L"Time to eat and drink!",
        {94,35,246,44},29,ink,true,DT_LEFT);
}
LRESULT CALLBACK toastProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_NCHITTEST: return HTTRANSPARENT;
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT:{
        PAINTSTRUCT ps;HDC dc=BeginPaint(hwnd,&ps);
        RECT r;GetClientRect(hwnd,&r);
        {Surface s(dc,r.right,r.bottom,toastZoom);paintToast(s);}
        EndPaint(hwnd,&ps);return 0;
    }
    case WM_TIMER: KillTimer(hwnd,1);ShowWindow(hwnd,SW_HIDE);return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
void remind(int mask){
    if(!mask)return;
    bool failed=soundOn&&!PlaySoundW(MAKEINTRESOURCEW(113),instance,SND_RESOURCE|SND_ASYNC|SND_NODEFAULT);
    if(failed) MessageBeep(MB_ICONASTERISK);
    if(!popupOn&&!failed)return;
    // Keep the alert on the active monitor without activating or focusing it.
    HWND active=GetForegroundWindow();
    auto monitor=MonitorFromWindow(active,MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO m{};m.cbSize=sizeof(m);
    GetMonitorInfoW(monitor,&m);
    UINT dx=96,dy=96;
    GetDpiForMonitor(monitor,MDT_EFFECTIVE_DPI,&dx,&dy);
    toastZoom=std::min(dx/96.,double(m.rcWork.right-m.rcWork.left)/(PopW+36));
    toastMask=mask;
    int w=px(PopW,toastZoom),h=px(PopH,toastZoom),margin=px(18,toastZoom);
    HRGN region=CreateRoundRectRgn(0,0,w+1,h+1,px(24,toastZoom),px(24,toastZoom));
    if(!SetWindowRgn(toast,region,FALSE))DeleteObject(region);
    SetWindowPos(toast,HWND_TOPMOST,m.rcWork.right-margin-w,m.rcWork.bottom-margin-h,w,h,SWP_NOACTIVATE|SWP_SHOWWINDOW);
    InvalidateRect(toast,nullptr,FALSE);UpdateWindow(toast);
    SetTimer(toast,1,8000,nullptr);
}
void updateView(){
    SetWindowTextW(controls[Start],actionLabel());
    EnableWindow(controls[Start],session.any());
    for(int id:{FoodOn,DrinkOn,Chime,Popup}){
        wchar_t desc[64];swprintf(desc,64,L"%ls %ls",info[id].name,checked(id)?L"on":L"off");
        SetWindowTextW(controls[id],desc);
    }
    RedrawWindow(mainWin,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
}
void setEdit(int i){
    wchar_t value[8];swprintf(value,8,L"%d",session.timers[i].minutes);
    SetWindowTextW(controls[i?DrinkEdit:FoodEdit],value);
}
void commit(int i){
    wchar_t value[8]{};
    GetWindowTextW(controls[i?DrinkEdit:FoodEdit],value,8);
    int m=_wtoi(value);
    if(value[0] && m!=session.timers[i].minutes){
        session.setMinutes(i,m,now());saveSettings();
        InvalidateRect(mainWin,nullptr,FALSE);
    }
    setEdit(i);
}
void tick(){
    if(!session.running())return;
    int old0=session.timers[0].seconds(),old1=session.timers[1].seconds();
    remind(session.tick(now()));
    for(int i=0;i<2;i++){
        if((i?old1:old0)!=session.timers[i].seconds()&&!IsIconic(mainWin)){
            RECT r=rect({baseX(i)+3,273,274,59});InvalidateRect(mainWin,&r,FALSE);
        }
    }
}
void updateFeedback(const wchar_t* message,int tint=muted){
    updateMessage=message;messageColor=tint;
    EnableWindow(controls[Check],!checking);
    InvalidateRect(controls[Check],nullptr,FALSE);
    RECT r=rect({24,578,W-48,60});InvalidateRect(mainWin,&r,FALSE);
}
void startCheck(){
    if(checking)return;
    try{
        checking=std::make_shared<update::Job>();
        lastStage=update::Stage::Checking;
        updateFeedback(L"Checking the latest release on GitHub...");
        // The worker owns only its job. Closing during a check never starts
        // a replacement, which is done exclusively by the UI thread.
        std::thread([job=checking]{update::fetch(*job);}).detach();
    }catch(...){
        checking.reset();updateFeedback(L"Could not start the check. Try again.",orange);
    }
}
void pollCheck(){
    using update::Stage;
    if(!checking)return;
    Stage s=checking->stage.load();
    if(s==lastStage)return;
    lastStage=s;
    if(s==Stage::Downloading){updateFeedback(L"Downloading a newer version...");return;}
    if(s==Stage::Verifying){updateFeedback(L"Verifying the download...");return;}
    if(s==Stage::Ready){
        SetFocus(mainWin);saveSettings();
        updateFeedback(L"Restarting with your current timers...",mint);
        RedrawWindow(mainWin,nullptr,nullptr,RDW_UPDATENOW|RDW_ALLCHILDREN);
        try{s=update::install(*checking,session,IsIconic(mainWin));}
        catch(...){s=Stage::SetupFailed;}
        if(s==Stage::Ready){DestroyWindow(mainWin);return;}
    }
    checking.reset();
    switch(s){
    case Stage::Current:updateFeedback(L"You're up to date.",mint);return;
    case Stage::Unavailable:updateFeedback(L"No published release found. Try again later.",orange);return;
    case Stage::Offline:updateFeedback(L"Can't reach GitHub. Check your connection.",orange);return;
    case Stage::RateLimit:updateFeedback(L"GitHub limited this request. Try again later.",orange);return;
    case Stage::InvalidRelease:updateFeedback(L"Release information is incomplete or invalid.",orange);return;
    case Stage::VerificationFailed:updateFeedback(L"Verification failed. Update skipped.",orange);return;
    case Stage::RolledBack:updateFeedback(L"Update failed. Previous version restored.",orange);return;
    case Stage::RestoreFailed:
        updateFeedback(L"Restore the .bak file in the app folder.",orange);
        MessageBoxW(mainWin,L"The update failed and the original could not be restored automatically. "
            L"Your previous version is the .bak file beside this app. Close the app and rename that file to SantosVitals.exe.",
            L"Santos Vitals",MB_OK|MB_ICONERROR);
        return;
    default:updateFeedback(L"Install failed. Use a writable folder and retry.",orange);
    }
}
void command(int id){
    int i=(id>=DrinkOn && id<=DrinkUp);
    switch(id){
    case Check:startCheck();return;
    case Start:remind(session.playPause(now()));break;
    case Reset:session.reset();ShowWindow(toast,SW_HIDE);break;
    case FoodOn:case DrinkOn:session.toggle(i,now());break;
    case FoodDown:case DrinkDown:case FoodUp:case DrinkUp:
        session.setMinutes(i,session.timers[i].minutes+((id==FoodDown||id==DrinkDown)?-1:1),now());
        setEdit(i);break;
    case Chime:soundOn=!soundOn;if(!soundOn){popupOn=true;PlaySoundW(nullptr,nullptr,0);}break;
    case Popup:popupOn=!popupOn;if(!popupOn){soundOn=true;ShowWindow(toast,SW_HIDE);}break;
    case Test:remind((session.timers[0].enabled?1:0)|(session.timers[1].enabled?2:0) | (!session.any()?3:0));return;
    default:return;
    }
    if(id!=Start&&id!=Reset)saveSettings();
    updateView();
}
void layout(){
    HFONT old=editFont;
    editFont=CreateFontW(-px(18),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    for(int id=1;id<Count;id++){
        auto b=info[id].box;
        if(edit(id)) {
            SendMessageW(controls[id],WM_SETFONT,(WPARAM)editFont,TRUE);
            b.y+=2;
        }
        RECT r=rect(b);
        MoveWindow(controls[id],r.left,r.top,r.right-r.left,r.bottom-r.top,TRUE);
    }
    if(old)DeleteObject(old);
}
void createControls(){
    for(int id=1;id<Count;id++){
        bool e=edit(id);
        DWORD flags=WS_TABSTOP|WS_CHILD|WS_VISIBLE|(e?(ES_NUMBER|ES_RIGHT|ES_AUTOHSCROLL):BS_OWNERDRAW);
        controls[id]=CreateWindowExW(0,e?L"EDIT":L"BUTTON",e?L"":info[id].name,flags,
            0,0,0,0,mainWin,(HMENU)(INT_PTR)id,instance,nullptr);
        if(e) SendMessageW(controls[id],EM_SETLIMITTEXT,3,0);
    }
    setEdit(0);setEdit(1);
    layout();
    updateView();
}
RECT mainBounds(HMONITOR mon,UINT dpi,RECT* pos=nullptr){
    MONITORINFO m{};m.cbSize=sizeof(m);GetMonitorInfoW(mon,&m);
    RECT r=m.rcWork;
    int w=r.right-r.left,h=r.bottom-r.top;
    RECT frame{};
    AdjustWindowRectExForDpi(&frame,style,FALSE,0,dpi);
    int borders=frame.right-frame.left,caption=frame.bottom-frame.top;
    zoom=std::min({dpi/96.,double(w-borders-12)/W,double(h-caption-12)/H});
    int winW=px(W)+borders,winH=px(H)+caption;
    int x=pos?std::clamp<int>(pos->left,r.left,r.right-winW):r.left+(w-winW)/2;
    int y=pos?std::clamp<int>(pos->top,r.top,r.bottom-winH):r.top+(h-winH)/2;
    return {x,y,x+winW,y+winH};
}
LRESULT CALLBACK mainProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_CREATE:{
        mainWin=hwnd;
        BOOL dark=TRUE;
        DwmSetWindowAttribute(hwnd,20,&dark,sizeof(dark));
        createControls();
        SetTimer(hwnd,1,200,nullptr);
        return 0;
    }
    case WM_DPICHANGED:{
        RECT* pos=(RECT*)lp;
        RECT r=mainBounds(MonitorFromRect(pos,MONITOR_DEFAULTTONEAREST),LOWORD(wp),pos);
        SetWindowPos(hwnd,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE);
        layout();updateView();return 0;
    }
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT ps;HDC dc=BeginPaint(hwnd,&ps);
        RECT r;GetClientRect(hwnd,&r);
        if(r.right>0&&r.bottom>0){Surface s(dc,r.right,r.bottom);paintMain(s);}
        EndPaint(hwnd,&ps);return 0;
    }
    case WM_CTLCOLOREDIT:{
        HDC dc=(HDC)wp;
        SetTextColor(dc,rgb(ink));SetBkColor(dc,rgb(well));return (LRESULT)editBrush;
    }
    case WM_DRAWITEM: paintButton(*(DRAWITEMSTRUCT*)lp);return TRUE;
    case WM_COMMAND:{
        int id=LOWORD(wp);
        if(edit(id)){
            if(HIWORD(wp)==EN_KILLFOCUS)commit(id==DrinkEdit);
            if(HIWORD(wp)==EN_SETFOCUS||HIWORD(wp)==EN_KILLFOCUS)InvalidateRect(hwnd,nullptr,FALSE);
        }else if(HIWORD(wp)==BN_CLICKED)command(id);
        return 0;
    }
    case WM_LBUTTONDOWN:{
        int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);
        for(int i=0;i<2;i++){
            RECT r=rect({baseX(i)+60,363,160,42});
            if(PtInRect(&r,{x,y})){
                HWND e=controls[i?DrinkEdit:FoodEdit];
                SetFocus(e);SendMessageW(e,EM_SETSEL,0,-1);return 0;
            }
        }
        SetFocus(hwnd);return 0;
    }
    case WM_TIMER: tick();pollCheck();return 0;
    case WM_POWERBROADCAST:if(wp==PBT_APMRESUMEAUTOMATIC)tick();return TRUE;
    case WM_CLOSE: SetFocus(hwnd); DestroyWindow(hwnd);return 0;
    case WM_DESTROY:KillTimer(hwnd,1);DestroyWindow(toast);PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
bool handleInput(MSG& m){
    if(m.message==WM_LBUTTONDOWN){
        SendMessageW(mainWin,WM_CHANGEUISTATE,MAKEWPARAM(UIS_SET,UISF_HIDEFOCUS),0);
        if(edit(GetDlgCtrlID(m.hwnd))&&GetFocus()!=m.hwnd){
            SetFocus(m.hwnd);
            SendMessageW(m.hwnd,EM_SETSEL,0,-1);
            return true;
        }
    }
    if(m.message==WM_MOUSELEAVE&&hoverId&&controls[hoverId]==m.hwnd){
        hoverId=0;
        InvalidateRect(m.hwnd,nullptr,FALSE);
    }
    if(m.message==WM_MOUSEMOVE){
        int id=m.hwnd==mainWin?0:GetDlgCtrlID(m.hwnd);
        if(id<1||id>=Count||edit(id))id=0;
        if(hoverId!=id){
            if(hoverId)InvalidateRect(controls[hoverId],nullptr,FALSE);
            hoverId=id;
            if(id){
                TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,m.hwnd,0};
                TrackMouseEvent(&track);
                InvalidateRect(controls[id],nullptr,FALSE);
            }
        }
        if(id) SetCursor(LoadCursorW(nullptr,IDC_HAND));
    }
    if(m.message!=WM_KEYDOWN)return false;
    HWND current=GetFocus();
    int id=current==mainWin?0:GetDlgCtrlID(current);
    if(m.wParam==VK_TAB){
        HWND next=GetNextDlgTabItem(mainWin,id?current:nullptr,GetKeyState(VK_SHIFT)<0);
        SendMessageW(mainWin,WM_CHANGEUISTATE,MAKEWPARAM(UIS_CLEAR,UISF_HIDEFOCUS),0);
        SetFocus(next);
        if(edit(GetDlgCtrlID(next)))SendMessageW(next,EM_SETSEL,0,-1);
        return true;
    }
    if(edit(id)){
        if(m.wParam=='A'&&GetKeyState(VK_CONTROL)<0){
            SendMessageW(current,EM_SETSEL,0,-1);
            return true;
        }
        if(m.wParam==VK_ESCAPE||m.wParam==VK_RETURN){
            if(m.wParam==VK_ESCAPE)setEdit(id==DrinkEdit);
            SetFocus(mainWin);return true;
        }
        if(m.wParam==VK_UP||m.wParam==VK_DOWN){
            commit(id==DrinkEdit);
            command(id+(m.wParam==VK_UP?1:-1));
            SendMessageW(current,EM_SETSEL,0,-1);return true;
        }
    }else if(m.wParam==VK_RETURN||(m.wParam==VK_SPACE&&!id)){
        if(!(m.lParam&(1<<30)))command(id?id:Start);
        return true;
    }
    return false;
}
}

int WINAPI wWinMain(HINSTANCE h,HINSTANCE,LPWSTR args,int show){
    loadSettings();
    update::Handoff handoff;
    bool resuming=handoff.load(args,session);
    if(HWND other=FindWindowW(mainClass,nullptr);other&&!resuming){
        if(IsIconic(other))ShowWindow(other,SW_RESTORE);
        SetForegroundWindow(other);return 0;
    }
    instance=h;
    GdiplusStartupInput startup;
    ULONG_PTR token;
    if(GdiplusStartup(&token,&startup,nullptr)!=Ok)return 1;
    HRSRC rsrc=FindResourceW(h,MAKEINTRESOURCEW(111),RT_RCDATA);
    DWORD count=0;
    fontResource=AddFontMemResourceEx(LockResource(LoadResource(h,rsrc)),SizeofResource(h,rsrc),nullptr,&count);
    sky=LoadBitmapW(h,MAKEINTRESOURCEW(110));
    editBrush=CreateSolidBrush(rgb(well));
    for(int i=0;i<2;i++) art[i]=(HICON)LoadImageW(h,MAKEINTRESOURCEW(102+i),IMAGE_ICON,80,80,LR_DEFAULTCOLOR);
    WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);
    wc.hInstance=h;wc.lpfnWndProc=mainProc;wc.lpszClassName=mainClass;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    wc.hIcon=LoadIconW(h,MAKEINTRESOURCEW(101));
    wc.hIconSm=(HICON)LoadImageW(h,MAKEINTRESOURCEW(101),IMAGE_ICON,16,16,LR_SHARED);
    if(!RegisterClassExW(&wc))return 1;
    wc.lpszClassName=alertClass;wc.lpfnWndProc=toastProc;
    if(!RegisterClassExW(&wc))return 1;
    toast=CreateWindowExW(WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TRANSPARENT|WS_EX_LAYERED,
        alertClass,L"Santos Vitals reminder",WS_POPUP,0,0,PopW,PopH,nullptr,nullptr,h,nullptr);
    if(!toast)return 1;
    SetLayeredWindowAttributes(toast,0,255,LWA_ALPHA);
    POINT p{}; GetCursorPos(&p);
    HMONITOR mon=MonitorFromPoint(p,MONITOR_DEFAULTTOPRIMARY);
    UINT dx=96,dy=96;
    GetDpiForMonitor(mon,MDT_EFFECTIVE_DPI,&dx,&dy);
    RECT r=mainBounds(mon,dx);
    auto hwnd=CreateWindowExW(0,mainClass,L"Santos Vitals",style,r.left,r.top,r.right-r.left,r.bottom-r.top,nullptr,nullptr,h,nullptr);
    if(!hwnd)return 1;
    if(resuming){
        if(!handoff.confirm()){DestroyWindow(hwnd);return 1;}
        updateFeedback(L"Update installed successfully.",mint);
        tick();
    }
    ShowWindow(hwnd,show); UpdateWindow(hwnd);
    MSG m{};
    while(GetMessageW(&m,nullptr,0,0)>0){
        if(handleInput(m))continue;
        TranslateMessage(&m); DispatchMessageW(&m);
    }
    for(auto icon:art)DestroyIcon(icon);
    DeleteObject(editBrush);DeleteObject(editFont);DeleteObject(sky);
    if(fontResource)RemoveFontMemResourceEx(fontResource);
    GdiplusShutdown(token);
    return 0;
}
