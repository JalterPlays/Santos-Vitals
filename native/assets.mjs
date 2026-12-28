// Generate the HUD resource atlas and alert bell.
import './design.mjs';
import {writeFileSync,readFileSync,mkdirSync} from 'node:fs';
mkdirSync('build',{recursive:true});
const save=(name,b)=>writeFileSync('build/'+name,b);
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
// Short non-musical notification sounds. The water drop is a single frequency sweep.
for(const [name,length,make] of [
  ['drop',.82,t=>.55*Math.sin(2*Math.PI*(510*t+1370*t*t))*Math.exp(-8*t)],
  ['wood',.64,t=>(.48*Math.sin(2*Math.PI*430*t)+.22*Math.sin(2*Math.PI*1087*t))*Math.exp(-13*t)],
  ['ping',1.15,t=>(.39*Math.sin(2*Math.PI*1100*t)+.12*Math.sin(2*Math.PI*1810*t))*Math.exp(-5.8*t)]
]){
  const samples=Math.round(length*rate);
  const data=Buffer.alloc(44+samples*2);
  wave.copy(data,0,0,44);
  data.writeUInt32LE(data.length-8,4);data.writeUInt32LE(data.length-44,40);
  for(let i=0;i<samples;i++)data.writeInt16LE(Math.round(make(i/rate)*32767*Math.min(1,i/240,(samples-i)/640)),44+i*2);
  save(name+'.wav',data);
}

const versionFile=readFileSync('version.h','utf8');
const version=['MAJOR','MINOR','PATCH'].map(key=>{
  const n=versionFile.match(new RegExp('^#define SV_'+key+' ([0-9]+)$','m'))?.[1];
  if (!n || +n>65535 || String(+n)!==n) throw new Error('Invalid version.h');
  return n;
}).join('.');
save('santos.manifest',readFileSync('santos.manifest','utf8').replace('@VERSION@',version));
save('version.txt',version+'\n');
