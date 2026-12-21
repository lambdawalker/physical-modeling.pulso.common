// SPDX-License-Identifier: MIT
// Structured Studio views share parameter IDs, presets, and mode geometry with
// the native editor. Spectrum meters come from the existing audio snapshot.
export function mountStudio(host,{info,get,set,knob,clearKnobs,action,choose,request,refresh,report,noun='bell',bodyLinks=[['Shell & material','Shell'],['Bell condition','Condition']],contactLinks=[['Open Mallet controls','Mallet']],contactTitle='Mallet and strike',contactText='Mallet properties are in the Mallet panel. Each key’s execution profile defines position, velocity, angle, motion and hand contact.'}){
 const tabs=['Bodies','Contact','Player','Outputs','Inspect'];
 let schema,slot=0,count=0,section='Bodies',active=false,signature='',abort=new AbortController(),frame=0,lastFrame=0,disposed=false;
 let importMessage='',importing=false;
 const field=key=>schema?.fields[key],id=key=>field(key)?.id,value=key=>Number(get(id(key))??0);
 const available=key=>{const parameter=info[id(key)];return !!parameter&&!parameter.hidden&&!parameter.readOnly&&parameter.enabled!==false;};
 const $=selector=>host.querySelector(selector),on=(el,type,fn,options={})=>el?.addEventListener(type,fn,{...options,signal:abort.signal});
 const element=(tag,className,text)=>{const el=document.createElement(tag);if(className)el.className=className;if(text!==undefined)el.textContent=text;return el;};
 const note=text=>element('p','studio-note',text);
 function button(text,fn,className=''){const el=element('button',className,text);el.type='button';on(el,'click',fn);return el;}
 function toggle(key,label){const f=field(key);if(!f||!info[f.id])return null;const el=button(label||f.label,()=>set(f.id,value(key)?0:1),'studio-toggle');el.dataset.toggle=f.id;el.setAttribute('aria-pressed',String(!!value(key)));return el;}
 function controls(parent,keys){for(const key of keys){const el=toggle(key);if(el)parent.append(el);}}
 function choice(key,label){const f=field(key);if(!f||!info[f.id])return element('span');const wrap=element('label','studio-choice'),select=element('select');wrap.append(element('span','',label||f.label),select);select.setAttribute('aria-label',label||f.label);select.dataset.value=f.id;f.choices.forEach((name,n)=>select.add(new Option(name,String(n))));on(select,'change',()=>set(f.id,Number(select.value)));return wrap;}
 function dial(key,label){const f=field(key);return f?dialId(f.id,label||f.label):element('span');}
 function dialId(parameter,label){if(!info[parameter])return element('span');const card=knob(parameter);if(label)card.querySelector('.knob-title').textContent=label;return card;}
 function row(className='studio-row'){return element('div',className);}
 function pad(){
  const group=element('section','studio-pad-section');group.append(element('h3','','Auxiliary damping pad'));
  const selector=element('label','studio-choice'),select=element('select');selector.append(element('span','',`${noun[0].toUpperCase()+noun.slice(1)} under pad`),select);select.setAttribute('aria-label',`${noun[0].toUpperCase()+noun.slice(1)} under auxiliary pad`);select.dataset.value=id('rest_part');
  for(let n=1;n<=info[id('rest_part')].maxValue;n++)select.add(new Option(`${noun[0].toUpperCase()+noun.slice(1)} ${n}${n>count?' · inactive':''}`,String(n)));
  on(select,'change',()=>set(id('rest_part'),Number(select.value)));
  const area=element('div','studio-pad');area.tabIndex=0;area.setAttribute('role','group');area.setAttribute('aria-label','Auxiliary pad position. Drag or use arrow keys.');
  area.innerHTML='<span class="studio-pad-x"></span><span class="studio-pad-y"></span><span class="studio-pad-point"></span>';
  let pointer=null;
  const place=e=>{const r=area.getBoundingClientRect();set(id('rest_x'),Math.max(0,Math.min(100,(e.clientX-r.left)/r.width*100)));set(id('rest_y'),Math.max(0,Math.min(100,(e.clientY-r.top)/r.height*100)));};
  on(area,'pointerdown',e=>{if(e.button||pointer!==null)return;e.preventDefault();pointer=e.pointerId;area.setPointerCapture(pointer);area.focus();place(e);});
  on(area,'pointermove',e=>{if(e.pointerId===pointer)place(e);});for(const event of ['pointerup','pointercancel','lostpointercapture'])on(area,event,()=>pointer=null);
  on(area,'keydown',e=>{if(!['ArrowLeft','ArrowRight','ArrowUp','ArrowDown'].includes(e.key))return;e.preventDefault();const step=e.shiftKey?10:1;const horizontal=e.key==='ArrowLeft'||e.key==='ArrowRight';set(id(horizontal?'rest_x':'rest_y'),value(horizontal?'rest_x':'rest_y')+(['ArrowLeft','ArrowUp'].includes(e.key)?-step:step));});
  const numbers=row('studio-pad-values');for(const [key,label] of [['rest_x','Pad X'],['rest_y','Pad Y']]){const l=element('label'),input=element('input');input.type='number';input.min=0;input.max=100;input.step=1;input.dataset.value=id(key);input.setAttribute('aria-label',label);l.append(element('span','',label),input);on(input,'change',()=>{if(Number.isFinite(input.valueAsNumber))set(id(key),input.valueAsNumber);});numbers.append(l);}
  group.append(selector,area,numbers,note('Resting pad contact. This is separate from the player’s hand in the execution profile.'));return group;
 }
 function render(){
  abort.abort();abort=new AbortController();clearKnobs();host.replaceChildren();if(!schema||!active)return;
  signature=JSON.stringify([slot,count,section,!!schema]);
  const header=element('header','studio-header'),title=element('h2','',`STUDIO / ${String(slot+1).padStart(2,'0')}`),tools=row();
  for(const [name,parameter]of [['Level match',schema.match],['Bypass FX',schema.bypass]]){const b=button(name,()=>set(parameter,get(parameter)?0:1));b.dataset.toggle=parameter;b.setAttribute('aria-pressed',String(!!get(parameter)));tools.append(b);}
  const close=button('Close',()=>choose('All'),'studio-close');close.setAttribute('aria-label','Close Studio');tools.append(close);header.append(title,tools);host.append(header);
  const nav=element('div','studio-tabs');nav.setAttribute('role','tablist');nav.setAttribute('aria-label','Studio panels');
  for(const name of tabs){const b=button(name,()=>show(name));b.setAttribute('role','tab');b.id='studio-tab-'+name.toLowerCase();b.setAttribute('aria-controls','studio-content');b.setAttribute('aria-selected',String(section===name));b.tabIndex=section===name?0:-1;
   on(b,'keydown',e=>{if(!['ArrowLeft','ArrowRight','Home','End'].includes(e.key))return;e.preventDefault();const next=e.key==='Home'?0:e.key==='End'?tabs.length-1:(tabs.indexOf(name)+(e.key==='ArrowRight'?1:-1)+tabs.length)%tabs.length;show(tabs[next]);host.querySelector('[role=tab][aria-selected=true]').focus();});nav.append(b);}
  host.append(nav);const content=element('div','studio-content');content.id='studio-content';content.setAttribute('role','tabpanel');content.setAttribute('aria-labelledby','studio-tab-'+section.toLowerCase());host.append(content);
  if(section==='Bodies'){
   const hasPad=['damper','pressure','rest_part','rest_x','rest_y'].every(available)&&Number.isFinite(info[id('rest_part')].maxValue)&&info[id('rest_part')].maxValue>=1;
   const toggles=row();controls(toggles,['radiation','sympathy','persistence',...(hasPad?['damper']:[])]);content.append(toggles);
   if(hasPad){const body=row('studio-body-grid');body.append(dial('pressure','Pad pressure'),pad());content.append(body);}
   const links=row();bodyLinks.forEach(([label,target])=>links.append(button(label,()=>choose(target))));content.append(links,note(`Physical properties use the selected ${noun}’s controls.`));
  }else if(section==='Contact'){
   content.append(element('h3','',contactTitle),note(contactText));
   const links=row();contactLinks.forEach(([label,target])=>links.append(button(label,()=>choose(target))));content.append(links,note('Ctrl-click a piano key, or hold it on touch, to edit its execution profile.'));
  }else if(section==='Player'){
   const toggles=row();controls(toggles,['hands','alternate','humanize','profiles']);content.append(toggles,choice('style','Player style'));
   const grid=row('studio-knob-grid');for(const key of ['left_power','right_power','left_scatter','right_scatter'])grid.append(dial(key));content.append(grid);
   const choices=row('studio-choice-grid');choices.append(choice('left_touch','Left touch'),choice('right_touch','Right touch'));content.append(choices,note('Two hands enables strength, scatter and touch. Profiles enables the selected player style.'));
  }else if(section==='Outputs'){
   if(schema.multi){const routes=row();controls(routes,['independent_out']);routes.append(choice('route','Output routing'));content.append(routes);}
   else content.append(note('Stereo mix. Separate output buses are available in the native Multi edition.'));
   content.append(element('h3','',`Recording presets · current ${noun}`));const presets=row('studio-presets');['Close','Overhead','Live stage'].forEach((name,n)=>presets.append(button(name,()=>action(36,n))));content.append(presets);
   const room=row('studio-output-grid'),ir=element('section','studio-ir'),toggles=row();controls(toggles,['custom_ir']);toggles.append(button('Microphones',()=>choose('Microphones')));ir.append(toggles);
   const upload=element('input');upload.type='file';upload.accept='.wav,audio/wav,audio/x-wav';upload.hidden=true;upload.setAttribute('aria-label','Import room impulse WAV');
   const importButton=button('Import WAV',()=>upload.click(),'studio-import');on(upload,'change',()=>importIR(upload.files[0]));ir.append(importButton,upload);
   const status=element('p','studio-ir-status');status.setAttribute('role','status');ir.append(status,note('Mono or stereo PCM / float WAV · up to 32 MiB. Room level is shared with the Room panel.'));
   on(ir,'dragover',e=>{e.preventDefault();ir.classList.add('dragover');});on(ir,'dragleave',()=>ir.classList.remove('dragover'));on(ir,'drop',e=>{e.preventDefault();ir.classList.remove('dragover');importIR(e.dataTransfer.files[0]);});
   room.append(ir,dialId(schema.roomLevel,'Room level'));content.append(room,note('The B microphone becomes active when its polar pattern is enabled.'));
  }else{
   const tools=row();controls(tools,['analyzer','modes']);tools.append(button('Previous mode',()=>set(id('mode'),value('mode')<=1?16:value('mode')-1)));const output=element('output','studio-mode-number');output.setAttribute('aria-live','polite');tools.append(output,button('Next mode',()=>set(id('mode'),value('mode')>=16?1:value('mode')+1)));content.append(tools);
   const spectrum=element('figure','studio-graph studio-spectrum');spectrum.innerHTML='<figcaption><strong>Spectrum</strong><output class="studio-peak">Peak —</output></figcaption><svg viewBox="0 0 640 210" role="img" aria-label="Live engine spectrum"><g class="spectrum-grid"><path d="M30 35H620M30 100H620M30 165H620"/><text x="2" y="39">0</text><text x="0" y="104">−40</text><text x="0" y="169">−80</text></g><g class="spectrum-bars"></g><path class="spectrum-floor" d="M30 165H620"/><g class="spectrum-labels"><text x="30" y="195">30 Hz</text><text x="350" y="195">1 kHz</text><text x="563" y="195">20 kHz</text></g></svg><p class="studio-graph-status"></p>';
   const bars=spectrum.querySelector('.spectrum-bars');for(let n=0;n<schema.meters.bands.length;n++){const bar=document.createElementNS('http://www.w3.org/2000/svg','rect');bar.setAttribute('x',String(30+n*590/schema.meters.bands.length));bar.setAttribute('width',String(590/schema.meters.bands.length-3));bars.append(bar);}content.append(spectrum);
   const modes=element('figure','studio-graph studio-modes');modes.innerHTML='<figcaption><strong class="studio-mode-label">Body · approximate mode</strong><span class="studio-mode-status"></span></figcaption><svg viewBox="0 0 640 290" role="img" aria-label="Animated approximate body mode"><g class="mode-lines"></g></svg><p class="studio-note">Illustrative mode shape, matching the VST. This is not a measured vibration map.</p>';
   for(let row=0;row<19;row++)for(let side=0;side<2;side++){const path=document.createElementNS('http://www.w3.org/2000/svg','path');path.classList.add(side?'mode-negative':'mode-positive');modes.querySelector('.mode-lines').append(path);}content.append(modes);
  }
  update();
 }
 async function importIR(file){
  if(!file||importing)return;importing=true;importMessage='Loading room impulse…';update();
  try{
   if(file.size>33554432)throw Error('Choose a WAV smaller than 32 MiB.');
   await request('impulse',{bytes:new Uint8Array(await file.arrayBuffer())});
   // The engine publishes readiness on its next audio block.
   await new Promise(resolve=>setTimeout(resolve,120));await refresh();
   if(!get(schema.meters.irReady))throw Error('Could not load this impulse. Choose a non-silent mono/stereo PCM or float WAV.');
   importMessage=`Loaded ${file.name}`;
  }catch(error){importMessage=error.message;report(error);}finally{importing=false;update();}
 }
 function update(){
  if(!schema||disposed)return;
  for(const el of host.querySelectorAll('[data-toggle]'))el.setAttribute('aria-pressed',String(!!get(el.dataset.toggle)));
  for(const el of host.querySelectorAll('[data-value]'))if(document.activeElement!==el)el.value=String(Math.round(Number(get(el.dataset.value)||0)*100)/100);
  const area=$('.studio-pad');if(area){area.style.setProperty('--pad-x',value('rest_x')+'%');area.style.setProperty('--pad-y',value('rest_y')+'%');area.classList.toggle('pad-off',!value('damper'));area.setAttribute('aria-description',`X ${Math.round(value('rest_x'))}, Y ${Math.round(value('rest_y'))}`);}
  const status=$('.studio-ir-status');if(status){status.textContent=importMessage||(get(schema.meters.irReady)?'Room impulse loaded.':'No room impulse loaded.');$('.studio-import').disabled=importing;}
  const mode=$('.studio-mode-number');if(mode)mode.textContent=`Mode ${value('mode')}`;
  const peak=$('.studio-peak');if(peak){const enabled=!!value('analyzer'),hz=Number(get(schema.meters.peak)||0);peak.textContent=enabled?`Peak ${hz.toFixed(0)} Hz`:'Spectrum off';peak.dataset.hz=String(enabled?hz:0);
   const levels=schema.meters.bands.map(id=>enabled?Math.max(0,Math.min(1,Number(get(id)||0))):0);
   for(const [n,bar]of [...host.querySelectorAll('.spectrum-bars rect')].entries()){const h=levels[n]*130;bar.setAttribute('y',String(165-h));bar.setAttribute('height',String(h));bar.classList.toggle('spectrum-local-peak',levels[n]>.12&&(n===0||levels[n]>levels[n-1])&&(n===levels.length-1||levels[n]>=levels[n+1]));}
   $('.studio-spectrum').dataset.level=String(Math.max(...levels));$('.studio-graph-status').textContent=enabled?(levels.some(x=>x>.01)?'Live engine analysis':'Play a key to inspect the sound.'):'Enable Spectrum to analyze the sound.';
  }
  const label=$('.studio-mode-label');if(label)label.textContent=schema.modeMesh.label;
  const state=$('.studio-mode-status');if(state)state.textContent=value('modes')?'Animated':'Paused';
 }
 function animate(now){
  if(disposed)return;frame=requestAnimationFrame(animate);
  if(!active||section!=='Inspect'||document.hidden||now-lastFrame<66||!schema?.modeMesh||!host.getClientRects().length)return;
  const svg=$('.studio-modes svg');if(!svg)return;const box=svg.getBoundingClientRect();if(box.bottom<0||box.top>innerHeight)return;
  lastFrame=now;const phase=value('modes')?Math.sin(now*.0039):0,paths=host.querySelectorAll('.mode-lines path');
  schema.modeMesh.rows.forEach((points,row)=>{const lines=['',''];for(let j=1;j<points.length;j++){
   const project=p=>[320+195*p[0]+63*p[1],150+63*p[1]-18*p[0]-31.5*p[2]*phase];const a=project(points[j-1]),b=project(points[j]);const side=points[j][2]*phase<0?1:0;lines[side]+=`M${a[0].toFixed(2)} ${a[1].toFixed(2)}L${b[0].toFixed(2)} ${b[1].toFixed(2)}`;
  }for(let side=0;side<2;side++)paths[row*2+side]?.setAttribute('d',lines[side]);});svg.dataset.signature=String(schema.modeMesh.signature);svg.dataset.frame=String(Math.floor(now));
 }
 frame=requestAnimationFrame(animate);
 function show(next){if(!tabs.includes(next))return;section=next;signature='';render();}
 return {show,setActive(on){if(active===on)return;active=on;host.hidden=!on;signature='';render();},update(next,currentSlot,currentCount){if(next)schema=next;if(currentSlot!==undefined)slot=currentSlot;if(currentCount!==undefined)count=currentCount;if(!active)return;const stamp=JSON.stringify([slot,count,section,!!schema]);if(stamp!==signature){signature=stamp;render();}else update();},dispose(){disposed=true;cancelAnimationFrame(frame);abort.abort();clearKnobs();host.replaceChildren();}};
}
