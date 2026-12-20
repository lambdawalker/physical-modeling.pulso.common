// SPDX-License-Identifier: MIT
import {mountNativeEditor} from './native-editor.js';
export async function mountHtmlEditor(plugin,root,options={}){
 root.innerHTML=`<div class="web-layout"><section class="stage-panel"><canvas tabindex="0" aria-label="Playable 3D instrument"></canvas><p>Tap a surface to play. Middle-drag to orbit; scroll to zoom. Focus the stage for native typing shortcuts.</p><div class="camera"><button data-orbit="-40">Orbit left</button><button data-orbit="40">Orbit right</button><button data-zoom="1">Zoom in</button><button data-zoom="-1">Zoom out</button></div></section><section class="controls-panel"><nav aria-label="Control groups"></nav><label>Find a parameter <input type="search" placeholder="Tuning, decay, microphone…"></label><div class="knobs"></div><div class="paging"><button class="previous">Previous</button><span></span><button class="next">Next</button></div></section></div><div class="piano-tools"><label>First MIDI note <input class="first-note" type="number" min="0" max="104" step="1" value="36"></label><label>Velocity <input class="velocity" type="number" min="1" max="127" value="100"></label></div><div class="piano" aria-label="Piano keyboard"></div><p class="experimental">HTML / WebGL preview. All exposed sound parameters are searchable; enum values use numeric IDs. Native profile pickers, pattern editing and kit Library remain in Native UI. Preset files are shared by both views.</p>`;
 const node=plugin.audioNode,info=await node.getParameterInfo(),entries=Object.entries(info),abort=new AbortController();
 const on=(el,type,fn)=>el.addEventListener(type,fn,{signal:abort.signal});
 let values=[],page=0,category='Play',widgets=new Map(),view;
 const groups={Play:/tuning|decay|output|gesture|pressure|strike|position|hardness|grip/i,Body:/body|shell|skin|head|material|thickness|stiffness|profile|length|depth|width|wear|tension/i,Player:/stick|mallet|hand|finger|rebound|force|velocity|variation/i,'Mics / FX':/mic|pan|stereo|reverb|echo|delay|filter|compress|drive|space|room|gain|wet|dry/i,Mappings:/CC|mapping|key |note |channel|slot/i,All:/.*/};
 const bank=root.querySelector('.knobs'),search=root.querySelector('input[type=search]'),nav=root.querySelector('nav');
 const updateWidgets=()=>{for(const [id,w]of widgets){if(document.activeElement!==w.input&&!w.dragging)w.input.value=Number(values[id]??info[id].defaultValue).toFixed(info[id].discreteStep?0:2);const t=((values[id]??info[id].defaultValue)-info[id].minValue)/(info[id].maxValue-info[id].minValue);w.dial.style.setProperty('--angle',`${-135+t*270}deg`);w.dial.setAttribute('aria-valuenow',values[id]??info[id].defaultValue);}};
 const set=(id,value)=>{const p=info[id];if(!Number.isFinite(value))return;value=Math.min(p.maxValue,Math.max(p.minValue,value));if(p.discreteStep)value=Math.round(value);values[id]=value;updateWidgets();node.setParameterValues({[id]:{id,value,normalized:false}}).catch(options.report);};
 function draw(){
  const query=search.value.toLowerCase(),matches=entries.filter(([,p])=>query?p.label.toLowerCase().includes(query):groups[category].test(p.label));
  const pages=Math.max(1,Math.ceil(matches.length/12));page=Math.min(page,pages-1);bank.replaceChildren();widgets.clear();
  for(const [id,p]of matches.slice(page*12,page*12+12)){
   const card=document.createElement('label');card.className='knob';
   const title=document.createElement('span');title.textContent=p.label;
   const dial=document.createElement('button');dial.type='button';dial.className='dial';dial.setAttribute('role','slider');dial.setAttribute('aria-label',p.label);dial.setAttribute('aria-valuemin',p.minValue);dial.setAttribute('aria-valuemax',p.maxValue);
   const input=document.createElement('input');input.type='number';input.min=p.minValue;input.max=p.maxValue;input.step=p.discreteStep||'any';input.setAttribute('aria-label',p.label+' value');input.dataset.parameter=id;
   const unit=document.createElement('small');unit.textContent=p.units||`${p.minValue} … ${p.maxValue}`;
   card.append(title,dial,input,unit);bank.append(card);const w={input,dial,dragging:false};widgets.set(id,w);
   let origin,start;
   dial.onpointerdown=e=>{e.preventDefault();w.dragging=true;origin=e.clientY;start=values[id];dial.setPointerCapture(e.pointerId);};
   dial.onpointermove=e=>{if(w.dragging)set(id,start+(origin-e.clientY)*(p.maxValue-p.minValue)/160);};
   dial.onpointerup=dial.onpointercancel=dial.onlostpointercapture=()=>w.dragging=false;
   dial.onkeydown=e=>{const step=p.discreteStep||(p.maxValue-p.minValue)/100;if(['ArrowUp','ArrowRight','ArrowDown','ArrowLeft','Home','End'].includes(e.key)){e.preventDefault();set(id,e.key==='Home'?p.minValue:e.key==='End'?p.maxValue:values[id]+(['ArrowUp','ArrowRight'].includes(e.key)?step:-step));}};
   input.onchange=()=>{set(id,input.valueAsNumber);updateWidgets();};
   input.onkeydown=e=>{if(e.key==='Enter')input.blur();if(e.key==='Escape'){input.value=values[id];input.blur();}};
  }
  root.querySelector('.paging span').textContent=`${page+1} / ${pages} · ${matches.length} parameters`;
  root.querySelector('.previous').disabled=page===0;root.querySelector('.next').disabled=page+1===pages;
  for(const b of nav.children)b.setAttribute('aria-pressed',String(b.textContent===category));updateWidgets();
 }
 for(const name of Object.keys(groups)){const b=document.createElement('button');b.textContent=name;on(b,'click',()=>{category=name;page=0;search.value='';draw();});nav.append(b);}
 on(search,'input',()=>{page=0;draw();});on(root.querySelector('.previous'),'click',()=>{page--;draw();});on(root.querySelector('.next'),'click',()=>{page++;draw();});
 view=await mountNativeEditor(plugin,root.querySelector('canvas'),{...options,sceneOnly:true,onSnapshot:snapshot=>{values=snapshot;updateWidgets();}});draw();
 for(const button of root.querySelectorAll('[data-orbit],[data-zoom]'))on(button,'click',()=>{const e=view.editor,scale=matchMedia('(max-width:700px)').matches?.75:1,x=(e._pulso_ui_scene_x()+e._pulso_ui_scene_width()/2)*scale,y=(e._pulso_ui_scene_y()+e._pulso_ui_scene_height()/2)*scale;if(button.dataset.orbit){e._pulso_ui_mouse(x,y,3,1,0);e._pulso_ui_motion(x+Number(button.dataset.orbit),y,0);e._pulso_ui_mouse(x+Number(button.dataset.orbit),y,3,0,0);}else e._pulso_ui_scroll(x,y,0,Number(button.dataset.zoom),0);});
 const active=new Map(),piano=root.querySelector('.piano'),first=root.querySelector('.first-note');
 first.value=['Foundry','Madera'].includes(plugin.descriptor.name)?60:36;
 const release=()=>{for(const note of active.values())view.midi(0x80,note,0);active.clear();for(const key of piano.children)key.classList.remove('held');};
 function keys(){release();piano.replaceChildren();const begin=Math.max(0,Math.min(104,Math.round(Number(first.value)||0)));first.value=begin;const names=['C','C♯','D','D♯','E','F','F♯','G','G♯','A','A♯','B'];for(let note=begin;note<begin+24;note++){const button=document.createElement('button');button.className=[1,3,6,8,10].includes(note%12)?'black':'white';button.textContent=names[note%12]+(Math.floor(note/12)-1);button.setAttribute('aria-label',`Play ${button.textContent}, MIDI ${note}`);button.onpointerdown=e=>{e.preventDefault();button.setPointerCapture(e.pointerId);active.set(e.pointerId,note);button.classList.add('held');view.midi(0x90,note,Math.max(1,Math.min(127,Math.round(Number(root.querySelector('.velocity').value))||100)));};button.onpointerup=button.onpointercancel=button.onlostpointercapture=e=>{if(active.has(e.pointerId)){view.midi(0x80,note,0);active.delete(e.pointerId);button.classList.remove('held');}};button.onkeydown=e=>{if(!e.repeat&&[' ','Enter'].includes(e.key)){e.preventDefault();view.midi(0x90,note,100);}};button.onkeyup=e=>{if([' ','Enter'].includes(e.key))view.midi(0x80,note,0);};piano.append(button);}}
 keys();on(first,'change',keys);on(window,'blur',release);on(document,'visibilitychange',()=>{if(document.hidden)release();});
 return {...view,dispose(){release();abort.abort();view.dispose();root.replaceChildren();}};
}
