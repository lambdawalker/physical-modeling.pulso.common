// SPDX-License-Identifier: MIT
// Mirror the native panel borders without stealing focus or routing any keys.
export function bindPanelFocus(root){
 const abort=new AbortController(), animations=new Map();
 const panels=new Map();
 let hovered=null;
 const on=(el,event,fn,capture=false)=>el.addEventListener(event,fn,{capture,signal:abort.signal});
 function clear(){
  hovered?.classList.remove('panel-hover');
  hovered=null;
  for(const animation of animations.values())animation.cancel();
  animations.clear();
 }
 for(const [area,border] of [
  ['.stage-panel','.stage-card'],['.controls-panel'],['.instrument-tabs'],
  ['.piano-dock'],['.aim-panel'],['.instrument-header']
 ]){
  const zone=root.querySelector(area),panel=border?root.querySelector(border):zone;
  if(!zone||!panel)continue;
  panels.set(zone,panel);
  panel.classList.add('panel-feedback');
  on(zone,'pointerenter',event=>{
   if(event.pointerType==='touch')return;
   hovered?.classList.remove('panel-hover');
   hovered=panel;
   panel.classList.add('panel-hover');
  });
  on(zone,'pointerleave',()=>{
   panel.classList.remove('panel-hover');
   if(hovered===panel)hovered=null;
  });
 }
 on(document,'keydown',event=>{
  if(event.repeat||event.isComposing||event.key==='Tab'||root.querySelector('dialog[open]'))return;
  const field=event.target.closest?.('input,select,textarea,[contenteditable=true]');
  const owner=[...panels].find(([zone])=>zone.contains(event.target))?.[1];
  const panel=field?owner:hovered||owner;
  if(!panel)return;
  // Search consumes the event in capture, performance keys in bubble. Wait
  // for both before lighting the panel, leaving host shortcuts alone.
  requestAnimationFrame(()=>{
   if(abort.signal.aborted||(!event.defaultPrevented&&(!field||event.key.length!==1&&event.key!=='Backspace'&&event.key!=='Delete')))return;
   animations.get(panel)?.cancel();
   const reduced=matchMedia('(prefers-reduced-motion: reduce)').matches;
   const animation=panel.animate([
    {outlineColor:'#ffb269',outlineWidth:reduced?'2px':'3px',boxShadow:'inset 0 0 0 5px #ffb26944'},
    {}
   ],{duration:reduced?100:280,easing:'ease-out'});
   animations.set(panel,animation);
   animation.onfinish=()=>animations.delete(panel);
  });
 },true);
 on(window,'blur',clear);
 return ()=>{
  abort.abort();
  clear();
  for(const panel of panels.values())panel.classList.remove('panel-feedback');
 };
}
