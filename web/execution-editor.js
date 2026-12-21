// SPDX-License-Identifier: MIT
// Views emit commands. The native Draft owns values, validation, audition and
// commit/cancel; there is no second browser-side profile store.
import {createKnob} from './knob.js';
let nextEditor=0;
export function executionSchemaKey(state){return JSON.stringify([state.note,state.groups,state.action,state.position&&Object.keys(state.position).filter(k=>k!=='normalized'&&k!=='disk').map(k=>[k,state.position[k]]),state.specs.map(({enabled,...field})=>field)]);}
export function executionFieldGroups(state){
 const children=new Set(state.specs.flatMap(s=>[s.variation,s.selector]).filter(i=>Number.isInteger(i)&&i>=0));
 return state.groups.map((name,group)=>({name,fields:state.specs.map((spec,id)=>({spec,id})).filter(({spec,id})=>spec.group===group&&!children.has(id)&&id!==state.action)}));
}
export function executionCurvePath(preview){
 if(!preview||!(preview.xMax>0)||!(preview.yMax>preview.yMin))return '';
 let next='M';return (preview.points||[]).map(([x,y])=>{if(!Number.isFinite(x)||!Number.isFinite(y)){next='M';return '';}const op=next;next='L';return `${op}${(Math.max(0,Math.min(1,x/preview.xMax))*300).toFixed(3)},${(105-Math.max(0,Math.min(1,(y-preview.yMin)/(preview.yMax-preview.yMin)))*100).toFixed(3)}`;}).join('');
}
export function executionPositionPath(position){
 if(!position)return '';const [cx,cy,rx,ry,rotation,rectangle]=position.normalized,angle=rotation*Math.PI/180;let d='';
 for(let n=0;n<=96;n++){const t=n*Math.PI/48;let u=Math.cos(t),v=Math.sin(t);if(rectangle){const m=Math.max(Math.abs(u),Math.abs(v));u/=m;v/=m;}const dx=u*rx,dy=v*ry,x=cx+dx*Math.cos(angle)-dy*Math.sin(angle),y=cy+dx*Math.sin(angle)+dy*Math.cos(angle);d+=(n?'L':'M')+`${x*300/127},${300-y*300/127}`;}return d+'Z';
}
export function mountExecutionEditor(root,view,releasePiano=()=>{}){
 const abort=new AbortController(),on=(el,type,fn,opts={})=>el?.addEventListener(type,fn,{...opts,signal:abort.signal});
 const dialog=document.createElement('dialog'),clip=`execution-playable-${++nextEditor}`;dialog.className='execution-editor';dialog.setAttribute('aria-label','Execution profile');root.append(dialog);
 dialog.innerHTML=`<header><div><h2>Execution profile <span class="note"></span></h2><p class="description"></p></div><button class="cancel" aria-label="Close profile editor">×</button></header><div class="execution-scroll"><section class="assignment-panel"><h3>Assignment</h3><div class="assignments"><label>Keyboard layout<div class="assignment-field"><select class="layout" aria-label="Keyboard layout"></select><input class="layout-name" aria-label="New layout name" maxlength="24" hidden><button class="layout-mode" aria-pressed="false">New layout</button></div></label><label>Execution profile<div class="assignment-field"><select class="profile" aria-label="Execution profile"></select><input class="name" aria-label="New profile name" maxlength="24" hidden><button class="profile-mode" aria-pressed="false">Copy for key</button></div></label><label>Instrument<select class="part" aria-label="Assigned instrument"></select></label></div><div class="assignment-options"><label class="action-label">Action<select class="profile-action"></select></label><label>MIDI controllers<select class="control-mode"><option value="0">Switches</option><option value="1">Bipolar</option><option value="2">Separate</option></select></label><label class="enabled-key"><input type="checkbox" class="key-enabled">Key enabled</label></div><details><summary class="affected-count"></summary><p class="affected"></p></details></section><div class="execution-fields"></div><div class="execution-preview" hidden><svg class="map" viewBox="0 0 300 300" tabindex="0" role="group" aria-label="Execution position"><defs><clipPath id="${clip}"><circle class="clip-head" cx="151.18" cy="148.82" r="148.82"/><rect class="clip-wall" width="300" height="300"/></clipPath></defs><path class="map-grid" d="M150 0V300M0 150H300"/><circle class="head-outline" cx="151.18" cy="148.82" r="148.82"/><path class="variation" clip-path="url(#${clip})"/><circle class="point" r="6"/></svg><p>Drag: position · Shift-drag: variation · Right-click: audition</p><button class="scene">Edit on 3D instrument</button></div><figure class="pressure-graph"><figcaption><strong class="curve-title"></strong><span class="curve-axes"></span></figcaption><svg class="envelope" viewBox="0 0 300 110" role="img"><path class="envelope-axis" d="M0 5V105H300"/><path class="envelope-line"/></svg></figure></div><p class="error" role="alert"></p><footer><button class="audition">Audition draft</button><button class="cancel">Cancel</button><button class="save">Save profile</button></footer>`;
 const sceneBar=document.createElement('div');sceneBar.className='execution-scene-bar';sceneBar.hidden=true;sceneBar.innerHTML='<span>Editing draft position on the assigned instrument</span><button>Return to profile editor</button>';root.prepend(sceneBar);
 const $=selector=>dialog.querySelector(selector);let state=null,signature='',widgets=new Map(),drag=null,hold=null;
 const refresh=()=>view.editor._pulso_ui_layout(0),action=(code,value=0,other=0)=>{view.editor._pulso_ui_action(code,value,other);refresh();};
 function fill(select,items,value){const options=items.map(x=>[String(x.id),x.name]);if(JSON.stringify([...select.options].map(x=>[x.value,x.textContent]))!==JSON.stringify(options))select.replaceChildren(...options.map(([id,name])=>new Option(name,id)));select.value=String(value);}
 const valid=id=>Number.isInteger(id)&&id>=0&&id<state.specs.length;
 function setField(id,value){const s=state?.specs[id];if(!s?.enabled||!Number.isFinite(value))return;value=Math.max(s.min,Math.min(s.max,value));if(s.step>0)value=s.min+Math.round((value-s.min)/s.step)*s.step;action(24,id,value);}
 function selectField(id,className='field-choice'){
  const s=state.specs[id],select=document.createElement('select');select.className=className;select.dataset.editField=id;select.setAttribute('aria-label',s.name);s.choices.forEach((name,i)=>select.add(new Option(name,String(s.min+i*(s.step||1)))));select.onchange=()=>setField(id,Number(select.value));return select;
 }
 function rebuild(){
  for(const widget of widgets.values())widget.cancel();widgets.clear();
  const box=$('.execution-fields'),preview=$('.execution-preview'),curve=$('.pressure-graph');$('.execution-scroll').append(preview,curve);box.replaceChildren();
  const info=Object.fromEntries(state.specs.map((s,id)=>[String(id),{label:s.name,units:s.unit,minValue:s.min,maxValue:s.max,defaultValue:s.initial,discreteStep:s.step}]));
  for(const {name,fields}of executionFieldGroups(state)){
   const group=document.createElement('fieldset'),legend=document.createElement('legend'),grid=document.createElement('div');legend.textContent=name;grid.className='profile-control-grid';group.append(legend);
   if(state.position&&fields.some(({id})=>id===state.position.x)){group.classList.add('position-group');preview.hidden=false;group.append(preview);}
   group.append(grid);
   for(const {spec:s,id}of fields){
    if(s.toggle){const label=document.createElement('label'),input=document.createElement('input');label.className='profile-switch';input.type='checkbox';input.dataset.editField=id;input.setAttribute('aria-label',s.name);input.onchange=()=>setField(id,Number(input.checked));label.append(document.createTextNode(s.name),input);legend.append(label);continue;}
    const knob=createKnob({id:String(id),depth:valid(s.variation)?String(s.variation):null,info,get:key=>state.values[Number(key)],set:(key,value)=>setField(Number(key),value),register:(key,widget)=>widgets.set(key,widget)});knob.dataset.field=id;
    if(s.choices?.length){const output=document.createElement('output');output.className='execution-choice';knob.querySelector('.knob-readouts').append(output);knob.querySelector('.base-readout').hidden=true;}
    if(valid(s.selector)){const select=selectField(s.selector,'velocity-source');knob.querySelector('.knob-title').after(select);const incoming=document.createElement('output');incoming.className='incoming-velocity';incoming.textContent='Incoming';knob.append(incoming);}
    else if(s.hint){const hint=document.createElement('small');hint.className='control-hint';hint.textContent=s.hint;knob.querySelector('.knob-title').after(hint);}
    grid.append(knob);
   }
   box.append(group);
  }
  preview.hidden=!state.position;
  const actionSpec=state.specs[state.action];$('.action-label').hidden=!actionSpec;if(actionSpec)fill($('.profile-action'),actionSpec.choices.map((name,i)=>({id:actionSpec.min+i*(actionSpec.step||1),name})),state.values[state.action]);
 }
 function graph(){
  const p=state.position;if(p){$('.clip-head').style.display=p.disk?'':'none';$('.clip-wall').style.display=p.disk?'none':'';$('.head-outline').style.display=p.disk?'':'none';$('.variation').setAttribute('d',executionPositionPath(p));$('.point').setAttribute('cx',p.normalized[0]*300/127);$('.point').setAttribute('cy',300-p.normalized[1]*300/127);}
  const curves=state.previews||[state.preview],template=$('.pressure-graph');
  while(dialog.querySelectorAll('.pressure-graph').length>Math.max(1,curves.length))dialog.querySelectorAll('.pressure-graph')[dialog.querySelectorAll('.pressure-graph').length-1].remove();
  while(dialog.querySelectorAll('.pressure-graph').length<curves.length)template.parentNode.append(template.cloneNode(true));
  for(const [i,figure]of [...dialog.querySelectorAll('.pressure-graph')].entries()){const q=curves[i];figure.hidden=!q?.points?.length;figure.querySelector('.curve-title').textContent=q?.title||'';figure.querySelector('.curve-axes').textContent=q?`0–${q.xMax} ${q.xLabel} / ${q.yMin}–${q.yMax} ${q.yLabel}`:'';figure.querySelector('.envelope').setAttribute('aria-label',q?.title||'Execution preview');figure.querySelector('.envelope-line').setAttribute('d',executionCurvePath(q));}
 }
 function receive(data){
  if(!data)return;state=data.key;sceneBar.hidden=!state?.scene;
  if(!state){for(const widget of widgets.values())widget.cancel();if(dialog.open)dialog.close();signature='';drag=null;return;}
  const next=executionSchemaKey(state);if(next!==signature){signature=next;rebuild();}
  if(state.scene){if(dialog.open)dialog.close();}else if(!dialog.open)dialog.showModal();
  $('.description').textContent=state.description||'';$('.note').textContent='MIDI '+state.note;$('.control-mode').value=state.mode;
  fill($('.layout'),state.layouts,state.layout);fill($('.profile'),state.profiles,state.profile);fill($('.part'),state.parts,state.part);
  $('.key-enabled').checked=!state.silent;$('.name').hidden=!state.copy;$('.profile').hidden=state.copy;$('.layout-name').hidden=!state.copyLayout;$('.layout').hidden=state.copyLayout;
  if(document.activeElement!==$('.name'))$('.name').value=state.name||'';if(document.activeElement!==$('.layout-name'))$('.layout-name').value=state.layoutName||'';
  for(const [selector,enabled,off,onText]of [['.profile-mode',state.copy,'Copy for key','Edit shared'],['.layout-mode',state.copyLayout,'New layout','Edit layout']]){$(selector).textContent=enabled?onText:off;$(selector).setAttribute('aria-pressed',String(enabled));}
  $('.save').textContent=state.copy?'Create profile':'Save shared profile';if(valid(state.action)){$('.profile-action').value=state.values[state.action];$('.profile-action').disabled=!state.specs[state.action].enabled;}
  for(const [id,w]of widgets)w.update(state.values[Number(id)]);
  for(const control of dialog.querySelectorAll('[data-edit-field]')){const id=Number(control.dataset.editField);control.disabled=!state.specs[id].enabled;if(control.type==='checkbox')control.checked=!!state.values[id];else control.value=String(state.values[id]);}
  for(const card of dialog.querySelectorAll('[data-field]')){
   const id=Number(card.dataset.field),s=state.specs[id];card.classList.toggle('control-inactive',!s.enabled&&!valid(s.variation)&&!valid(s.selector));card.classList.toggle('base-inactive',!s.enabled);
   for(const control of card.querySelectorAll('[data-parameter]'))control.disabled=!state.specs[Number(control.dataset.parameter)].enabled;
   const choice=card.querySelector('.execution-choice');if(choice){const label=s.choices[Math.round((state.values[id]-s.min)/(s.step||1))]||'';choice.textContent=label;card.querySelector('.dial').setAttribute('aria-valuetext',label);}
   if(valid(s.selector)){const incoming=!s.enabled&&!state.values[s.selector];card.querySelector('.incoming-velocity').hidden=!incoming;card.querySelector('.base-readout').hidden=incoming;}
  }
  $('.affected-count').textContent=state.copy?'New profile for this key':`${state.affected.length} assignments share this profile`;
  $('.affected').textContent=state.affected.map(a=>`${state.layouts.find(l=>l.id===a.layout)?.name||a.layout}: MIDI ${a.note}, ${state.parts.find(p=>p.id===a.part)?.name||a.part}`).join(' · ');$('.error').textContent=state.error||'';graph();
 }
 const close=()=>action(20,-1);for(const button of dialog.querySelectorAll('.cancel'))on(button,'click',close);
 on(dialog,'cancel',e=>{e.preventDefault();close();});on(dialog,'click',e=>{if(e.target===dialog){const r=dialog.getBoundingClientRect();if(e.clientX<r.left||e.clientX>r.right||e.clientY<r.top||e.clientY>r.bottom)close();}});
 on($('.key-enabled'),'change',e=>action(32,Number(!e.target.checked)));on($('.control-mode'),'change',e=>action(23,Number(e.target.value)));on($('.profile'),'change',e=>action(21,state.part,Number(e.target.value)));on($('.part'),'change',e=>action(21,Number(e.target.value),state.profile));on($('.layout'),'change',e=>action(22,Number(e.target.value)));
 on($('.profile-mode'),'click',()=>action(26,Number(!state.copy),Number(state.copyLayout)));on($('.layout-mode'),'click',()=>action(26,Number(state.copy),Number(!state.copyLayout)));on($('.profile-action'),'change',e=>setField(state.action,Number(e.target.value)));
 function sendName(code,text){for(let i=0;i<8;i++){let word=0;for(let j=0;j<3;j++)word|=(text.charCodeAt(i*3+j)||0)<<(8*j);view.editor._pulso_ui_action(code,i,word);}}
 // Keep typed copy names in the same native draft as the knobs. Otherwise a
 // subsequent pointer gesture would restore the old name from the snapshot.
 on($('.name'),'input',()=>{sendName(27,$('.name').value);refresh();});
 on($('.layout-name'),'input',()=>{sendName(28,$('.layout-name').value);refresh();});
 on($('.save'),'click',()=>{if((state.copy&&!/^[ -~]{1,24}$/.test($('.name').value))||(state.copyLayout&&!/^[ -~]{1,24}$/.test($('.layout-name').value))){$('.error').textContent='Use 1–24 printable ASCII characters for names.';return;}if(state.copy)sendName(27,$('.name').value);if(state.copyLayout)sendName(28,$('.layout-name').value);action(29);});
 on($('.audition'),'click',()=>action(30));on($('.scene'),'click',()=>{const stage=root.querySelector('.stage-panel');if(stage)stage.open=true;action(31,1);root.querySelector('canvas')?.scrollIntoView({block:'center'});});on(sceneBar.querySelector('button'),'click',()=>action(31,0));
 on($('.execution-fields'),'wheel',e=>{if(!e.ctrlKey)return;const card=e.target.closest('[data-field]');if(!card)return;e.preventDefault();let id=Number(card.dataset.field);if(e.shiftKey&&valid(state.specs[id].variation))id=state.specs[id].variation;setField(id,state.values[id]+(e.deltaY<0?1:-1)*(state.specs[id].step||1));},{passive:false});
 const map=$('.map');on(map,'pointerdown',e=>{if(e.button||!state?.position)return;e.preventDefault();map.setPointerCapture(e.pointerId);const p=state.position;drag={id:e.pointerId,x:e.clientX,y:e.clientY,vx:state.values[p.xVariation]||0,vy:state.values[p.yVariation]||0,variation:e.shiftKey};move(e);});
 function move(e){if(!drag||drag.id!==e.pointerId||!state?.position)return;const r=map.getBoundingClientRect(),p=state.position;if(drag.variation){if(valid(p.xVariation))setField(p.xVariation,drag.vx+100*(e.clientX-drag.x)/r.width);if(valid(p.yVariation))setField(p.yVariation,drag.vy-100*(e.clientY-drag.y)/r.height);}else{const x=state.specs[p.x],y=state.specs[p.y];action(37,x.min+(x.max-x.min)*(e.clientX-r.left)/r.width,y.min+(y.max-y.min)*(1-(e.clientY-r.top)/r.height));}}
 on(map,'pointermove',move);for(const type of ['pointerup','pointercancel','lostpointercapture'])on(map,type,()=>drag=null);on(map,'contextmenu',e=>{e.preventDefault();action(30);});
 on(map,'keydown',e=>{if(e.key==='Enter'||e.key===' '){e.preventDefault();action(30);}else if(state?.position&&e.key.startsWith('Arrow')){e.preventDefault();const p=state.position,x=state.specs[p.x],y=state.specs[p.y];action(37,state.values[p.x]+(e.key==='ArrowRight'?1:e.key==='ArrowLeft'?-1:0)*(x.step||1),state.values[p.y]+(e.key==='ArrowUp'?1:e.key==='ArrowDown'?-1:0)*(y.step||1));}});
 on(root.querySelector('canvas'),'pointerup',()=>{if(state?.scene)refresh();});
 const piano=root.querySelector('.piano'),open=button=>{view.releaseKeyboard();releasePiano();action(20,Number(button.dataset.midi));};
 on(piano,'pointerdown',e=>{const button=e.target.closest('[data-midi]');if(!button)return;if(e.ctrlKey){e.preventDefault();e.stopImmediatePropagation();open(button);}else if(e.pointerType==='touch'){if(hold)clearTimeout(hold.timer);hold={id:e.pointerId,x:e.clientX,y:e.clientY,fired:false,timer:setTimeout(()=>{if(hold){hold.fired=true;open(button);}},550)};}},{capture:true});
 on(piano,'pointermove',e=>{if(hold&&hold.id===e.pointerId&&Math.hypot(e.clientX-hold.x,e.clientY-hold.y)>7){clearTimeout(hold.timer);hold=null;}},{capture:true});
 for(const type of ['pointerup','pointercancel'])on(piano,type,e=>{if(hold&&hold.id===e.pointerId){clearTimeout(hold.timer);if(hold.fired){e.preventDefault();e.stopImmediatePropagation();}hold=null;}},{capture:true});
 on(piano,'keydown',e=>{const button=e.target.closest('[data-midi]');if(button&&e.ctrlKey&&e.key==='Enter'){e.preventDefault();e.stopImmediatePropagation();open(button);}},{capture:true});
 return {receive,dispose(){if(hold)clearTimeout(hold.timer);for(const w of widgets.values())w.cancel();abort.abort();sceneBar.remove();dialog.remove();}};
}
