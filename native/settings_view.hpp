#pragma once
// Settings stay in the dashboard window, so changing a chime never stops a session.
enum SettingId {
    SBack=firstSetting,SProfiles,SAlerts,SHud,SKeys,SDone,
    SServer=110,SNew=118,SName,SFood,SDrink,SEatOn,SDrinkOn,SSave,SDelete,
    SSounds=130,SFoodTone,SDrinkTone,SFoodTest,SDrinkTest,SVolume,SPopups,SShowTest,
    SAlertCorner,SAlertSize,SAlertDuration,SAlertOpacity,SHudOn=145,SHudLayout,SHudCorner,
    SHudSize,SHudOpacity,SMinTray,SCloseTray,SMotion,SLaunchUpdates,SKeyToggle=155,SResetKeys,SBind=160,SEnd=SBind+hotkeyCount
};
enum class Kind { Plain,Primary,Picker,On,Off,Tab,Selected,Remove,Edit };
struct Setting {
    HWND child=nullptr;
    Box b{};
    std::wstring caption;
    Kind kind=Kind::Plain;
    bool visible=false;
    int icon=-1;
};
Setting fields[SEnd]{};
int settingsHover=0,capture=-1,selected=0;
Profile draft;
std::wstring panelMessage;
int panelTint=mint;
void notice(std::wstring text,int color=mint){
    panelMessage=std::move(text);panelTint=color;
    RECT r=rect({24,711,548,46});InvalidateRect(mainWin,&r,FALSE);
}
void cancelCapture(){
    if(capture>=0){capture=-1;registerShortcuts();}
}
void layoutSettings(){
    for(auto& f:fields)if(f.child&&f.visible){
        if(f.kind==Kind::Edit)SendMessageW(f.child,WM_SETFONT,(WPARAM)editFont,FALSE);
        RECT r=rect(f.b);
        MoveWindow(f.child,r.left,r.top,r.right-r.left,r.bottom-r.top,FALSE);
        if(!IsWindowVisible(f.child))ShowWindow(f.child,SW_SHOWNA);
    }
}
std::wstring percent(int n){return std::to_wstring(n)+L"%";}
void field(int id,Box b,std::wstring label,Kind type=Kind::Plain,int icon=-1,bool enabled=true){
    auto& f=fields[id];
    bool input=type==Kind::Edit;
    if(!f.child){
        DWORD style=WS_TABSTOP|WS_CHILD|BS_OWNERDRAW;
        if(input)style=WS_TABSTOP|WS_CHILD|ES_AUTOHSCROLL|(id==SName?0:ES_NUMBER);
        f.child=CreateWindowExW(0,input?L"EDIT":L"BUTTON",L"",style,0,0,0,0,
            mainWin,(HMENU)(INT_PTR)id,instance,nullptr);
        if(input)SendMessageW(f.child,EM_SETLIMITTEXT,id==SName?24:3,0);
    }
    f.b=b;f.kind=type;f.icon=icon;f.visible=true;
    f.caption=label;
    // The drawn text can be short. Expose the complete control name to Windows.
    const wchar_t* context=nullptr;
    switch(id){
    case SSounds:context=L"Chimes";break;
    case SVolume:context=L"Volume";break;
    case SFoodTone:context=L"Hunger chime";break;
    case SDrinkTone:context=L"Thirst chime";break;
    case SFoodTest:context=L"Hunger";break;
    case SDrinkTest:context=L"Thirst";break;
    case SPopups:context=L"Pop-up alerts";break;
    case SHudOn:context=L"Mini HUD";break;
    case SHudLayout:context=L"Layout";break;
    case SHudSize:case SAlertSize:context=L"Size";break;
    case SHudOpacity:case SAlertOpacity:context=L"Opacity";break;
    case SHudCorner:context=L"HUD position";break;
    case SAlertCorner:context=L"Corner";break;
    case SAlertDuration:context=L"Show for";break;
    case SMinTray:context=L"Minimize to tray";break;
    case SCloseTray:context=L"Close to tray";break;
    case SMotion:context=L"Motion";break;
    case SLaunchUpdates:context=L"Check for updates on launch";break;
    case SKeyToggle:context=L"Global hotkeys";break;
    }
    if(id>=SBind&&id<SEnd)context=actions[id-SBind];
    if(context)label=std::wstring(context)+L" "+label;
    SetWindowTextW(f.child,label.c_str());
    EnableWindow(f.child,enabled);
}
void toggleField(int id,int y,bool on,bool enabled=true){
    field(id,{586,y,110,36},on?L"On":L"Off",on?Kind::On:Kind::Off,-1,enabled);
}
void fillSettings(){
    if(!page)return;
    for(auto& f:fields)f.visible=false;
    field(SBack,{24,18,138,37},L"Dashboard",Kind::Plain,Back);
    const wchar_t* tabs[]={L"Profiles",L"Sound & alerts",L"HUD & tray",L"Hotkeys"};
    int icons[]={Server,Speaker,Screen,Keys};
    for(int i=0;i<4;i++)
        field(SProfiles+i,{24+176*i,134,168,46},tabs[i],page==i+1?Kind::Selected:Kind::Tab,icons[i]);
    if(page==1){
        draft=selected<0?Profile{}:prefs.profiles[selected];
        for(int i=0;i<int(prefs.profiles.size());i++){
            field(SServer+i,{42,254+45*i,241,39},prefs.profiles[i].name,
                  i==selected?Kind::Selected:Kind::Plain,i==prefs.current?Pulse:-1);
        }
        field(SNew,{42,635,241,41},L"+   New profile",Kind::Plain,-1,prefs.profiles.size()<profileLimit);
        field(SName,{352,311,326,26},draft.name,Kind::Edit);
        field(SFood,{352,406,140,26},std::to_wstring(draft.minutes[0]),Kind::Edit);
        field(SDrink,{536,406,140,26},std::to_wstring(draft.minutes[1]),Kind::Edit);
        field(SEatOn,{339,453,164,36},draft.enabled[0]?L"Hunger on":L"Hunger off",draft.enabled[0]?Kind::On:Kind::Off);
        field(SDrinkOn,{523,453,164,36},draft.enabled[1]?L"Thirst on":L"Thirst off",draft.enabled[1]?Kind::On:Kind::Off);
        field(SSave,{339,616,222,48},L"Save & use",Kind::Primary);
        field(SDelete,{573,616,114,48},L"Delete",Kind::Remove,-1,selected>=0&&selected!=prefs.current);
    }else if(page==2){
        toggleField(SSounds,216,soundOn);
        for(int i=0;i<2;i++){
            auto tone=prefs.tone[i];
            auto name=tone==toneCount?PathFindFileNameW(prefs.wav[i].c_str()):toneNames[tone];
            field(SFoodTone+i,{230,277+i*50,316,38},name,Kind::Picker);
            field(SFoodTest+i,{558,277+i*50,138,38},L"Preview",Kind::Plain,Wave);
        }
        field(SVolume,{230,377,466,38},percent(prefs.volume),Kind::Picker);
        toggleField(SPopups,479,popupOn);
        field(SShowTest,{403,479,170,36},L"Test reminder",Kind::Plain,Wave);
        field(SAlertCorner,{48,554,314,38},corners[prefs.alertCorner],Kind::Picker);
        field(SAlertSize,{382,554,314,38},percent(prefs.alertSize),Kind::Picker);
        field(SAlertDuration,{48,634,314,38},std::to_wstring(prefs.alertDuration)+L" seconds",Kind::Picker);
        field(SAlertOpacity,{382,634,314,38},percent(prefs.alertOpacity),Kind::Picker);
    }else if(page==3){
        toggleField(SHudOn,216,prefs.hud);
        field(SHudLayout,{48,304,314,38},prefs.hudStyle?L"Rings":L"Bars",Kind::Picker);
        field(SHudCorner,{382,304,314,38},prefs.hudPosition.custom()?L"Custom":corners[prefs.hudCorner],Kind::Picker);
        field(SHudSize,{48,384,314,38},percent(prefs.hudSize),Kind::Picker);
        field(SHudOpacity,{382,384,314,38},percent(prefs.hudOpacity),Kind::Picker);
        toggleField(SMinTray,507,prefs.minTray);
        toggleField(SCloseTray,553,prefs.closeTray);
        toggleField(SMotion,599,motionOn&&systemMotion,systemMotion);
        toggleField(SLaunchUpdates,645,prefs.checkOnLaunch);
    }else{
        toggleField(SKeyToggle,216,prefs.hotkeys);
        for(int i=0;i<hotkeyCount;i++)
            field(SBind+i,{402,298+47*i,294,38},capture==i?L"Press a shortcut...":keyLabel(prefs.keys[i]),
                  capture==i?Kind::Selected:Kind::Plain);
        field(SResetKeys,{470,638,226,38},L"Restore shortcuts",Kind::Plain,Rewind);
    }
    field(SDone,{582,714,138,38},L"Done",Kind::Primary);
    for(auto& f:fields)if(f.child&&!f.visible)ShowWindow(f.child,SW_HIDE);
    layoutSettings();
    RedrawWindow(mainWin,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
}
void showPage(int next){
    SetFocus(mainWin);cancelCapture();
    hoverId=settingsHover=0;
    if(!page&&next)for(int id=1;id<Count;id++)ShowWindow(controls[id],SW_HIDE);
    page=next;configureMotion();
    if(page){
        panelMessage.clear();selected=prefs.current;
        fillSettings();
    }else{
        for(auto& f:fields)if(f.child){f.visible=false;ShowWindow(f.child,SW_HIDE);}
        for(int id=1;id<Count;id++)ShowWindow(controls[id],SW_SHOWNA);
        updateView();
    }
}
void settingsButton(const DRAWITEMSTRUCT& item){
    int id=int(item.CtlID);
    if(id<firstSetting||id>=SEnd)return;
    auto& f=fields[id];
    auto [x,y,w,h]=f.b;
    bool disabled=item.itemState&ODS_DISABLED;
    int offset=(item.itemState&ODS_SELECTED)?1:0;
    bool active=f.kind==Kind::Selected,on=f.kind==Kind::On,chip=on||f.kind==Kind::Off;
    bool pick=f.kind==Kind::Picker,server=id>=SServer&&id<SNew;
    bool primary=f.kind==Kind::Primary,hot=!disabled&&settingsHover==id;
    Surface s(item.hDC,item.rcItem.right,item.rcItem.bottom);
    s.fill(id==SDone?bg:card);
    if(id==SBack||f.kind==Kind::Tab||(id>=SProfiles&&id<=SKeys))s.art(City,-x,-y-39,W,219);
    int back=primary?mint:active||on?0x173d39:pick?well:f.kind==Kind::Tab?0x141a27:0x222b3a;
    int line=primary||active?mint:on?0x347e70:hot?0x73839b:edge;
    int fg=primary?0x0d2825:active||on?mint:f.kind==Kind::Remove?red:ink;
    if(disabled){back=0x191e29;line=edge;fg=0x748099;}
    s.box(1,1+offset,w-2,h-2-offset,9,hot?brighten(back):back,line);
    int inset=f.icon>=0?26:0;
    if(f.icon>=0){
        int ix=server?3:id==SShowTest?13:id==SResetKeys?31:id==SAlerts?13:17;
        int size=server?32:20;
        s.art(f.icon,ix,(h-size)/2+offset,size,size);
    }
    if(chip){
        s.box(13,(h-16)/2+offset,30,16,8,on?mint:0x60697e);
        s.box(on?29:15,(h-12)/2+offset,12,12,6,on?0x102625:ink);
        inset=37;
    }
    if(pick)s.art(Down,w-32,(h-19)/2+offset,19,19);
    bool left=server||pick;
    s.text(f.caption.c_str(),{inset+(left?14:0),offset,w-inset-(pick?48:server?29:0),h},
           primary?18:16,fg,Strong,(left?DT_LEFT:DT_CENTER)|DT_END_ELLIPSIS);
    if((item.itemState&ODS_FOCUS)&&!(item.itemState&ODS_NOFOCUSRECT)){
        RECT r{3,3,s.w-3,s.h-3};DrawFocusRect(s.dc,&r);
    }
}
void paintSettings(Surface& s){
    s.fill(bg);
    s.art(City,0,-39,W,219);
    s.text(L"SETTINGS",{27,57,310,66},50,ink,Display,DT_LEFT);
    auto label=[&](int x,int y,const wchar_t* text,int width=310,int color=muted){
        s.text(text,{x,y,width,25},16,color,Strong,DT_LEFT|DT_END_ELLIPSIS);
    };
    auto heading=[&](int x,int y,const wchar_t* text,int width=335){
        s.text(text,{x,y,width,36},24,ink,Display,DT_LEFT);
    };
    auto help=[&](int x,int y,const wchar_t* text,int width=520){
        s.text(text,{x,y,width,23},15,muted,Text,DT_LEFT|DT_END_ELLIPSIS);
    };
    auto panel=[&](int y,int height){s.box(24,y,696,height,15,card,edge);};
    const wchar_t* foot=L"Changes are saved automatically.";
    if(page==1){
        s.box(24,198,278,500,15,card,edge);
        s.box(316,198,404,500,15,card,edge);
        heading(44,210,L"SERVER PROFILES",200);
        auto count=std::to_wstring(prefs.profiles.size())+L" / "+std::to_wstring(profileLimit);
        s.text(count.c_str(),{225,214,56,29},17,mint,Clock,DT_RIGHT);
        heading(339,216,selected<0?L"NEW PROFILE":L"EDIT PROFILE");
        label(339,268,L"Server name");
        label(339,365,L"Hunger  /  min",160,orange);label(523,365,L"Thirst  /  min",160,blue);
        for(int id:{SName,SFood,SDrink}){
            auto b=fields[id].b;
            s.box(b.x-13,b.y-9,b.w+26,44,9,well,GetFocus()==fields[id].child?mint:edge);
        }
        help(339,511,L"Choose 1 to 999 minutes for each reminder.",360);
        help(339,537,L"New defaults take effect on reset or relaunch.",362);
        help(339,563,L"Switching servers resets your session stats.",362);
        foot=L"Save & use applies this profile. Done discards unsaved edits.";
    }else if(page==2){
        panel(198,246);panel(461,237);
        heading(48,210,L"CHIMES");
        help(48,244,L"Choose a built-in sound or a short local WAV file.");
        s.art(Burger,46,280,35,33);s.art(Soda,46,330,35,33);
        label(91,283,L"Hunger",116,orange);label(91,333,L"Thirst",116,blue);
        label(48,383,L"Volume",170);
        heading(48,476,L"POP-UP ALERTS");
        label(48,525,L"Screen corner");label(382,525,L"Size");
        label(48,605,L"Show for");label(382,605,L"Opacity");
        foot=L"At least one alert stays on. Previews play at the chosen volume.";
    }else if(page==3){
        panel(198,250);panel(465,233);
        heading(48,210,L"MINI HUD");
        help(48,244,L"Drag while Santos Vitals is active. Clicks pass through in game.",640);
        label(48,274,L"Layout");label(382,274,L"Position");
        label(48,354,L"Size");label(382,354,L"Opacity");
        heading(48,470,L"DESKTOP");
        label(48,503,L"Minimize to tray",420,ink);
        help(48,523,L"Hide the taskbar button while reminders keep running.");
        label(48,549,L"Close to tray",420,ink);
        help(48,569,L"Keep running after closing. Right-click the tray icon to exit.");
        label(48,595,L"Motion",420,ink);
        help(48,615,systemMotion?L"Animate gauges, city lights, low warnings and alerts.":L"Windows has turned off animations.");
        label(48,641,L"Check for updates on launch",490,ink);
        help(48,661,L"Verify and install new stable releases from GitHub automatically.");
        if(!trayAdded)foot=L"Tray unavailable. Minimize keeps the taskbar button and Close exits.";
    }else{
        panel(198,500);
        heading(48,210,L"GLOBAL HOTKEYS");
        help(48,244,L"Click a shortcut, then press Ctrl or Alt plus a letter, number or F1–F11.");
        for(int i=0;i<hotkeyCount;i++){
            int y=298+47*i;
            label(48,y+6,actions[i],252,i==0?orange:i==1?blue:ink);
            if(capture<0&&prefs.hotkeys&&!registered[i])label(304,y+6,L"Unavailable",98,red);
        }
        help(48,643,L"Snooze targets a recent alert or the next timer.",407);
        foot=capture>=0?L"Press Esc to cancel. You may also hold Shift.":L"Hotkeys also work when Santos Vitals is in the tray.";
    }
    s.text(panelMessage.empty()?foot:panelMessage.c_str(),{25,710,546,46},15,
           panelMessage.empty()?muted:panelTint,Text,DT_LEFT|DT_END_ELLIPSIS);
}
std::wstring fieldText(int id){
    wchar_t text[80]{};
    GetWindowTextW(fields[id].child,text,80);
    return text;
}
void saveProfile(){
    auto name=fieldText(SName);
    auto begin=name.find_first_not_of(L" \r\n\t");
    if(begin==std::wstring::npos){notice(L"Enter a server name.",orange);return;}
    name=name.substr(begin,name.find_last_not_of(L" \r\n\t")-begin+1);
    for(size_t i=0;i<prefs.profiles.size();i++)if(int(i)!=selected&&
         CompareStringOrdinal(name.c_str(),-1,prefs.profiles[i].name.c_str(),-1,TRUE)==CSTR_EQUAL){
        notice(L"That server name is already in use.",orange);return;
    }
    for(int i=0;i<2;++i){
        auto raw=fieldText(SFood+i);
        if(raw.empty()||raw.find_first_not_of(L"0123456789")!=std::wstring::npos||_wtoi(raw.c_str())<1){
            notice(L"Enter a time from 1 to 999 minutes.",orange);return;
        }
        draft.minutes[i]=_wtoi(raw.c_str());
    }
    if(!allowProfileChange(selected))return;
    draft.name=name;
    if(selected<0){
        if(prefs.profiles.size()>=profileLimit)return;
        selected=int(prefs.profiles.size());prefs.profiles.push_back(draft);
    }else prefs.profiles[selected]=draft;
    if(selected==prefs.current&&session.active()){
        // Enable new reminders first so swapping the enabled timer does not end a session.
        for(bool enable:{true,false})for(int i=0;i<2;i++)
            if(draft.enabled[i]==enable&&session.timers[i].enabled!=enable)session.toggle(i,now());
    }
    if(!applyProfile(selected)){notice(updateMessage,orange);fillSettings();return;}
    showPage(0);
}
void deleteProfile(){
    if(selected<0||selected==prefs.current)return;
    if(MessageBoxW(mainWin,L"Delete this server profile and its defaults?",L"Delete profile",
        MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return;
    prefs.profiles.erase(prefs.profiles.begin()+selected);
    if(prefs.current>selected)--prefs.current;
    selected=prefs.current;
    if(saveAll())notice(L"Profile deleted.");else notice(updateMessage,orange);
    fillSettings();
}
int choose(int id,const std::vector<std::wstring>& values,int current){
    HMENU menu=CreatePopupMenu();
    for(int k=0;k<int(values.size());k++)AppendMenuW(menu,k==current?MF_CHECKED:0,k+1,values[k].c_str());
    return int(menuAt(menu,fields[id].child))-1;
}
bool selectNumber(int id,int& setting,const std::vector<int>& values,const wchar_t* unit=L"%"){
    int current=-1;
    std::vector<std::wstring> labels;
    for(auto n:values){
        if(n==setting)current=int(labels.size());
        labels.push_back(std::to_wstring(n)+unit);
    }
    int chosen=choose(id,labels,current);
    if(chosen<0)return false;
    setting=values[chosen];return true;
}
bool selectTone(int i){
    int choice=choose(SFoodTone+i,{toneNames[0],toneNames[1],toneNames[2],toneNames[3],L"Choose WAV file..."},prefs.tone[i]);
    if(choice<0)return false;
    if(choice==toneCount){
        OPENFILENAMEW dialog{};
        wchar_t path[MAX_PATH]{};
        dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=mainWin;
        dialog.lpstrFile=path;dialog.nMaxFile=MAX_PATH;
        dialog.lpstrFilter=L"WAV files (*.wav)\0*.wav\0\0";
        dialog.lpstrTitle=L"Choose a local chime  /  16-bit PCM, up to 5 seconds";
        dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_EXPLORER;
        if(!GetOpenFileNameW(&dialog))return false;
        auto data=customSound(path);
        if(data.empty()){notice(L"Use a local 16-bit PCM WAV up to 5 seconds and 1 MB.",orange);return false;}
        samples[i]=std::move(data);prefs.wav[i]=path;
    }else{
        prefs.wav[i].clear();samples[i]=builtin(choice);
    }
    prefs.tone[i]=choice;
    playAlert(1<<i);
    return true;
}
void settingsCommand(int id){
    if(id<firstSetting||id>=SEnd||!fields[id].visible||!IsWindowEnabled(fields[id].child))return;
    notice(L"");
    bool wasCapture=capture>=0;
    if(id==SBack||id==SDone){showPage(0);return;}
    if(id>=SProfiles&&id<=SKeys){showPage(id-SProfiles+1);return;}
    if(id>=SServer&&id<=SNew){
        selected=id==SNew?-1:id-SServer;
        fillSettings();
        if(id==SNew){
            auto name=fields[SName].child;
            SetWindowTextW(name,L"");SetFocus(name);
        }
        return;
    }
    if(id>=SBind&&id<SEnd){
        capture=id-SBind;unregisterShortcuts();
        fillSettings();SetFocus(fields[id].child);return;
    }
    if(wasCapture)cancelCapture();
    const std::vector<int> sizes={75,90,100,110,125,150};
    const std::vector<int> opacity={40,55,70,85,95,100};
    switch(id){
    case SSave:saveProfile();return;
    case SDelete:deleteProfile();return;
    case SEatOn:case SDrinkOn:{
        int i=id-SEatOn;
        bool enabled=draft.enabled[i]=!draft.enabled[i];
        field(id,fields[id].b,(i?L"Thirst ":L"Hunger ")+std::wstring(enabled?L"on":L"off"),
              enabled?Kind::On:Kind::Off);
        InvalidateRect(fields[id].child,nullptr,FALSE);return;
    }
    case SSounds:
        soundOn=!soundOn;
        if(!soundOn){stopSound();popupOn=true;}
        break;
    case SFoodTone:case SDrinkTone:if(!selectTone(id-SFoodTone))return;break;
    case SFoodTest:case SDrinkTest:
        if(!playAlert(1<<(id-SFoodTest)))notice(L"Check your audio device.",orange);
        return;
    case SVolume:
        if(!selectNumber(id,prefs.volume,{5,10,15,20,25,30,40,50,60,70,75,80,90,100}))return;
        if(soundOn)playAlert(1);
        break;
    case SPopups:popupOn=!popupOn;if(!popupOn){soundOn=true;hideToast();}break;
    case SShowTest:command(Test);return;
    case SAlertCorner:case SHudCorner:{
        auto& corner=id==SAlertCorner?prefs.alertCorner:prefs.hudCorner;
        bool custom=id==SHudCorner&&prefs.hudPosition.custom();
        int i=choose(id,{corners[0],corners[1],corners[2],corners[3]},custom?-1:corner);
        if(i<0)return;
        if(id==SHudCorner)prefs.hudPosition={};
        corner=i;break;
    }
    case SAlertDuration:if(!selectNumber(id,prefs.alertDuration,{3,5,8,10,12,15,20,30},L" seconds"))return;break;
    case SAlertSize:if(!selectNumber(id,prefs.alertSize,sizes))return;break;
    case SAlertOpacity:if(!selectNumber(id,prefs.alertOpacity,opacity))return;break;
    case SHudOn:prefs.hud=!prefs.hud;break;
    case SHudLayout:{
        int i=choose(id,{L"Bars",L"Rings"},prefs.hudStyle);
        if(i<0)return;
        prefs.hudStyle=i;break;
    }
    case SHudSize:if(!selectNumber(id,prefs.hudSize,sizes))return;break;
    case SHudOpacity:if(!selectNumber(id,prefs.hudOpacity,opacity))return;break;
    case SMinTray:prefs.minTray=!prefs.minTray;break;
    case SCloseTray:prefs.closeTray=!prefs.closeTray;break;
    case SMotion:if(systemMotion)motionOn=!motionOn;configureMotion();break;
    case SLaunchUpdates:
        prefs.checkOnLaunch=!prefs.checkOnLaunch;
        if(!prefs.checkOnLaunch&&checking&&checking->automatic){
            bool clearProgress=!footerAvailable();
            checking.reset();
            if(clearProgress)updateFeedback(L"");else syncCheckButton();
        }
        break;
    case SKeyToggle:prefs.hotkeys=!prefs.hotkeys;registerShortcuts();break;
    case SResetKeys:prefs.keys=defaultKeysRP;registerShortcuts();break;
    default:return;
    }
    if(!saveAll())notice(updateMessage,orange);
    updateView();fillSettings();
}
bool captureKey(MSG& m){
    if(m.wParam==VK_ESCAPE){
        cancelCapture();notice(L"");fillSettings();return true;
    }
    if(m.wParam==VK_SHIFT||m.wParam==VK_CONTROL||m.wParam==VK_MENU||(m.lParam&(1<<30)))return true;
    unsigned mods=(GetKeyState(VK_CONTROL)<0?MOD_CONTROL:0)|(GetKeyState(VK_MENU)<0?MOD_ALT:0)|
        (GetKeyState(VK_SHIFT)<0?MOD_SHIFT:0);
    Shortcut next{mods,unsigned(m.wParam)};
    if(!supportedKey(next)){
        notice(L"Use Ctrl or Alt with a letter, number or F1–F11. Esc cancels.",orange);
        return true;
    }
    for(int i=0;i<hotkeyCount;i++)if(i!=capture&&prefs.keys[i]==next){
        notice(L"That shortcut already belongs to another action.",orange);return true;
    }
    auto i=capture;
    prefs.keys[i]=next;
    cancelCapture();
    if(!saveAll())notice(updateMessage,orange);
    else if(prefs.hotkeys&&!registered[i])notice(L"Windows could not register that shortcut. Choose another.",orange);
    else notice(L"Shortcut saved.");
    fillSettings();
    return true;
}
bool handleSettingsInput(MSG& m){
    int target=GetDlgCtrlID(m.hwnd);
    if(target<firstSetting||target>=SEnd||fields[target].kind==Kind::Edit)target=0;
    if(m.message==WM_MOUSEMOVE||m.message==WM_MOUSELEAVE){
        if(m.message==WM_MOUSELEAVE)target=0;
        if(settingsHover!=target){
            if(settingsHover)InvalidateRect(fields[settingsHover].child,nullptr,FALSE);
            settingsHover=target;
            if(target){
                TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,m.hwnd,0};
                TrackMouseEvent(&track);InvalidateRect(m.hwnd,nullptr,FALSE);
            }
        }
        if(target&&IsWindowEnabled(m.hwnd))SetCursor(LoadCursorW(nullptr,IDC_HAND));
    }
    if(m.message==WM_LBUTTONDOWN){
        SendMessageW(mainWin,WM_CHANGEUISTATE,MAKEWPARAM(UIS_SET,UISF_HIDEFOCUS),0);
        if(capture>=0&&!target){cancelCapture();notice(L"");fillSettings();}
    }
    if(m.message!=WM_KEYDOWN&&m.message!=WM_SYSKEYDOWN)return false;
    if(m.message==WM_SYSKEYDOWN&&m.wParam==VK_F4)return false;
    if(capture>=0)return captureKey(m);
    if(m.message==WM_SYSKEYDOWN)return false;
    if(m.wParam==VK_ESCAPE){showPage(0);return true;}
    auto focus=GetFocus();
    int id=GetDlgCtrlID(focus);
    if(m.wParam==VK_TAB){
        HWND next=GetNextDlgTabItem(mainWin,focus==mainWin?nullptr:focus,GetKeyState(VK_SHIFT)<0);
        SendMessageW(mainWin,WM_CHANGEUISTATE,MAKEWPARAM(UIS_CLEAR,UISF_HIDEFOCUS),0);
        SetFocus(next);
        if(page==1)InvalidateRect(mainWin,nullptr,FALSE);
        return true;
    }
    if(id>=SName&&id<=SDrink&&m.wParam=='A'&&GetKeyState(VK_CONTROL)<0){
        SendMessageW(focus,EM_SETSEL,0,-1);return true;
    }
    if(m.wParam==VK_RETURN){
        if(!(m.lParam&(1<<30)))settingsCommand(id>=SName&&id<=SDrink?SSave:id);
        return true;
    }
    return false;
}
