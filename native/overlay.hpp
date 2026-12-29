#pragma once
// Reminders always pass through. The HUD is movable only over our active app.
Ms toastStart=0,toastDuration=0;
int toastX=0,toastY=0,toastAway=1;
std::wstring toastFeedback;
double hudZoom=1;
constexpr int hudWidth=254,hudHeight=88;
struct Placement{int x,y,w,h;double scale;};
bool hudMovable=false;
struct HudDrag {
    bool active=false;
    POINT start{};
    double gripX=0,gripY=0;
    HudPosition pending;
} drag;

BOOL CALLBACK findHudDisplay(HMONITOR monitor,HDC,LPRECT,LPARAM result){
    MONITORINFOEXW m{};m.cbSize=sizeof m;
    if(!GetMonitorInfoW(monitor,&m)||prefs.hudPosition.display!=m.szDevice)return TRUE;
    *reinterpret_cast<HMONITOR*>(result)=monitor;
    return FALSE;
}
HMONITOR overlayMonitor(bool alert){
    if(!alert&&prefs.hudPosition.custom()){
        HMONITOR monitor=nullptr;
        EnumDisplayMonitors(nullptr,nullptr,findHudDisplay,reinterpret_cast<LPARAM>(&monitor));
        // Keep the original preference when a second display is disconnected.
        if(monitor)return monitor;
        return MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY);
    }
    return MonitorFromWindow(GetForegroundWindow(),MONITOR_DEFAULTTOPRIMARY);
}
Placement placeOverlay(int width,int height,int corner,int size,bool alert,const POINT* cursor=nullptr){
    auto monitor=cursor?MonitorFromPoint(*cursor,MONITOR_DEFAULTTONEAREST):overlayMonitor(alert);
    MONITORINFOEXW m{};m.cbSize=sizeof m;
    GetMonitorInfoW(monitor,&m);
    UINT dx=96,dy=96;
    GetDpiForMonitor(monitor,MDT_EFFECTIVE_DPI,&dx,&dy);
    auto work=m.rcWork;
    double z=std::min({dx/96.*size/100.,double(work.right-work.left)/(width+36),
                        double(work.bottom-work.top)/(height+36)});
    int w=px(width,z),h=px(height,z),margin=px(18,z);
    int x=(corner&1)?work.right-margin-w:work.left+margin;
    int y=(corner&2)?work.bottom-margin-h:work.top+margin;
    if(!alert){
        HudAxis horizontal{int(work.left),int(work.right-work.left),w};
        HudAxis vertical{int(work.top),int(work.bottom-work.top),h};
        if(cursor){
            x=horizontal.drag(cursor->x,drag.gripX);
            y=vertical.drag(cursor->y,drag.gripY);
            drag.pending={m.szDevice,horizontal.offset(x),vertical.offset(y)};
        }else if(prefs.hudPosition.custom()){
            x=horizontal.place(prefs.hudPosition.x);
            y=vertical.place(prefs.hudPosition.y);
        }
    }
    if(alert&&IsWindowVisible(miniHud)){
        RECT hud{},wanted{x,y,x+w,y+h},intersection{};
        GetWindowRect(miniHud,&hud);
        if(IntersectRect(&intersection,&wanted,&hud))
            y=std::clamp<int>((corner&2)?hud.top-margin-h:hud.bottom+margin,work.top,work.bottom-h);
    }
    return {x,y,w,h,z};
}
void placeWindow(HWND hwnd,Placement p){
    int d=px(24,p.scale);
    HRGN region=CreateRoundRectRgn(0,0,p.w+1,p.h+1,d,d);
    if(!SetWindowRgn(hwnd,region,FALSE))DeleteObject(region);
    SetWindowPos(hwnd,HWND_TOPMOST,p.x,p.y,p.w,p.h,SWP_NOACTIVATE);
}
void setHudMovable(bool movable){
    if(!miniHud||hudMovable==movable)return;
    hudMovable=movable;
    // WS_EX_TRANSPARENT on a layered window also bypasses hit-testing in
    // other processes, so returning HTCLIENT alone cannot enable dragging.
    auto flags=GetWindowLongPtrW(miniHud,GWL_EXSTYLE);
    SetWindowLongPtrW(miniHud,GWL_EXSTYLE,movable?flags&~WS_EX_TRANSPARENT:flags|WS_EX_TRANSPARENT);
    SetWindowPos(miniHud,nullptr,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);
    InvalidateRect(miniHud,nullptr,FALSE);
}
void beginHudDrag(LPARAM lp){
    RECT r{};
    if(!hudMovable||!GetClientRect(miniHud,&r)||r.right<=0||r.bottom<=0)return;
    POINT grip{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
    drag.gripX=double(grip.x)/r.right;
    drag.gripY=double(grip.y)/r.bottom;
    ClientToScreen(miniHud,&grip);
    drag.start=grip;
    // The foreground dashboard owns capture. The overlay never takes focus.
    SetCapture(mainWin);
    drag.active=GetCapture()==mainWin;
    SetCursor(LoadCursorW(nullptr,IDC_SIZEALL));
}
void moveHud(LPARAM lp){
    // Use the coordinates from the event, even when the pointer has already
    // moved again by the time Windows delivers the button release.
    POINT cursor{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
    if(!drag.active||!ClientToScreen(mainWin,&cursor))return;
    if(!drag.pending.custom()&&cursor.x==drag.start.x&&cursor.y==drag.start.y)return;
    auto p=placeOverlay(hudWidth,hudHeight,prefs.hudCorner,prefs.hudSize,false,&cursor);
    if(hudZoom==p.scale){
        SetWindowPos(miniHud,HWND_TOPMOST,p.x,p.y,0,0,SWP_NOSIZE|SWP_NOACTIVATE);
    }else{
        hudZoom=p.scale;
        placeWindow(miniHud,p);
        RedrawWindow(miniHud,nullptr,nullptr,RDW_INVALIDATE|RDW_UPDATENOW);
    }
}
void finishHudDrag(bool commit){
    if(!drag.active)return;
    auto position=drag.pending;
    drag={};
    if(GetCapture()==mainWin)ReleaseCapture();
    if(!position.custom())return;
    if(commit){
        prefs.hudPosition=position;
        if(!storePreferences())updateFeedback(L"Could not save the HUD position.",orange);
        if(page==3)fillSettings();
    }
    syncHud(true);
}
void paintHud(Surface& s){
    s.fill(bg);
    s.box(1,1,hudWidth-2,hudHeight-2,12,well,0x434e61);
    bool running=session.running(),paused=session.active()&&!running;
    int indicator=running?mint:paused?orange:muted;
    if(hudMovable){
        for(int y:{10,14,18})for(int x:{13,17})s.box(x,y,2.5,2.5,1,indicator);
    }else s.box(14,12,6,6,3,indicator);
    s.text(running?L"IN SESSION":paused?L"PAUSED":L"STANDBY",{26,4,87,21},13,indicator,Clock,DT_LEFT);
    s.text(prefs.active().name.c_str(),{110,4,130,21},13,accent,Strong,DT_RIGHT|DT_END_ELLIPSIS);
    for(int i=0;i<2;i++){
        auto& t=session.timers[i];
        int tint=t.enabled?mix(i?blue:orange,red,t.warning()):muted;
        if(animated()&&running&&t.low())tint=mix(tint,ink,.32*sine(now()*.005));
        auto value=clockText(t);
        if(prefs.hudStyle==0){
            int y=27+i*27;
            s.art(i?Soda:Burger,11,y,27,25,t.enabled?1:.35);
            s.text(value.c_str(),{40,y-1,56,26},19,tint,Clock,DT_LEFT);
            for(int j=0;j<16;j++){
                double a=clamp01(16*t.fractionLeft()-j);
                s.box(98+j*9,y+8,7,9,1.5,mix(0x283346,tint,a));
            }
        }else{
            int x=13+i*119;
            {
                Graphics g(s.dc);
                g.SetSmoothingMode(SmoothingModeAntiAlias);
                g.ScaleTransform(float(s.z),float(s.z));
                Pen pen(Color(0xff283346),4);
                g.DrawEllipse(&pen,x,32,42,42);
                pen.SetColor(Color(0xff000000u|tint));
                g.DrawArc(&pen,RectF(float(x),32,42,42),-90.f,float(360*t.fractionLeft()));
            }
            s.art(i?Soda:Burger,x+6,39,30,28,t.enabled?1:.35);
            s.text(value.c_str(),{x+46,29,64,27},21,ink,Clock);
            auto label=t.snoozed?L"SNOOZED":t.low()?L"LOW":i?L"THIRST":L"HUNGER";
            s.text(label,{x+46,54,64,18},13,tint,Clock);
        }
    }
}
void syncHud(bool force){
    if(!miniHud)return;
    if(!prefs.hud){
        finishHudDrag(false);
        if(IsWindowVisible(miniHud))ShowWindow(miniHud,SW_HIDE);
        return;
    }
    if(drag.active){InvalidateRect(miniHud,nullptr,FALSE);return;}
    if(force||!IsWindowVisible(miniHud)){
        auto p=placeOverlay(hudWidth,hudHeight,prefs.hudCorner,prefs.hudSize,false);
        hudZoom=p.scale;
        placeWindow(miniHud,p);
        // Render the first frame before exposing the overlay at its target opacity.
        if(!IsWindowVisible(miniHud)){
            SetLayeredWindowAttributes(miniHud,0,0,LWA_ALPHA);
            ShowWindow(miniHud,SW_SHOWNOACTIVATE);
        }
        RedrawWindow(miniHud,nullptr,nullptr,RDW_INVALIDATE|RDW_UPDATENOW);
        SetLayeredWindowAttributes(miniHud,0,BYTE(255*prefs.hudOpacity/100),LWA_ALPHA);
    }else InvalidateRect(miniHud,nullptr,FALSE);
}
void paintToast(Surface& s){
    s.fill(bg);
    int tint=toastMask==1?orange:toastMask==2?blue:mint;
    s.box(1,1,PopW-2,PopH-2,13,card,edge);
    if(toastMask==3){s.art(Burger,10,14,54,51);s.art(Soda,36,34,50,47);}
    else if(toastMask)s.art(toastMask==1?Burger:Soda,14,17,64,61);
    else s.art(Badge,25,23,49,49);
    s.text(L"SANTOS VITALS   /   GTA RP",{94,10,258,31},16,tint,Clock,DT_LEFT);
    auto label=toastMask==1?L"Time to eat!":toastMask==2?L"Time to drink!":L"Time to eat and drink!";
    s.text(toastFeedback.empty()?label:toastFeedback.c_str(),
        {94,30,262,46},toastFeedback.empty()?25:22,ink,Strong,DT_LEFT|DT_END_ELLIPSIS);
    double left=animated()?1-clamp01(double(now()-toastStart)/toastDuration):1;
    s.box(16,85,PopW-32,3,1.5,edge);
    s.box(16,85,(PopW-32)*left,3,1.5,tint);
}
void hideToast(){
    KillTimer(toast,1);
    ShowWindow(toast,SW_HIDE);
}
void toastFrame(){
    Ms elapsed=now()-toastStart;
    if(elapsed>=toastDuration){hideToast();return;}
    double visible=animated()?std::min(ease(elapsed/300.),ease((toastDuration-elapsed)/300.)):1;
    SetLayeredWindowAttributes(toast,0,BYTE(255*visible*prefs.alertOpacity/100.),LWA_ALPHA);
    SetWindowPos(toast,HWND_TOPMOST,toastX,toastY+px(toastAway*(1-visible)*28,toastZoom),0,0,
        SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW);
    InvalidateRect(toast,nullptr,FALSE);
    SetTimer(toast,1,!animated()?UINT(toastDuration-elapsed):elapsed<350||elapsed+350>toastDuration?16:70,nullptr);
}
LRESULT CALLBACK toastProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_NCHITTEST:return hwnd==miniHud&&hudMovable?HTCLIENT:HTTRANSPARENT;
    case WM_SETCURSOR:
        if(hwnd==miniHud&&hudMovable){SetCursor(LoadCursorW(nullptr,IDC_SIZEALL));return TRUE;}
        break;
    case WM_LBUTTONDOWN:
        if(hwnd==miniHud)beginHudDrag(lp);
        return 0;
    case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT ps;HDC dc=BeginPaint(hwnd,&ps);
        RECT r;GetClientRect(hwnd,&r);
        if(r.right&&r.bottom){
            bool hud=hwnd==miniHud;
            Surface s(dc,r.right,r.bottom,hud?hudZoom:toastZoom,hud);
            if(hud)paintHud(s);else paintToast(s);
        }
        EndPaint(hwnd,&ps);return 0;
    }
    case WM_TIMER:if(hwnd==toast)toastFrame();return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
void showToast(int mask,const std::wstring& feedback=L""){
    auto p=placeOverlay(PopW,PopH,prefs.alertCorner,prefs.alertSize,true);
    toastMask=mask;toastFeedback=feedback;toastZoom=p.scale;
    toastX=p.x;toastY=p.y;toastAway=(prefs.alertCorner&2)?1:-1;
    toastDuration=feedback.empty()?prefs.alertDuration*1000:2300;
    placeWindow(toast,p);
    toastStart=now();toastFrame();
}
void remind(int mask){
    if(!mask)return;
    bool failed=soundOn&&!playAlert(mask);
    if(failed)MessageBeep(MB_ICONASTERISK);
    if(popupOn||failed)showToast(mask);
}
