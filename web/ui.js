// SPDX-License-Identifier: MIT
import {visibleParameters} from './parameter-ui.js';
export async function createGui(plugin) {
    const host=document.createElement('div'),root=host.attachShadow({mode:'open'});host.tabIndex=0;
    root.innerHTML=`<style>
    :host{display:block;color:#f4f0e8;background:#181b20;font:15px system-ui;border-radius:20px;padding:24px;max-width:1000px}
    h1{font-size:34px;margin:0}p{color:#b5bec9}button,input,select{font:inherit}button,select,input[type=search]{background:#292f38;color:inherit;border:1px solid #536071;border-radius:8px;padding:10px}button{cursor:pointer}button:focus-visible,input:focus-visible{outline:3px solid #ffb86c}
    .bar{display:flex;flex-wrap:wrap;gap:10px;margin:18px 0}.keys{display:flex;gap:4px;overflow:auto;padding:8px 0}.keys button{min-width:44px;height:110px;background:#eee9dd;color:#171b20;touch-action:none}.keys button.active{background:#ffb86c}
    .controls{display:grid;grid-template-columns:repeat(auto-fit,minmax(220px,1fr));gap:12px;max-height:480px;overflow:auto}.control{background:#242a32;padding:12px;border-radius:10px}label{display:block;margin-bottom:8px}input[type=range]{width:100%;accent-color:#ffb86c}input[type=number]{width:90px;background:#181b20;color:inherit;border:1px solid #536071;border-radius:6px;padding:5px}.status{min-height:1.5em}
    </style><h1></h1><p>Physical modeling percussion · Pulso</p>
    <div class=bar><button id=panic>Stop all sound</button><button id=save>Save preset</button><button id=load>Load preset</button><input id=file type=file accept=.json hidden><button id=midi>Connect MIDI</button><select id=octave aria-label="Keyboard starting note"></select></div>
    <div class=keys aria-label="Playable keyboard"></div><p>Play with touch or A W S E D F T G Y H U J K. Change the starting note to reach other gestures.</p>
    <div class=status role=status></div><div class=bar><input id=search type=search placeholder="Find a control" aria-label="Find a control"></div><div class=controls></div>`;
    root.querySelector('h1').textContent=plugin.descriptor.name;
    const node=plugin.audioNode,context=plugin.audioContext;
    const abort=new AbortController(),on=(el,type,fn)=>el.addEventListener(type,fn,{signal:abort.signal});
    const status=root.querySelector('.status');
    const report=e=>{status.textContent=e.message||String(e);};
    const midi=(bytes)=>node.scheduleEvents({type:'wam-midi',time:context.currentTime+.005,data:{bytes}});
    const held=new Map();let midiAccess;let controlsAbort=new AbortController();
    function stop(){held.clear();node.clearEvents();for(let ch=0;ch<16;ch++)midi([0xb0|ch,120,0]);root.querySelectorAll('.active').forEach(x=>x.classList.remove('active'));}
    on(root.querySelector('#panic'),'click',stop);
    const octave=root.querySelector('#octave');
    for(let note=0;note<=108;note+=12){const o=new Option('Notes '+note+'–'+(note+12),String(note));octave.add(o);}
    octave.value=['Foundry','Madera'].includes(plugin.descriptor.name)?'60':'36';
    const letters='awsedftgyhujk';
    function press(index,key){if(held.has(key))return;const note=Number(octave.value)+index;held.set(key,note);midi([0x90,note,100]);root.querySelectorAll('.keys button')[index]?.classList.add('active');}
    function release(key){const note=held.get(key);if(note===undefined)return;held.delete(key);midi([0x80,note,0]);root.querySelectorAll('.keys button')[note-Number(octave.value)]?.classList.remove('active');}
    function keyboard(){stop();const keys=root.querySelector('.keys');keys.replaceChildren();for(let i=0;i<13;i++){const b=document.createElement('button');b.textContent=String(Number(octave.value)+i);b.setAttribute('aria-label','Play MIDI note '+b.textContent);on(b,'pointerdown',e=>{b.setPointerCapture(e.pointerId);press(i,'p'+e.pointerId);});for(const event of ['pointerup','pointercancel','lostpointercapture'])on(b,event,e=>release('p'+e.pointerId));keys.append(b);}}
    on(octave,'change',keyboard);keyboard();
    on(host,'keydown',e=>{if(e.repeat||e.ctrlKey||e.metaKey||e.altKey||['INPUT','SELECT','TEXTAREA'].includes(e.composedPath()[0]?.tagName))return;const i=letters.indexOf(e.key.toLowerCase());if(i>=0){e.preventDefault();press(i,e.code);}});
    on(window,'keyup',e=>release(e.code));on(window,'blur',stop);
    on(document,'visibilitychange',()=>{if(document.hidden)stop();});
    on(root.querySelector('#save'),'click',async()=>{try{const state=await node.getState();const url=URL.createObjectURL(new Blob([JSON.stringify(state,null,2)],{type:'application/json'}));const a=document.createElement('a');a.href=url;a.download=plugin.descriptor.name+'-'+plugin.descriptor.version+'.json';a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);}catch(e){report(e);}});
    on(root.querySelector('#load'),'click',()=>root.querySelector('#file').click());
    on(root.querySelector('#file'),'change',async e=>{try{const file=e.target.files[0];if(!file)return;if(file.size>2000000)throw Error('Preset is too large');const state=JSON.parse(await file.text());if(state.schema!==1||state.product!==plugin.descriptor.identifier)throw Error('Choose a preset for this instrument version');stop();await node.setState(state);await controls();status.textContent='Preset loaded';}catch(e){report(e);}});
    const attach=()=>{for(const input of midiAccess.inputs.values())input.onmidimessage=e=>midi(Array.from(e.data));};
    on(root.querySelector('#midi'),'click',async()=>{try{if(!navigator.requestMIDIAccess)throw Error('Hardware MIDI is unavailable in this browser. Use the keyboard above.');midiAccess=await navigator.requestMIDIAccess({sysex:false});attach();midiAccess.onstatechange=()=>{stop();attach();};status.textContent='MIDI connected';}catch(e){report(e);}});
    let info=visibleParameters(await node.getParameterInfo(),await node.editorRequest('presentation')),values=await node.getParameterValues(false);
    async function controls(){values=await node.getParameterValues(false);draw();}
    function draw(){controlsAbort.abort();controlsAbort=new AbortController();const list=root.querySelector('.controls'),query=root.querySelector('#search').value.toLowerCase();list.replaceChildren();let count=0;for(const [id,p] of Object.entries(info)){if(!p.label.toLowerCase().includes(query))continue;if(++count>80)continue;const box=document.createElement('div');box.className='control';const label=document.createElement('label');label.textContent=p.label;const range=document.createElement('input'),number=document.createElement('input');range.type='range';number.type='number';for(const input of [range,number]){input.min=p.minValue;input.max=p.maxValue;input.step=p.discreteStep||'any';input.value=values[id].value;input.setAttribute('aria-label',p.label);input.addEventListener('input',()=>{const value=input.valueAsNumber;if(!Number.isFinite(value))return;range.value=number.value=String(value);values[id].value=value;node.setParameterValues({[id]:{id,value,normalized:false}}).catch(report);},{signal:controlsAbort.signal});}box.append(label,range,number,document.createTextNode(' '+p.units));list.append(box);}status.textContent='Showing '+Math.min(count,80)+' of '+count+' matching controls. Search to narrow the list.';}
    on(root.querySelector('#search'),'input',draw);draw();
    host.dispose=()=>{stop();abort.abort();controlsAbort.abort();if(midiAccess){midiAccess.onstatechange=null;for(const input of midiAccess.inputs.values())input.onmidimessage=null;}};
    return host;
}
