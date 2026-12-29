#pragma once
// The desktop menus and shortcuts use the same timer operations as the dashboard.
constexpr int keyBase=600;
std::array<bool,hotkeyCount> registered{};
constexpr const wchar_t* actions[]={L"I ate",L"I drank",L"I ate and drank",L"Snooze next by 5 min",
    L"Snooze next by 10 min",L"Start, pause or resume",L"Show or hide mini HUD"};
void unregisterShortcuts(){
    for(int i=0;i<hotkeyCount;i++)if(registered[i]){
        UnregisterHotKey(mainWin,keyBase+i);registered[i]=false;
    }
}
void registerShortcuts(){
    unregisterShortcuts();
    if(!prefs.hotkeys)return;
    bool problem=false;
    for(int i=0;i<hotkeyCount;i++){
        auto k=prefs.keys[i];
        registered[i]=RegisterHotKey(mainWin,keyBase+i,k.mods|MOD_NOREPEAT,k.key)!=0;
        problem|=!registered[i];
    }
    if(problem&&footerAvailable())updateFeedback(L"Shortcut in use. See Settings > Hotkeys.",orange,8000);
}
std::wstring keyLabel(Shortcut k){
    std::wstring label;
    if(k.mods&MOD_CONTROL)label+=L"Ctrl + ";
    if(k.mods&MOD_ALT)label+=L"Alt + ";
    if(k.mods&MOD_SHIFT)label+=L"Shift + ";
    if(k.key>=VK_F1)label+=L"F"+std::to_wstring(k.key-VK_F1+1);
    else label+=wchar_t(k.key);
    return label;
}
void acknowledge(const std::wstring& text,int mask,bool background,bool success=true){
    if(footerAvailable())updateFeedback(text,success?mint:orange,3200);
    // Acknowledgements must never obscure a different reminder still on screen.
    if(IsWindowVisible(toast)&&toastFeedback.empty()){
        if(!mask||(toastMask&~mask))return;
        hideToast();
    }
    if(popupOn&&background)showToast(mask,text);
}
void snooze(int mask,int mins,bool background){
    tick();
    if(!mask)mask=session.snoozeTarget(now());
    int applied=session.snooze(mask,mins,now());
    if(!applied){
        acknowledge(session.active()?L"Snooze limit reached":L"Start a session first",0,background,false);
        return;
    }
    for(int i=0;i<2;i++)if(applied&(1<<i))fillFrom(i,sceneLevel[i]);
    std::wstring label=applied==1?L"Hunger":applied==2?L"Thirst":L"Both";
    acknowledge(label+L" snoozed "+std::to_wstring(mins)+L" min",applied,background);
    updateView();
}
void executeAction(int action,bool background){
    if(action<0||action>=hotkeyCount)return;
    if(action==5||action==6){
        command(action==5?Start:HudSwitch);
        auto state=session.running()?L"Session started":session.active()?L"Session paused":L"Enable a reminder first";
        if(background)acknowledge(action==5?state:prefs.hud?L"Mini HUD on":L"Mini HUD off",0,true);
        return;
    }
    if(action==3||action==4){snooze(0,action==3?5:10,background);return;}
    int mask=action+1;
    for(int i=0;i<2;i++)if(mask&(1<<i))fillFrom(i,displayLevel(i,now()));
    mask=session.log(mask,now());
    if(!mask){
        acknowledge(session.active()?L"Reminder is off":L"Start a session first",0,background,false);
        return;
    }
    acknowledge(mask==1?L"Meal logged":mask==2?L"Drink logged":L"Meal and drink logged",mask,background);
    updateView();
}
// Keep the system menu's keyboard navigation and MSAA names while drawing the
// same colors and type used for the controls. Respect Windows high contrast.
struct MenuRow {
    MSAAMENUINFO accessible{};
    wchar_t text[100]{};
    int width=0;
    bool divider=false;
};
bool measureMenu(MEASUREITEMSTRUCT& item){
    if(item.CtlType!=ODT_MENU||!item.itemData)return false;
    auto& row=*reinterpret_cast<const MenuRow*>(item.itemData);
    item.itemWidth=px(row.width);
    item.itemHeight=px(row.divider?41:34);
    return true;
}
bool paintMenu(const DRAWITEMSTRUCT& item){
    if(item.CtlType!=ODT_MENU||!item.itemData)return false;
    auto& row=*reinterpret_cast<const MenuRow*>(item.itemData);
    const bool selected=item.itemState&ODS_SELECTED,checked=item.itemState&ODS_CHECKED;
    const bool disabled=item.itemState&(ODS_DISABLED|ODS_GRAYED);
    int saved=SaveDC(item.hDC);
    const auto r=item.rcItem;
    SetViewportOrgEx(item.hDC,r.left,r.top,nullptr);
    {
        Surface s(item.hDC,r.right-r.left,r.bottom-r.top);
        int y=row.divider?7:0;
        s.fill(card);
        if(y)s.box(10,3,s.w/zoom-20,1,0,edge);
        if(selected&&!disabled)s.box(2,y+1,s.w/zoom-4,32,5,0x244841);
        if(checked)s.box(10,y+14,7,7,3.5,mint);
        s.text(row.text,{25,y,int(s.w/zoom)-33,34},16,disabled?0x738198:selected||checked?mint:ink,
               Strong,DT_LEFT|DT_END_ELLIPSIS);
    }
    RestoreDC(item.hDC,saved);
    return true;
}
void styleMenu(HMENU menu,HWND anchor,std::vector<MenuRow>& rows,HBRUSH brush){
    HIGHCONTRASTW contrast{};contrast.cbSize=sizeof(contrast);
    if(SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(contrast),&contrast,0)&&
       (contrast.dwFlags&HCF_HIGHCONTRASTON))return;
    MENUINFO info{};info.cbSize=sizeof(info);info.fMask=MIM_BACKGROUND|MIM_STYLE;
    info.hbrBack=brush;info.dwStyle=MNS_NOCHECK;
    SetMenuInfo(menu,&info);
    int width=188;
    if(anchor){
        RECT r;GetWindowRect(anchor,&r);
        width=std::clamp(int((r.right-r.left)/zoom),188,316);
    }
    int n=GetMenuItemCount(menu);
    rows.resize(std::max(0,n));
    bool divider=false;
    for(int i=0;i<n;i++){
        if((GetMenuState(menu,i,MF_BYPOSITION)&MF_SEPARATOR)&&RemoveMenu(menu,i,MF_BYPOSITION)){
            --n;--i;divider=true;continue;
        }
        auto& row=rows[i];
        row.divider=divider;divider=false;
        int len=GetMenuStringW(menu,i,row.text,100,MF_BYPOSITION);
        if(!len)continue;
        for(int j=1;j<len;j++)if(row.text[j-1]==L'&'&&row.text[j]==L'&'){
            std::wmemmove(row.text+j,row.text+j+1,len-j);--len;
        }
        row.width=std::max(width,len*9+46);
        row.accessible={DWORD(MSAA_MENU_SIG),DWORD(len),row.text};
        MENUITEMINFOW mi{};mi.cbSize=sizeof(mi);mi.fMask=MIIM_FTYPE|MIIM_DATA;
        mi.fType=MFT_OWNERDRAW;mi.dwItemData=reinterpret_cast<ULONG_PTR>(&row);
        SetMenuItemInfoW(menu,i,TRUE,&mi);
    }
}
UINT menuAt(HMENU menu,HWND anchor=nullptr){
    if(!menu)return 0;
    std::vector<MenuRow> rows;
    HBRUSH menuBrush=CreateSolidBrush(rgb(card));
    styleMenu(menu,anchor,rows,menuBrush);
    POINT p;
    if(anchor){
        RECT r;GetWindowRect(anchor,&r);p={r.left,r.bottom};
    }else GetCursorPos(&p);
    SetForegroundWindow(mainWin);
    UINT choice=TrackPopupMenu(menu,TPM_LEFTALIGN|TPM_RIGHTBUTTON|TPM_RETURNCMD|TPM_NONOTIFY,
                                p.x,p.y,0,mainWin,nullptr);
    PostMessageW(mainWin,WM_NULL,0,0);
    DestroyMenu(menu);DeleteObject(menuBrush);
    return choice;
}
void showSnooze(int i){
    HMENU menu=CreatePopupMenu();
    AppendMenuW(menu,MF_STRING,5,L"Snooze 5 min");
    AppendMenuW(menu,MF_STRING,10,L"Snooze 10 min");
    auto delay=menuAt(menu,controls[i?SnoozeDrink:SnoozeFood]);
    if(delay)snooze(1<<i,int(delay),false);
}
bool allowProfileChange(int next){
    return next==prefs.current||!session.active()||MessageBoxW(mainWin,
        L"Switching servers ends your current session and resets its statistics. Switch now?",
        L"Change server profile",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES;
}
bool applyProfile(int next){
    const bool restart=next!=prefs.current||!session.active();
    prefs.current=next;
    prefs.apply(session,restart);
    if(restart){
        hideToast();stopSound();
        for(int i=0;i<2;i++){setEdit(i);fillFrom(i,0);}
    }
    bool saved=saveAll();
    if(saved&&footerAvailable())updateFeedback(L"Using "+prefs.active().name+L".",mint,3500);
    updateView();return saved;
}
void showProfiles(){
    HMENU menu=CreatePopupMenu();
    for(size_t i=0;i<prefs.profiles.size();i++){
        auto name=prefs.profiles[i].name;
        for(size_t p=0;(p=name.find(L'&',p))!=std::wstring::npos;p+=2)name.insert(p,1,L'&');
        AppendMenuW(menu,int(i)==prefs.current?MF_CHECKED:0,1+i,name.c_str());
    }
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    AppendMenuW(menu,MF_STRING,90,L"Manage profiles...");
    int id=int(menuAt(menu,controls[ProfileList]));
    if(id==90)showPage(1);
    else if(id>0&&id-1!=prefs.current&&allowProfileChange(id-1))applyProfile(id-1);
}
NOTIFYICONDATAW trayData(){
    NOTIFYICONDATAW data{};
    data.cbSize=sizeof(data);
    data.hWnd=mainWin;data.uID=1;
    return data;
}
void refreshTray(){
    if(!mainWin)return;
    auto data=trayData();
    data.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;
    data.uCallbackMessage=trayMessage;
    data.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));
    auto minutes=[](const Timer& t){
        return t.enabled?std::to_wstring((t.seconds()+59)/60)+L" min":std::wstring(L"off");
    };
    auto status=session.running()?L"In session":session.active()?L"Paused":L"Standby";
    swprintf(data.szTip,128,L"Santos Vitals  /  %ls\n%ls  |  Hunger %ls  |  Thirst %ls",
        prefs.active().name.c_str(),status,minutes(session.timers[0]).c_str(),minutes(session.timers[1]).c_str());
    if(trayAdded&&Shell_NotifyIconW(NIM_MODIFY,&data))return;
    trayAdded=Shell_NotifyIconW(NIM_ADD,&data)!=FALSE;
    // If Explorer is unavailable, keep a way to restore the app.
    if(!trayAdded&&shownOnce&&!IsWindowVisible(mainWin))
        ShowWindow(mainWin,SW_SHOWMINNOACTIVE);
}
void closeDesktop(){
    unregisterShortcuts();
    if(trayAdded){
        auto data=trayData();
        Shell_NotifyIconW(NIM_DELETE,&data);trayAdded=false;
    }
}
void showDashboard(){
    if(IsIconic(mainWin)||!IsWindowVisible(mainWin))ShowWindow(mainWin,SW_RESTORE);
    SetForegroundWindow(mainWin);configureMotion();tick();updateView();
}
void showTrayMenu(){
    HMENU menu=CreatePopupMenu();
    AppendMenuW(menu,MF_STRING,1,L"Open Santos Vitals");
    SetMenuDefaultItem(menu,1,FALSE);
    AppendMenuW(menu,session.any()?0:MF_GRAYED,2,
        session.running()?L"Pause session":session.active()?L"Resume session":L"Start session");
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    for(int i=0;i<5;i++){
        bool enabled=session.active()&&(i>1||session.timers[i].enabled);
        AppendMenuW(menu,enabled?0:MF_GRAYED,10+i,actions[i]);
    }
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    AppendMenuW(menu,prefs.hud?MF_CHECKED:0,3,L"Mini HUD");
    AppendMenuW(menu,MF_STRING,4,L"Settings...");
    AppendMenuW(menu,MF_STRING,5,L"Exit Santos Vitals");
    int choice=menuAt(menu);
    switch(choice){
    case 1:showDashboard();break;
    case 2:command(Start);break;
    case 3:command(HudSwitch);break;
    case 4:showDashboard();showPage(2);break;
    case 5:DestroyWindow(mainWin);break;
    default:if(choice>=10&&choice<15)executeAction(choice-10);
    }
}
