// SPDX-License-Identifier: MIT
// Search and input ergonomics shared by native-backed HTML instruments.
export function bindControlSearch({root,input,clear,scope,areas,redraw,getAll,setAll,pairs,info,get,set}){
 const abort=new AbortController(),on=(el,event,fn,options={})=>el.addEventListener(event,fn,{...options,signal:abort.signal});let hover=false;
 on(input,'input',redraw);on(clear,'click',()=>{input.value='';redraw();input.focus({preventScroll:true});});
 if(scope)on(scope,'click',()=>{setAll(!getAll());redraw();});
 for(const area of areas){on(area,'pointerenter',()=>hover=true);on(area,'pointerleave',()=>hover=false);}
 on(document,'keydown',e=>{if(e.defaultPrevented||e.isComposing||root.querySelector('dialog[open]'))return;const editing=e.target.closest?.('input,select,textarea,[contenteditable=true]');if(e.key==='Escape'&&(e.target===input||hover||input.value)&&(!editing||e.target===input)){e.preventDefault();input.value='';redraw();return;}if(!hover||editing||e.ctrlKey||e.altKey||e.metaKey||e.key.length!==1)return;e.preventDefault();e.stopPropagation();input.focus({preventScroll:true});input.value+=e.key;redraw();},{capture:true});
 on(root,'wheel',e=>{const card=e.target.closest?.('.knob');if(!e.ctrlKey||!e.deltaY||!card||card.classList.contains('control-inactive')||root.querySelector('dialog[open]'))return;const id=e.shiftKey?pairs[card.dataset.base]:card.dataset.base,p=info[id];if(!p)return;e.preventDefault();set(id,(get(id)??p.defaultValue)-Math.sign(e.deltaY)*(p.discreteStep||(p.maxValue-p.minValue)/100));},{passive:false});
 return ()=>abort.abort();
}
export function matchControls({entries,info,query,categories={},owners={},slot=0,count=Infinity,all=false}){
 const terms=query.trim().toLowerCase().split(/\s+/).filter(Boolean);
 return entries.filter(({id,depth})=>{const owner=owners[id];if(owner&&(owner.slot>=count||!all&&owner.slot!==slot))return false;const text=[info[id]?.label,info[depth]?.label,...(categories[id]||[])].join(' ').toLowerCase();return terms.every(t=>text.includes(t));});
}
