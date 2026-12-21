// SPDX-License-Identifier: MIT
// Native kit, score and controller workflows. Products supply actions and labels,
// never a second serialization format or a second sequencer state.
import {panelUI,downloadFile,syncFiles} from './panel-ui.js';

export function mountWorkbench(host,options,config={}){
 const {get,action,choose,editor,report}=options;
 const ui=panelUI(host,options),{el,on,button,row,note,select,choice,dial,toggle}=ui;
 const pages=config.pages||['Library','Steps','MIDI'];
 const commands={cell:50,recipe:51,velocity:52,timing:53,copyPattern:54,bar:56,kitSlot:60,kit:61,exportMidi:62,learn:70,...config.actions};
 const perSlot=config.stepsPerSlot||32,perBar=config.stepsPerBar||16;
 const product=config.product||'pulso',saveKit=config.saveKit??1,loadKit=config.loadKit??2;
 let data,slot=0,count=0,active=false,section=pages[0],stamp='',busy=false,disposed=false,message='';
 const path=(name)=>`${editor().ENV.HOME}/${config.storageDir}/${name}`;
 const kitPath=()=>path(`kit${data.slot}.txt`);
 function invoke(id,value=0,other=0){message='';action(id,value,other);update();}
 function actionButton(item,fallback){
  const run=()=>{invoke(item.action??fallback,item.id??0);const file=item.download,bytes=file&&editor()[file.property||'pulsoDownload'];if(bytes)downloadFile(bytes,file.filename||`${product}-performance.mid`,file.type||'audio/midi');};
  const key=button(item.label,()=>item.confirm?confirm(item.confirm,run):run());key.dataset.workAction='';key.workAction=item;return key;
 }
 async function persist(fn){
  if(busy||disposed)return;busy=true;message='';host.inert=true;const module=editor();
  try{const result=await fn();if(disposed)return;await syncFiles(module);if(!disposed)message=result||data.message||'';}
  catch(e){if(!disposed){message=e.message;report?.(e);}}
  finally{busy=false;if(!disposed){host.inert=false;update();}}
 }
 function confirm(text,fn){
  const dialog=el('dialog','work-confirm');
  dialog.append(el('p','',text),button('Cancel',()=>dialog.close()),button('Continue',()=>{dialog.close();fn();}));
  on(dialog,'close',()=>dialog.remove());host.append(dialog);dialog.showModal();
 }
 async function importFile(file,definition){
  await persist(async()=>{
   if(file.size>(definition.limit||2097152))throw Error('This file is too large.');
   const fs=editor().FS,p=path(definition.fileName(data)),parent=p.slice(0,p.lastIndexOf('/')),targetSlot=data.slot;
   const bytes=new Uint8Array(await file.arrayBuffer());
   if(disposed)return;
   if(data.slot!==targetSlot)throw Error('The selected kit slot changed. Select the intended slot and import again.');
   fs.mkdirTree(parent);const old=fs.analyzePath(p).exists?fs.readFile(p):null;
   try{
    fs.writeFile(p,bytes);
    invoke(definition.action??commands.kit,definition.value??loadKit);
    if(definition.success&&data.message!==definition.success)throw Error(data.message||'Unable to load this file');
   }catch(e){if(old)fs.writeFile(p,old);else if(fs.analyzePath(p).exists)fs.unlink(p);throw e;}
   return data.message;
  });
 }
 function importControl(definition){
  const input=el('input');input.type='file';input.accept=definition.accept||'.txt';input.hidden=true;input.setAttribute('aria-label',definition.label);
  on(input,'change',()=>{const file=input.files[0];input.value='';if(file)confirm(definition.confirm||'Apply this file to the current instrument?',()=>importFile(file,definition));});
  const wrap=row();wrap.append(button(definition.label,()=>input.click()),input);return wrap;
 }
 function render(){
  ui.reset();if(!active||!data)return;stamp=`${section}:${slot}:${count}:${data.bar??0}`;
  const header=el('header','studio-header');header.append(el('h2','',section.toUpperCase()),button('Close',()=>choose('All')));
  host.append(header,ui.tabs(pages,pages.indexOf(section),n=>show(pages[n]),'Instrument tools'));
  if(section==='Library'){
   if(config.storageDir){
    host.append(select('Kit slot',Array.from({length:config.kitSlots||8},(_,i)=>[i+1,`Kit ${i+1}`]),()=>data.slot,n=>invoke(commands.kitSlot,n)));
    const tools=row();
    tools.append(button('Save kit',()=>persist(()=>invoke(commands.kit,saveKit))),button('Load kit',()=>confirm('Replace the current kit from this slot?',()=>invoke(commands.kit,loadKit))));
    tools.append(button('Export kit',()=>persist(()=>{invoke(commands.kit,saveKit);if(data.message!==(config.savedMessage||'Kit saved'))throw Error(data.message);downloadFile(editor().FS.readFile(kitPath()),`${product}-kit${data.slot}.txt`,'text/plain');})));
    host.append(tools,importControl({label:'Import native kit',fileName:d=>`kit${d.slot}.txt`,success:config.loadedMessage||'Kit loaded',confirm:'Replace the current kit with this file?'}));
    host.append(note('Native kit files preserve the instrument settings. Recording presets are in Mic + FX / Compare.'));
   }
   for(const definition of config.extraImports||[])host.append(importControl(definition));
   const factories=config.factoryKits||data.factoryKits||[];
   if(factories.length){const presets=row();for(const item of factories)presets.append(button(item.label,()=>confirm(`Load ${item.label}?`,()=>invoke(item.action??commands.kit,item.id))));host.append(el('h3','','Factory kits'),presets);}
   const extra=row();for(const item of config.libraryActions||data.libraryActions||[])extra.append(actionButton(item,commands.kit));host.append(extra);
  }else if(section==='Steps'){
   const arrange=row('studio-knob-grid');for(const id of data.arrange||[]){if(!options.info[id])continue;const choices=options.choices?.()[id];arrange.append(choices?choice({id,label:options.info[id].label,choices}):dial({id}));}host.append(arrange);
   const tools=row();for(let bar=0;bar<Math.ceil(perSlot/perBar);bar++)tools.append(button(`Bar ${bar+1}`,()=>invoke(commands.bar,bar)));
   tools.append(button('Copy factory pattern',()=>confirm('Replace edited steps with the selected factory pattern?',()=>invoke(commands.copyPattern))));
   if(commands.exportMidi!==null)tools.append(button('Export MIDI',()=>{invoke(commands.exportMidi);if(editor().pulsoDownload)downloadFile(editor().pulsoDownload,`${product}-groove.mid`,'audio/midi');}));host.append(tools);
   const scroll=el('div','step-scroll'),grid=el('div','instrument-step-grid');grid.style.gridTemplateColumns=`70px repeat(${perBar},minmax(28px,1fr))`;grid.setAttribute('role','group');grid.setAttribute('aria-label','Step sequencer');
   for(let b=0;b<count;b++){
    const label=data.slotNames?.[b]||`${options.noun||'Instrument'} ${b+1}`;grid.append(el('strong','',label));
    for(let j=0;j<perBar;j++){const step=(data.bar||0)*perBar+j;if(step>=perSlot)break;const index=b*perSlot+step,key=button(String(j+1),()=>invoke(commands.cell,index));key.dataset.cell=index;key.setAttribute('aria-label',`${label}, step ${step+1}`);on(key,'contextmenu',e=>{e.preventDefault();invoke(commands.cell,index,1);});grid.append(key);}
   }
   scroll.append(grid);host.append(scroll);const edit=row('studio-choice-grid');
   edit.append(select('Hit recipe',(data.strokes||[]).map((n,i)=>[i,n]),()=>data.cells?.[slot*perSlot+data.step]?.art||0,n=>invoke(commands.recipe,n)));
   for(const [key,label,min,max,a]of [['velocity','Velocity',1,127,commands.velocity],['ms','Timing (ms)',config.timingMin??-24,config.timingMax??24,commands.timing]]){
    if(a===null)continue;const wrap=el('label','studio-choice'),input=el('input');input.type='number';input.min=min;input.max=max;input.step=1;input.dataset.stepValue=key;input.setAttribute('aria-label',label);on(input,'change',()=>{if(Number.isFinite(input.valueAsNumber))invoke(a,input.valueAsNumber);});wrap.append(el('span','',label),input);edit.append(wrap);
   }
   edit.append(button('Clear step',()=>invoke(commands.cell,slot*perSlot+data.step,1)));host.append(edit,note('Select a cell to edit or add a hit. Right-click clears it. Keyboard assignments are edited per key.'));
  }else if(section==='MIDI'){
   const controls=row();if(data.factoryCC!==undefined)controls.append(toggle(data.factoryCC,'Factory CC mappings'));
   if(commands.learn!==null)controls.append(button('Learn controller',()=>invoke(commands.learn,0)),button('Clear learned controllers',()=>confirm('Clear custom MIDI controller assignments?',()=>invoke(commands.learn,1))));
   for(const item of config.midiActions||data.midiActions||[])controls.append(actionButton(item,commands.kit));
   if(config.midiExport)controls.append(button('Export MIDI',()=>{invoke(commands.exportMidi);if(editor().pulsoDownload)downloadFile(editor().pulsoDownload,`${product}-performance.mid`,'audio/midi');else{message='No recorded notes to export yet.';update();}}));
   host.append(controls,note(config.midiNote||'Click a knob’s CC badge to assign its value or variation. Ctrl-click a piano key, or hold it on touch, to edit its execution profile.'));
  }
  const status=el('p','work-status');status.setAttribute('role','status');host.append(status);update();
 }
 function update(){
  if(!active||!data)return;ui.update();const status=host.querySelector('.work-status');if(status)status.textContent=message||data.message||'';
  for(const key of host.querySelectorAll('[data-work-action]')){const item=key.workAction;if(item.active){const pressed=!!data[item.active];key.setAttribute('aria-pressed',String(pressed));key.textContent=pressed&&item.activeLabel?item.activeLabel:item.label;}}
  for(const key of host.querySelectorAll('[data-cell]')){const index=Number(key.dataset.cell),s=data.cells?.[index];key.classList.toggle('has-hit',!!s?.velocity);key.setAttribute('aria-pressed',String(index===slot*perSlot+data.step));key.classList.toggle('playing',data.stepMeter!==undefined&&index%perSlot===Math.round(get(data.stepMeter))-1);key.title=s?.velocity?`${data.strokes?.[s.art]||'Hit'} · ${s.velocity} · ${s.ms||0} ms`:'Empty';}
  for(const input of host.querySelectorAll('[data-step-value]'))if(document.activeElement!==input)input.value=data.cells?.[slot*perSlot+data.step]?.[input.dataset.stepValue]||0;
 }
 function show(name){if(section===name&&active)return;section=name;message='';render();}
 return {show,setActive(v){if(active===v)return;active=v;host.hidden=!v;render();},update(next,currentSlot,currentCount){if(next)data=next;if(currentSlot!==undefined)slot=currentSlot;if(currentCount!==undefined)count=currentCount;if(!active)return;if(stamp!==`${section}:${slot}:${count}:${data?.bar??0}`)render();else update();},dispose(){disposed=true;host.inert=false;ui.dispose();}};
}
