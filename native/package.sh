#!/usr/bin/env bash
# Build and test the same binary that will be checked into the release commit.
set -euo pipefail
cd "$(dirname "$0")/.."
bash native/test.sh
bash native/build.sh
node web/bundle.mjs
mkdir -p windows
cp native/build/SantosVitals.exe windows/SantosVitals.exe
chmod 644 windows/SantosVitals.exe
node --input-type=module <<'JS'
import fs from 'node:fs';
import crypto from 'node:crypto';
const tag='v'+fs.readFileSync('native/build/version.txt','utf8').trim();
const name='SantosVitals.exe';
const bytes=fs.readFileSync('windows/'+name);
const digest='sha256:'+crypto.createHash('sha256').update(bytes).digest('hex');
fs.writeFileSync('windows/manifest.json',JSON.stringify({tag,name,size:bytes.length,digest},null,2)+'\n');
JS
cat windows/manifest.json
