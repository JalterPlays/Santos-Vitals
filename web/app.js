
'use strict';
const $=selector=>document.querySelector(selector);
const note=$('#note'),start=$('#start'),toast=$('#toast'),bell=$('#bell');
const load=(key,defaultValue)=>{
  try{return localStorage.getItem(key)??defaultValue}catch{return defaultValue}
};
const save=(key,value)=>{try{localStorage.setItem(key,value);return true}catch{return false}};
const images=['@png(burger)','@png(soda)'];
const reduced=matchMedia('(prefers-reduced-motion: reduce)');

let running=false,paused=false,desktop=false,hideTimer,started=0,elapsed=0,counts=[0,0];
const minute=60000,maxCycle=24*60*minute;
const valid=n=>Number.isInteger(n)&&n>=1&&n<=999;
const initialProfile=()=>({name:'Default',minutes:[120,120],enabled:[true,true]});
const legacy=initialProfile();
for(const [i,key] of ['Food','Drink'].entries()){
  const old=Number(load(key,0)),saved=Number(load(key+'DefaultMinutes',0));
  legacy.minutes[i]=valid(saved)?saved:valid(old)&&old!==(i?15:30)?old:120;
  legacy.enabled[i]=load(key+'Enabled','true')==='true';
}
const readObject=key=>{try{return JSON.parse(load(key,'null'))}catch{return null}};
const savedProfiles=readObject('servers');
const pair=(v,check)=>Array.isArray(v)&&v.length===2&&v.every(check);
const profiles=Array.isArray(savedProfiles)&&savedProfiles.length>0&&savedProfiles.length<=8&&
  savedProfiles.every(p=>p&&typeof p.name==='string'&&p.name.trim()&&p.name.length<=24&&
    pair(p.minutes,valid)&&pair(p.enabled,v=>typeof v==='boolean'))?savedProfiles:[legacy];
let current=Number(load('current',0));
if(!Number.isInteger(current)||current<0||current>=profiles.length)current=0;
const prefs={};
const toggles=['chime','popup','motion','hud','hotkeys'];
for(const key of toggles)prefs[key]=load(key,key==='hud'||key==='hotkeys'?'false':'true')==='true';
if(!prefs.chime&&!prefs.popup)prefs.popup=true;
const corners=['Top left','Top right','Bottom left','Bottom right'];
const sizes=[75,90,100,110,125,150],opacity=[40,55,70,85,95,100];
const options={alertCorner:[corners,3],alertSize:[sizes,100],alertDuration:[[3,5,8,10,12,15,20,30],8],
  alertOpacity:[opacity,100],hudCorner:[corners,1],hudStyle:[['Bars','Rings'],0],hudSize:[sizes,100],hudOpacity:[opacity,85]};
prefs.volume=Math.min(100,Math.max(1,Number(load('volume',75))||75));
const info=$('#info');
for(const [key,[values,def]] of Object.entries(options)){
  const setting=$('#'+key);
  values.forEach((v,i)=>{
    const index=typeof v==='string';
    setting.add(new Option(index?v:v+(key==='alertDuration'?' seconds':'%'),index?i:v));
  });
  setting.value=load(key,def);
  if(setting.selectedIndex<0)setting.value=def;
  prefs[key]=Number(setting.value);
  setting.onchange=()=>{
    if(key==='hudCorner'){
      hudPosition=null;
      store('hudPosition','null');
    }
    prefs[key]=Number(setting.value);
    store(key,prefs[key]);viewOverlays();
  };
}
function store(key,value){
  const ok=save(key,value);
  if(!ok)info.textContent=note.textContent='Allow browser storage or free some space to save your settings.';
  return ok;
}
function syncPreferences(){
  for(const key of toggles){
    const on=prefs[key]&&(key!=='motion'||!reduced.matches);
    $('#'+key).setAttribute('aria-checked',on);
  }
  $('#mini').setAttribute('aria-pressed',prefs.hud);
  $('#motion').disabled=reduced.matches;
  $('#motion').title=reduced.matches?'Animations are off in your system settings.':'Animate the dashboard and reminders';
  document.body.classList.toggle('still',!prefs.motion||reduced.matches);
}
for(const key of toggles)$('#'+key).onclick=()=>{
  prefs[key]=!prefs[key];
  if(!prefs.popup&&!prefs.chime)prefs[key==='popup'?'chime':'popup']=true;
  if(!prefs.popup)hideToast();
  if(!prefs.chime)stopAudio();
  for(const option of toggles)store(option,prefs[option]);
  syncPreferences();viewOverlays();
};
$('#mini').onclick=()=>$('#hud').click();
reduced.addEventListener('change',syncPreferences);
syncPreferences();

function createTimer(key,i){
  const title=i?'THIRST':'HUNGER',def=profiles[current].minutes[i];
  const el=document.createElement('article');
  el.innerHTML=`<header><h2>${title}</h2><button class="switch" role="switch" aria-label="${title} reminders"></button></header>
    <div class="meter">
      <div class="ring"></div><div class="spark"></div><img class="item" alt="">
      <div class="time" role="timer" aria-label="${key} countdown"></div><div class="percent"></div>
    </div>
    <div class="quick">
      <button class="log"><img alt="" src="@png(tick)">${i?'I DRANK':'I ATE'}</button>
      <div class="snooze"><button aria-hidden="true" tabindex="-1"><img alt="" src="@png(snooze)">Snooze</button>
      <select aria-label="Snooze ${key}"><option value="" hidden>Snooze</option><option value="5">5 minutes</option><option value="10">10 minutes</option></select></div>
    </div>
    <div class="interval">Remind every<div class="step">
      <button aria-label="Decrease ${key} interval">−</button>
      <label><input type="number" min="1" max="999" inputmode="numeric" aria-label="${key} minutes"> min</label>
      <button aria-label="Increase ${key} interval">+</button>
    </div></div>
    <div class="shortcuts">
      <button aria-label="Add 5 minutes to ${title}">+5 min</button>
      <button aria-label="Add 10 minutes to ${title}">+10 min</button>
      <button class="save">
        <svg aria-hidden="true" viewBox="0 0 24 24"><path d="m12 2 3.1 6.4 7 1-5 5 1.1 7L12 18l-6.2 3.4 1.1-7-5-5 7-1z"/></svg>
        <span></span>
      </button>
    </div>`;
  el.querySelector('.item').src=images[i];
  $('section').append(el);
  const [toggle,log,snoozeButton,minus,plus,five,ten,setDefault]=el.querySelectorAll('button'),input=el.querySelector('input');
  const minutes=n=>Math.max(1,Math.min(999,Math.round(n)));
  const t={
    el,toggle,meter:el.querySelector('.meter'),time:el.querySelector('.time'),percent:el.querySelector('.percent'),
    min:def,defaultMin:def,on:profiles[current].enabled[i],log,snoozeButton,snooze:el.querySelector('.snooze select'),refresh,
    restore(){input.value=this.min=this.defaultMin;this.reset();refresh()},
    reset(){this.recentUntil=0;this.snoozed=false;this.duration=this.left=this.min*60000;this.end=Date.now()+this.left}
  };
  function refresh(){
    const n=Number.isFinite(input.valueAsNumber)?minutes(input.valueAsNumber):t.min;
    const blocked=d=>n+d>999||(n===t.min&&t.duration+d*minute>maxCycle);
    minus.disabled=n<=1;plus.disabled=blocked(1);
    five.disabled=blocked(5);ten.disabled=blocked(10);
    setDefault.disabled=n===t.defaultMin;
    if(!setDefault.disabled)setDefault.classList.remove('saved');
    setDefault.querySelector('span').textContent=setDefault.disabled?'Default '+n+' min':'Set default';
    setDefault.title=setDefault.disabled?'Used on reset and launch':'Current default is '+t.defaultMin+' min';
    setDefault.setAttribute('aria-label',setDefault.disabled?title+' default, '+n+' minutes':'Set '+title+' default to '+n+' minutes');
  }
  t.restore();
  function edit(n){
    const value=Number.isFinite(n)?minutes(n):t.min;
    input.value=value;
    refresh();
    if(value===t.min)return;
    t.min=value;t.reset();refresh();tick();
  }
  function adjust(delta){
    if(running)tick();
    if(t.min+delta<1||t.min+delta>999||t.duration+delta*minute>maxCycle)return;
    t.min+=delta;input.value=t.min;
    if(t.left+delta*minute>0){
      t.duration+=delta*minute;t.left+=delta*minute;t.end+=delta*minute;
    }else{
      t.reset();
      if(running&&t.on){t.recentUntil=Date.now()+minute;remind([i])}
      else t.left=1;
    }
    refresh();tick();
  }
  minus.onclick=()=>adjust(-1);
  plus.onclick=()=>adjust(1);
  five.onclick=()=>adjust(5);
  ten.onclick=()=>adjust(10);
  log.onclick=()=>record([i]);
  t.snooze.onchange=()=>{const delay=Number(t.snooze.value);t.snooze.value='';snooze([i],delay)};
  setDefault.onclick=()=>{
    profiles[current].minutes[i]=t.min;
    if(!saveProfiles()){profiles[current].minutes[i]=t.defaultMin;return}
    t.defaultMin=t.min;refresh();
    setDefault.classList.add('saved');
    $('#saveStatus').textContent=(i?'Thirst':'Hunger')+' default saved at '+t.min+' min.';
  };
  input.onfocus=()=>input.select();
  input.oninput=refresh;
  input.onchange=input.onblur=()=>edit(input.valueAsNumber);
  input.onkeydown=e=>{
    if(e.key==='ArrowUp'||e.key==='ArrowDown'){
      e.preventDefault();edit(input.valueAsNumber);adjust(e.key==='ArrowUp'?1:-1);input.select();return;
    }
    if(e.key==='Escape')input.value=t.min;
    if(e.key==='Enter'||e.key==='Escape')input.blur();
  };
  toggle.onclick=()=>{
    t.on=!t.on;
    profiles[current].enabled[i]=t.on;saveProfiles();t.reset();refresh();
    if(!timers.some(a=>a.on)){clearSession()}
    tick();
  };
  return t;
}
const timers=['Food','Drink'].map(createTimer);

// Optional local sounds stay in browser storage, never fetched from a URL.
const presets=['Glass bell','Water drop','Wood tap','Bright ping'];
const audio=[bell,$('#drop'),$('#wood'),$('#ping')];
const sounds=[],custom=[];
let secondSound;
function stopAudio(){
  clearTimeout(secondSound);
  for(const a of audio.concat(custom))if(a)a.pause();
}
function playback(due){
  stopAudio();
  function play(i){
    const a=sounds[i]===4?custom[i]:audio[sounds[i]];
    a.volume=prefs.volume/100;
    a.currentTime=0;
    a.play().catch(err=>{
      if(err.name==='AbortError')return;
      note.textContent=info.textContent='Allow audio in your browser to hear reminders.';
      if(!prefs.popup)showToast(due,alertText(due));
    });
  }
  play(due[0]);
  if(due.length===2&&(sounds[0]!==sounds[1]||sounds[0]===4))secondSound=setTimeout(()=>play(due[1]),200);
}
function customAudio(data){
  if(typeof data!=='string'||data.length>1400000||!/^data:audio[/]wav;base64,UklGR[a-z0-9+/=]+$/i.test(data))return;
  return new Audio(data);
}
for(let i=0;i<2;i++){
  const label=document.createElement('div');
  label.className='tone';
  label.textContent=i?'Thirst':'Hunger';
  const menu=document.createElement('select'),preview=document.createElement('button');
  menu.setAttribute('aria-label',label.textContent+' chime');
  preview.setAttribute('aria-label','Preview '+label.textContent.toLowerCase()+' chime');
  presets.forEach((name,j)=>menu.add(new Option(name,j)));
  menu.add(new Option('Choose WAV file…',4));
  custom[i]=customAudio(load('wav'+i,''));
  if(custom[i])menu.add(new Option('Custom WAV',5));
  let tone=Number(load('tone'+i,i));
  sounds[i]=Number.isInteger(tone)&&tone>=0&&(tone<4||tone===4&&custom[i])?tone:i;
  const display=()=>menu.value=sounds[i]===4?5:sounds[i];
  display();
  menu.onchange=()=>{
    const n=Number(menu.value);
    if(n!==4){
      sounds[i]=n===5?4:n;store('tone'+i,sounds[i]);playback([i]);return;
    }
    display();
    const input=document.createElement('input');
    input.type='file';input.accept='.wav';
    input.onchange=async()=>{
      const file=input.files[0];
      if(!file)return;
      const invalid=()=>info.textContent='Use a playable WAV file up to 5 seconds and 1 MB.';
      if(!file.name.toLowerCase().endsWith('.wav')||file.size>1048576)return invalid();
      const reader=new FileReader();
      reader.onload=()=>{
        const a=customAudio(reader.result);
        if(!a)return invalid();
        a.onerror=invalid;
        a.onloadedmetadata=()=>{
          if(!(a.duration>0&&a.duration<=5))return invalid();
          if(!store('wav'+i,reader.result))return;
          stopAudio();custom[i]=a;
          if(menu.options.length===5)menu.add(new Option('Custom WAV',5));
          sounds[i]=4;display();store('tone'+i,4);playback([i]);
          info.textContent='Custom sound saved in this browser.';
        };
      };
      reader.onerror=invalid;
      reader.readAsDataURL(new Blob([file],{type:'audio/wav'}));
    };
    input.click();
  };
  preview.type='button';preview.textContent='Preview';preview.onclick=()=>playback([i]);
  label.append(menu,preview);$('#tones').append(label);
}
const volume=$('#volume');
volume.value=prefs.volume;
volume.oninput=()=>{
  prefs.volume=Number(volume.value);
  $('output').value=volume.value+'%';
};
volume.oninput();
volume.onchange=()=>{store('volume',prefs.volume);if(prefs.chime)playback([0])};

const hudView=$('#hudView'),hudTitle=$('#hudTitle');
const savedHud=readObject('hudPosition');
let hudPosition=pair(savedHud,n=>Number.isFinite(n)&&n>=0&&n<=1)?savedHud:null;
let hudDrag=null;
const customPosition=new Option('Custom','custom');
customPosition.disabled=true;
$('#hudCorner').add(customPosition);
$('#mealIcon').src=images[0];$('#drinkIcon').src=images[1];
const rows=images.map(src=>{
  const row=document.createElement('div');
  row.className='hudRow';
  row.innerHTML='<img alt=""><span class="hudTime"></span><span class="hudBar"></span><span class="hudType"></span>';
  row.firstChild.src=src;$('#bars').append(row);
  return row;
});
function position(el,corner,size,opacity,shift=0){
  const s=el.style,right=corner&1,bottom=corner&2;
  s.inset='auto';s[right?'right':'left']='14px';s[bottom?'bottom':'top']=14+shift+'px';
  s.setProperty('--origin',(right?'right':'left')+' '+(bottom?'bottom':'top'));
  s.setProperty('--alpha',opacity/100);
  s.setProperty('--scale',Math.max(.1,Math.min(size/100,(document.documentElement.clientWidth-34)/(el.offsetWidth||1),
    (innerHeight-28)/(el.offsetHeight||1))));
}
function placeHud([x,y]){
  const rect=hudView.getBoundingClientRect();
  const width=Math.max(0,document.documentElement.clientWidth-rect.width);
  const height=Math.max(0,innerHeight-rect.height);
  hudView.style.setProperty('--origin','left top');
  hudView.style.inset=(y*height)+'px auto auto '+(x*width)+'px';
}
hudView.onpointerdown=e=>{
  if(hudDrag||!e.isPrimary||e.button!==0)return;
  e.preventDefault();
  const r=hudView.getBoundingClientRect();
  hudDrag={id:e.pointerId,x:e.clientX-r.left,y:e.clientY-r.top};
  hudView.setPointerCapture(e.pointerId);
  hudView.classList.add('dragging');
};
hudView.onpointermove=e=>{
  if(hudDrag?.id!==e.pointerId)return;
  const r=hudView.getBoundingClientRect();
  const ratio=(px,space)=>Math.max(0,Math.min(1,px/Math.max(1,space)));
  hudDrag.pending=[ratio(e.clientX-hudDrag.x,document.documentElement.clientWidth-r.width),
    ratio(e.clientY-hudDrag.y,innerHeight-r.height)];
  placeHud(hudDrag.pending);
};
function finishHudDrag(commit){
  if(!hudDrag)return;
  const {id,pending}=hudDrag;
  hudDrag=null;
  if(hudView.hasPointerCapture(id))hudView.releasePointerCapture(id);
  hudView.classList.remove('dragging');
  if(commit&&pending){
    hudPosition=pending;
    store('hudPosition',JSON.stringify(hudPosition));
  }
  viewOverlays();
}
hudView.onpointerup=e=>{if(hudDrag?.id===e.pointerId)finishHudDrag(true)};
hudView.onpointercancel=hudView.onlostpointercapture=e=>{
  if(hudDrag?.id===e.pointerId)finishHudDrag(false);
};
window.addEventListener('blur',()=>finishHudDrag(false));
function viewOverlays(){
  hudView.hidden=!prefs.hud;
  hudView.classList.toggle('rings',prefs.hudStyle===1);
  position(hudView,prefs.hudCorner,prefs.hudSize,prefs.hudOpacity);
  customPosition.hidden=!hudPosition;
  $('#hudCorner').value=hudPosition?'custom':prefs.hudCorner;
  const location=hudDrag?.pending||hudPosition;
  if(location)placeHud(location);
  const box=hudView.getBoundingClientRect(),frame=$('main').getBoundingClientRect();
  const reserve=prefs.hud&&box.left<frame.right&&box.right>frame.left;
  document.body.classList.toggle('spaceTop',reserve&&box.top<=20);
  document.body.classList.toggle('spaceBottom',reserve&&box.bottom>=innerHeight-20);
  document.body.style.setProperty('--space',Math.ceil(box.height)+26+'px');
  if(!toast.hidden){
    position(toast,prefs.alertCorner,prefs.alertSize,prefs.alertOpacity);
    if(!hudView.hidden){
      const a=hudView.getBoundingClientRect(),b=toast.getBoundingClientRect();
      if(a.right>b.left&&b.right>a.left&&a.bottom>b.top&&a.top<b.bottom){
        const shift=prefs.alertCorner&2?innerHeight-a.top:a.bottom;
        position(toast,prefs.alertCorner,prefs.alertSize,prefs.alertOpacity,Math.min(shift,innerHeight-b.height-14));
      }
    }
  }
}
window.addEventListener('resize',viewOverlays);
// At startup the embedded art and fonts can finish loading after the first layout.
new ResizeObserver(viewOverlays).observe(hudView);
function hideToast(){
  clearTimeout(hideTimer);toast.hidden=true;
}
function alertText(due){return 'Time to '+due.map(i=>i?'drink':'eat').join(' and ')+'!'}
function showToast(due,message){
  hideToast();
  $('#message').textContent=message;
  $('.icons').replaceChildren(...due.map(i=>{
    const img=new Image();img.src=images[i];img.alt='';return img;
  }));
  toast.style.setProperty('--tint',due.length===2?'var(--accent)':due[0]?'#49ceff':'#ffa74d');
  toast.style.setProperty('--duration',prefs.alertDuration+'s');
  void toast.offsetHeight;
  toast.hidden=false;viewOverlays();
  hideTimer=setTimeout(hideToast,prefs.alertDuration*1000);
}
function remind(due){
  const msg=alertText(due);
  if(prefs.popup)showToast(due,msg);
  if(prefs.chime)playback(due);
  if(desktop)try{
    new Notification('Santos Vitals',{body:msg,tag:'santos-vitals'});
  }catch{setDesktop(false);note.textContent='Desktop alerts are unavailable in this browser.'}
}
function record(ids){
  if(!running&&!paused)return;
  for(const i of ids)if(timers[i].on){counts[i]++;timers[i].reset();timers[i].refresh()}
  hideToast();tick();
}
function snooze(ids,mins){
  if(!(running||paused)||![5,10].includes(mins))return;
  tick();
  const now=Date.now(),delay=mins*minute;
  if(!ids){
    const active=[0,1].filter(i=>timers[i].on);
    ids=active.filter(i=>timers[i].recentUntil>now);
    const next=Math.min(...active.map(i=>timers[i].left));
    if(!ids.length)ids=active.filter(i=>timers[i].left===next);
  }
  for(const i of ids){
    const t=timers[i];
    if(!t.on)continue;
    if(now<t.recentUntil)t.left=t.duration=delay;
    else if(t.duration+delay<=maxCycle){t.left+=delay;t.duration+=delay}
    else{note.textContent='Snooze limit reached.';continue}
    t.recentUntil=0;t.snoozed=true;t.end=now+t.left;t.refresh();
  }
  hideToast();tick();
}
function two(n){return String(n).padStart(2,'0')}
function tick(){
  const now=Date.now(),due=[];
  timers.forEach((t,i)=>{
    if(running&&t.on){
      if(now>=t.end){
        due.push(i);
        t.snoozed=false;t.recentUntil=now+minute;
        t.duration=t.min*minute;
        t.end=now+t.duration-(now-t.end)%t.duration;
        t.refresh();
      }
      t.left=Math.min(t.duration,t.end-now);
    }
    const s=Math.ceil(t.left/1000);
    const inactive=!t.on||!running&&!paused;
    t.log.disabled=t.snoozeButton.disabled=t.snooze.disabled=inactive;
    if(s===t.lastSecond&&t.on===t.lastEnabled&&t.duration===t.lastDuration&&t.snoozed===t.lastDelay)return;
    t.lastSecond=s;t.lastEnabled=t.on;t.lastDuration=t.duration;t.lastDelay=t.snoozed;
    t.toggle.setAttribute('aria-checked',t.on);
    t.el.classList.toggle('off',!t.on);
    t.time.classList.toggle('wide',t.on&&s>=6000);
    t.time.textContent=t.on?two(Math.floor(s/60))+':'+two(s%60):'OFF';
    const level=t.on?t.left/t.duration:0,low=t.on&&level<=.1;
    const risk=t.on?Math.min(1,Math.max(0,1.25-level*5)):0;
    t.el.classList.toggle('low',low);
    t.meter.style.setProperty('--risk',risk);
    t.percent.textContent=t.on?(low?'LOW  ':t.snoozed?'ZZ  ':'')+Math.ceil(level*100)+'%':'';
    t.meter.style.setProperty('--sweep',268*level+'deg');
    const row=rows[i];
    row.classList.toggle('low',low);
    row.style.setProperty('--level',level*100+'%');
    row.style.setProperty('--shade',t.on?getComputedStyle(t.percent).color:'var(--soft)');
    row.querySelector('.hudTime').textContent=t.time.textContent;
    row.lastChild.textContent=low?'LOW':t.snoozed?'SNOOZED':i?'THIRST':'HUNGER';
  });
  if(due.length)remind(due);
  document.body.classList.toggle('live',running);
  document.body.classList.toggle('paused',paused);
  start.disabled=!timers.some(t=>t.on);
  const action=start.disabled?'ENABLE A REMINDER':running?'PAUSE SESSION':paused?'RESUME SESSION':'START SESSION';
  const state=running?'IN SESSION':paused?'PAUSED':'STANDBY';
  if(start.textContent!==action)start.textContent=action;
  if($('#state').textContent!==state)$('#state').textContent=state;
  if(hudTitle.textContent!=='●  '+state)hudTitle.textContent='●  '+state;
  if(hudTitle.dataset.name!==profiles[current].name)hudTitle.dataset.name=profiles[current].name;
  const sec=Math.floor((elapsed+(running?Math.max(0,now-started):0))/1000);
  const duration=[Math.floor(sec/3600),Math.floor(sec/60)%60,sec%60].map(two).join(':');
  if($('#elapsed').textContent!==duration)$('#elapsed').textContent=duration;
  if($('#meals').textContent!==String(counts[0]))$('#meals').textContent=counts[0];
  if($('#drinks').textContent!==String(counts[1]))$('#drinks').textContent=counts[1];
}
start.onclick=()=>{
  const now=Date.now();
  if(running){tick();elapsed+=Math.max(0,now-started)}
  else{started=now;timers.forEach(t=>t.end=now+t.left)}
  running=!running;paused=!running;tick();
};
function clearSession(){
  running=paused=false;counts=[0,0];elapsed=0;hideToast();stopAudio();
}
function reset(){
  clearSession();timers.forEach(t=>t.restore());tick();
}
$('#reset').onclick=reset;
$('#testAlert').onclick=$('#test').onclick=()=>{
  const active=[0,1].filter(i=>timers[i].on);
  remind(active.length?active:[0,1]);
};
function setDesktop(on){
  desktop=on;
  $('#alerts').setAttribute('aria-checked',on);
  note.textContent=on?'Keep this tab open during your session.':'';
}
$('#alerts').onclick=async()=>{
  if(desktop)return setDesktop(false);
  try{
    if('Notification' in window&&await Notification.requestPermission()==='granted')return setDesktop(true);
  }catch{}
  note.textContent='Desktop alerts need browser permission and support. You can still use in-app reminders.';
};

const servers=$('#servers'),panel=$('#panel'),tabs=[...document.querySelectorAll('[data-tab]')];
let selected=current,capture=-1;
function saveProfiles(){return store('servers',JSON.stringify(profiles))&&store('current',current)}
function serverList(){
  servers.replaceChildren(...profiles.map((p,i)=>new Option(p.name,i)),new Option('Manage profiles…','manage'));
  servers.value=current;
}
function switchAllowed(i){
  return i===current||!running&&!paused||confirm('Switch servers and reset this session and its statistics?');
}
function applyProfile(i){
  const next=profiles[i],restart=i!==current||!running&&!paused;
  current=i;
  if(restart)clearSession();
  timers.forEach((t,j)=>{
    t.defaultMin=next.minutes[j];
    if(t.on!==next.enabled[j])t.reset();
    t.on=next.enabled[j];
    if(restart)t.restore();else t.refresh();
  });
  if(!timers.some(t=>t.on))clearSession();
  saveProfiles();serverList();tick();
}
servers.onchange=()=>{
  const value=servers.value;
  servers.value=current;
  if(value==='manage')return openSettings('profiles');
  if(switchAllowed(Number(value)))applyProfile(Number(value));
};
function editProfile(i){
  selected=i;
  const p=i<0?initialProfile():profiles[i];
  $('#profileTitle').textContent=i<0?'NEW PROFILE':'EDIT PROFILE';
  $('#pName').value=i<0?'':p.name;
  $('#pFood').value=p.minutes[0];$('#pDrink').value=p.minutes[1];
  $('#eFood').checked=p.enabled[0];$('#eDrink').checked=p.enabled[1];
  $('#remove').disabled=i===current||i<0;
  $('#new').disabled=profiles.length>=8;
  $('#list').replaceChildren(...profiles.map((p,j)=>{
    const b=document.createElement('button');
    b.textContent=p.name;b.dataset.active=j===current;
    b.setAttribute('aria-current',j===i);
    b.onclick=()=>editProfile(j);
    return b;
  }));
  info.textContent='Save & use applies this profile. Done discards unsaved edits.';
}
$('#new').onclick=()=>{editProfile(-1);$('#pName').focus()};
$('#editor').onsubmit=e=>{
  e.preventDefault();
  const name=$('#pName').value.trim(),minutes=[$('#pFood').valueAsNumber,$('#pDrink').valueAsNumber];
  if(!name||name.length>24||profiles.some((p,i)=>i!==selected&&p.name.toLowerCase()===name.toLowerCase())){
    info.textContent='Enter a unique server name.';return;
  }
  if(!minutes.every(valid)||!switchAllowed(selected))return;
  if(selected===-1){
    if(profiles.length>=8)return;
    selected=profiles.length;
  }
  profiles[selected]={name,minutes,enabled:[$('#eFood').checked,$('#eDrink').checked]};
  applyProfile(selected);closeSettings();
};
$('#remove').onclick=()=>{
  if(selected===current||selected<0||!confirm('Delete this server profile and its defaults?'))return;
  profiles.splice(selected,1);
  if(current>selected)current--;
  saveProfiles();serverList();editProfile(current);
};
function openSettings(id='sounds'){
  $('.hero').hidden=$('.body').hidden=true;panel.hidden=false;
  capture=-1;showBindings();
  for(const b of tabs){
    $('#'+b.dataset.tab).hidden=b.dataset.tab!==id;
    b.setAttribute('aria-pressed',b.dataset.tab===id);
  }
  info.textContent='Changes are saved automatically.';
  if(id==='profiles')editProfile(current);
  window.scrollTo(0,0);
}
function closeSettings(){
  panel.hidden=true;$('.hero').hidden=$('.body').hidden=false;
  capture=-1;tick();$('#settings').focus();
}
for(const b of tabs)b.onclick=()=>openSettings(b.dataset.tab);
$('#settings').onclick=()=>openSettings();
$('#done').onclick=$('#back').onclick=closeSettings;
const actions=['I ate','I drank','I ate and drank','Snooze next by 5 min','Snooze next by 10 min',
  'Start, pause or resume','Show or hide mini HUD'];
const defaults=['F','D','B','5','0','P','H'].map(k=>'Ctrl + Alt + '+k);
let keys=readObject('shortcuts');
if(!Array.isArray(keys)||keys.length!==actions.length||new Set(keys).size!==keys.length||
   !keys.every(k=>typeof k==='string'&&/^(Ctrl \+ (Alt \+ )?|Alt \+ )(Shift \+ )?([0-9A-Z]|F([1-9]|1[01]))$/.test(k)))
  keys=defaults.slice();
function showBindings(){
  $('#bindings').replaceChildren(...keys.map((key,i)=>{
    const row=document.createElement('div'),b=document.createElement('button');
    row.textContent=actions[i];b.textContent=capture===i?'Press a shortcut…':key;
    b.setAttribute('aria-pressed',capture===i);
    b.onclick=()=>{capture=i;showBindings()};
    row.append(b);return row;
  }));
}
$('#defaults').onclick=()=>{capture=-1;keys=defaults.slice();store('shortcuts',JSON.stringify(keys));showBindings()};
document.addEventListener('keydown',e=>{
  if(e.key==='Escape'&&hudDrag){finishHudDrag(false);return}
  if(e.key==='Escape'&&!panel.hidden){
    if(capture>=0){capture=-1;showBindings();info.textContent='Shortcut unchanged.'}
    else closeSettings();
    return;
  }
  if(e.repeat||e.metaKey||!e.ctrlKey&&!e.altKey)return;
  if(!/^([a-zA-Z0-9]|F([1-9]|1[01]))$/.test(e.key))return;
  const key=(e.ctrlKey?'Ctrl + ':'')+(e.altKey?'Alt + ':'')+(e.shiftKey?'Shift + ':'')+e.key.toUpperCase();
  const index=keys.indexOf(key);
  if(capture!==-1){
    e.preventDefault();
    if(index>=0&&index!==capture){info.textContent='Shortcut already assigned.';return}
    keys[capture]=key;capture=-1;showBindings();
    if(store('shortcuts',JSON.stringify(keys)))info.textContent='Shortcut saved.';
    return;
  }
  if(!prefs.hotkeys||index<0||e.target.matches('input,select,textarea'))return;
  e.preventDefault();
  if(index<=2)record(index===2?[0,1]:[index]);
  if(index===3||index===4)snooze(null,index===3?5:10);
  if(index===5)start.click();
  if(index===6)$('#mini').click();
});
serverList();tick();viewOverlays();
document.fonts.ready.then(viewOverlays);
setInterval(()=>{if(running)tick()},200);
document.addEventListener('visibilitychange',tick);
