// Package the optional browser edition as one self-contained HTML file.
import fs from 'node:fs';
import {fileURLToPath} from 'node:url';
process.chdir(fileURLToPath(new URL('.',import.meta.url)));
const base='../native/';
const replaceFile=(name,type)=>'data:'+type+';base64,'+fs.readFileSync(base+name).toString('base64');
const html=fs.readFileSync('template.html','utf8')
  .replaceAll(/@png\(([\w-]+)\)/g,(_,name)=>replaceFile('build/hud/'+name+'.png','image/png'))
  .replaceAll(/@font\(([\w-]+)\)/g,(_,name)=>replaceFile('art/fonts/'+name+'.ttf','font/ttf'))
  .replaceAll('@bell',replaceFile('build/bell.wav','audio/wav'))
  .replaceAll('@version',fs.readFileSync(base+'build/version.txt','utf8').trim());
const licenses=['barlow','anton'].map(n=>fs.readFileSync(base+'art/fonts/'+n+'-LICENSE.txt','utf8')).join('\n');
fs.writeFileSync('index.html',html+'\n<!--\n'+licenses+'\n-->\n');
