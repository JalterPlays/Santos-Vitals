// Generate resources from the original Santos Vitals art and a short synthesized bell.
import {writeFileSync,readFileSync,mkdirSync} from 'node:fs';
mkdirSync('build',{recursive:true});
const save=(name,b)=>writeFileSync('build/'+name,b);
const palette={'#':0x18152a,w:0xfff8da,y:0xffce66,o:0xfa8139,r:0xcb4526,d:0x853037,c:0xa8dfff,b:0x5386ce,t:0x2be3ff,s:0x1273f1,l:0x764137,h:0xb76c3a};
const food=[
'        #####   ',
'      ##yyyyy#  ',
'     #yywwyoor# ',
'    #yywyoorrr# ',
'    #yyoorrrdr# ',
'    #oorrrrrdd# ',
'    #rorrrddd#  ',
'   #w#rrddd##   ',
'  #wwd#####     ',
' ##ww#          ',
'#www#           ',
'#www#           ',
' #www#          ',
'  ##w#          ',
'    #           ',
'                '];
const drink=[
'     ######     ',
'     #oyyo#     ',
'    ##dddd##    ',
'    #wccccb#    ',
'    ##bccb##    ',
'     #wccb#     ',
'    #wccccb#    ',
'   #wcccccbb#   ',
'  #wwbtttttbb#  ',
'  #wbwtttttsb#  ',
'  #cbwttttssb#  ',
'  #cbttttsssb#  ',
'   #bbssssbb#   ',
'    ########    ',
'                ',
'                '];
Object.assign(palette,{p:0xff677d,q:0xc53f6a,m:0x92ffdd});
const vitals=[
'                ',
'  ####    ####  ',
' #pppp#  #pppp# ',
'#pwwppp##pppppp#',
'#pwpppppppppppq#',
'#pppppmpppppppq#',
'#ppppmmpppmpppq#',
'#mmmmmpmppmpmmm#',
' #pppppmppmppq# ',
'  #pppppmmppq#  ',
'   #pppppmqq#   ',
'    #ppppqq#    ',
'     #ppqq#     ',
'      #qq#      ',
'       ##       ',
'                '];
function icon(art){
  const sizes=art===vitals?[16,32,48,64,128]:[80], header=Buffer.alloc(6+16*sizes.length);
  header.writeUInt16LE(1,2);header.writeUInt16LE(sizes.length,4);
  let pos=header.length, parts=[header];
  sizes.forEach((n,i)=>{
    const stride=Math.ceil(n/32)*4, data=Buffer.alloc(40+n*n*4+stride*n);
    data.writeUInt32LE(40);data.writeUInt32LE(n,4);data.writeUInt32LE(2*n,8);data.writeUInt16LE(1,12);data.writeUInt16LE(32,14);
    data.writeUInt32LE(n*n*4,20);
    for(let y=0;y<n;y++)for(let x=0;x<n;x++){
      const v=palette[art[15-Math.floor(y*16/n)][Math.floor(x*16/n)]];
      if(v) data.writeUInt32LE(0xff000000+v,40+4*(y*n+x));
      else data[40+4*n*n+y*stride+(x>>3)]|=128>>(x%8);
    }
    const off=6+i*16;
    header[off]=header[off+1]=n%256;header.writeUInt16LE(1,off+4);header.writeUInt16LE(32,off+6);
    header.writeUInt32LE(data.length,off+8);header.writeUInt32LE(pos,off+12);
    parts.push(data);pos+=data.length;
  });
  return Buffer.concat(parts);
}
for(const [k,art] of Object.entries({vitals,food,drink}))save(k+'.ico',icon(art));

// Two logical pixels per texel. The central valley frames the clock title.
const W=312,H=86,sky=Buffer.alloc(54+W*H*4),night=0x111122;
sky.write('BM');sky.writeUInt32LE(sky.length,2);sky.writeUInt32LE(54,10);
sky.writeUInt32LE(40,14);sky.writeInt32LE(W,18);sky.writeInt32LE(H,22);
sky.writeUInt16LE(1,26);sky.writeUInt16LE(32,28);
function put(x,y,c){
  x=Math.floor(x);y=Math.floor(y);
  if(x>=0&&x<W&&y>=0&&y<H)sky.writeUInt32LE(c,54+4*((H-y-1)*W+x));
}
let seed=81;
const rand=()=>((seed=seed*16807%2147483647)/2147483647);
function mix(a,b,p){
  let c=0;
  for(let i=0;i<=16;i+=8)c|=Math.round(((a>>i)&255)*(1-p)+((b>>i)&255)*p)<<i;
  return c;
}
const colors=[0x201f49,0x403775,0x77549a,0xec8d98,0xffc38b];
for(let y=0;y<H;y++){
  const f=Math.min(y/17,3.999);
  for(let x=0;x<W;x++)put(x,y,mix(colors[~~f],colors[~~f+1],f%1));
}
for(let i=0;i<123;i++){
  let x=~~(rand()*W),y=~~(rand()*42);
  if((x>58&&x<254&&y>10)||Math.hypot(x-263,y-20)<12)continue;
  put(x,y,rand()<.5?0xe3bcd8:0xffe8c3);
}
for(let [x,y] of [[35,24],[60,11],[238,9],[290,29],[282,11],[55,35],[12,8]]){
  for(let j=-1;j<=1;j++)put(x+j,y,0xffe7ac);
  for(let j=-2;j<=2;j++)put(x,y+j,0xffe7ac);
  put(x,y,0xfff9ea);
}
for(let x=-10;x<=10;x++)for(let y=-10;y<=10;y++){
  if(x*x+y*y<=99&&(x-5)**2+(y+3)**2>85)put(x+263,y+20,0xffe2a6);
}
for(let i=0;i<29;i++){
  const x=~~(rand()*W),y=~~(37+rand()*19);
  if(x>85&&x<223)continue;
  let col=mix(0xad6491,0xffb396,(y-37)/19);
  for(let j=0;j<4;j++){
    let start=x+~~(rand()*20),len=3+rand()*20;
    for(let a=0;a<len;a++)put(start+a,y+~~(j/2),col);
  }
}
// Original pixel skyline, with distant towers and palms in silhouette.
function skyline(width,height,plot,random,night) {
  function block(x,y,w,h,col){
    for(let b=0;b<h;b++)for(let a=0;a<w;a++)plot(x+a,y+b,col);
  }
  for(let layer=0;layer<3;layer++){
    const tint=[0x4e3b75,0x2c2654,0x1b1a36][layer];
    for(let x=-4;x<width;){
      let side=Math.min(1,Math.abs(x-width/2)/(width*.42));
      let w=5+Math.floor(random()*(6+layer*3));
      let y=height-22+layer*6-Math.floor((.28+.72*side)*(6+random()*21));
      if(layer===0&&side>.75&&random()<.24)y-=7;
      block(x,y,w,height-y,tint);
      if(w>7){
        block(x+2,y-2,w-4,2,tint);
        if(random()<.22){
          block(x+3,y-7,1,5,tint);plot(x+3,y-7,0xff969a);
        }
      }
      for(let row=y+2;row<height;row+=3)for(let col=x+1;col<x+w-1;col+=3){
        if(random()<.32)block(col,row,layer===2?2:1,1,random()<.33?0xeaa484:0x937ab2);
      }
      x+=w+Math.floor(random()*3);
    }
  }
  const palm=(cx,cy,lean,scale)=>{
    const dot=(x,y,size=1)=>block(Math.round(cx+x*scale),Math.round(cy+y*scale),size,size,night);
    for(let j=0;j<height-cy;j++){
      const shift=Math.round(lean*(j+.008*j*j));
      block(cx+shift-1,cy+j,j>29?4:3,1,night);
    }
    for(const [tx,ty,lift] of [[-15,3,4],[-9,12,2],[-7,-7,3],[5,-8,1],[15,-3,3],[12,7,4],[3,12,2]]){
      for(let j=0;j<23;j++){
        let t=j/22, x=tx*t,y=ty*t-4*lift*t*(1-t);
        dot(x,y,t<.9?2:1);
        if(j%3===0&&j>1&&t<.9)dot(x,y+2);
      }
    }
  };
  palm(20,height-61,-.12,1.05);palm(42,height-42,-.08,.76);
  palm(width-18,height-54,.1,1);palm(width-40,height-35,.15,.72);
  for(let x=0;x<width;x++)block(x,height-7+Math.floor(2*Math.sin(x/11)),1,10,night);
}
skyline(W,H,put,rand,night);
save('sky.bmp',sky);

// PCM mono, 16-bit. One struck bell with decaying overtones, no music.
const rate=44100,n=Math.round(rate*1.8),wave=Buffer.alloc(44+2*n);
wave.write('RIFF');wave.writeUInt32LE(wave.length-8,4);wave.write('WAVEfmt ',8);wave.writeUInt32LE(16,16);
wave.writeUInt16LE(1,20);wave.writeUInt16LE(1,22);wave.writeUInt32LE(rate,24);wave.writeUInt32LE(2*rate,28);
wave.writeUInt16LE(2,32);wave.writeUInt16LE(16,34);wave.write('data',36);wave.writeUInt32LE(n*2,40);
for(let i=0;i<n;i++){
  const t=i/rate;
  const partial=(f,decay)=>Math.sin(2*Math.PI*f*t)*Math.exp(-decay*t);
  const sample=.33*partial(740,3.5)+.105*partial(1480,4.6)+.055*partial(2222,7.2)+.03*partial(3320,12);
  wave.writeInt16LE(Math.round(32767*sample*Math.min(1,t/.012,(n-1-i)/1500)),44+i*2);
}
save('bell.wav',wave);

const versionFile=readFileSync('version.h','utf8');
const version=['MAJOR','MINOR','PATCH'].map(key=>{
  const n=versionFile.match(new RegExp('^#define SV_'+key+' ([0-9]+)$','m'))?.[1];
  if (!n || +n>65535 || String(+n)!==n) throw new Error('Invalid version.h');
  return n;
}).join('.');
save('santos.manifest',readFileSync('santos.manifest','utf8').replace('@VERSION@',version));
save('version.txt',version+'\n');
