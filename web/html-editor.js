// SPDX-License-Identifier: MIT
import {createCCAssignment} from './cc-assignment.js';
import knobPairs from './knob-pairs.js';
import {knobGroups,createKnob} from './knob.js';
import {mountNativeEditor} from './native-editor.js';
export async function mountHtmlEditor(plugin,root,options={}){
 root.innerHTML=`<div class="web-layout"><details class="stage-panel" open><summary>3D instrument <span>Tap to play · fold to focus on controls</span></summary><canvas tabindex="0" aria-label="Playable 3D instrument"></canvas><p class="stage-help">Tap to play. Middle-drag to orbit; scroll to zoom.</p><details class="camera-settings"><summary>Camera</summary><div class="camera"><button data-orbit="-40">Orbit left</button><button data-orbit="40">Orbit right</button><button data-zoom="1">Zoom in</button><button data-zoom="-1">Zoom out</button></div></details></details><section class="controls-panel"><nav aria-label="Control groups"></nav><label class="search-label"><span>Find a parameter</span><input type="search" placeholder="Tuning, decay, microphone…"></label><div class="knobs"></div><div class="paging"><button class="previous">Previous</button><span></span><button class="next">Next</button></div></section></div><section class="piano-dock" aria-label="Performance keyboard"><div class="piano-bar"><button class="octave-down" aria-label="Previous octave">− Octave</button><span>Play</span><button class="octave-up" aria-label="Next octave">+ Octave</button><details><summary>Keyboard settings</summary><div class="piano-tools"><label>First MIDI note <input class="first-note" type="number" min="0" max="104" step="1" value="36"></label><label>Velocity <input class="velocity" type="number" min="1" max="127" value="100"></label></div></details></div><div class="piano" aria-label="Piano keyboard"></div></section><details class="experimental"><summary>Playing tips and preview details</summary><p>Amber center: value. Teal ring: variation. Drag vertically or tap a readout to type. Tap either CC badge to assign a controller.</p><p>HTML / WebGL preview. All exposed sound parameters are searchable; enum values use numeric IDs. Native profile pickers, pattern editing and kit Library remain in Native UI. Preset files are shared by both views.</p></details>`;
 const node=plugin.audioNode,info=await node.getParameterInfo(),entries=knobGroups(info,knobPairs),abort=new AbortController();
 const on=(el,type,fn)=>el.addEventListener(type,fn,{signal:abort.signal});
 let values=[],page=0,category='Play',widgets=new Map(),view;
 const phone=matchMedia('(max-width:600px) and (orientation:portrait)');
 const cc=createCCAssignment(root,{info,read:id=>view?.editor._pulso_ui_cc(Number(id))??-2,assign:async(id,number)=>{view.editor._pulso_ui_assign_cc(Number(id),number);await view.update();updateWidgets();},report:options.report});
 const groups={Play:/tuning|decay|output|gesture|pressure|strike|position|hardness|grip/i,Body:/body|shell|skin|head|material|thickness|stiffness|profile|length|depth|width|wear|tension/i,Player:/stick|mallet|hand|finger|rebound|force|velocity|variation/i,'Mics / FX':/mic|pan|stereo|reverb|echo|delay|filter|compress|drive|space|room|gain|wet|dry/i,Mappings:/CC|mapping|key |note |channel|slot/i,All:/.*/};
 const bank=root.querySelector('.knobs'),search=root.querySelector('input[type=search]'),nav=root.querySelector('nav');
 const updateWidgets=()=>{for(const [id,w]of widgets)w.update(values[id]);};
 const set=(id,value)=>{const p=info[id];if(!Number.isFinite(value))return;value=Math.min(p.maxValue,Math.max(p.minValue,value));if(p.discreteStep)value=Math.round(value);values[id]=value;updateWidgets();node.setParameterValues({[id]:{id,value,normalized:false}}).catch(options.report);};
 function draw(){
  const query=search.value.toLowerCase(),matches=entries.filter(({id,depth})=>[id,depth].filter(Boolean).some(key=>query?info[key].label.toLowerCase().includes(query):groups[category].test(info[key].label)));
  const size=phone.matches?4:12,pages=Math.max(1,Math.ceil(matches.length/size));page=Math.min(page,pages-1);bank.replaceChildren();widgets.clear();
  for(const {id,depth}of matches.slice(page*size,page*size+size))bank.append(createKnob({id,depth,info,cc,get:id=>values[id],set,register:(id,w)=>widgets.set(id,w)}));
  root.querySelector('.paging span').textContent=`${page+1} / ${pages} · ${matches.length} controls`;
  root.querySelector('.previous').disabled=page===0;root.querySelector('.next').disabled=page+1===pages;
  for(const b of nav.children)b.setAttribute('aria-pressed',String(b.textContent===category));updateWidgets();
 }
 for(const name of Object.keys(groups)){const b=document.createElement('button');b.textContent=name;on(b,'click',()=>{category=name;page=0;search.value='';draw();});nav.append(b);}
 on(phone,'change',()=>{page=0;draw();});
 on(search,'input',()=>{page=0;draw();});on(root.querySelector('.previous'),'click',()=>{page--;draw();});on(root.querySelector('.next'),'click',()=>{page++;draw();});
 view=await mountNativeEditor(plugin,root.querySelector('canvas'),{...options,sceneOnly:true,onSnapshot:snapshot=>{values=snapshot;updateWidgets();}});draw();
 for(const button of root.querySelectorAll('[data-orbit],[data-zoom]'))on(button,'click',()=>{const e=view.editor,scale=view.logicalWidth/1120,x=(e._pulso_ui_scene_x()+e._pulso_ui_scene_width()/2)*scale,y=(e._pulso_ui_scene_y()+e._pulso_ui_scene_height()/2)*scale;if(button.dataset.orbit){e._pulso_ui_mouse(x,y,3,1,0);e._pulso_ui_motion(x+Number(button.dataset.orbit),y,0);e._pulso_ui_mouse(x+Number(button.dataset.orbit),y,3,0,0);}else e._pulso_ui_scroll(x,y,0,Number(button.dataset.zoom),0);});
 const active=new Map(),piano=root.querySelector('.piano'),first=root.querySelector('.first-note');
 first.value=['Foundry','Madera'].includes(plugin.descriptor.name)?60:36;
 const release=()=>{for(const note of active.values())view.midi(0x80,note,0);active.clear();for(const key of piano.children)key.classList.remove('held');};
 function keys(){release();piano.replaceChildren();const begin=Math.max(0,Math.min(104,Math.round(Number(first.value)||0)));first.value=begin;const names=['C','C♯','D','D♯','E','F','F♯','G','G♯','A','A♯','B'];for(let note=begin;note<begin+24;note++){const button=document.createElement('button');button.className=[1,3,6,8,10].includes(note%12)?'black':'white';button.textContent=names[note%12]+(Math.floor(note/12)-1);button.setAttribute('aria-label',`Play ${button.textContent}, MIDI ${note}`);button.onpointerdown=e=>{e.preventDefault();button.setPointerCapture(e.pointerId);active.set(e.pointerId,note);button.classList.add('held');view.midi(0x90,note,Math.max(1,Math.min(127,Math.round(Number(root.querySelector('.velocity').value))||100)));};button.onpointerup=button.onpointercancel=button.onlostpointercapture=e=>{if(active.has(e.pointerId)){view.midi(0x80,note,0);active.delete(e.pointerId);button.classList.remove('held');}};button.onkeydown=e=>{if(!e.repeat&&[' ','Enter'].includes(e.key)){e.preventDefault();view.midi(0x90,note,100);}};button.onkeyup=e=>{if([' ','Enter'].includes(e.key))view.midi(0x80,note,0);};piano.append(button);}}
 keys();on(first,'change',keys);
 for(const [selector,delta]of [['.octave-down',-12],['.octave-up',12]])on(root.querySelector(selector),'click',()=>{first.value=Number(first.value)+delta;keys();});
 on(root,'focusin',e=>{if(e.target.matches('input'))root.classList.add(e.target.closest('.piano-dock')?'keyboard-edit':'typing');});
 on(root,'focusout',()=>root.classList.remove('typing','keyboard-edit'));
 on(window,'blur',()=>{release();for(const w of widgets.values())w.cancel();});on(document,'visibilitychange',()=>{if(document.hidden)release();});
 return {...view,dispose(){release();abort.abort();view.dispose();root.replaceChildren();}};
}
