// Original HUD artwork shared by the desktop executable and offline web app.
// Static surfaces are rasterized at 2x. Progress, lights and controls animate at runtime.
import {createCanvas,GlobalFonts,Path2D,loadImage} from '@napi-rs/canvas';
import fs from 'node:fs';
import {fileURLToPath} from 'node:url';
process.chdir(fileURLToPath(new URL('.',import.meta.url)));
fs.mkdirSync('build/hud',{recursive:true});
for(const [family,name] of Object.entries({poster:'Anton-Regular',heavy:'BarlowCondensed-BlackItalic',digits:'BarlowCondensed-Bold',body:'Barlow-SemiBold'})){
  if(!GlobalFonts.registerFromPath('art/fonts/'+name+'.ttf',family))throw Error(name);
}
const tau=Math.PI*2;
const orange='#ffa74d',blue='#49ceff',mint='#60f2c6',white='#f4f6fb';
let c;
function asset(name,w,h,fn,scale=2){
  const surface=createCanvas(w*scale,h*scale);
  c=surface.getContext('2d');c.scale(scale,scale);c.lineJoin='round';c.lineCap='round';
  fn();
  fs.writeFileSync('build/hud/'+name+'.png',surface.toBuffer('image/png'));
}
function gradient(x,y,u,v,...colors){
  let g=c.createLinearGradient(x,y,u,v);
  colors.forEach((s,i)=>g.addColorStop(i/(colors.length-1),s));return g;
}
function glow(x,y,r,color){
  const g=c.createRadialGradient(x,y,0,x,y,r);
  g.addColorStop(0,color);g.addColorStop(1,color.slice(0,7)+'00');
  c.fillStyle=g;c.fillRect(x-r,y-r,r*2,r*2);
}
function path(d,fill,line,weight=1){
  const p=new Path2D(d);
  if(fill){c.fillStyle=fill;c.fill(p);}
  if(line){c.strokeStyle=line;c.lineWidth=weight;c.stroke(p);}
}
function rect(x,y,w,h,r,fill,line,weight=1){
  c.beginPath();c.roundRect(x,y,w,h,r);
  if(fill){c.fillStyle=fill;c.fill();}
  if(line){c.strokeStyle=line;c.lineWidth=weight;c.stroke();}
}
function circle(x,y,r,color){c.beginPath();c.arc(x,y,r,0,tau);c.fillStyle=color;c.fill();}
function label(text,x,y,font,col,align='left'){
  c.font=font;c.textAlign=align;c.fillStyle=col;c.fillText(text,x,y);
}
const city=await loadImage('art/overlook.png');
asset('city',744,219,()=>{
  // Keep the skyline, horizon and wheels in frame across all display scales.
  c.drawImage(city,0,84,2172,639,0,0,744,219);
  c.fillStyle=gradient(0,0,372,0,'#090b16ba','#0b0e1f67','#0b0d1a00');c.fillRect(0,0,372,219);
  c.fillStyle=gradient(0,154,0,219,'#0b0e1500','#0b0e1560','#0b0e15ff');c.fillRect(0,154,744,65);
});
asset('brand',276,146,()=>{
  c.save();c.transform(1,0,-.17,1,27,0);
  const rows=[['SANTOS',65,white],['VITALS',124,gradient(0,70,0,123,'#ffce67','#ff8241','#ff4867')]];
  c.font='64px poster';c.lineJoin='round';
  for(const [color,width,yoff] of [['#090d18',10,5],['#090d18',9,0],['#151626',5,0]]){
    c.lineWidth=width;c.strokeStyle=color;
    for(const [s,y] of rows)c.strokeText(s,0,y+yoff);
  }
  for(const [s,y,col] of rows)label(s,0,y,'64px poster',col);
  const end=c.measureText('VITALS').width+7;
  for(let i=0;i<3;i++){
    const x=end+i*12;
    path('M'+x+' 124l5 -55h8l-5 55z',gradient(0,69,0,124,'#ffc666','#ff4268'),'#11111e',2);
  }
  c.restore();
});
function map(tint){
  let seed=2105;
  const r=()=> (seed=seed*16807%2147483647)/2147483647;
  c.save();c.translate(156,126);c.rotate(-.43);
  for(let j=-14;j<15;j++){
    for(let i=-10;i<11;i++){
      const x=i*29,y=j*15;
      if(r()<.26)continue;
      rect(x,y,27,13,1.6,null,'#a4b3dc0e',.65);
      if(r()<.5)path('M'+(x+8)+' '+y+'v13',null,'#a4b3dc0b',.8);
    }
  }
  for(const d of ['M-204 -65C-158 -66 -176 -12 -124 -5S-83 43 -112 71S-145 126 -53 249',
    'M-211 96Q-133 24 -89 21C-46 18 15 68 136 17L221 -44','M48 -200V-92Q49 -62 78 -62H240',
    'M-40 -206L-44 0L58 111Q91 158 33 212','M164 -209L120 -31C99 69 172 63 179 198']){
    path(d,null,'#a7b6e11c',4);path(d,null,'#171b28',2.5);
  }
  c.restore();
  glow(170,132,145,'#131822fa');glow(170,132,117,'#10131cdd');
  glow(170,135,145,tint+'0e');
}
for(let i=0;i<2;i++){
  const tint=i?blue:orange;
  asset('panel'+i,340,370,()=>{
    c.save();
    rect(.5,.5,339,369,16,gradient(0,0,0,282,'#1b1e2a','#131722','#151923'));
    c.clip();glow(10,-40,244,tint+'1e');
    if(i){c.save();c.translate(340,0);c.scale(-1,1);}
    map(tint); if(i)c.restore();
    c.fillStyle=gradient(0,181,0,230,'#15192300','#151923ff');c.fillRect(0,181,340,189);
    c.restore();
    rect(.5,.5,339,369,16,null,gradient(0,0,300,231,tint+'80','#454451','#323746'));
    path('M18 218.5 H322',null,'#313643');
    for(let k=0;k<2;k++)path('M'+(17+k*6)+' 34l5 -14h3.8l-5 14Z',tint);
  });
}
function dial(tint,dim,lit){
  const rad=d=>d*Math.PI/180;
  const arc=(r,a,b,w,col)=>{
    c.beginPath();c.arc(105,105,r,rad(a),rad(b));c.lineWidth=w;c.strokeStyle=col;c.stroke();
  };
  c.lineCap='butt';
  if(lit){
    for(let i=0;i<14;i++)arc(84,136,404,8+i*1.8,tint+'06');
  }else{
    glow(105,102,93,'#090e18cc');
    arc(75,136,404,1,'#ffffff15');
    arc(95,136,404,1,'#ffffff20');
  }
  for(let i=0;i<40;i++){
    const t=i/40, a=136+t*268;
    const shade=lit?gradient(17,170,190,27,dim,tint,i>30?'#ffffff':tint):'#343b4b';
    arc(84,a+.46,a+6.23,8.2,shade);
  }
  for(let j=0;j<=80;j++){
    const angle=rad(136+268*j/80),x=Math.cos(angle),y=Math.sin(angle);
    const l=j%10===0?7:j%5===0?4:2;
    c.strokeStyle=lit?tint+(j%5===0?'dd':'77'):'#62718591';c.lineWidth=j%5===0?1.3:.85;
    c.beginPath();c.moveTo(105+x*92,105+y*92);c.lineTo(105+x*(92+l),105+y*(92+l));c.stroke();
  }
}
asset('track',210,210,()=>dial('','',false));
asset('gauge0',210,210,()=>dial(orange,'#ff6544',true));
asset('gauge1',210,210,()=>dial(blue,'#5082fa',true));

const ink='#0e111b';
asset('burger',80,76,()=>{
  c.translate(0,1);c.rotate(-.025);
  const bread=gradient(10,12,12,48,'#fff592','#ffba3e','#da5a21');
  // Bottom bun, grilled patty, two layers of melted cheese, tomato, lettuce.
  path('M8 51 Q39 43 70 50 L69 60 Q68 70 40 69 Q10 70 8 60Z',gradient(0,53,0,69,'#b44819','#f58a27','#ffcb56'),ink,3);
  path('M13 59 Q21 66 39 65',null,'#ffe584',2.1);
  path('M6 47Q7 40 21 39L62 39Q75 40 72 51Q70 58 63 56Q58 60 50 58Q46 60 39 59Q33 61 24 58Q12 60 8 55Z','#5d2930',ink,3);
  path('M11 51l5 2 4 -1 3 2m22 0 4 -2 3 1m7 -3 3 2 4 -2',null,'#b85531',2.5);
  path('M6 41Q13 39 33 39L70 42L61 47L53 47L44 56L36 48L23 48L16 52Z','#ffab21',ink,2.4);
  path('M13 42L49 43L43 51L36 46L22 46L17 48Z','#fff157');
  path('M7 35Q6 32 37 30Q73 30 71 39Q68 45 43 44L29 43Q6 45 7 35Z','#ee3631',ink,2);
  path('M11 37Q13 41 28 40',null,'#ff985c',1.8);
  path('M8 28L69 29Q80 37 69 38L61 36Q56 43 48 37Q41 34 35 39Q26 44 21 37Q18 34 11 38Q1 40 5 33Z','#70cc32',ink,2.5);
  path('M9 32L20 31Q27 37 34 33L63 31L66 34L52 34Q49 36 39 34L28 38L19 34L9 35Z','#bff15b');
  path('M6 28C7 12 22 6 39 6Q69 5 72 27Q73 33 42 32Q4 34 6 28Z',bread,ink,3);
  path('M9 26C15 9 28 8 44 9Q21 11 19 27Z','#ffe084');
  path('M12 28Q47 31 69 25L69 28Q49 33 12 28','#d36121');
  for(const [x,y,a] of [[21,20,-.6],[28,14,-.3],[38,18,.5],[44,12,.1],[54,17,.5],[58,23,-.5],[32,24,-.3]]){
    c.save();c.translate(x,y);c.rotate(a);rect(-2.5,-1.2,5,2.4,1.2,'#fff6b9');c.restore();
  }
});
asset('soda',80,76,()=>{
  c.translate(42,40);c.rotate(.115);c.translate(-40,-40);
  path('M43 20 L48 6 L62 2',null,ink,8);
  path('M43 20 L48 6 L62 2',null,'#b8f8ff',4);
  path('M44 20L49 7L61 4',null,'#3eaaff',1.7);
  path('M15 21H63L57 68Q51 73 23 69Z',gradient(18,30,62,45,'#54dfff','#1599fd','#2249b4'),ink,3);
  path('M19 24L28 25L32 67L24 65Z','#64e7ff');
  path('M53 23L61 24L56 66L48 68Z','#284aca');
  path('M21 29L59 26L59 31L22 35Z','#2091fb');
  path('M22 56L58 48L57 53L23 61Z','#7de8ff');
  path('M43 28C39 34 30 42 30 48A9.6 9.6 0 0 0 49 48Q49 42 43 28Z','#f5ffff','#253b91',1.8);
  path('M35 48Q36 53 40 53',null,'#49bfff',2);
  path('M12 21L15 15Q35 11 61 13L67 18L67 24Q34 28 12 24Z',gradient(25,13,25,26,'#fff','#d1fbff','#39bbfc'),ink,2.8);
  path('M16 20Q46 22 63 19',null,'#3985c7',1.8);
  path('M21 16L49 15',null,'#fff',2.2);
  for(const [x,y,r] of [[13,51,2],[7,44,2.6],[14,36,1.5],[64,49,1.5],[68,41,2.3]]) {
    circle(x,y,r+1,ink);circle(x,y,r,'#94edff');
  }
});
asset('controls',696,62,()=>{
  rect(.5,.5,695,61,13,'#151923','#2a2f3c');
  path('M196 15V47M353 15V47M513 15V47',null,'#343948');
});
asset('danger',210,210,()=>dial('#ff465a','#ff3852',true));
const icons={
  gear:'M10 2h4l.7 2.8 2.2 1.3 2.8-.8 2 3.4-2 2v2.6l2 2-2 3.4-2.8-.8-2.2 1.3L14 22h-4l-.7-2.8-2.2-1.3-2.8.8-2-3.4 2-2v-2.6l-2-2 2-3.4 2.8.8 2.2-1.3z M15.2 12A3.2 3.2 0 1 1 8.8 12A3.2 3.2 0 1 1 15.2 12',
  screen:'M4 4h16q2 0 2 2v10q0 2-2 2H4q-2 0-2-2V6q0-2 2-2ZM8 21h8M6 13h3m3 0h5',
  snooze:'M9.5 3.4A9 9 0 1 0 21 14M12 8v5l-3 2M16 3h5l-5 6h5',
  tick:'M4 12l5 5L20 6',
  server:'M4 3h16v7H4zM4 14h16v7H4zM7 6.5h1M7 17.5h1',
  down:'M6 9l6 6 6-6',
  back:'M10 5l-7 7 7 7M4 12h17',
  speaker:'M2 9h5l6-5v16l-6-5H2zM16 8q4 4 0 8M19 5q7 7 0 14',
  keys:'M2 5h20v14H2zM6 9h.3M10 9h.3M14 9h.3M18 9h.3M7 15h10'
};
for(const [name,d] of Object.entries(icons)){
  asset(name,24,24,()=>path(d,null,name==='tick'?'#101a21':name==='server'?mint:'#e7eaf7',name==='tick'?3:1.85));
}
asset('play',506,56,()=>{
  rect(.5,.5,505,55,11,gradient(0,0,506,32,'#7df8c6','#4beec4','#38d5c0'),'#c2ffed99');
  c.clip();
  for(let i=0;i<12;i++){
    const x=403+i*13;
    c.globalAlpha=.028+i*.009;
    path('M'+x+' 56l31 -56h7l-31 56Z','#122236');
  }
});
asset('badge',128,128,()=>{
  rect(2,2,124,124,26,'#111521','#2f3645',3);
  path('M64 107L16 59C-4 26 38 0 64 33C90 0 132 26 112 59Z',gradient(64,21,64,96,'#ffcf63','#ff704a','#fe4168'));
  path('M12 62H45L56 43L70 80L79 62H116',null,ink,14);
  path('M12 62H45L56 43L70 80L79 62H116',null,mint,6);
});

for(const [name,color] of Object.entries({dangerGlow:'#ff254e',tail:'#ff3220',lamp:'#ffbd7a',pulse:'#62ffce',dot:'#ffffff'})){
  asset(name,64,64,()=>{
    glow(32,32,32,color+'4a');glow(32,32,21,color+'72');glow(32,32,8,color+'d0');
    glow(32,32,4,'#fffed5c0');
  });
}
for(const [name,col] of Object.entries({reset:'#edf0fa',refresh:'#aebaca'})){
  asset(name,24,24,()=>{
    if(name==='reset')path('M3 10L3 4M3 10H9M3 10A9 9 0 1 1 4 16',null,col,2.3);
    else path('M20.5 9A9 9 0 0 0 4 7M20.5 4V9H15.5M3.5 15A9 9 0 0 0 20 17M3.5 20V15H8.5',null,col,2.1);
  });
}
asset('glint',140,56,()=>{
  c.fillStyle=gradient(16,0,124,50,'#ffffff00','#ffffff32','#ffffff04','#ffffff44','#ffffff00');
  path('M0 56L32 0H140L108 56Z',c.fillStyle);
});
asset('test',24,24,()=>path('M4 10V14M8 6V18M12 2V22M16 8V16M20 5V19',null,'#67e9c7',2.1));
const ico=fs.readFileSync('build/hud/badge.png');
const dir=Buffer.alloc(22);
dir.writeUInt16LE(1,2);dir.writeUInt16LE(1,4);
dir.writeUInt16LE(1,10);dir.writeUInt16LE(32,12);
dir.writeUInt32LE(ico.length,14);dir.writeUInt32LE(22,18);
fs.writeFileSync('build/vitals.ico',Buffer.concat([dir,ico]));
