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
const a=await instance('first'),b=await instance('second');
// A 3/4 bar, halfway through the next beat: convert to quarter-note position.
const transportCall=b.engine._pulso_transport;let observed;
b.engine._pulso_transport=(...args)=>{observed=args;};
b._onTransport({currentBar:2,currentBarStarted:-.25,tempo:120,timeSigNumerator:3,timeSigDenominator:4,playing:true});
b._process(0,1,[],[[new Float32Array(1),new Float32Array(1)]]);
assert.deepEqual(observed,[120,6.5,1]);b.engine._pulso_transport=transportCall;b.transport=null;
const state=a._getState(),keys=Object.keys(state.parameterValues);
// UI visibility must not remove hidden storage from WAM save/recall.
let presentationReply;
a.port.postMessage=message=>{if(message.pulsoReply===77)presentationReply=message;};
await a._onMessage({data:{pulsoRequest:true,id:77,kind:'presentation'}});
assert(presentationReply&&!presentationReply.error);
const presentation=presentationReply.result,{visibleParameters}=await import(url('parameter-ui.js'));
const visible=visibleParameters(a._parameterInfo,presentation);
assert(Object.keys(visible).length>0&&Object.keys(visible).length<keys.length);
for(const [id,metadata]of Object.entries(presentation)){
 if(metadata.hidden||metadata.readOnly)assert(!(id in visible));
 if(metadata.hidden&&!metadata.readOnly&&id in a._parameterInfo)assert(id in state.parameterValues);
}
assert.deepEqual(a._getState(),state);
const key=keys.find(id=>visible[id]&&visible[id].minValue<visible[id].maxValue);assert(key);
const info=visible[key];
const original=state.parameterValues[key].value,changed=original===info.minValue?info.maxValue:info.minValue;
a._setParameterValue({id:key,value:changed,normalized:false});
assert.equal(a._getParameterValues(false,[key])[key].value,changed);
assert.equal(b._getParameterValues(false,[key])[key].value,original);
a._setState(state);assert.equal(a._getParameterValues(false,[key])[key].value,original);
a._setParameterValue({id:key,value:NaN,normalized:false});assert.equal(a._getParameterValues(false,[key])[key].value,original);
const note=auditionNote(descriptor.name);
a.scheduleEvents({type:'wam-midi',time:32/48000,data:{bytes:[144,note,110]}});
const left=new Float32Array(128),right=new Float32Array(128),silent=new Float32Array(128),silentR=new Float32Array(128);
let peak=0,frames=[];
for(let block=0;block<200;block++){
    globalThis.currentTime=block*128/48000;
    assert(a.process([],[[left,right]],{}));assert(b.process([],[[silent,silentR]],{}));
    for(let i=0;i<128;i++){assert(Number.isFinite(left[i])&&Number.isFinite(right[i]));assert.equal(silent[i],0);assert.equal(silentR[i],0);if(block===0&&i<32)assert.equal(left[i],0);peak=Math.max(peak,Math.abs(left[i]),Math.abs(right[i]));frames.push(left[i],right[i]);}
}
assert(peak>1e-6);
if(process.argv[3])fs.writeFileSync(process.argv[3],Buffer.from(new Float32Array(frames).buffer));
a.destroy();b.destroy();console.log(JSON.stringify({product:descriptor.name,parameters:keys.length,peak,isolated:true,recalled:true,sampleAccurateMidi:true}));
