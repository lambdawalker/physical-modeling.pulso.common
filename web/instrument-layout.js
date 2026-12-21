// SPDX-License-Identifier: MIT
// Shared instrument frame. Products supply content and native-owned slot data;
// panel geometry, collapse, splitters and persistence have one implementation.
import {icon} from './icons.js';
import {createButton} from './panel-ui.js';

const escape=value=>String(value).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const clamp=(value,min,max)=>Math.min(max,Math.max(min,value));
const finite=(value,fallback)=>Number.isFinite(Number(value))?Number(value):fallback;

export function slotBankMarkup({noun='instrument',plural='instruments'}={}){
 return `<div class="slot-bank"><button class="slots-back" aria-label="Previous ${escape(plural)}" title="Previous ${escape(plural)}">${icon('chevron_left')}</button><div class="slot-strip" role="group" aria-label="${escape(plural)}"></div><button class="slots-forward" aria-label="Next ${escape(plural)}" title="Next ${escape(plural)}">${icon('chevron_right')}</button></div>`;
}

const cameraControls=()=>`<button data-orbit="-30" aria-label="Orbit left" title="Orbit left">${icon('rotate_left')}<span>Orbit left</span></button><button data-orbit="30" aria-label="Orbit right" title="Orbit right">${icon('rotate_right')}<span>Orbit right</span></button><button data-zoom="1" aria-label="Zoom in" title="Zoom in">${icon('zoom_in')}<span>Zoom in</span></button><button data-zoom="-1" aria-label="Zoom out" title="Zoom out">${icon('zoom_out')}<span>Zoom out</span></button>`;

export function workspaceMarkup({modes='',actions='',tools='',camera=cameraControls(),heading='',content='',caption='',hint='Middle-drag to orbit · Shift to pan · wheel to zoom'}={}){
 return `<div class="instrument-workspace">
  <div class="stage-zone"><details class="stage-panel" open>
   <summary aria-label="Collapse 3D view" title="Collapse 3D view">${icon('deployed_code')}</summary>
   <div class="stage-modes">${modes}</div>
   <div class="stage-card"><div class="stage-actions">${actions}</div><div class="stage-tools">${tools}</div>
    <div class="stage-canvas"><canvas tabindex="0" aria-label="Playable 3D instrument"></canvas></div>
    <div class="stage-footer"><span>${escape(hint)}</span><span class="stage-caption">${escape(caption)}</span></div>
   </div><details class="camera-settings"><summary>Camera controls</summary><div class="camera">${camera}</div></details>
  </details><div class="portrait-dock-host"></div></div>
  <div class="width-divider" role="separator" tabindex="0" aria-label="Stage width" aria-orientation="vertical" aria-valuemin="30" aria-valuemax="65"></div>
  <section class="controls-panel" aria-label="Sound controls"><div class="controls-heading"><button class="stage-restore" aria-label="Expand 3D view" title="Expand 3D view">${icon('deployed_code')}</button>${heading}</div><div class="controls-scroll">${content}</div></section>
 </div><div class="height-divider" role="separator" tabindex="0" aria-label="Workspace height" aria-orientation="horizontal" aria-valuemin="280" aria-valuemax="900"></div>`;
}

export async function loadInstrumentLayoutStyles(){
 const link=document.createElement('link');link.rel='stylesheet';link.href=new URL('./instrument-layout.css',import.meta.url);
 await new Promise((resolve,reject)=>{link.onload=resolve;link.onerror=()=>{link.remove();reject(Error('Could not load instrument layout styles'));};document.head.append(link);});
 return ()=>link.remove();
}

export function mountInstrumentLayout(root,{storageKey,legacyKeys=[],onVisibilityChange=()=>{},onResize=()=>{}}={}){
 const abort=new AbortController(),on=(el,type,fn,options={})=>el.addEventListener(type,fn,{...options,signal:abort.signal}),$=s=>root.querySelector(s);
 const stage=$('.stage-panel'),workspace=$('.instrument-workspace'),strip=$('.slot-strip');
 let prefs={width:48,height:430,collapsed:false},slotsSignature='',selectSlot=()=>{},disposed=false,dock=null,dockVisible=true;
 const adjacent=matchMedia('(min-width:560px) and (max-width:900px) and (orientation:portrait)');
 const read=key=>{try{return JSON.parse(localStorage.getItem(key));}catch{return null;}};
 const stored=read(storageKey);let saved=stored;
 if(saved===null)for(const key of legacyKeys){const old=read(key);if(old!==null){saved=typeof old==='boolean'?{...saved,collapsed:old}:{...saved,...old};}}
 if(saved&&typeof saved==='object')prefs={width:clamp(finite(saved.width,48),30,65),height:clamp(finite(saved.height,430),280,900),collapsed:!!saved.collapsed};
 const persist=()=>{try{localStorage.setItem(storageKey,JSON.stringify(prefs));}catch{}};
 root.classList.add('pulso-layout');
 function apply(){
  root.classList.toggle('stage-collapsed',prefs.collapsed);stage.open=!prefs.collapsed;
  root.style.setProperty('--stage-width',prefs.width+'%');root.style.setProperty('--workspace-height',prefs.height+'px');
  $('.width-divider').setAttribute('aria-valuenow',Math.round(prefs.width));$('.width-divider').setAttribute('aria-valuetext',Math.round(prefs.width)+' percent');
  $('.height-divider').setAttribute('aria-valuenow',Math.round(prefs.height));$('.height-divider').setAttribute('aria-valuetext',Math.round(prefs.height)+' pixels');
  $('.stage-restore').hidden=!prefs.collapsed;
  relocateDock();onVisibilityChange(!prefs.collapsed);onResize();
 }
 on(stage,'toggle',()=>{const collapsed=!stage.open;if(collapsed===prefs.collapsed)return;prefs.collapsed=collapsed;apply();persist();});
 on($('.stage-restore'),'click',()=>{prefs.collapsed=false;apply();persist();stage.querySelector('summary').focus();});
 function splitter(selector,key,min,max,step){
  const el=$(selector);let drag=null;
  const change=value=>{prefs[key]=clamp(value,min,max);apply();};
  on(el,'pointerdown',e=>{if(e.button!==0||drag)return;e.preventDefault();drag={id:e.pointerId,x:e.clientX,y:e.clientY,value:prefs[key],width:workspace.getBoundingClientRect().width};el.setPointerCapture(e.pointerId);el.classList.add('dragging');});
  on(el,'pointermove',e=>{if(e.pointerId!==drag?.id)return;change(drag.value+(key==='width'?(e.clientX-drag.x)/Math.max(1,drag.width)*100:e.clientY-drag.y));});
  for(const type of ['pointerup','pointercancel','lostpointercapture'])on(el,type,()=>{if(!drag)return;drag=null;el.classList.remove('dragging');persist();});
  on(el,'keydown',e=>{const keys=key==='width'?['ArrowLeft','ArrowRight']:['ArrowUp','ArrowDown'];if(![...keys,'Home','End'].includes(e.key))return;e.preventDefault();change(e.key==='Home'?min:e.key==='End'?max:prefs[key]+(e.key===keys[1]?step:-step));persist();});
  on(el,'dblclick',()=>{change(key==='width'?48:430);persist();});
 }
 splitter('.width-divider','width',30,65,2);splitter('.height-divider','height',280,900,20);
 // Camera utilities are a shared popover, not part of the canvas geometry.
 const camera=$('.camera-settings');
 on(document,'pointerdown',e=>{if(camera.open&&!camera.contains(e.target))camera.open=false;});
 on(camera,'keydown',e=>{if(e.key==='Escape'){e.preventDefault();camera.open=false;camera.querySelector('summary').focus();}});
 const updateArrows=()=>{const end=strip.scrollWidth-strip.clientWidth;$('.slots-back').disabled=strip.scrollLeft<=1;$('.slots-forward').disabled=strip.scrollLeft>=end-1;};
 on(strip,'scroll',updateArrows,{passive:true});
 on($('.slots-back'),'click',()=>{strip.scrollLeft-=Math.max(80,strip.clientWidth*.75);updateArrows();});
 on($('.slots-forward'),'click',()=>{strip.scrollLeft+=Math.max(80,strip.clientWidth*.75);updateArrows();});
 on(strip,'click',e=>{const b=e.target.closest('[data-slot]');if(b&&strip.contains(b))selectSlot(Number(b.dataset.slot));});
 function relocateDock(){
  if(!dock)return;
  const host=adjacent.matches&&!prefs.collapsed&&dockVisible?$('.portrait-dock-host'):$('.landscape-dock-host');
  if(host&&dock.parentElement!==host)host.append(dock);
  const landscape=$('.landscape-dock-host');if(landscape)landscape.hidden=!dockVisible;
 }
 function placePerformanceDock(node,{visible=true}={}){dock=node;dockVisible=visible;relocateDock();}
 on(adjacent,'change',()=>{relocateDock();onResize();});
 const resize=new ResizeObserver(()=>{updateArrows();relocateDock();onResize();});resize.observe(root);resize.observe(strip);
 function updateSlots({slots=[],count=slots.length,max=count,selected=0,noun='instrument',canAdd=true,onSelect=()=>{}}={}){
  selectSlot=onSelect;const visible=Math.min(max,count+(canAdd?2:0)),signature=JSON.stringify([slots,count,max,selected,noun,canAdd]);
  if(signature===slotsSignature)return;slotsSignature=signature;strip.replaceChildren();
  for(let i=0;i<visible;i++){
   const slot=i<count?slots[i]:null,b=createButton('',null,{className:'slot-card'}),number=document.createElement('span'),label=document.createElement('strong');
   b.dataset.slot=i;b.setAttribute('aria-pressed',String(i===selected));
   const name=slot?.name||`${noun} ${i+1}`;b.setAttribute('aria-label',i<count?`Select ${noun} ${i+1}: ${name}`:`Add ${noun} ${i+1}`);b.title=i<count?name:`Add ${noun} ${i+1}`;
   number.className='slot-number';number.textContent=String(i+1).padStart(2,'0');label.className='slot-name';label.textContent=i<count?(slot?.code||name):'+';b.append(number,label);strip.append(b);
  }
  const active=strip.children[selected];if(active){const left=active.offsetLeft-strip.offsetLeft;strip.scrollLeft=clamp(strip.scrollLeft,left+active.offsetWidth-strip.clientWidth,left);}
  updateArrows();
 }
 apply();
 return {updateSlots,placePerformanceDock,dispose(){if(disposed)return;disposed=true;persist();abort.abort();resize.disconnect();root.classList.remove('pulso-layout','stage-collapsed');root.style.removeProperty('--stage-width');root.style.removeProperty('--workspace-height');}};
}
