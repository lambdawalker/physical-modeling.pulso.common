// SPDX-License-Identifier: MIT
// Regression check against a separately built/deployed prior browser engine.
import fs from 'node:fs';
import path from 'node:path';
import {pathToFileURL} from 'node:url';
import assert from 'node:assert/strict';
const roots=process.argv.slice(2,4).map(p=>path.resolve(p));
if(roots.length!==2)throw Error('Usage: node compare-engines.mjs old-directory new-directory');
const note=Number(process.argv[4]??60);
for(const rate of [44100,48000,96000]){
 const renders=[];
 for(const root of roots){
  const {default:create}=await import(pathToFileURL(path.join(root,'engine.js')));
  const e=await create({wasmBinary:fs.readFileSync(path.join(root,'engine.wasm'))});assert(e._pulso_init(rate));
  const data=new Float32Array(128*300*2);e._pulso_midi(144,note,100);
  for(let block=0;block<300;block++){
   if(block===30)e._pulso_midi(128,note,0);if(block===100)e._pulso_midi(144,note+2,80);
   e._pulso_render(128);
   for(let ch=0;ch<2;ch++){const ptr=e._pulso_output(ch)/4;data.set(e.HEAPF32.subarray(ptr,ptr+128),(block*2+ch)*128);}
  }
  renders.push(data);e._pulso_destroy();
 }
 assert.deepEqual(renders[0],renders[1],`Audio changed at ${rate} Hz`);
 console.log(`${rate} Hz: ${renders[0].length} bit-identical samples`);
}
