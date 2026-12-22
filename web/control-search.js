// SPDX-License-Identifier: MIT
// Search and input ergonomics shared by native-backed HTML instruments.
export function bindControlSearch({root,input,clear,scope,areas,redraw,getAll,setAll,canClear=()=>true}){
 const abort=new AbortController();
 const on=(el,event,fn,options={})=>el.addEventListener(event,fn,{...options,signal:abort.signal});
 const inSearchArea=target=>target instanceof Node&&areas.some(area=>area.contains(target));
 let hovered=false,automaticFocus=false;

 on(input,'input',redraw);
 on(input,'pointerdown',()=>{automaticFocus=false;});
 on(input,'blur',()=>{automaticFocus=false;});
 on(clear,'click',()=>{
  input.value='';
  automaticFocus=false;
  redraw();
  input.focus({preventScroll:true});
 });
 if(scope)on(scope,'click',()=>{setAll(!getAll());redraw();});

 for(const area of areas){
  on(area,'pointerenter',e=>{if(e.pointerType!=='touch')hovered=true;});
  on(area,'pointerleave',e=>{
   if(inSearchArea(e.relatedTarget))return;
   hovered=false;
   if(automaticFocus&&document.activeElement===input)input.blur();
  });
 }

 on(document,'keydown',e=>{
  if(e.defaultPrevented||e.isComposing||root.querySelector('dialog[open]'))return;
  const editing=e.target.closest?.('input,select,textarea,[contenteditable=true]');
  if(e.key==='Escape'&&(e.target===input||hovered||input.value)&&(!editing||e.target===input)&&canClear()){
   e.preventDefault();
   input.value='';
   redraw();
   if(automaticFocus&&document.activeElement===input)input.blur();
   return;
  }
  if(!hovered||editing||e.ctrlKey||e.altKey||e.metaKey||e.key.length!==1||!e.key.trim())return;
  e.preventDefault();
  e.stopPropagation();
  automaticFocus=true;
  input.focus({preventScroll:true});
  input.value+=e.key;
  redraw();
 },{capture:true});

 return ()=>abort.abort();
}
export function matchControls({entries,info,query,categories={},owners={},slot=0,count=Infinity,all=false}){
 const terms=query.trim().toLowerCase().split(/\s+/).filter(Boolean);
 return entries.filter(({id,depth})=>{const owner=owners[id];if(owner&&(owner.slot>=count||!all&&owner.slot!==slot))return false;const text=[info[id]?.label,info[depth]?.label,...(categories[id]||[])].join(' ').toLowerCase();return terms.every(t=>text.includes(t));});
}
