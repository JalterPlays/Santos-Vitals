#define WINVER 0x0A00
#define _WIN32_WINNT 0x0A00
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <shlwapi.h>
#include <shlobj.h>
#include <shellscalingapi.h>
#include <gdiplus.h>
#include <dwmapi.h>
#include <mmsystem.h>
#include <cmath>
#include <cwchar>
#include <thread>
#include <commdlg.h>
#include <oleacc.h>
#include <utility>
#include "preferences.hpp"
#include "chime.hpp"
#include "update.hpp"
#include "timer.hpp"

using namespace santos;
using namespace Gdiplus;

namespace {
constexpr wchar_t mainClass[] = L"SantosVitals.Desktop.10", alertClass[] = L"SantosVitals.Alert.10";
constexpr int W=744, H=764, PopW=365, PopH=100;
constexpr DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
enum Control {FoodOn=1,FoodDown,FoodEdit,FoodUp,FoodFive,FoodTen,FoodDefault,
              DrinkOn,DrinkDown,DrinkEdit,DrinkUp,DrinkFive,DrinkTen,DrinkDefault,
              Start,Reset,Test,Check,LogFood,LogDrink,SnoozeFood,SnoozeDrink,ProfileList,HudSwitch,Settings,Count};
constexpr int bg=0x0b0e15, card=0x151923, edge=0x32394a, ink=0xf4f6fb, muted=0xaab2c5,
              red=0xff5166, mint=0x60f2c6, orange=0xffa74d, blue=0x49ceff, accent=0xd4daea, well=0x0d111a;
constexpr int baseX(int i) {return 24+356*i;}
constexpr int cardTop=193,cardHeight=370,dialY=cardTop+134;
struct Box {int x,y,w,h;};
struct ControlInfo {Box box;const wchar_t* name;};
constexpr ControlInfo info[Count]={
    {{},L""},
    {{302,208,44,24},L"Hunger reminders"},{{168,469,34,34},L"Decrease food interval"},
    {{205,472,46,28},L"Food minutes"},{{306,469,34,34},L"Increase food interval"},
    {{42,517,74,34},L"Add 5 minutes to hunger"},{{124,517,80,34},L"Add 10 minutes to hunger"},
    {{212,517,134,34},L"Set hunger default"},
    {{658,208,44,24},L"Thirst reminders"},{{524,469,34,34},L"Decrease drink interval"},
    {{561,472,46,28},L"Drink minutes"},{{662,469,34,34},L"Increase drink interval"},
    {{398,517,74,34},L"Add 5 minutes to thirst"},{{480,517,80,34},L"Add 10 minutes to thirst"},
    {{568,517,134,34},L"Set thirst default"},
    {{24,579,506,56},L"Start session"},{{544,579,176,56},L"Reset"},
    {{548,663,154,38},L"Test reminder"},{{536,721,184,34},L"Check for updates"},
    {{42,421,158,36},L"I ate"},{{398,421,158,36},L"I drank"},
    {{208,421,138,36},L"Snooze hunger"},{{564,421,138,36},L"Snooze thirst"},
    {{36,663,172,38},L"Server profiles"},{{472,17,117,37},L"Mini HUD"},{{597,17,123,37},L"Settings"}
};
HINSTANCE instance;
HWND mainWin, toast, miniHud, controls[Count]{};
int page=0;
constexpr UINT trayMessage=WM_APP+52;
UINT taskbarCreated=0;
bool trayAdded=false,shownOnce=false;
void command(int id);
void showPage(int next);
void syncHud(bool force=false);
void updateView();
void updateFeedback(const std::wstring& message,int tint=muted,Ms duration=0);
void layoutSettings();
void settingsCommand(int id);
void settingsButton(const DRAWITEMSTRUCT& item);
void executeAction(int action,bool background=true);
void refreshTray();
void configureMotion();
void registerShortcuts();
void unregisterShortcuts();

HFONT editFont;
HBRUSH editBrush;
HANDLE fonts[4]{};
Session session;
std::shared_ptr<update::Job> checking;
update::Stage lastStage=update::Stage::Checking;
bool footerAvailable(){
    return !checking||(checking->automatic&&lastStage==update::Stage::Checking);
}
std::wstring updateMessage;
Ms clearMessageAt=0;
int messageColor=muted;
const std::wstring versionLabel=[](){
    std::string label="Santos Vitals  v" SV_VERSION;
    return std::wstring(label.begin(),label.end());
}();
bool soundOn=true,popupOn=true,motionOn=true,systemMotion=true;
bool legacyIntervals=false;
constexpr const wchar_t* defaultKeys[]={L"FoodDefaultMinutes",L"DrinkDefaultMinutes"};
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

bool saveSettings();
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
    // Keep current intervals for a live updater handoff. A normal launch uses defaults.
    for(int i=0;i<2;++i){
        int current=get(i?L"DrinkMinutes":L"FoodMinutes",initialMinutes);
        int saved=get(defaultKeys[i],0);
        legacyIntervals|=saved==0;
        session.timers[i].defaultMinutes=savedInterval(saved,current,i?15:30);
        session.setMinutes(i,current,0);
    }
    session.timers[0].enabled=get(L"Food",1)!=0;
    session.timers[1].enabled=get(L"Drink",1)!=0;
    motionOn=get(L"Motion",1)!=0;
    soundOn=get(L"Chime",1)!=0;
    popupOn=get(L"Popup",1)!=0;
    if(!soundOn&&!popupOn) popupOn=true;
    if(migrate)saveSettings();
}
bool put(const wchar_t* key,int n){
    wchar_t value[16];swprintf(value,16,L"%d",n);
    return settings[0] && WritePrivateProfileStringW(L"Reminders",key,value,settings);
}
bool saveSettings(){
    if(!settings[0])return false;
    return put(defaultKeys[0],session.timers[0].defaultMinutes)&&
           put(defaultKeys[1],session.timers[1].defaultMinutes)&&
           put(L"FoodMinutes",session.timers[0].minutes)&&put(L"DrinkMinutes",session.timers[1].minutes)&&
           put(L"Food",session.timers[0].enabled)&&put(L"Drink",session.timers[1].enabled)&&
           put(L"Motion",motionOn)&&put(L"Chime",soundOn)&&put(L"Popup",popupOn);
}

#include "hud.hpp"
#include "local.hpp"

constexpr int firstSetting=100;
void paintSettings(Surface& s);
void showProfiles();
void showSnooze(int i);
void showTrayMenu();
void closeDesktop();
void showDashboard();
void fillSettings();
bool handleSettingsInput(MSG& m);
bool saveAll(){
    prefs.remember(session);
    if(saveSettings()&&storePreferences())return true;
    updateFeedback(L"Could not save. Check folder access.",orange);
    return false;
}
std::wstring clockText(const Timer& t){
    if(!t.enabled)return L"OFF";
    wchar_t text[32];
    swprintf(text,32,L"%02d:%02d",t.seconds()/60,t.seconds()%60);
    return text;
}
std::wstring elapsedText(){
    auto secs=session.timeInCity(now())/1000;
    wchar_t text[40];
    swprintf(text,40,L"%02llu:%02llu:%02llu",secs/3600,(secs/60)%60,secs%60);
    return text;
}


bool checked(int id){
    return session.timers[id==DrinkOn].enabled;
}
bool animated(){return motionOn&&systemMotion;}
const wchar_t* actionLabel(){
    if(!session.any())return L"ENABLE A REMINDER";
    if(session.running())return L"PAUSE SESSION";
    return session.state==Session::State::Ready?L"START SESSION":L"RESUME SESSION";
}
Ms entry=0,slideStart[Count]{},lastPaint=0,sessionPulse=0,fillStart[2]{};
double oldLevel[2]{};
double transition(Ms t,Ms start,int duration){
    if(!animated()||!start)return 1.;
    return t<=start?0.:ease(double(t-start)/duration);
}
double displayLevel(int i,Ms t){
    auto& timer=session.timers[i];
    double target=timer.fractionLeft();
    double a=transition(t,fillStart[i],650);
    return oldLevel[i]+(target-oldLevel[i])*a;
}
void fillFrom(int i,double from){
    oldLevel[i]=from;fillStart[i]=now();
}
int pendingMinutes(int i){
    auto input=controls[i?DrinkEdit:FoodEdit];
    if(input&&input==GetFocus()){
        wchar_t value[8]{};
        GetWindowTextW(input,value,8);
        if(value[0])return std::clamp(_wtoi(value),1,maxMinutes);
    }
    return session.timers[i].minutes;
}
void refreshShortcuts(int i){
    int id=i?DrinkDefault:FoodDefault;
    if(!controls[id])return;
    const int mins=pendingMinutes(i),saved=session.timers[i].defaultMinutes;
    auto canAdd=[&](int delta){return mins==session.timers[i].minutes?
        session.timers[i].canAdd(delta):mins<=maxMinutes-delta;};
    EnableWindow(controls[i?DrinkDown:FoodDown],mins>1);
    EnableWindow(controls[i?DrinkUp:FoodUp],canAdd(1));
    EnableWindow(controls[i?DrinkFive:FoodFive],canAdd(5));
    EnableWindow(controls[i?DrinkTen:FoodTen],canAdd(10));
    wchar_t label[96]{};
    if(mins==saved)swprintf(label,96,L"%ls default, %d minutes",i?L"Thirst":L"Hunger",saved);
    else swprintf(label,96,L"%ls to %d minutes, currently %d",info[id].name,mins,saved);
    SetWindowTextW(controls[id],label);
    EnableWindow(controls[id],mins!=saved);
    InvalidateRect(controls[id],nullptr,FALSE);
}
void paintButton(const DRAWITEMSTRUCT& item){
    int id=(int)item.CtlID;
    auto [x,y,w,h]=info[id].box;
    bool step=id==FoodDown||id==FoodUp||id==DrinkDown||id==DrinkUp;
    bool toggle=id==FoodOn||id==DrinkOn;
    Surface s(item.hDC,item.rcItem.right,item.rcItem.bottom,zoom,step||toggle||id==Reset);
    bool hot=hoverId==id,pressed=item.itemState&ODS_SELECTED;
    int offset=pressed?2:0;
    auto color=[&](int c){return hot&&!pressed?brighten(c):c;};
    s.fill(step?well:(id==Start||id==Reset||id==Check)?bg:card);
    if(id==Start){
        const bool active=session.any();
        int fg=active?0x0b2624:muted;
        if(active){
            s.art(Run,0,offset,w,h,hot?.93:1);
            double p=animated()?std::fmod(double(now()-entry),6500)/1250:2;
            if(p<1&&p>.04)s.art(Glint,8+((p-.04)/.96)*(w-156),offset,140,h,std::sin(pi*(p-.04)/.96));
            int iconX=session.state==Session::State::Paused?154:165;
            if(session.running()){
                s.box(iconX,19+offset,5,18,1,fg);s.box(iconX+9,19+offset,5,18,1,fg);
            }else s.triangle(iconX,18+offset,19,fg);
        }else s.box(1,1,w-2,h-2,11,card,edge);
        s.text(actionLabel(),{active?13:0,offset-1,w,h},26,fg,Display);
    }else if(id==Reset){
        s.box(1,1+offset,w-2,h-2-offset,11,color(0x202534),0x373e50);
        s.art(Rewind,40,17+offset,21,21);
        s.text(L"RESET",{18,offset-1,w,h},22,ink,Display);
    }else if(step){
        s.box(1,1+offset,w-2,h-2-offset,6,color(0x282f40));
        int fg=item.itemState&ODS_DISABLED?0x66748a:ink;
        s.box(10,16+offset,14,2,1,fg);
        if(id==FoodUp||id==DrinkUp)s.box(16,10+offset,2,14,1,fg);
    }else if((id>=FoodFive&&id<=FoodDefault)||(id>=DrinkFive&&id<=DrinkDefault)){
        int i=id>=DrinkFive,tint=i?blue:orange;
        bool disabled=item.itemState&ODS_DISABLED;
        if(id==FoodDefault||id==DrinkDefault){
            int saved=session.timers[i].defaultMinutes;
            bool isDefault=pendingMinutes(i)==saved;
            wchar_t label[28]{};
            if(isDefault)swprintf(label,28,L"Default %d min",saved);
            int fg=isDefault?accent:mint;
            s.box(1,1+offset,w-2,h-2-offset,8,isDefault?0x1b2130:color(0x183332),isDefault?edge:0x337767);
            s.star(isDefault?15:21,16.5f+offset,7,isDefault?tint:mint,isDefault);
            s.text(isDefault?label:L"Set default",{18,offset,w-18,h},14,fg,Strong);
        }else{
            int back=disabled?0x191e29:color(mix(card,tint,.115));
            s.box(1,1+offset,w-2,h-2-offset,8,back,disabled?edge:mix(card,tint,.38));
            s.text(id==FoodFive||id==DrinkFive?L"+5 min":L"+10 min",{0,offset,w,h},16,disabled?muted:tint,Strong);
        }
    }else if(id==Check){
        if(hot&&!checking)s.box(0,0,w,h,7,card);
        auto label=!checking?info[Check].name:
            lastStage==update::Stage::Downloading?L"Downloading...":
            lastStage==update::Stage::Verifying?L"Verifying...":
            lastStage==update::Stage::Ready?L"Installing...":L"Checking...";
        s.art(Refresh,16,8+offset,18,18);
        s.text(label,{24,offset,w-24,h},15,hot?mint:accent,Strong);
    }else if(id==LogFood||id==LogDrink){
        bool enabled=!(item.itemState&ODS_DISABLED);
        int tint=id==LogFood?orange:blue;
        int fg=enabled?0x101a21:mix(muted,tint,.32);
        s.box(1,1+offset,w-2,h-2-offset,8,enabled?color(tint):mix(card,tint,.065),enabled?0:mix(edge,tint,.16));
        if(enabled)s.art(TickIcon,id==LogFood?43:35,9+offset,18,18);
        s.text(id==LogFood?L"I ATE":L"I DRANK",{enabled?10:0,offset,w,h},19,fg,Display);
    }else if(id==SnoozeFood||id==SnoozeDrink){
        bool enabled=!(item.itemState&ODS_DISABLED);
        s.box(1,1+offset,w-2,h-2-offset,8,enabled?color(0x252e3f):0x191e29,edge);
        s.art(SleepIcon,14,9+offset,18,18,enabled?1:.48);
        s.text(L"Snooze",{3,offset,w,h},15,enabled?ink:muted,Strong);
        s.art(Down,w-29,9+offset,17,17,enabled?1:.48);
    }else if(id==HudSwitch||id==Settings){
        s.art(City,-x,-y,W,219);
        bool active=id==HudSwitch&&prefs.hud;
        s.box(1,1+offset,w-2,h-2-offset,9,color(active?0x145049:0x141826),active?mint:0x484453);
        s.art(id==HudSwitch?Screen:Gear,12,9+offset,19,19);
        s.text(id==HudSwitch?L"Mini HUD":L"Settings",{12,offset,w,h},15,active?mint:ink,Strong);
    }else if(id==ProfileList){
        s.box(1,1+offset,w-2,h-2-offset,8,color(0x202838),0x343e52);
        s.art(Server,10,9+offset,20,20);
        s.text(prefs.active().name.c_str(),{37,offset,w-63,h},15,ink,Strong,DT_LEFT|DT_END_ELLIPSIS);
        s.art(Down,w-25,10+offset,17,17);
    }else if(id==Test){
        s.box(1,1+offset,w-2,h-3-offset,8,color(0x222a38),0x40495a);
        s.art(Wave,13,9+offset,19,19);
        s.text(L"Test reminder",{22,offset,w-22,h-1},15,ink,Strong);
    }else if(toggle){
        bool on=checked(id);
        double value=transition(now(),slideStart[id],200);
        if(!on)value=1-value;
        if(id==FoodOn||id==DrinkOn){
            int i=id==DrinkOn;
            s.art(i?DrinkPanel:FoodPanel,baseX(i)-x,cardTop-y,340,cardHeight);
        }
        int col=id==FoodOn?orange:id==DrinkOn?blue:mint;
        s.box(1,1,w-2,h-2,11,color(mix(0x40485a,col,value)));
        s.box(float(4+(w-h)*value),4,h-8,h-8,8,mix(0xe0e4ee,0x0d1922,value));
    }
    if((item.itemState&ODS_FOCUS)&&!(item.itemState&ODS_NOFOCUSRECT)){
        RECT r{2,2,s.w-2,s.h-2};DrawFocusRect(s.dc,&r);
    }
}
void streetLights(Surface& s,double t){
    double intensity=.48+.38*sine(t*2.75);
    for(auto p:{POINT{475,129},POINT{485,128},POINT{541,125},POINT{557,124}}){
        s.glow(Tail,p.x,p.y,37,intensity);
        s.art(Tail,p.x-29,p.y-1,58,3,intensity*.8);
    }
    // A pair of cars follows the curves of the freeway below the overlook.
    for(int i=0;i<4;i++){
        double p=std::fmod(t*.24+i*.25,1.);
        if(i%2)p=1-p;
        auto bezier=[=](double a,double b,double c,double d){
            double q=1.-p;
            return a*q*q*q+3*b*q*q*p+3*c*q*p*p+d*p*p*p;
        };
        double x=bezier(321,305,258,288)+(i%2?0:4),y=bezier(164,148,146,141);
        s.glow(i%2?Tail:Dot,x,y,8,std::sin(pi*p));
    }
    s.glow(Tail,711,51,12,std::pow(sine(3.4*t),8));
    for(int i=0;i<12;i++){
        double v=std::pow(sine(t*1.38+i*27.),6);
        s.glow(Lamp,306+((i*31)%150),125+((i*83)%17),8,.9*v);
    }
}
// Cache expensive text, map textures and gauges separately from moving lights.
std::unique_ptr<Surface> scene,frame;
bool sceneDirty=true;
double sceneLevel[2]{};
void paintStatic(Surface& s){
    const Ms t=now();
    s.fill(bg);
    {
        s.art(City,0,0,W,219);

        double intro=transition(t,entry,500);
        s.art(Brand,21-30*(1-intro),4,276,146,.45+.55*intro);
        s.text(L"GTA RP",{33,139,65,27},17,ink,Clock,DT_LEFT);
        s.box(93,146,1,14,.5f,0x777382);
        bool running=session.running(),paused=session.state==Session::State::Paused;
        int stateCol=running?mint:paused?orange:0xcdd3e2;
        s.box(107.5,149.5,7,7,3.5,stateCol);
        s.text(running?L"IN SESSION":paused?L"PAUSED":L"STANDBY",
            {123,139,130,27},17,stateCol,Clock,DT_LEFT);
    }
    for(int i=0;i<2;i++){
        int x=baseX(i),cx=x+170,tint=i?blue:orange;
        const auto& timer=session.timers[i];
        s.art(i?DrinkPanel:FoodPanel,x,cardTop,340,cardHeight);
        s.text(i?L"THIRST":L"HUNGER",{x+34,cardTop+5,150,41},23,timer.enabled?ink:muted,Display,DT_LEFT);
        sceneLevel[i]=displayLevel(i,t);
        double risk=timer.warning();
        tint=mix(tint,red,risk);
        s.dial(i,cx,dialY,sceneLevel[i],risk);
        wchar_t value[16]{};
        swprintf(value,16,L"%02d:%02d",timer.seconds()/60,timer.seconds()%60);
        s.text(timer.enabled?value:L"OFF",{cx-82,dialY-18,164,65},timer.seconds()>=6000?45:53,
               timer.enabled?mix(ink,red,risk*.66):muted,Clock);
        swprintf(value,16,L"%ls%d%%",timer.low()?L"LOW  ":timer.snoozed?L"ZZ  ":L"",timer.percentLeft());
        if(timer.enabled)s.text(value,{cx-54,dialY+45,108,31},20,tint,Clock);
        s.text(L"Remind every",{x+18,cardTop+265,119,54},16,muted,Strong,DT_LEFT);
        s.box(x+139,cardTop+272,183,42,9,well,GetFocus()==controls[i?DrinkEdit:FoodEdit]?tint:edge);
        s.text(L"min",{x+234,cardTop+271,45,44},16,accent,Text,DT_LEFT);
    }
    s.art(Controls,24,651,696,62);
    s.text(L"TIME IN CITY",{221,658,150,18},12,muted,Clock);
    s.text(elapsedText().c_str(),{221,675,150,29},22,ink,Clock);
    s.art(Burger,389,667,31,30);s.art(Soda,464,667,31,30);
    s.text(std::to_wstring(session.consumed[0]).c_str(),{420,665,39,33},21,orange,Clock,DT_LEFT);
    s.text(std::to_wstring(session.consumed[1]).c_str(),{497,665,39,33},21,blue,Clock,DT_LEFT);
    s.art(Badge,26,728,20,20);
    s.text(versionLabel.c_str(),{54,717,150,42},14,muted,Strong,DT_LEFT);
    if(!updateMessage.empty())s.text(updateMessage.c_str(),{191,717,338,42},14,messageColor,Text,DT_LEFT|DT_END_ELLIPSIS);
}

void paintMoving(Surface& s){
    const Ms t=now();
    double secs=animated()?(t-entry)*.001:0.;
    if(animated()){
        streetLights(s,secs);
        if(session.running())s.glow(Pulse,111,153,17+16*sine(secs*4),.8);
    }
    for(int i=0;i<2;i++){
        const int cx=baseX(i)+170;
        auto& timer=session.timers[i];
        // The tip must follow the cached dial even when the first frame takes longer to draw.
        double level=sceneLevel[i];
        double beat=animated()&&session.running()?sine(secs*4.8+i):0.;
        if(level>0){
            double angle=(136+268*level)*pi/180.;
            s.glow(Dot,cx+84*std::cos(angle),dialY+84*std::sin(angle),22+8*beat,.60+beat*.38);
        }
        if(timer.low() && session.running() && animated())
            s.glow(DangerGlow,cx,dialY+60,76,.24+.5*sine(secs*4.5));
        double intro=transition(t,fillStart[i],600);
        double lift=timer.enabled&&animated()?1.9*std::sin(2.1*secs+i*2.2):0.;
        double kick=std::sin(pi*transition(t,sessionPulse,560))*5;
        double size=62+kick-8*(1-intro);
        s.art(i?Soda:Burger,cx-size/2.,dialY-39-size*.475+lift,size,size*.95,timer.enabled?1:.32);
    }
}

void paintFrame(HDC dc,RECT bounds,RECT dirty){
    if(page){Surface panel(dc,bounds.right,bounds.bottom);paintSettings(panel);return;}
    if(!scene||scene->w!=bounds.right||scene->h!=bounds.bottom||zoom!=scene->z){
        scene=std::make_unique<Surface>(dc,bounds.right,bounds.bottom);
        frame=std::make_unique<Surface>(dc,bounds.right,bounds.bottom);
        scene->target=nullptr;frame->target=nullptr;
        sceneDirty=true;
    }
    if(sceneDirty){paintStatic(*scene);sceneDirty=false;}
    int x=dirty.left,y=dirty.top,w=dirty.right-x,h=dirty.bottom-y;
    BitBlt(frame->dc,x,y,w,h,scene->dc,x,y,SRCCOPY);
    paintMoving(*frame);
    BitBlt(dc,x,y,w,h,frame->dc,x,y,SRCCOPY);
}

#include "overlay.hpp"

void updateView(){
    sceneDirty=true;
    SetWindowTextW(controls[Start],actionLabel());
    EnableWindow(controls[Start],session.any());
    for(int i=0;i<2;i++){
        bool on=session.active()&&session.timers[i].enabled;
        EnableWindow(controls[i?LogDrink:LogFood],on);
        EnableWindow(controls[i?SnoozeDrink:SnoozeFood],on);
    }
    SetWindowTextW(controls[HudSwitch],prefs.hud?L"Mini HUD on":L"Mini HUD off");
    SetWindowTextW(controls[ProfileList],(L"Server profile "+prefs.active().name).c_str());
    refreshShortcuts(0);refreshShortcuts(1);
    for(int id:{FoodOn,DrinkOn}){
        wchar_t desc[64];swprintf(desc,64,L"%ls %ls",info[id].name,checked(id)?L"on":L"off");
        SetWindowTextW(controls[id],desc);
    }
    syncHud(true);refreshTray();
    RedrawWindow(mainWin,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
}
void setEdit(int i){
    wchar_t value[8];swprintf(value,8,L"%d",session.timers[i].minutes);
    SetWindowTextW(controls[i?DrinkEdit:FoodEdit],value);
    refreshShortcuts(i);
}
void commit(int i){
    wchar_t value[8]{};
    GetWindowTextW(controls[i?DrinkEdit:FoodEdit],value,8);
    int m=_wtoi(value);
    if(value[0] && m!=session.timers[i].minutes){
        sceneDirty=true;
        fillFrom(i,displayLevel(i,now()));session.setMinutes(i,m,now());
        InvalidateRect(mainWin,nullptr,FALSE);
    }
    setEdit(i);
}
void tick(){
    if(!session.running())return;
    int old0=session.timers[0].seconds(),old1=session.timers[1].seconds();
    int due=session.tick(now());
    const bool changed=old0!=session.timers[0].seconds()||old1!=session.timers[1].seconds();
    static Ms lastElapsed=0;
    auto elapsed=session.timeInCity(now())/1000;
    if(changed||due||lastElapsed!=elapsed){
        sceneDirty=true;
        if(!page&&IsWindowVisible(mainWin)&&!IsIconic(mainWin)){
            RECT stats=rect({221,656,150,50});InvalidateRect(mainWin,&stats,FALSE);
        }
        if(lastElapsed/60!=elapsed/60)refreshTray();
        lastElapsed=elapsed;
    }
    if(prefs.hud&&(changed||due||(animated()&&(session.timers[0].low()||session.timers[1].low()))))
        syncHud();
    if(due){refreshShortcuts(0);refreshShortcuts(1);}
    for(int i=0;i<2;++i)if(due&(1<<i))fillFrom(i,0);
    remind(due);
    for(int i=0;i<2;i++){
        if(!page&&IsWindowVisible(mainWin)&&(i?old1:old0)!=session.timers[i].seconds()&&!IsIconic(mainWin)){
            RECT r=rect({baseX(i)+60,cardTop+28,220,186});InvalidateRect(mainWin,&r,FALSE);
        }
    }
}
void syncCheckButton(){
    EnableWindow(controls[Check],!checking);
    InvalidateRect(controls[Check],nullptr,FALSE);
}
void updateFeedback(const std::wstring& message,int tint,Ms duration){
    updateMessage=message;messageColor=tint;sceneDirty=true;
    clearMessageAt=duration?now()+duration:0;
    syncCheckButton();
    RECT r=rect({24,714,W-48,50});InvalidateRect(mainWin,&r,FALSE);
}
void startCheck(bool automatic=false){
    if(checking)return;
    try{
        checking=std::make_shared<update::Job>(automatic);
        lastStage=update::Stage::Checking;
        // Leave the footer available for startup warnings and timer feedback.
        if(automatic)syncCheckButton();
        else updateFeedback(L"Checking the latest release on GitHub...");
        // The worker owns only its job. Closing during a check never starts
        // a replacement, which is done exclusively by the UI thread.
        std::thread([job=checking]{update::fetch(*job);}).detach();
    }catch(...){
        checking.reset();updateFeedback(L"Could not start the check. Try again.",orange);
    }
}
bool busyForRestart(){
    if(page||drag.active||GetCapture()||!IsWindowEnabled(mainWin)||edit(GetDlgCtrlID(GetFocus())))return true;
    GUITHREADINFO info{};info.cbSize=sizeof info;
    return GetGUIThreadInfo(GetCurrentThreadId(),&info)&&(info.flags&(GUI_INMENUMODE|GUI_INMOVESIZE));
}
void pollCheck(){
    using update::Stage;
    if(!checking)return;
    Stage s=checking->stage.load();
    if(s==lastStage)return;
    // An automatic restart must not discard edits, dismiss a menu or interrupt
    // a drag. Leave Ready pending and try again after that interaction ends.
    if(s==Stage::Ready&&busyForRestart())return;
    const bool keepMessage=footerAvailable()&&!updateMessage.empty();
    const bool automatic=checking->automatic;
    lastStage=s;
    if(s==Stage::Downloading){updateFeedback(L"Downloading a newer version...");return;}
    if(s==Stage::Verifying){updateFeedback(L"Verifying the download...");return;}
    if(s==Stage::Ready){
        if(automatic&&settingsWarning){
            checking.reset();updateFeedback(L"Review unreadable profiles before updating.",orange);return;
        }
        if(!saveAll()){checking.reset();updateFeedback(L"Could not save. Update postponed.",orange);return;}
        unregisterShortcuts();
        updateFeedback(L"Restarting with your current timers...",mint);
        RedrawWindow(mainWin,nullptr,nullptr,RDW_UPDATENOW|RDW_ALLCHILDREN);
        // The user may have already returned to the game during the download.
        WORD show=IsIconic(mainWin)||!IsWindowVisible(mainWin)?SW_SHOWMINNOACTIVE:
            GetForegroundWindow()==mainWin?SW_SHOWNORMAL:SW_SHOWNOACTIVATE;
        try{s=update::install(*checking,session,show);}
        catch(...){s=Stage::SetupFailed;}
        if(s==Stage::Ready){DestroyWindow(mainWin);return;}
        registerShortcuts();
    }
    checking.reset();
    if(automatic&&(s==Stage::Current||s==Stage::Offline||s==Stage::Unavailable||s==Stage::RateLimit)){
        if(keepMessage)syncCheckButton();
        else if(s==Stage::Current)updateFeedback(L"You're up to date.",mint,4000);
        else if(s==Stage::RateLimit)updateFeedback(L"GitHub rate limit. Try again later.",muted,6000);
        else updateFeedback(L"Update check unavailable. Try again later.",muted,6000);
        return;
    }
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
void advanceFrame(){
    if(page || !animated() || IsIconic(mainWin) || !IsWindowVisible(mainWin))return;
    auto t=now();
    bool fast=t-entry<1000 || t-sessionPulse<700;
    for(int id:{FoodOn,DrinkOn}){
        if(t-slideStart[id]<270){
            InvalidateRect(controls[id],nullptr,FALSE);fast=true;
        }
    }
    for(auto start:fillStart)fast|=(t<start||t-start<760);
    if(t-lastPaint<(fast?15u:54u))return;
    lastPaint=t;
    static bool wasFast=true;
    auto dirty=[](Box b){RECT r=rect(b);InvalidateRect(mainWin,&r,FALSE);};
    if(fast||wasFast){
        sceneDirty=true;
        dirty({0,0,W,412});
    }else{
        dirty({275,115,305,60}); // Downtown traffic and tail lamps
        dirty({704,44,15,15});
        if(session.running())dirty({92,134,38,38});
        for(int i=0;i<2;++i){
            int cx=baseX(i)+170;
            dirty({cx-35,dialY-75,70,72});
            auto& timer=session.timers[i];
            if(timer.low()&&session.running())dirty({cx-40,dialY+20,80,80});
            if(timer.enabled&&session.running()){
                double angle=(136+268*sceneLevel[i])*pi/180.;
                dirty({cx+int(84*std::cos(angle))-18,dialY+int(84*std::sin(angle))-18,36,36});
            }
        }
    }
    wasFast=fast;
    if((t-entry)%6500<1400)InvalidateRect(controls[Start],nullptr,FALSE);
}
void configureMotion(){
    sceneDirty=true;
    BOOL allowed=TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&allowed,0);
    systemMotion=allowed!=FALSE;
    if(mainWin){
        if(!page&&animated()&&!IsIconic(mainWin)&&IsWindowVisible(mainWin))SetTimer(mainWin,2,16,nullptr);
        else KillTimer(mainWin,2);
        InvalidateRect(mainWin,nullptr,FALSE);
    }
}
void command(int id){
    int i=(id>=DrinkOn && id<=DrinkDefault);
    if(id==FoodOn||id==DrinkOn)slideStart[id]=now();
    if(id>=FoodOn && id<=DrinkTen && id!=FoodDefault)fillFrom(i,displayLevel(i,now()));
    switch(id){
    case Check:startCheck();return;
    case Settings:showPage(2);return;
    case ProfileList:showProfiles();return;
    case LogFood:case LogDrink:executeAction(id==LogDrink,false);return;
    case SnoozeFood:case SnoozeDrink:showSnooze(id==SnoozeDrink);return;
    case HudSwitch:
        prefs.hud=!prefs.hud;
        if(saveAll()&&footerAvailable()&&hudMovable)
            updateFeedback(prefs.hud?L"Drag the HUD to move it. Esc cancels.":L"Mini HUD hidden.",mint,5000);
        if(page==3)fillSettings();
        break;
    case Start:sessionPulse=now();remind(session.playPause(now()));break;
    case Reset:
        session.reset();hideToast();stopSound();
        for(int j=0;j<2;j++){fillFrom(j,0);setEdit(j);}
        if(footerAvailable())updateFeedback(L"Session reset to saved defaults.",mint,3000);
        break;
    case FoodOn:case DrinkOn:
        session.toggle(i,now());saveAll();
        if(!session.any()){hideToast();stopSound();}
        break;
    case FoodDown:case DrinkDown:case FoodUp:case DrinkUp:
    case FoodFive:case DrinkFive:case FoodTen:case DrinkTen:{
        int delta=id==FoodDown||id==DrinkDown?-1:id==FoodUp||id==DrinkUp?1:
            id==FoodFive||id==DrinkFive?5:10;
        remind(session.adjust(i,delta,now()));
        setEdit(i);break;
    }
    case FoodDefault:case DrinkDefault:{
        auto& timer=session.timers[i];
        int previous=timer.defaultMinutes;
        timer.defaultMinutes=timer.minutes;
        if(!saveAll()){
            timer.defaultMinutes=previous;prefs.remember(session);saveSettings();
            break;
        }
        if(footerAvailable())updateFeedback((i?L"Thirst":L"Hunger")+std::wstring(L" default saved at ")+
            std::to_wstring(timer.minutes)+L" min.",mint,3200);
        break;
    }
    case Test:remind(session.any()?session.enabledMask():3);return;
    default:return;
    }
    updateView();
}
void layout(){
    HFONT old=editFont;
    editFont=CreateFontW(-px(18),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Barlow SemiBold");
    for(int id=1;id<Count;id++){
        auto b=info[id].box;
        if(edit(id)) {
            SendMessageW(controls[id],WM_SETFONT,(WPARAM)editFont,TRUE);
            b.y+=2;
        }
        RECT r=rect(b);
        MoveWindow(controls[id],r.left,r.top,r.right-r.left,r.bottom-r.top,TRUE);
    }
    layoutSettings();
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
#include "desktop.hpp"
#include "settings_view.hpp"

LRESULT CALLBACK mainProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==taskbarCreated&&taskbarCreated){trayAdded=false;refreshTray();return 0;}
    switch(msg){
    case WM_CREATE:{
        mainWin=hwnd;
        if(!prepare(instance,zoom))return -1;
        configureMotion();
        entry=now();fillStart[0]=entry;fillStart[1]=entry+75;
        BOOL dark=TRUE;
        DwmSetWindowAttribute(hwnd,20,&dark,sizeof(dark));
        taskbarCreated=RegisterWindowMessageW(L"TaskbarCreated");
        createControls();
        registerShortcuts();
        SetTimer(hwnd,1,200,nullptr);
        return 0;
    }
    case WM_DPICHANGED:{
        RECT* pos=(RECT*)lp;
        RECT r=mainBounds(MonitorFromRect(pos,MONITOR_DEFAULTTONEAREST),LOWORD(wp),pos);
        SetWindowPos(hwnd,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE);
        prepare(instance,zoom);layout();updateView();return 0;
    }
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT ps;HDC dc=BeginPaint(hwnd,&ps);
        RECT r;GetClientRect(hwnd,&r);
        if(r.right>0&&r.bottom>0){paintFrame(dc,r,ps.rcPaint);}
        EndPaint(hwnd,&ps);return 0;
    }
    // Every button is fully owner-drawn. Avoid a system-color background
    // between hiding one set of child controls and painting the next page.
    case WM_CTLCOLORBTN:return (LRESULT)GetStockObject(NULL_BRUSH);
    case WM_CTLCOLOREDIT:{
        HDC dc=(HDC)wp;
        SetTextColor(dc,rgb(ink));SetBkColor(dc,rgb(well));return (LRESULT)editBrush;
    }
    case WM_MEASUREITEM:return measureMenu(*(MEASUREITEMSTRUCT*)lp);
    case WM_DRAWITEM:
        if(!wp)return paintMenu(*(DRAWITEMSTRUCT*)lp);
        if(wp>=firstSetting)settingsButton(*(DRAWITEMSTRUCT*)lp);
        else if(wp>0&&wp<Count)paintButton(*(DRAWITEMSTRUCT*)lp);
        return TRUE;
    case WM_HOTKEY:
        if(wp>=keyBase&&wp<keyBase+hotkeyCount&&registered[wp-keyBase])
            executeAction(int(wp-keyBase));
        return 0;
    case trayMessage:
        if(lp==WM_RBUTTONUP)showTrayMenu();
        else if(lp==WM_LBUTTONUP)showDashboard();
        return 0;
    case WM_COMMAND:{
        int id=LOWORD(wp);
        if(id>=firstSetting){
            if(page&&HIWORD(wp)==BN_CLICKED)settingsCommand(id);
            if(page==1&&(HIWORD(wp)==EN_SETFOCUS||HIWORD(wp)==EN_KILLFOCUS))InvalidateRect(hwnd,nullptr,FALSE);
            return 0;
        }
        if(edit(id)){
            if(HIWORD(wp)==EN_CHANGE)refreshShortcuts(id==DrinkEdit);
            if(HIWORD(wp)==EN_KILLFOCUS)commit(id==DrinkEdit);
            if(HIWORD(wp)==EN_SETFOCUS||HIWORD(wp)==EN_KILLFOCUS){sceneDirty=true;InvalidateRect(hwnd,nullptr,FALSE);}
        }else if(HIWORD(wp)==BN_CLICKED)command(id);
        return 0;
    }
    case WM_LBUTTONDOWN:{
        if(page){SetFocus(hwnd);return 0;}
        int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);
        for(int i=0;i<2;i++){
            RECT r=rect({baseX(i)+178,cardTop+272,104,42});
            if(PtInRect(&r,{x,y})){
                HWND e=controls[i?DrinkEdit:FoodEdit];
                SetFocus(e);SendMessageW(e,EM_SETSEL,0,-1);return 0;
            }
        }
        SetFocus(hwnd);return 0;
    }
    case WM_MOUSEMOVE:
        if(drag.active){moveHud(lp);return 0;}
        break;
    case WM_LBUTTONUP:
        if(drag.active){moveHud(lp);finishHudDrag(true);return 0;}
        break;
    case WM_CANCELMODE:case WM_CAPTURECHANGED:
        finishHudDrag(false);break;
    case WM_TIMER:
        if(wp==2)advanceFrame();
        else{
            if(clearMessageAt&&now()>=clearMessageAt)updateFeedback(L"");
            tick();pollCheck();
        }
        return 0;
    case WM_DISPLAYCHANGE:
    case WM_SETTINGCHANGE:
        finishHudDrag(false);
        configureMotion();syncHud(true);
        if(IsWindowVisible(toast))toastFrame();
        return 0;
    case WM_ACTIVATE:
        if(LOWORD(wp)==WA_INACTIVE)finishHudDrag(false);
        setHudMovable(LOWORD(wp)!=WA_INACTIVE&&!HIWORD(wp)&&IsWindowVisible(hwnd));
        if(LOWORD(wp)==WA_INACTIVE&&capture>=0){cancelCapture();notice(L"");fillSettings();}
        break;
    case WM_SIZE:
        setHudMovable(wp!=SIZE_MINIMIZED&&IsWindowVisible(hwnd)&&GetForegroundWindow()==hwnd);
        if(wp==SIZE_MINIMIZED&&prefs.minTray&&trayAdded)ShowWindow(hwnd,SW_HIDE);
        configureMotion();return 0;
    case WM_SHOWWINDOW:
        setHudMovable(wp&&!IsIconic(hwnd)&&GetForegroundWindow()==hwnd);
        if(wp)shownOnce=true;
        if(!wp)KillTimer(hwnd,2);
        else if(!page&&animated()&&!IsIconic(hwnd))SetTimer(hwnd,2,16,nullptr);
        break;
    case WM_POWERBROADCAST:if(wp==PBT_APMRESUMEAUTOMATIC)tick();return TRUE;
    case WM_CLOSE:
        SetFocus(hwnd);
        if(prefs.closeTray&&trayAdded){cancelCapture();ShowWindow(hwnd,SW_HIDE);}
        else DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        KillTimer(hwnd,1);KillTimer(hwnd,2);closeDesktop();stopSound();
        DestroyWindow(toast);DestroyWindow(miniHud);PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
bool handleInput(MSG& m){
    if(drag.active&&m.message==WM_KEYDOWN&&m.wParam==VK_ESCAPE){
        finishHudDrag(false);return true;
    }
    if(page)return handleSettingsInput(m);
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
        if(id&&IsWindowEnabled(m.hwnd)) SetCursor(LoadCursorW(nullptr,IDC_HAND));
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
    loadSettings();loadPreferences();
    update::Handoff handoff;
    bool resuming=handoff.load(args,session);
    if(!resuming||(legacyIntervals&&session.state==Session::State::Ready))session.reset();
    if(HWND other=FindWindowW(mainClass,nullptr);other&&!resuming){
        if(IsIconic(other)||!IsWindowVisible(other))ShowWindow(other,SW_RESTORE);
        SetForegroundWindow(other);return 0;
    }
    instance=h;
    bool soundWarning=!loadTone(0);soundWarning|=!loadTone(1);
    GdiplusStartupInput startup;
    ULONG_PTR token;
    if(GdiplusStartup(&token,&startup,nullptr)!=Ok)return 1;
    int fontIds[]={111,115,116,117};
    for(int i=0;i<4;i++){
        auto r=FindResourceW(h,MAKEINTRESOURCEW(fontIds[i]),RT_RCDATA);
        DWORD count=0;
        fonts[i]=AddFontMemResourceEx(LockResource(LoadResource(h,r)),SizeofResource(h,r),nullptr,&count);
    }
    editBrush=CreateSolidBrush(rgb(well));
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
    miniHud=CreateWindowExW(WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TRANSPARENT|WS_EX_LAYERED,
        alertClass,L"Santos Vitals Mini HUD",WS_POPUP,0,0,hudWidth,hudHeight,nullptr,nullptr,h,nullptr);
    if(!toast||!miniHud)return 1;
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
    if(settingsWarning)updateFeedback(L"Could not read profiles. Using previous defaults.",orange);
    else if(soundWarning)updateFeedback(L"Sound missing. Using a built-in chime.",orange);
    ShowWindow(hwnd,show);configureMotion();UpdateWindow(hwnd);
    // A verified installer handoff just completed a check. Only ordinary
    // first-instance launches should start another background request.
    if(!resuming&&prefs.checkOnLaunch)startCheck(true);
    MSG m{};
    while(GetMessageW(&m,nullptr,0,0)>0){
        if(handleInput(m))continue;
        TranslateMessage(&m); DispatchMessageW(&m);
    }
    frame.reset();scene.reset();
    DeleteObject(editBrush);DeleteObject(editFont);
    for(auto font:fonts)if(font)RemoveFontMemResourceEx(font);
    GdiplusShutdown(token);
    return 0;
}
