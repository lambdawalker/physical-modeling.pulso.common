// SPDX-License-Identifier: MIT
// Hover enables performance without moving focus away from editable controls.
export function performanceKeys({send,blur}){
 const areas=new Set(),hovered=new Set(),held=new Map(),abort=new AbortController();let keyboardNavigation=true;
 const on=(target,type,fn)=>target.addEventListener(type,fn,{signal:abort.signal});
 const codes={Backspace:8,Enter:13,Escape:27,Delete:127,Home:0xe034,ArrowLeft:0xe035,ArrowUp:0xe036,ArrowRight:0xe037,ArrowDown:0xe038};
 const code=e=>codes[e.key]??(e.key.length===1?e.key.toLowerCase().codePointAt(0):0);
 const editing=()=>document.querySelector('dialog[open]')||document.activeElement?.closest('input,textarea,select,[contenteditable=true]');
 const enabled=()=>hovered.size||keyboardNavigation&&[...areas].some(el=>el===document.activeElement||el.contains(document.activeElement));
 function release(){for(const value of held.values())send(value.key,0,value.mod);if(held.size)blur();held.clear();}
 function add(el){areas.add(el);on(el,'pointerenter',e=>{if(e.pointerType!=='touch')hovered.add(el);});on(el,'pointerleave',()=>{hovered.delete(el);if(!hovered.size)release();});}
 on(document,'pointermove',()=>{keyboardNavigation=false;});
 on(document,'keydown',e=>{
  if(e.key==='Tab'){keyboardNavigation=true;return;}
  if(e.defaultPrevented||e.repeat||e.isComposing||e.ctrlKey||e.altKey||e.metaKey||editing()||!enabled()||!code(e))return;
  const key=code(e),mod=e.shiftKey?1:0;if(held.has(e.code))return;
  e.preventDefault();held.set(e.code,{key,mod});send(key,1,mod);
 });
 on(document,'keyup',e=>{const value=held.get(e.code);if(!value)return;e.preventDefault();held.delete(e.code);send(value.key,0,value.mod);});
 on(document,'focusin',()=>{if(editing())release();});
 on(window,'blur',()=>{hovered.clear();release();});
 on(document,'visibilitychange',()=>{if(document.hidden){hovered.clear();release();}});
 return {add,release,dispose(){release();abort.abort();areas.clear();hovered.clear();}};
}
