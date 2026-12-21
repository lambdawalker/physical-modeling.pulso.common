// SPDX-License-Identifier: MIT
// Shared geometry and persistence contract, exercised against each real product
// and against a small standalone frame in Common's own CI.
const {chromium}=require('playwright');
const fs=require('node:fs'),path=require('node:path'),http=require('node:http'),assert=require('node:assert/strict');
const root=path.resolve(process.argv[2]),fixture=process.argv.includes('--fixture');
const fixtureHTML=`<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><link rel="stylesheet" href="editor.css"><link rel="stylesheet" href="instrument-editor.css"><link rel="stylesheet" href="instrument-controls.css"><link rel="stylesheet" href="surface-pad.css"></head><body data-view="html"><main><div id="viewport" class="html pulso-product"></div></main><script type="module">
import {workspaceMarkup,slotBankMarkup,mountInstrumentLayout,loadInstrumentLayoutStyles} from './instrument-layout.js';
import {icon} from './icons.js';
import {createKnob} from './knob.js';
await loadInstrumentLayoutStyles();const root=document.querySelector('#viewport');
root.innerHTML='<header class="instrument-header"><strong class="wordmark">PULSO</strong><div class="preset-picker"><button>‹</button><select><option>Studio</option></select><button>›</button></div>'+slotBankMarkup({noun:'drum',plural:'Drums'})+'</header>'+workspaceMarkup({modes:'<button aria-pressed="true">'+icon('graphic_eq')+'</button><button>'+icon('pan_tool')+'</button>',actions:'<button>'+icon('mic')+'Mic</button><button>'+icon('tune')+'FX</button><button>'+icon('model')+'Model</button><button>'+icon('cable')+'I/O</button>',tools:'<button>'+icon('center_focus_strong')+'</button><button>'+icon('restart_alt')+'</button>',heading:'<h2>All</h2><span class="current-slot">DRUM 1</span><label class="search-label">'+icon('search')+'<input type="search" placeholder="Search knobs…"></label><button class="search-scope">Current</button><button class="clear-search">×</button>',content:'<div class="knobs"></div>',camera:'<button>Orbit left</button><button>Orbit right</button>'})+'<nav class="instrument-tabs"><button>All</button><button>Play</button><button>Body</button></nav><div class="performance-row"><div class="landscape-dock-host"></div><div class="piano-dock" style="min-height:150px">Performance keyboard</div></div>';
window.knobValues={};const info={},widgets=new Map();
for(let i=1;i<=24;i++){const id=String(i),depth=String(i+100);info[id]={label:i===2?'Mallet contact point':'Control '+i,minValue:0,maxValue:127,discreteStep:.5,defaultValue:64,units:'%'};info[depth]={label:'Control '+i+' variation',minValue:0,maxValue:100,discreteStep:1,defaultValue:10,units:'%'};window.knobValues[id]=64;window.knobValues[depth]=10;}
for(let i=1;i<=24;i++){const id=String(i),depth=String(i+100);document.querySelector('.knobs').append(createKnob({id,depth,info,get:id=>window.knobValues[id],set:(id,value)=>{window.knobValues[id]=value;widgets.get(id).update(value);},register:(id,w)=>widgets.set(id,w),cc:{read:()=>-1,open:id=>window.assigned=id}}));}
window.frame=mountInstrumentLayout(root,{storageKey:'layout-fixture',legacyKeys:['old-layout'],onVisibilityChange:v=>window.sceneVisible=v});
window.slots=Array.from({length:8},(_,i)=>({name:'Studio drum '+(i+1),code:'STD '+(i+1)}));
window.frame.updateSlots({slots:window.slots,count:8,max:12,selected:0,noun:'drum',onSelect:i=>window.selectedSlot=i});
const dock=document.createElement('div');dock.className='surface-pad';dock.innerHTML='<div class="surface-tools"><button>○</button><button>□</button><button>↗</button></div><div class="surface-chart" style="border:1px solid #44dec8"></div><div class="surface-selectors"><button>S1</button><button>S2</button><button>S3</button></div>';window.frame.placePerformanceDock(dock);window.ready=true;
</script></body></html>`;
const server=http.createServer((req,res)=>{
 const pathname=decodeURIComponent(req.url.split('?')[0]);
 if(fixture&&pathname==='/fixture.html'){res.setHeader('Content-Type','text/html');res.end(fixtureHTML);return;}
 const file=path.resolve(root,'.'+pathname);if(!file.startsWith(root+path.sep)){res.writeHead(403).end();return;}
 fs.readFile(file,(e,bytes)=>{if(e){res.writeHead(404).end();return;}res.setHeader('Content-Type',file.endsWith('.js')?'text/javascript':file.endsWith('.css')?'text/css':file.endsWith('.wasm')?'application/wasm':file.endsWith('.html')?'text/html':'application/octet-stream');res.end(bytes);});
});
(async()=>{
 await new Promise(r=>server.listen(0,'127.0.0.1',r));
 const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--no-sandbox','--autoplay-policy=no-user-gesture-required','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
 try{
  const page=await browser.newPage({viewport:{width:1360,height:1000}}),errors=[];
  page.on('pageerror',e=>errors.push(e.message));
  if(!fixture)await page.addInitScript(()=>{const Original=AudioWorkletNode;window.AudioWorkletNode=class extends Original{constructor(...a){super(...a);window.testNode=this;}};});
  else await page.addInitScript(()=>localStorage.setItem('old-layout',JSON.stringify({width:46,height:390,collapsed:false})));
  await page.goto(`http://127.0.0.1:${server.address().port}/${fixture?'fixture.html':'index.html'}`);
  if(fixture)await page.waitForFunction(()=>window.ready);
  else{await page.locator('#start').click();await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');await page.selectOption('#view','html');await page.waitForFunction(()=>!document.querySelector('#view').disabled&&document.querySelector('.pulso-layout'));}
  const settled=()=>page.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r))));
  const geometry=()=>page.evaluate(()=>{const box=s=>{const r=document.querySelector(s).getBoundingClientRect();return {x:r.x,y:r.y,width:r.width,height:r.height,right:r.right,bottom:r.bottom};};return {stage:box('.stage-card'),controls:box('.controls-scroll'),workspace:box('.instrument-workspace'),input:box('.search-label input'),heading:box('.controls-heading'),body:document.documentElement.scrollWidth,screen:innerWidth};});
  const equalPanels=async()=>{await settled();const g=await geometry();assert(Math.abs(g.stage.y-g.controls.y)<1,'Panel top edges align');assert(Math.abs(g.stage.height-g.controls.height)<1,'Stage and knob panel share exact height');assert(g.stage.height>=270);assert(g.body<=g.screen+1,'No horizontal page overflow');assert(g.input.y>=g.heading.y&&g.input.bottom<=g.heading.bottom+1,'Search stays aligned within heading');return g;};
  let before=await equalPanels();
  if(fixture){
   const knob=page.locator('.pulso-knob[data-base="1"]');await knob.hover();
   await page.keyboard.down('Control');await page.mouse.wheel(0,-80);await page.keyboard.up('Control');
   await page.waitForFunction(()=>window.knobValues['1']===64.5);assert.equal(await page.evaluate(()=>window.knobValues['101']),10);
   await page.keyboard.down('Control');await page.keyboard.down('Shift');await page.mouse.wheel(0,-80);await page.keyboard.up('Shift');await page.keyboard.up('Control');
   await page.waitForFunction(()=>window.knobValues['101']===11);assert.equal(await page.evaluate(()=>window.knobValues['1']),64.5);
   const input=knob.getByRole('spinbutton',{name:'Control 1 value',exact:true});await input.fill('21.5');await input.press('Enter');assert.equal(await page.evaluate(()=>window.knobValues['1']),21.5);
   await knob.locator('.base-cc').click();assert.equal(await page.evaluate(()=>window.assigned),'1');
   const inner=await knob.locator('.dial-inner').boundingBox(),outer=await knob.locator('.dial-outer').boundingBox(),art=await knob.locator('.dial-inner svg').boundingBox();
   const adjacent=await page.locator('.pulso-knob[data-base="2"] .dial-inner').boundingBox();assert(Math.abs(inner.y-adjacent.y)<1,'One- and two-line labels keep adjacent dials aligned');
   assert(inner.width>=44&&outer.width>inner.width,'Shared knobs retain usable center and annular targets');assert(Math.abs(art.width-art.height)<1,'Shared knob artwork stays circular');
  }

  const snapshot=fixture?null:await page.evaluate(async()=>{window.originalNode=window.testNode;return window.testNode.getParameterValues(false);});
  const width=page.locator('.width-divider'),height=page.locator('.height-divider');
  await width.focus();await page.keyboard.press('ArrowRight');let after=await equalPanels();assert(after.stage.width>before.stage.width+5);
  const w=await width.boundingBox();await page.mouse.move(w.x+w.width/2,w.y+w.height/2);await page.mouse.down();await page.mouse.move(w.x+w.width/2-55,w.y+w.height/2,{steps:5});await page.mouse.up();after=await equalPanels();assert(after.stage.width<before.stage.width);
  const h=await height.boundingBox();await page.mouse.move(h.x+h.width/2,h.y+h.height/2);await page.mouse.down();await page.mouse.move(h.x+h.width/2,h.y+h.height/2+60,{steps:5});await page.mouse.up();after=await equalPanels();assert(after.stage.height>=before.stage.height+58,'Height handle resizes both panels');
  await height.focus();await page.keyboard.press('ArrowUp');const savedHeight=Number(await height.getAttribute('aria-valuenow')),savedWidth=Number(await width.getAttribute('aria-valuenow'));
  await page.locator('.stage-panel>summary').click();await page.waitForFunction(()=>document.querySelector('.pulso-layout').classList.contains('stage-collapsed'));
  assert.equal(await page.locator('.stage-zone').isVisible(),false);assert(await page.locator('.stage-restore').isVisible());
  const collapsed=await page.locator('.controls-panel').boundingBox(),workspace=await page.locator('.instrument-workspace').boundingBox();assert(Math.abs(collapsed.width-workspace.width)<1,'Collapse reclaims the entire stage column');
  if(fixture){assert.equal(await page.evaluate(()=>window.sceneVisible),false);await page.reload();await page.waitForFunction(()=>window.ready);}
  else{await page.selectOption('#view','native');await page.waitForFunction(()=>!document.querySelector('#view').disabled);await page.selectOption('#view','html');await page.waitForFunction(()=>!document.querySelector('#view').disabled);}
  assert(await page.locator('.stage-restore').isVisible(),'Collapsed state survives UI replacement');
  assert.equal(Number(await height.getAttribute('aria-valuenow')),savedHeight);assert.equal(Number(await width.getAttribute('aria-valuenow')),savedWidth);
  await page.locator('.stage-restore').click();await equalPanels();
  if(fixture){await page.locator('.slot-card[data-slot="1"]').click();assert.equal(await page.evaluate(()=>window.selectedSlot),1);await page.evaluate(()=>{window.slots[2]={name:'Changed offscreen drum',code:'CHANGED'};window.frame.updateSlots({slots:window.slots,count:8,max:12,selected:1,noun:'drum'});});assert.match(await page.locator('.slot-card[data-slot="2"]').getAttribute('aria-label'),/Changed offscreen drum/);assert.equal(await page.locator('.slot-card[data-slot="2"] .slot-name').textContent(),'CHANGED');}
  const capture=async name=>{if(!process.env.SCREENSHOT_DIR)return;fs.mkdirSync(process.env.SCREENSHOT_DIR,{recursive:true});await page.screenshot({path:path.join(process.env.SCREENSHOT_DIR,`shared-layout-${name}.png`),fullPage:true});};
  await capture('desktop');
  for(const [widthValue,heightValue,name]of [[844,390,'landscape'],[768,1024,'portrait'],[390,844,'phone']]){
   await page.setViewportSize({width:widthValue,height:heightValue});await settled();const g=await geometry();assert(g.body<=g.screen+1,`${name} fits screen`);
   if(widthValue>heightValue)await equalPanels();
   const cards=await page.locator('.slot-card').evaluateAll(bs=>bs.map(b=>b.getBoundingClientRect().height));assert(cards.length>0&&cards.every(h=>h===cards[0]),'Slot cards share dimensions');
   assert.equal(await page.locator('.stage-panel>summary').count(),1);await capture(name);
  }
  if(!fixture){assert(await page.evaluate(()=>window.originalNode===window.testNode),'Layout changes retain audio node');assert.deepEqual(await page.evaluate(()=>window.testNode.getParameterValues(false)),snapshot,'Layout changes do not write host controls');}
  assert.deepEqual(errors,[]);console.log('Shared layout alignment, pointer/keyboard resizing, slots, collapse, persistence and responsive geometry passed');
 }finally{await browser.close();server.close();}
})().catch(e=>{console.error(e);process.exitCode=1;server.close();});
