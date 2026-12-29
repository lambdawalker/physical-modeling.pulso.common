// SPDX-License-Identifier: MIT
// Shared local audition/draft map. Presentation geometry never changes a recipe.
import {surfaceForward,surfaceInverse,surfaceContains,surfacePath} from './surface-map.js';
import {icon} from './icons.js';
import {createKnob} from './knob.js';
let serial=0;
export function mountSurfacePad(host,options){
 const abort=new AbortController(),on=(el,event,fn,opts={})=>el.addEventListener(event,fn,{...opts,signal:abort.signal});
 const $=s=>host.querySelector(s),clip='pulso-surface-'+ ++serial;
 let physical=options.physical??true,state={},geometry={},signature='',pointer=null;
 host.classList.add('surface-pad');
 host.innerHTML=`<div class="surface-tools"><button type="button" data-variation="0" aria-label="Ellipse variation" title="Ellipse variation">${icon('Ellipse shape')}</button><button type="button" data-variation="1" aria-label="Rectangle variation" title="Rectangle variation">${icon('Rectangle shape')}</button><button type="button" class="surface-settings" aria-label="Strike variation" title="Strike variation" aria-expanded="false">${icon('Crosshair shape')}</button><button type="button" class="surface-physical" aria-label="Show actual hitting surface" title="Show actual hitting surface" aria-pressed="true"><svg viewBox="0 0 28 28" aria-hidden="true"><path fill-rule="evenodd"/></svg></button></div><div class="surface-chart"><svg class="surface-map" viewBox="-3 -3 306 306" tabindex="0" role="group" aria-label="Strike position"><defs><clipPath id="${clip}"><path clip-rule="evenodd"/></clipPath></defs><path class="surface-outline" fill-rule="evenodd"/><g clip-path="url(#${clip})"><path class="surface-grid"/><path class="surface-variation"/></g><circle class="surface-point" r="6"/></svg><div class="surface-values"><label>X <input class="surface-x" type="number" min="0" max="127" aria-label="Strike X"></label><label>Y <input class="surface-y" type="number" min="0" max="127" aria-label="Strike Y"></label></div></div><div class="surface-selectors" role="group" aria-label="Hitting surfaces"></div><div class="surface-popover" role="dialog" aria-label="Strike variation" hidden><div class="surface-popover-heading"><strong>Strike variation</strong><button type="button" class="surface-close" aria-label="Close strike variation">×</button></div><div class="surface-knobs"></div></div>`;
 const widgets=new Map(),info={x:{label:'X variation',units:'%',minValue:0,maxValue:100,defaultValue:0,discreteStep:1},y:{label:'Y variation',units:'%',minValue:0,maxValue:100,defaultValue:0,discreteStep:1},angle:{label:'Area angle',units:'deg',minValue:0,maxValue:179,defaultValue:0,discreteStep:1}};
 const value=id=>id==='angle'?state.rotation||0:id==='x'?state.spreadX||0:state.spreadY||0;
 for(const id of ['x','y','angle'])if(id==='angle'?options.rotation:options.variation){$('.surface-knobs').append(createKnob({id,info,get:value,set:(id,v)=>{if(id==='angle')options.rotation(v);else options.variation(id==='x'?v:state.spreadX||0,id==='y'?v:state.spreadY||0);update();},register:(id,w)=>widgets.set(id,w)}));}
 function close(focus=false){$('.surface-popover').hidden=true;$('.surface-settings').setAttribute('aria-expanded','false');if(focus)$('.surface-settings').focus();}
 function svgPoint(x,y){const p=surfaceForward(geometry,x,y,physical);return `${300*p.x},${300*(1-p.y)}`;}
 let updateTarget;
 function update(){
  state=options.get()||{};const surfaces=state.surfaces||[];geometry=surfaces.find(s=>s.id==state.face)||surfaces[0]||{};
  const next=JSON.stringify(surfaces.map(s=>[s.id,s.label]));
  if(next!==signature){signature=next;const rail=$('.surface-selectors');rail.replaceChildren();surfaces.forEach((s,i)=>{const b=document.createElement('button');b.type='button';b.textContent='S'+(i+1);b.dataset.surface=s.id;b.title=`S${i+1} · ${s.label}`;b.setAttribute('aria-label',`Surface ${i+1}: ${s.label}`);on(b,'click',()=>{options.surface?.(s.id);update();});rail.append(b);});const play=document.createElement('button');play.type='button';play.className='surface-audition';play.innerHTML=icon('Strike');play.title='Audition';play.setAttribute('aria-label','Audition');on(play,'click',()=>options.audition?.());rail.append(play);}
  for(const b of host.querySelectorAll('[data-surface]'))b.setAttribute('aria-pressed',String(b.dataset.surface==state.face));
  for(const b of host.querySelectorAll('[data-variation]')){b.hidden=!options.variationShape;b.setAttribute('aria-pressed',String(Number(b.dataset.variation)===(state.variationShape||0)));}
  $('.surface-settings').hidden=!widgets.size;$('.surface-physical').setAttribute('aria-pressed',String(physical));
  $('.surface-physical path').setAttribute('d',surfacePath(geometry,true,22));$('.surface-physical path').setAttribute('transform','translate(3 3)');
  const outline=surfacePath(geometry,physical,300);$('.surface-outline').setAttribute('d',outline);$('clipPath path').setAttribute('d',outline);
  const grid=[];for(let axis=0;axis<2;axis++)for(let line=1;line<4;line++){let path='';for(let j=0;j<=64;j++)path+=(j?'L':'M')+svgPoint(axis?line/4:j/64,axis?j/64:line/4);grid.push(path);}$('.surface-grid').setAttribute('d',grid.join(''));
  const x=(state.x??64)/127,y=(state.y??64)/127,angle=(state.rotation||0)*Math.PI/180,spread=[];
  for(let j=0;j<=128;j++){const t=j*Math.PI/64;let u=Math.cos(t),v=Math.sin(t);if(state.variationShape){const n=Math.max(Math.abs(u),Math.abs(v));u/=n;v/=n;}u*=.01*(state.spreadX||0);v*=.01*(state.spreadY||0);spread.push((j?'L':'M')+svgPoint(x+u*Math.cos(angle)-v*Math.sin(angle),y+u*Math.sin(angle)+v*Math.cos(angle)));}
  $('.surface-variation').setAttribute('d',spread.join('')+'Z');const p=surfaceForward(geometry,x,y,physical);$('.surface-point').setAttribute('cx',300*p.x);$('.surface-point').setAttribute('cy',300*(1-p.y));
  for(const [selector,v]of [['.surface-x',state.x??64],['.surface-y',state.y??64]])if(document.activeElement!==$(selector))$(selector).value=Math.round(v);
  for(const [id,w]of widgets)w.update(value(id));
  updateTarget?.();
  $('.surface-map').setAttribute('aria-label',`${geometry.label||'Strike'} position X ${Math.round(state.x??64)}, Y ${Math.round(state.y??64)}. Drag to place; Shift-drag for variation; right-click to audition.`);
 }
 on($('.surface-physical'),'click',()=>{physical=!physical;update();});
 for(const b of host.querySelectorAll('[data-variation]'))on(b,'click',()=>{options.variationShape?.(Number(b.dataset.variation));update();});
 on($('.surface-settings'),'click',()=>{const p=$('.surface-popover');p.hidden=!p.hidden;$('.surface-settings').setAttribute('aria-expanded',String(!p.hidden));if(!p.hidden){p.style.position='fixed';const r=$('.surface-settings').getBoundingClientRect(),w=p.offsetWidth,h=p.offsetHeight;p.style.left=Math.max(8,Math.min(innerWidth-w-8,r.left))+'px';p.style.top=Math.max(8,Math.min(innerHeight-h-8,r.top-h-8))+'px';p.style.bottom='auto';}});on($('.surface-close'),'click',()=>close(true));
 on(document,'pointerdown',e=>{if(!host.contains(e.target))close();},{capture:true});on(document,'keydown',e=>{if(e.key==='Escape'&&!$('.surface-popover').hidden){e.preventDefault();e.stopPropagation();close(true);}},{capture:true});
 for(const selector of ['.surface-x','.surface-y'])on($(selector),'change',()=>{options.position?.(Math.max(0,Math.min(127,Number($('.surface-x').value))),Math.max(0,Math.min(127,Number($('.surface-y').value))));update();});
 const map=$('.surface-map'),point=e=>{const r=map.getBoundingClientRect();return {x:((e.clientX-r.left)/r.width*306-3)/300,y:1-((e.clientY-r.top)/r.height*306-3)/300};};
 if(options.spaceStrike){
  const circle=$('.surface-point');
  const extra=className=>{
   const el=document.createElementNS(map.namespaceURI,'circle');
   el.setAttribute('class',className);
   el.setAttribute('visibility','hidden');
   map.append(el);
   return el;
  };
  const dot=extra('surface-preview'),ring=extra('surface-impact');
  dot.setAttribute('r',8);
  let hover=null,previousHit,previousSlot,animation;
  function target(){
   if(!hover||!hover.onMap)return null;
   const p=point(hover);
   if(!surfaceContains(geometry,p.x,p.y,physical))return null;
   const q=surfaceInverse(geometry,p.x,p.y,physical);
   let x=Math.round(q.x*127),y=Math.round(q.y*127);
   // Match the engine's 7-bit disk projection even in the square view.
   if(geometry.shape==='disk'||geometry.shape===1){
    const radius=Math.hypot((x-64)/(x<64?64:63),(y-64)/(y<64?64:63));
    if(radius>1){x=64+Math.trunc((x-64)/radius);y=64+Math.trunc((y-64)/radius);}
   }
   return {x,y};
  }
  function preview(){
   const q=target();
   circle.classList.toggle('surface-ready',!!hover&&!q);
   dot.setAttribute('visibility',q?'visible':'hidden');
   if(q){
    const p=surfaceForward(geometry,q.x/127,q.y/127,physical);
    dot.setAttribute('cx',300*p.x);dot.setAttribute('cy',300*(1-p.y));
   }
  }
  updateTarget=()=>{
   preview();
   if(state.slot===previousSlot&&state.hit&&state.hit!==previousHit){
    animation?.cancel();
    ring.setAttribute('cx',circle.getAttribute('cx'));ring.setAttribute('cy',circle.getAttribute('cy'));
    ring.setAttribute('visibility','visible');
    const reduced=matchMedia('(prefers-reduced-motion: reduce)').matches;
    animation=ring.animate([{r:'12px',opacity:1},{r:reduced?'12px':'34px',opacity:0}],{duration:reduced?100:320,easing:'ease-out'});
    animation.onfinish=()=>ring.setAttribute('visibility','hidden');
   }
   previousHit=state.hit;previousSlot=state.slot;
  };
  const track=e=>{
   if(e.pointerType==='touch')return;
   hover={clientX:e.clientX,clientY:e.clientY,onMap:map.contains(e.target)};
   preview();
  };
  const clear=()=>{hover=null;preview();};
  on(host,'pointerenter',track);on(host,'pointermove',track);
  on(map,'pointerenter',track);on(host,'pointerleave',clear);on(host,'pointercancel',clear);on(window,'blur',clear);
  on(document,'keydown',e=>{
   if(!hover||e.key!==' '||e.defaultPrevented||e.ctrlKey||e.altKey||e.metaKey||e.isComposing||
      host.hidden||!host.getClientRects().length||document.querySelector('dialog[open]')||
      e.target.closest?.('input,select,textarea,[contenteditable=true]'))return;
   e.preventDefault();
   if(e.repeat)return;
   const q=target();
   if(q)options.position?.(q.x,q.y);
   options.audition?.();
  },{capture:true});
 }
 const move=e=>{if(pointer?.variation){const dx=100*(e.clientX-pointer.x)/pointer.width,dy=100*(pointer.y-e.clientY)/pointer.height;options.variation?.(Math.max(0,Math.min(100,pointer.sx+dx)),Math.max(0,Math.min(100,pointer.sy+dy)));}else{const p=point(e),q=surfaceInverse(geometry,p.x,p.y,physical);options.position?.(127*q.x,127*q.y);}update();};
 on(map,'pointerdown',e=>{if(e.button||pointer)return;const p=point(e);if(!surfaceContains(geometry,p.x,p.y,physical))return;e.preventDefault();const r=map.getBoundingClientRect();pointer={id:e.pointerId,variation:e.shiftKey&&!!options.variation,x:e.clientX,y:e.clientY,width:r.width,height:r.height,sx:state.spreadX||0,sy:state.spreadY||0};map.setPointerCapture(e.pointerId);map.focus({preventScroll:true});move(e);});
 on(map,'pointermove',e=>{if(e.pointerId===pointer?.id)move(e);});for(const event of ['pointerup','pointercancel','lostpointercapture'])on(map,event,()=>pointer=null);
 on(map,'contextmenu',e=>{e.preventDefault();const p=point(e);if(surfaceContains(geometry,p.x,p.y,physical))options.audition?.();});
 on(map,'keydown',e=>{if(e.defaultPrevented)return;if(e.key===' '||e.key==='Enter'){e.preventDefault();if(!options.spaceStrike||!e.repeat)options.audition?.();}else if(['ArrowLeft','ArrowRight','ArrowUp','ArrowDown'].includes(e.key)){e.preventDefault();const step=e.shiftKey?8:1;options.position?.((state.x??64)+(e.key==='ArrowRight'?step:e.key==='ArrowLeft'?-step:0),(state.y??64)+(e.key==='ArrowUp'?step:e.key==='ArrowDown'?-step:0));update();}});
 on(window,'resize',()=>close());on(window,'blur',()=>{pointer=null;close();});
 update();return {update,dispose(){abort.abort();for(const w of widgets.values())w.cancel();host.replaceChildren();host.classList.remove('surface-pad');}};
}
