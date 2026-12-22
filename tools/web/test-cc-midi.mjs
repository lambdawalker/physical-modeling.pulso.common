// SPDX-License-Identifier: MIT
import {auditionNote} from './test-note.cjs';
// Execute the real Wasm DSP and WAM processor in a minimal worklet harness.
// This complements, and does not replace, test.cjs's real browser check.
import fs from 'node:fs';
import path from 'node:path';
import {pathToFileURL} from 'node:url';
import assert from 'node:assert/strict';
const root=path.resolve(process.argv[2]);
const url=name=>pathToFileURL(path.join(root,name)).href;
globalThis.AudioWorkletNode=class{};
const sdk=await import(url('sdk/index.js'));
globalThis.AudioWorkletProcessor=class{constructor(){this.port={postMessage(){},close(){}};}};
globalThis.sampleRate=48000;globalThis.currentTime=0;
sdk.initializeWamEnv('2.0.0');sdk.initializeWamGroup('test','test');
const descriptor=JSON.parse(fs.readFileSync(path.join(root,'descriptor.json'))),id=descriptor.identifier;
for(const fn of ['getRingBuffer','getWamEventRingBuffer','getWamArrayRingBuffer','getWamParameter','getWamParameterInfo','getWamParameterInterpolator','getWamProcessor'])sdk[fn](id);
let Processor;globalThis.registerProcessor=(name,value)=>{assert.equal(name,id);Processor=value;};
await import(url('processor.js'));
const compiled=await WebAssembly.compile(fs.readFileSync(path.join(root,'engine.wasm')));
async function instance(instanceId){const p=new Processor({processorOptions:{moduleId:id,instanceId,groupId:'test',compiled}});await p.ready;p._initialize();p._initialized=true;return p;}

// The state comes from assignments performed through the real browser UI.
const state=JSON.parse(fs.readFileSync(0,'utf8'));
async function render(base,variation){
 const p=await instance('cc-'+base+'-'+variation);p._setState(state);
 p._onMidi({bytes:[0xb0,71,base]});p._onMidi({bytes:[0xb0,72,variation]});
 const note=auditionNote(descriptor.name);
 p._onMidi({bytes:[0x90,note,110]});
 const samples=[];
 for(let block=0;block<160;block++){
  const l=new Float32Array(128),r=new Float32Array(128);
  p._process(0,128,[],[[l,r]]);
  for(let i=0;i<128;i++){assert(Number.isFinite(l[i])&&Number.isFinite(r[i]));samples.push(l[i],r[i]);}
 }
 p.destroy();return samples;
}
const plain=await render(64,0),base=await render(100,0),variation=await render(64,127);
assert(plain.some(v=>Math.abs(v)>1e-6),'Audible reference');
assert(plain.some((v,i)=>Math.abs(v-base[i])>1e-6),'Assigned base CC changes rendered audio');
assert(plain.some((v,i)=>Math.abs(v-variation[i])>1e-6),'Assigned variation CC changes rendered audio');
console.log(JSON.stringify({product:descriptor.name,midiBaseAudio:true,midiVariationAudio:true}));
