// SPDX-License-Identifier: MIT
import {panelUI,downloadFile,syncFiles} from './panel-ui.js';
export function mountRecording(host,options){
 const {get,set,action,choose,editor,report,noun='bell'}=options,ui=panelUI(host,options),{el,on,button,row,note,toggle,choice,select,dial}=ui;
 const names=['Strip','Mics','Shape','Space','Compare'];let data,slot=0,section=0,active=false,stamp='',busy=false,fileMessage='';
 const fields=()=>data.fields,f=key=>fields()[key],v=key=>Number(get(f(key).id)||0);
 const presetPath=()=>`${editor().ENV.HOME}/.pulso-recording-v1-${data.section}-${data.recall}.txt`;
 const refresh=()=>{stamp='';render();};
 function status(text){const s=host.querySelector('.recording-status');if(s)s.textContent=text;}
 async function persist(fn){if(busy)return;fileMessage='';busy=true;try{fn();await syncFiles(editor());}catch(e){report(e);fileMessage=e.message;status(fileMessage);}finally{busy=false;}}
 async function importPreset(file){if(!file)return;fileMessage='';try{if(file.size>65536)throw Error('Choose a recording preset smaller than 64 KiB.');const fs=editor().FS,path=presetPath(),prior=fs.analyzePath(path).exists?fs.readFile(path):null;fs.writeFile(path,new Uint8Array(await file.arrayBuffer()));action(45);if(data.message!=='Preset loaded'){if(prior)fs.writeFile(path,prior);else fs.unlink(path);throw Error(data.message);}await syncFiles(editor());}catch(e){report(e);fileMessage=e.message;status(fileMessage);}}
 function render(){
  ui.reset();if(!active||!data)return;stamp=`${slot}:${section}:${data.secondary}`;on(host,'click',()=>{fileMessage='';},{capture:true});
  const header=el('header','studio-header'),tools=row();header.append(el('h2','',`MIC + FX / ${String(slot+1).padStart(2,'0')}`));tools.append(toggle(f('match').id,'Level match'),toggle(f('bypass').id,'Bypass FX'),button('Close',()=>choose('All')));header.append(tools);host.append(header,ui.tabs(names,section,show,'Recording panels'));
  const content=el('div','studio-content');content.setAttribute('role','tabpanel');content.setAttribute('aria-label',names[section]);host.append(content);
  const b=section===1&&data.secondary;
  if(section<=1){
   if(section===1){const r=row();for(let i=0;i<2;i++){const key=button(i?'Mic B':'Mic A',()=>{action(46,i);refresh();});key.setAttribute('aria-pressed',String(!!i===b));r.append(key);}r.append(toggle(f(b?'back_b':'back').id,'Face away'));content.append(r);}
   const selectors=row('studio-choice-grid');selectors.append(choice(f(b?'model_b':'model_a'),b?'Mic B model':'Mic A model'));if(section===1)selectors.append(choice(f(b?'pattern_b':'pattern'),b?'Mic B pattern':'Mic A pattern'));content.append(selectors);
  }
  if(section===3){const r=row('studio-choice-grid');r.append(select('Room source',[[0,'Synthetic room'],[1,'Imported room']],()=>v('custom_ir'),n=>set(f('custom_ir').id,n)),choice(f('space'),'Room character'),choice(f('sync'),'Echo sync'));content.append(r,button('Import room WAV…',()=>choose('Outputs')),note('Room acoustics, reverb FX and echo use their existing shared controls.'));}
  if(section<4){
   if(section===2)content.append(el('h3','','Transients · saturation · output'));
   const grid=row('studio-knob-grid recording-knob-grid');(data.pages[section+'-'+(b?1:0)]||[]).forEach((field,i)=>{if(section===2&&i===4){const title=el('h3','','Parametric EQ · compression');title.className='recording-grid-heading';grid.append(title);}grid.append(dial(field));});content.append(grid);
   if(section===2)content.append(note('Limit at 0 dB is off. Lower it to set the output ceiling.'));
   if(section===0)content.append(note('Echo time follows tempo when sync is enabled in Space.'));
   if(section===1){const r=row();for(const [key,label]of [['mute_a','Mute A'],['mute_b','Mute B'],['invert_b','Flip B'],['align','Align']])r.append(toggle(f(key).id,label));if(!b&&f('polarity_a'))r.append(toggle(f('polarity_a').id,'Invert A'));content.append(r);if(!b&&f('delay_a')){const grid=row('studio-knob-grid');grid.append(dial(f('delay_a')));content.append(grid);}const polar=el('figure','studio-graph recording-polar');polar.innerHTML='<figcaption><strong>Microphone polar response</strong><span class="polar-state"></span></figcaption><svg viewBox="0 0 240 240" role="img" tabindex="0" aria-label="Microphone polar response. Drag or use arrow keys to orbit; Shift-drag changes distance."><circle class="polar-guide" cx="120" cy="120" r="96"/><path class="polar-guide" d="M24 120H216M120 24V216M52 52L188 188M52 188L188 52"/><path class="polar-positive"/><path class="polar-negative"/><circle class="polar-capsule" r="5"/><circle class="polar-origin" cx="120" cy="120" r="3"/></svg><p class="studio-note">Drag to orbit · Shift-drag for distance · arrow keys to position</p>';content.append(polar);bindPolar(polar.querySelector('svg'));}
  }else{
   content.append(el('h3','',`Compare · current ${noun} + effects`));const banks=row();for(let i=0;i<2;i++){const key=button(i?'B':'A',()=>action(40,i));key.dataset.bank=i;banks.append(key);}banks.append(button('Copy to other bank',()=>action(41)));content.append(banks,note('Switch banks to store the current sound and hear the other snapshot.'));
   const selectors=row('studio-choice-grid');selectors.append(select('Preset scope',['All','Mics','Inserts','Space'].map((n,i)=>[i,n]),()=>data.section,n=>action(42,n)),select('Recording preset slot',[0,1,2].map(n=>[n,`User ${n+1}`]),()=>data.recall,n=>action(43,n)));content.append(el('h3','','Recording presets'),selectors);
   const tools=row();tools.append(button('Load recording preset',()=>action(45)),button('Save recording preset',()=>persist(()=>action(44))),button('Export recording preset',()=>persist(()=>{action(44);if(data.message!=='Preset saved')throw Error(data.message);downloadFile(editor().FS.readFile(presetPath()),`pulso-recording-v1-${data.section}-${data.recall}.txt`,'text/plain');})));
   const input=el('input');input.type='file';input.accept='.txt';input.hidden=true;input.setAttribute('aria-label','Import recording preset');on(input,'change',()=>{importPreset(input.files[0]);input.value='';});tools.append(button('Import recording preset',()=>input.click()),input);content.append(tools,note('Local slots are shared by both web interfaces on this browser. Import or export the native recording preset files to move them between devices.'));
  }
  const msg=el('p','recording-status');msg.setAttribute('role','status');content.append(msg);update();
 }
 function bindPolar(svg){
  let drag=null;const ids=()=>({az:f(data.secondary?'az_b':'az').id,el:f(data.secondary?'el_b':'el').id,cm:f(data.secondary?'cm_b':'distance_a').id});
  on(svg,'pointerdown',e=>{if(e.button||!data.polar?.enabled)return;e.preventDefault();const p=ids();drag={pointer:e.pointerId,x:e.clientX,y:e.clientY,az:get(p.az),el:get(p.el),cm:get(p.cm),shift:e.shiftKey};svg.setPointerCapture(e.pointerId);svg.focus();});
  on(svg,'pointermove',e=>{if(!drag||e.pointerId!==drag.pointer)return;const p=ids(),dx=e.clientX-drag.x,dy=e.clientY-drag.y;if(drag.shift)set(p.cm,drag.cm-dy*.75);else{set(p.az,((drag.az+dx*1.5+540)%360+360)%360-180);set(p.el,drag.el-dy);}});
  for(const name of ['pointerup','pointercancel','lostpointercapture'])on(svg,name,()=>drag=null);
  on(svg,'keydown',e=>{if(!data.polar?.enabled||!['ArrowLeft','ArrowRight','ArrowUp','ArrowDown'].includes(e.key))return;e.preventDefault();const p=ids(),x=['ArrowLeft','ArrowRight'].includes(e.key),id=x?p.az:p.el;set(id,Number(get(id))+(e.key==='ArrowRight'||e.key==='ArrowUp'?1:-1)*(e.shiftKey?10:1));});
 }
 function update(){
  if(!active||!data)return;ui.update();for(const key of host.querySelectorAll('[data-bank]'))key.setAttribute('aria-pressed',String(Number(key.dataset.bank)===data.bank));
  const shape=host.querySelector('.recording-polar'),p=data.polar;if(shape&&p){const paths=['',''];for(let i=1;i<p.points.length;i++){const a=p.points[i-1],b=p.points[i];paths[a[2]<0?1:0]+=`M${120+a[0]*96} ${120+a[1]*96}L${120+b[0]*96} ${120+b[1]*96}`;}shape.querySelector('.polar-positive').setAttribute('d',p.enabled?paths[0]:'');shape.querySelector('.polar-negative').setAttribute('d',p.enabled?paths[1]:'');const dot=shape.querySelector('.polar-capsule');dot.setAttribute('cx',120+p.capsule[0]*90);dot.setAttribute('cy',120+p.capsule[1]*90);dot.style.opacity=p.enabled?'1':'0';shape.querySelector('.polar-state').textContent=p.enabled?(data.secondary?'Mic B':'Mic A'):(data.secondary?'Mic B is off':'Classic pickup');shape.dataset.enabled=p.enabled;shape.dataset.pattern=p.pattern;}
  const time=data.pages['3-0'][5]?.id;for(const card of host.querySelectorAll('.knob')){const disabled=card.dataset.base===time&&v('sync')!==0;card.classList.toggle('control-inactive',disabled);for(const input of card.querySelectorAll('button,input'))input.disabled=disabled;}
  const character=host.querySelector('select[aria-label="Room character"]');if(character)character.disabled=!!v('custom_ir');status(fileMessage||(section===4?data.message:''));
 }
 function show(index){section=typeof index==='string'?names.indexOf(index):index;if(section<0)section=0;stamp='';render();}
 return {show,setActive(value){if(active===value)return;active=value;host.hidden=!value;stamp='';render();},update(next,currentSlot){if(next)data=next;if(currentSlot!==undefined)slot=currentSlot;if(!active)return;if(stamp!==`${slot}:${section}:${data?.secondary}`)render();else update();},dispose(){ui.dispose();}};
}
