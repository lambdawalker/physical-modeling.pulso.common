// SPDX-License-Identifier: MIT
// Small DOM helpers for shared structured panels. No parameter state.
export function createButton(text,onClick,{className='',label,title,signal}={}){
 const button=document.createElement('button');button.type='button';button.className=className;button.textContent=text;
 if(label!==undefined)button.setAttribute('aria-label',label);if(title!==undefined)button.title=title;
 if(onClick)button.addEventListener('click',onClick,signal?{signal}:{});return button;
}
export function panelUI(host,{info,get,set,knob,clearKnobs}){
 let abort=new AbortController();
 const el=(tag,cls,text)=>{const e=document.createElement(tag);if(cls)e.className=cls;if(text!==undefined)e.textContent=text;return e;};
 const on=(e,type,fn,options={})=>e.addEventListener(type,fn,{...options,signal:abort.signal});
 const button=(text,fn,cls='')=>createButton(text,fn,{className:cls,signal:abort.signal});
 const row=(cls='studio-row')=>el('div',cls),note=text=>el('p','studio-note',text);
 function toggle(id,label){const b=button(label,()=>set(id,get(id)?0:1));b.dataset.toggle=id;return b;}
 function select(label,options,read,write){const wrap=el('label','studio-choice'),input=el('select');input.setAttribute('aria-label',label);for(const [value,text]of options)input.add(new Option(text,String(value)));wrap.append(el('span','',label),input);on(input,'change',()=>write(Number(input.value)));input.readPanelValue=read;return wrap;}
 function choice(f,label=f.label){const e=select(label,f.choices.map((n,i)=>[i,n]),()=>get(f.id),v=>set(f.id,v));e.querySelector('select').dataset.parameter=f.id;return e;}
 function dial(f){const card=knob(f.id);if(card.querySelector('.knob-title'))card.querySelector('.knob-title').textContent=f.label||info[f.id]?.label;return card;}
 function tabs(names,current,choose,label){const nav=row('studio-tabs');nav.style.gridTemplateColumns=`repeat(${names.length},minmax(0,1fr))`;nav.setAttribute('role','tablist');nav.setAttribute('aria-label',label);names.forEach((name,i)=>{const b=button(name,()=>choose(i));b.setAttribute('role','tab');b.setAttribute('aria-selected',String(i===current));b.tabIndex=i===current?0:-1;on(b,'keydown',e=>{if(!['ArrowLeft','ArrowRight','Home','End'].includes(e.key))return;e.preventDefault();const next=e.key==='Home'?0:e.key==='End'?names.length-1:(i+(e.key==='ArrowRight'?1:-1)+names.length)%names.length;choose(next);host.querySelector('[role=tab][aria-selected=true]')?.focus();});nav.append(b);});return nav;}
 function update(){for(const e of host.querySelectorAll('[data-toggle]'))e.setAttribute('aria-pressed',String(!!get(e.dataset.toggle)));for(const e of host.querySelectorAll('select'))if(e.readPanelValue&&document.activeElement!==e)e.value=String(e.readPanelValue());}
 return {el,on,button,row,note,toggle,select,choice,dial,tabs,update,reset(){abort.abort();abort=new AbortController();clearKnobs();host.replaceChildren();},dispose(){abort.abort();clearKnobs();host.replaceChildren();}};
}
export function downloadFile(bytes,name,type='application/octet-stream'){
 const url=URL.createObjectURL(new Blob([bytes],{type})),a=document.createElement('a');a.href=url;a.download=name;a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);
}
export function syncFiles(editor){return new Promise((resolve,reject)=>editor.FS.syncfs(false,error=>error?reject(error):resolve()));}
