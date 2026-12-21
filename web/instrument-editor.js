// SPDX-License-Identifier: MIT
import {mountNativeEditor} from './native-editor.js';
import {mountPiano} from './piano.js';
import {createCCAssignment} from './cc-assignment.js';
import {createKnob,knobGroups} from './knob.js';
import pairs from './knob-pairs.js';
import {visibleParameters} from './parameter-ui.js';
import {bindControlSearch,matchControls} from './control-search.js';
import {mountStudio} from './studio-panel.js';
import {mountRecording} from './recording-panel.js';

// The product exports native catalog/actions; this shell owns layout and ergonomics.
export async function mountInstrument(plugin,root,options={},config={}){
 const product=config.product||plugin.descriptor.name,noun=config.noun||'instrument',plural=config.plural||noun+'s';
 const storageKey=config.storageKey||product.toLowerCase().replace(/[^a-z0-9-]/g,'-');
 const commands={select:0,count:1,preset:2,stepPreset:3,position:4,velocity:5,surface:6,audition:7,focus:8,reset:9,vibration:10,hands:11,orbit:12,zoom:13,pan:14,profile:20,learnTarget:71,visiblePanel:90,...config.actions};
 const title=noun.charAt(0).toUpperCase()+noun.slice(1);
 const builtinTabs=['All','Play','Body','Mix','Studio','Player','Microphones','Recording','FX','Room','Outputs','Inspect'];
 const tabs=config.tabs||builtinTabs;
 const styles=[],cleanup=[];
 try{
 for(const file of [...new Set(['instrument-controls.css','panels.css','instrument-editor.css','execution-editor.css',...(config.styles||[])])]){
  const link=document.createElement('link');link.rel='stylesheet';link.href=new URL(file,import.meta.url);styles.push(link);
  await new Promise((resolve,reject)=>{link.onload=resolve;link.onerror=()=>reject(Error('Could not load '+file));document.head.append(link);});
 }
 root.classList.add('pulso-instrument','pulso-product');
 root.dataset.product=product;
 root.innerHTML=`<header class="instrument-header"><strong class="wordmark"><span class="brand"></span> <span>▥</span></strong><div class="preset-picker"><button data-command="stepPreset" data-value="-1" aria-label="Previous drum preset">‹</button><select aria-label="Drum preset" class="drum-preset"></select><button data-command="stepPreset" data-value="1" aria-label="Next drum preset">›</button></div><button class="remove-drum" aria-label="Remove last drum">−</button><button class="add-drum" aria-label="Add drum">+</button><div class="slot-strip" role="group" aria-label="Drums"></div></header>
 <div class="instrument-workspace"><details class="stage-panel" open><summary>◈ <span>3D stage</span></summary><div class="stage-toolbar"><button data-group="Microphones">Mic</button><button data-group="FX">FX</button><button data-group="Studio">Model</button><button data-group="Outputs">I/O</button><button data-command="focus" class="focus-drum" aria-pressed="false">Focus drum</button><button data-command="reset" aria-label="Reset camera">↺</button></div><div class="stage-canvas"><canvas tabindex="0" aria-label="Playable 3D instrument"></canvas></div><div class="stage-caption">Middle-drag to orbit · Shift to pan · wheel to zoom</div><div class="camera"><button data-orbit="-30">Orbit left</button><button data-orbit="30">Orbit right</button><button data-zoom="1">Zoom in</button><button data-zoom="-1">Zoom out</button><button data-command="vibration">Vibration</button><button data-command="hands">Hands</button></div></details>
 <section class="controls-panel" aria-label="Sound controls"><div class="controls-heading"><h2>All</h2><span class="current-slot">DRUM 1</span><label class="search-label"><span class="sr-only">Find a parameter</span><input type="search" placeholder="Search knobs…" aria-label="Find a parameter"></label><button class="search-scope" aria-pressed="false">Current</button><button class="clear-search" aria-label="Clear knob search" disabled>×</button></div><div class="controls-scroll"><p class="learn-banner" hidden></p><p class="search-feedback" role="status" hidden></p><div class="knobs control-grid"></div><section class="studio-panel" aria-label="Studio" hidden></section><section class="studio-panel recording-panel" aria-label="Mic and FX" hidden></section><section class="studio-panel workbench-panel" aria-label="Instrument tools" hidden></section><div class="group-actions"></div></div></section></div>
 <nav class="instrument-tabs" aria-label="Control groups"></nav><div class="performance-row"><section class="aim-panel" aria-label="Audition surface"><select aria-label="Audition surface"><option value="1">Head</option><option value="2">Rim</option><option value="3">Shell</option></select><svg class="aim-map" viewBox="0 0 128 128" tabindex="0" role="group" aria-label="Audition position"><circle class="aim-head" cx="64" cy="63" r="63"/><path d="M64 0V128M0 64H128"/><circle class="aim-point" r="4"/></svg><output></output><button class="audition">Audition</button></section><section class="piano-dock" aria-label="Performance keyboard"><div class="piano-bar"><button class="octave-down" aria-label="Previous octave">− Octave</button><span>Ctrl-click key to edit · touch: hold</span><button class="octave-up" aria-label="Next octave">+ Octave</button><details><summary>Keyboard</summary><div class="piano-tools"><label>First MIDI note <input class="first-note" type="number" min="0" max="104" value="36"></label><label>Velocity <input class="velocity" type="number" min="1" max="127" value="100"></label></div></details></div><div class="piano"></div></section></div>
 <details class="playing-tips"><summary>Playing tips</summary><p>Hover the keyboard or scene to play. Ctrl-click a key, hold it on touch, or press Ctrl+Enter to edit its execution profile. Shift-drag a knob for variation. Ctrl+wheel changes its value; add Shift for variation. Type over knobs or tabs to search names and categories; Escape clears. Audition position is local; MIDI keys use their own profiles.</p></details>`;
 const abort=new AbortController(),on=(el,event,fn,opts={})=>el.addEventListener(event,fn,{...opts,signal:abort.signal}),$=s=>root.querySelector(s);
 cleanup.push(()=>abort.abort());
 $('.brand').textContent=product.toUpperCase();
 for(const [selector,label] of [['.preset-picker button:first-child',`Previous ${noun} preset`],['.drum-preset',`${title} preset`],['.preset-picker button:last-child',`Next ${noun} preset`],['.remove-drum',`Remove last ${noun}`],['.add-drum',`Add ${noun}`],['.slot-strip',plural]])$(selector).setAttribute('aria-label',label);
 for(const b of root.querySelectorAll('[data-command]'))if(commands[b.dataset.command]===null)b.hidden=true;
 $('.remove-drum').hidden=commands.count===null;$('.add-drum').hidden=commands.select===null;
 const node=plugin.audioNode,info=visibleParameters(await node.getParameterInfo(),await node.editorRequest('presentation')),entries=knobGroups(info,pairs),report=options.report||console.error;
 const banks=Array.from({length:4},()=>new Map());let values=[],view,keyboard,profiles,studio,recording,workbench,layout,category='All',all=false,stamp='',surfaceStamp='',ready=false;
 const surfaceOptions=()=>typeof config.surfaces==='function'?config.surfaces(layout):config.surfaces||[];
 const get=id=>values[id],refresh=()=>view?.editor._pulso_ui_layout(0);
 const action=(id,value=0,other=0)=>{if(id===null||id===undefined)return;view?.editor._pulso_ui_action(id,value,other);refresh();};
 const command=(name,value=0,other=0)=>action(commands[name],value,other);
 const cancel=bank=>{for(const list of bank.values())for(const w of list)w.cancel();bank.clear();};
 cleanup.push(()=>banks.forEach(cancel));
 const update=()=>{for(const bank of banks)for(const [id,list]of bank)for(const w of list)w.update(get(id));studio?.update();recording?.update();workbench?.update();};
 const set=(id,value)=>{const p=info[id];if(!p||!Number.isFinite(value))return;value=Math.max(p.minValue,Math.min(p.maxValue,value));if(p.discreteStep)value=p.minValue+Math.round((value-p.minValue)/p.discreteStep)*p.discreteStep;values[id]=value;view?.editor._pulso_ui_parameter(Number(id),value);update();refresh();node.setParameterValues({[id]:{id,value,normalized:false}}).catch(report);};
 const cc=createCCAssignment(root,{info,read:id=>view?.editor._pulso_ui_cc(Number(id))??-2,assign:async(id,cc)=>{view.editor._pulso_ui_assign_cc(Number(id),cc);await view.update();update();},report});
 function knob(id,bank=banks[0]){
  id=String(id);if(!info[id])return document.createElement('span');
  const register=(id,w)=>{if(!bank.has(id))bank.set(id,[]);bank.get(id).push(w);};
  const card=createKnob({id,depth:pairs[id],info,get,set,cc,register});card.querySelector('.knob-title').textContent=info[id].label.replace(/^(Drum|Slot|Pickup|Bell|Instrument) \d+ /,'');
  const choices=layout?.catalog.choices[id];if(choices){const label=document.createElement('output');label.className='choice-value';card.querySelector('.knob-readouts').append(label);register(id,{update(v){label.textContent=choices[Math.round(v??info[id].defaultValue)-info[id].minValue]||'';},cancel(){}});card.querySelector('.base-readout').hidden=true;}
  return card;
 }
 const studioPages={Studio:'Bodies',Player:'Player',Outputs:'Outputs',Inspect:'Inspect',...config.studioPages},recordingPages={Microphones:'Mics',FX:'Shape',Recording:'Strip',Room:'Space',Compare:'Compare',...config.recordingPages},workPages=config.workPages||[];
 function choose(name){if(name==='Execution'){command('profile',layout?.profileNote??(typeof config.defaultNote==='function'?config.defaultNote(layout):config.defaultNote)??36);return;}category=name;$('input[type=search]').value='';draw();}
 function draw(){
  if(!layout)return;const query=$('input[type=search]').value,searching=!!query.trim();
  const s=!searching&&studioPages[category],r=!searching&&recordingPages[category],w=!searching&&!!workbench&&workPages.includes(category);
  studio.setActive(!!s);if(s)studio.show(s);recording.setActive(!!r);if(r)recording.show(r);workbench?.setActive(!!w);if(w)workbench?.show(category);
  command('visiblePanel',w?2:r?1:0);const bank=$('.knobs');bank.hidden=!!(s||r||w);cancel(banks[0]);bank.replaceChildren();$('.group-actions').replaceChildren();
  let matches=[];
  if(!bank.hidden){
   if(searching)matches=matchControls({entries,info,query,categories:layout.catalog.categories,owners:layout.catalog.owners,slot:layout.slot,count:layout.count,all});
   else{const ids=category==='All'?[...new Set(Object.values(layout.catalog.groups).flat())]:layout.catalog.groups[category]||[],depths=new Set(Object.values(pairs).map(String));matches=[...new Set(ids.map(String))].filter(id=>info[id]&&!depths.has(id)).map(id=>({id}));}
   for(const {id}of matches){const card=knob(id);if(searching&&all&&layout.catalog.owners[id]){const own=layout.catalog.owners[id],sup=document.createElement('sup');sup.className='knob-slot';sup.textContent=`${own.slot+1}${own.mic?' · '+own.mic:''}`;sup.title=`${own.label||title+' '+(own.slot+1)}${own.mic?' / Mic '+own.mic:''}`;card.querySelector('.knob-title').append(sup);}bank.append(card);}
  }
  $('.controls-heading h2').textContent=searching?'Search':category;$('.clear-search').disabled=!query;$('.search-scope').textContent=all?'All slots':'Current';$('.search-scope').setAttribute('aria-pressed',String(all));$('.search-scope').setAttribute('aria-label',all?`Search all ${plural} and microphones`:`Search current ${noun} and microphones`);
  $('.search-feedback').hidden=!searching;$('.search-feedback').textContent=`${matches.length} controls · ${all?`all active ${plural}`:`current ${noun}`}`;
  for(const b of $('.instrument-tabs').children)b.setAttribute('aria-pressed',String(!searching&&b.textContent===category));update();
 }
 for(const name of tabs){const b=document.createElement('button');b.textContent=name;on(b,'click',()=>choose(name));$('.instrument-tabs').append(b);}
 const panelOptions=bank=>({info,get,set,knob:id=>knob(id,bank),clearKnobs:()=>cancel(bank),action,choose,editor:()=>view.editor,report,noun,choices:()=>layout?.catalog.choices||{}});
 studio=mountStudio($('.studio-panel'),{...panelOptions(banks[1]),request:(...args)=>node.editorRequest(...args),refresh:()=>view.update(),bodyLinks:[[`${title} construction`,'Body']],contactLinks:[['Edit execution profile','Execution']],contactTitle:'Execution',contactText:'Playing motion and contact belong to each key’s execution profile. Construction and material settings belong to the instrument.',...config.studio});
 cleanup.push(()=>studio.dispose());recording=mountRecording($('.recording-panel'),panelOptions(banks[2]));cleanup.push(()=>recording.dispose());workbench=config.mountWorkbench?.($('.workbench-panel'),panelOptions(banks[3]));cleanup.push(()=>workbench?.dispose());
 const searchDispose=bindControlSearch({root,input:$('input[type=search]'),clear:$('.clear-search'),scope:$('.search-scope'),areas:[$('.controls-panel'),$('.instrument-tabs')],redraw:draw,getAll:()=>all,setAll:v=>all=v,pairs,info,get,set});
 cleanup.push(searchDispose);
 const portrait=matchMedia('(max-width:900px) and (orientation:portrait)');let landscape=null,cameraReady=false,inPortrait=portrait.matches,restoring=false,cameraTimer,cameraStamp='';
 cleanup.push(()=>clearTimeout(cameraTimer));
 const valid=c=>c&&['yaw','pitch','zoom','x','y'].every(k=>Number.isFinite(c[k]))&&typeof c.focus==='boolean';
 function restore(c){if(!valid(c))return;restoring=true;command('orbit',c.yaw,c.pitch);command('zoom',c.zoom,+c.focus);command('pan',c.x,c.y);restoring=false;}
 function focusPortrait(){restore(landscape);if(!layout.camera?.focus)command('focus');}
 function saveCamera(){if(cameraStamp)try{localStorage.setItem(storageKey+'-camera-v1',cameraStamp);}catch{}}
 function remember(){if(!cameraReady||restoring||!valid(layout?.camera))return;if(!inPortrait)landscape={...layout.camera};const next=JSON.stringify({landscape,portrait:inPortrait?layout.camera:null});if(next===cameraStamp)return;cameraStamp=next;clearTimeout(cameraTimer);cameraTimer=setTimeout(saveCamera,200);}
 function receive(next){
  layout=next;profiles?.receive(next);studio.update(next.studio,next.slot,next.count);recording.update(next.recording,next.slot);workbench?.update(next.work,next.slot,next.count);remember();
  $('.current-slot').textContent=`${title.toUpperCase()} ${next.slot+1}`;$('.focus-drum').setAttribute('aria-pressed',String(!!next.camera?.focus));$('.focus-drum').textContent=next.camera?.focus?'Show kit':`Focus ${noun}`;$('.remove-drum').disabled=next.count<=1;$('.add-drum').disabled=next.count>=next.max;
  const key=`${next.slot}:${next.count}:${next.profile}`;
  if(key!==stamp){stamp=key;$('.drum-preset').replaceChildren(...next.catalog.profiles.map(p=>new Option(p.name,String(p.id))));$('.drum-preset').value=next.profile;const strip=$('.slot-strip');strip.replaceChildren();for(let i=0;i<next.count;i++){const b=document.createElement('button');b.textContent=String(i+1).padStart(2,'0');b.setAttribute('aria-label',`Select ${noun} ${i+1}`);b.setAttribute('aria-pressed',String(i===next.slot));on(b,'click',()=>command('select',i));strip.append(b);}if(ready)draw();}
  const a=next.aim,surfaces=surfaceOptions(),hasAim=!!a&&surfaces.length>0;$('.aim-panel').hidden=!hasAim;$('.performance-row').classList.toggle('without-aim',!hasAim);if(hasAim){const select=$('.aim-panel select'),signature=JSON.stringify(surfaces);if(signature!==surfaceStamp){surfaceStamp=signature;select.replaceChildren(...surfaces.map(s=>new Option(s.label,s.id)));}select.value=a.face;$('.aim-point').setAttribute('cx',a.x);$('.aim-point').setAttribute('cy',127-a.y);$('.aim-head').style.display=(a.round??surfaces.find(s=>s.id==a.face)?.round)?'':'none';$('.aim-panel output').textContent=`X ${a.x} · Y ${a.y}`;}const learn=next.work?.learn??-1;$('.learn-banner').hidden=learn===-1;$('.learn-banner').textContent=learn===-2?'Choose a knob, then move a MIDI controller.':'Move a MIDI controller to assign the selected knob.';
 }
 view=await mountNativeEditor(plugin,$('canvas'),{...options,sceneOnly:true,onLayout:receive,onSnapshot:snapshot=>{values=snapshot;refresh();update();keyboard?.update();},onMidi:(s,k,v)=>{keyboard?.midi(s,k,v);options.onMidi?.(s,k,v);}});
 cleanup.push(()=>view.dispose());keyboard=mountPiano(root,view,plugin.descriptor.name,{configureOnKey:true});cleanup.push(()=>keyboard.dispose());profiles=config.mountExecution?.(root,view,()=>keyboard.release());cleanup.push(()=>profiles?.dispose());view.editor._pulso_ui_layout(1);ready=true;draw();
 let saved;try{saved=JSON.parse(localStorage.getItem(storageKey+'-camera-v1'));}catch{}landscape=valid(saved?.landscape)?saved.landscape:layout.camera;if(inPortrait&&!valid(saved?.portrait))focusPortrait();else restore(inPortrait?saved.portrait:landscape);cameraReady=true;
 on(portrait,'change',()=>{const next=portrait.matches;if(next===inPortrait)return;if(next)landscape={...layout.camera};inPortrait=next;if(next)focusPortrait();else restore(landscape);remember();});
 const resize=new ResizeObserver(()=>{const box=$('.stage-canvas'),canvas=$('canvas'),ratio=view.editor._pulso_ui_scene_width()/Math.max(1,view.editor._pulso_ui_scene_height());canvas.style.width=Math.max(box.clientWidth,box.clientHeight*ratio)+'px';});resize.observe($('.stage-canvas'));
 cleanup.push(()=>resize.disconnect());
 on($('.stage-panel'),'toggle',()=>{root.classList.toggle('stage-collapsed',!$('.stage-panel').open);view.setSceneVisible($('.stage-panel').open);try{localStorage.setItem(storageKey+'-stage-collapsed',String(!$('.stage-panel').open));}catch{}});try{if(localStorage.getItem(storageKey+'-stage-collapsed')==='true')$('.stage-panel').open=false;}catch{}
 for(const b of root.querySelectorAll('[data-command]'))on(b,'click',()=>command(b.dataset.command,Number(b.dataset.value)||0));for(const b of root.querySelectorAll('[data-group]'))on(b,'click',()=>choose(b.dataset.group));on($('.drum-preset'),'change',e=>command('preset',Number(e.target.value)));on($('.remove-drum'),'click',()=>command('count',layout.count-1));on($('.add-drum'),'click',()=>command('select',layout.count));
 for(const b of root.querySelectorAll('[data-orbit],[data-zoom]'))on(b,'click',()=>{const e=view.editor,x=e._pulso_ui_scene_x()+e._pulso_ui_scene_width()/2,y=e._pulso_ui_scene_y()+e._pulso_ui_scene_height()/2,scale=view.logicalWidth/1120;if(b.dataset.orbit){e._pulso_ui_mouse(x*scale,y*scale,3,1,0);e._pulso_ui_motion((x+Number(b.dataset.orbit))*scale,y*scale,0);e._pulso_ui_mouse((x+Number(b.dataset.orbit))*scale,y*scale,3,0,0);}else e._pulso_ui_scroll(x*scale,y*scale,0,Number(b.dataset.zoom),0);refresh();});
 on($('.controls-panel'),'pointerdown',e=>{if(layout.work?.learn!==-2)return;const card=e.target.closest('.knob');if(!card)return;const id=Number(e.target.closest('[data-parameter]')?.dataset.parameter||card.dataset.base);if(view.editor._pulso_ui_cc(id)===-2)return;e.preventDefault();e.stopImmediatePropagation();command('learnTarget',id);},{capture:true});
 on($('.aim-panel select'),'change',e=>command('surface',Number(e.target.value)));on($('.audition'),'click',()=>command('audition'));const map=$('.aim-map');let pointer=null;const place=e=>{const r=map.getBoundingClientRect();command('position',127*(e.clientX-r.left)/r.width,127*(1-(e.clientY-r.top)/r.height));};
 on(map,'pointerdown',e=>{if(e.button)return;e.preventDefault();pointer=e.pointerId;map.setPointerCapture(pointer);place(e);});on(map,'pointermove',e=>{if(e.pointerId===pointer)place(e);});for(const ev of ['pointerup','pointercancel','lostpointercapture'])on(map,ev,()=>pointer=null);on(map,'contextmenu',e=>{e.preventDefault();command('audition');});on(map,'keydown',e=>{if(e.key===' '||e.key==='Enter'){e.preventDefault();command('audition');}else if(e.key.startsWith('Arrow')){e.preventDefault();command('position',layout.aim.x+(e.key==='ArrowRight'?1:e.key==='ArrowLeft'?-1:0),layout.aim.y+(e.key==='ArrowUp'?1:e.key==='ArrowDown'?-1:0));}});
 on(window,'blur',()=>keyboard.release());
 on(window,'pagehide',saveCamera);
 return {...view,releasePerformance(){view.releaseKeyboard();keyboard.release();},dispose(){remember();saveCamera();ready=false;cameraReady=false;clearTimeout(cameraTimer);resize.disconnect();profiles?.dispose();studio.dispose();recording.dispose();workbench?.dispose();searchDispose();keyboard.dispose();abort.abort();for(const bank of banks)cancel(bank);view.dispose();styles.forEach(s=>s.remove());root.replaceChildren();root.classList.remove('pulso-instrument','pulso-product');delete root.dataset.product;}};
 }catch(error){for(const dispose of cleanup.reverse())try{dispose();}catch{}styles.forEach(s=>s.remove());root.replaceChildren();root.classList.remove('pulso-instrument','pulso-product');delete root.dataset.product;throw error;}
}


export default mountInstrument;
