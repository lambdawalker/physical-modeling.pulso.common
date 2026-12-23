// SPDX-License-Identifier: MIT
const {auditionNote}=require('./test-note.cjs');
// Exercise the real native and HTML editors, Wasm DSP and browser audio.
const {chromium}=require('playwright');
const http=require('node:http'),fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const root=path.resolve(process.argv[2]);
const server=http.createServer((req,res)=>{
 const file=path.resolve(root,'.'+decodeURIComponent(req.url.split('?')[0]));
 if(!file.startsWith(root+path.sep)){res.writeHead(403).end();return;}
 fs.readFile(file,(error,bytes)=>{if(error){res.writeHead(404).end();return;}
 res.setHeader('Content-Type',file.endsWith('.css')?'text/css':file.endsWith('.js')?'text/javascript':file.endsWith('.wasm')?'application/wasm':file.endsWith('.html')?'text/html':'application/json');res.end(bytes);});
});
(async()=>{
 await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
 const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--no-sandbox','--autoplay-policy=no-user-gesture-required','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
 try{
  const page=await browser.newPage({viewport:{width:1280,height:1100}}),errors=[];
  page.on('pageerror',error=>errors.push(error.message));
  await page.addInitScript(({webgl1})=>{
   if(webgl1){const get=HTMLCanvasElement.prototype.getContext;HTMLCanvasElement.prototype.getContext=function(type,...args){return type==='webgl2'?null:get.call(this,type,...args);};}
   // Reproduce a queued offscreen -> onscreen batch during layout startup.
   // The last entry must determine visibility, even if both arrive together.
   const Observer=IntersectionObserver;window.batchedStageVisibility=false;
   window.IntersectionObserver=class extends Observer{constructor(callback,options){super((entries,observer)=>{
    const latest=entries[entries.length-1];
    if(!window.batchedStageVisibility&&latest?.target.matches('.stage-canvas')&&latest.isIntersecting){window.batchedStageVisibility=true;callback([{target:latest.target,isIntersecting:false,time:latest.time-.1},...entries],observer);}else callback(entries,observer);
   },options);}};
   window.audioProbe={peak:0,frames:0,finite:true,script:0,worklet:0};
   const original=AudioContext.prototype.createScriptProcessor;
   AudioContext.prototype.createScriptProcessor=function(...args){window.audioProbe.script++;return original.apply(this,args);};
   const Node=AudioWorkletNode;
   window.AudioWorkletNode=class extends Node{constructor(...args){super(...args);window.testNode=this;window.audioProbe.worklet++;const meter=args[0].createAnalyser();this.connect(meter);const samples=new Float32Array(meter.fftSize);setInterval(()=>{meter.getFloatTimeDomainData(samples);window.audioProbe.frames+=samples.length;for(const value of samples){window.audioProbe.finite&&=Number.isFinite(value);window.audioProbe.peak=Math.max(window.audioProbe.peak,Math.abs(value));}},10);}};
  },{webgl1:!!process.env.WEBGL1});
  await page.goto(`http://127.0.0.1:${server.address().port}/index.html`);
  await page.locator('#start').click();
  await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready',null,{timeout:60000});
  const product=await page.locator('h1').textContent();
  const touchSurface=async(x,y,distance)=>{if(product==='Surco'){await page.mouse.move(x,y);await page.mouse.down();await page.mouse.move(x+distance,y,{steps:12});await page.mouse.up();}else await page.mouse.click(x,y);};
  const canvas=page.locator('canvas');await canvas.focus();
  // All seven native adapters expose their actual typing map, including Q.
  await page.keyboard.press('Escape'); // Escape must not destroy the browser instrument.
  await page.keyboard.press('q');
  await page.waitForFunction(()=>window.audioProbe.peak>1e-6,null,{timeout:15000});
  const probe=await page.evaluate(()=>window.audioProbe);assert(probe.finite);
  const pixels=await page.evaluate(()=>{
   const c=document.querySelector('canvas'),data=c.getContext('2d').getImageData(0,0,c.width,c.height).data;
   let lit=0;for(let i=0;i<data.length;i+=4)if(data[i]+data[i+1]+data[i+2]>160)lit++;return lit;
  });assert(pixels>10000,'Native controls and model must be drawn');
  await page.locator('#stop').click();
  const bounds=await canvas.boundingBox(),x=bounds.x+bounds.width*.35,y=bounds.y+bounds.height*.38;
  const before=await canvas.screenshot();
  await page.mouse.move(x,y);await page.mouse.down({button:'middle'});await page.mouse.move(x+80,y+30,{steps:8});await page.mouse.up({button:'middle'});
  await page.waitForTimeout(250);const after=await canvas.screenshot();
  assert(!before.equals(after),'Orbit must update the model');
  await page.locator('#stop').click(); // Resume after panic, then strike visible surfaces.
  await page.waitForTimeout(80);
  let surfaceAudio=false;
  for(const [sx,sy] of [[320,300],[200,300],[440,300],[320,400],[200,400],[440,400],[100,250],[520,250]]){
   await page.evaluate(()=>window.audioProbe.peak=0);
   await touchSurface(bounds.x+sx/1120*bounds.width,bounds.y+sy/800*bounds.height,bounds.width*60/1120);
   await page.waitForTimeout(100);
   if(await page.evaluate(()=>window.audioProbe.peak>1e-6)){surfaceAudio=true;break;}
  }
  assert(surfaceAudio,'Picking a visible model surface must produce audio');
  // Changing the presentation must preserve the same audio node and values.
  const beforeState=await page.evaluate(async()=>{window.originalNode=window.testNode;return window.testNode.getParameterValues(false);});
  // A fixed legacy canvas cannot pass the portrait/landscape resize round trip.
  const originalViewport=page.viewportSize();
  await page.setViewportSize({width:430,height:900});
  await page.waitForFunction(()=>{const c=document.querySelector('#viewport.native canvas');return c&&c.height>c.width&&c.clientWidth<=innerWidth&&c.getContext('2d').getImageData(0,0,c.width,c.height).data.some((v,i)=>i%4!==3&&v>150);},null,{timeout:15000});
  await page.setViewportSize(originalViewport);
  await page.waitForFunction(()=>{const c=document.querySelector('#viewport.native canvas');return c&&c.width>c.height;});
  await page.selectOption('#view','html');
  await page.waitForFunction(()=>!document.querySelector('#view').disabled);
  assert.equal(await page.locator('#status').textContent(),'Ready','Renderer switch failed');
  await page.locator('.knob input').first().waitFor();
  assert(await page.evaluate(()=>window.originalNode===window.testNode),'Switching views must not restart audio');
  assert.deepEqual(await page.evaluate(()=>window.testNode.getParameterValues(false)),beforeState);
  await page.waitForFunction(()=>document.querySelector('#metrics').textContent.includes('WebGL'),null,{timeout:15000});
  await page.waitForFunction(()=>window.batchedStageVisibility);
  // A resize requires another actual GPU draw, so a stale first frame cannot pass.
  const divider=page.locator('.height-divider');await divider.focus();await page.keyboard.press('ArrowDown');
  await page.waitForFunction(()=>{const c=document.querySelector('.stage-canvas canvas');return c.width===Math.max(1,Math.round(c.clientWidth*Math.min(devicePixelRatio,1.5)));},null,{timeout:5000});
  await page.keyboard.press('ArrowUp');
  if(process.env.SCREENSHOT)await page.screenshot({path:process.env.SCREENSHOT,fullPage:true});
  const stageBounds=await page.locator('canvas').evaluate(canvas=>{
   const r=canvas.getBoundingClientRect(),clip=canvas.closest('.stage-canvas')?.getBoundingClientRect()||r;
   const x=Math.max(0,r.left,clip.left),y=Math.max(0,r.top,clip.top),right=Math.min(innerWidth,r.right,clip.right),bottom=Math.min(innerHeight,r.bottom,clip.bottom);
   return {x,y,width:Math.max(0,right-x),height:Math.max(0,bottom-y)};
  });let htmlSurface=false;
  assert(stageBounds.width>0&&stageBounds.height>0,'A visible stage is available for surface picking');
  const probes=[[.35,.4],[.65,.4],[.5,.5],[.25,.5],[.75,.5],[.5,.3],[.25,.3],[.75,.3],[.5,.7]];
  // Rack framing and exact-distance microphones can move small playable faces
  // between the first probes. Search only the visible clipped stage, never UI.
  for(let y=0;y<7;y++)for(let x=0;x<9;x++)probes.push([.1+.1*x,.15+.1*y]);
  for(const [u,v]of probes){
   await page.evaluate(()=>{for(let channel=0;channel<16;channel++)window.testNode.scheduleEvents({type:'wam-midi',time:0,data:{bytes:[0xb0|channel,120,0]}});});
   await page.waitForTimeout(150);await page.evaluate(()=>window.audioProbe.peak=0);
   await touchSurface(stageBounds.x+stageBounds.width*u,stageBounds.y+stageBounds.height*v,stageBounds.width*.08);await page.waitForTimeout(100);
   if(await page.evaluate(()=>window.audioProbe.peak>1e-6)){htmlSurface=true;break;}
  }
  assert(htmlSurface,'WebGL surface coordinates must reach the native picker and audio engine');
  // Surface picking can select another rack slot. Return to the first slot
  // before editing its retained tuning parameter.
  if(await page.locator('.pulso-product').count()){
   await page.locator('.slot-strip button').first().click();
   await page.locator('.instrument-tabs button').filter({hasText:/^All$/}).click();
  }else if(await page.locator('.foundry-tabs').count()){
   await page.locator('.slot-card').first().click();
   await page.locator('.foundry-tabs button').filter({hasText:/^All$/}).click();
  }
  // Exercise retained tuning, not the first card (which can be a level/mute).
  const tuning=['Cuero','Dueto'].includes(product)?'1':'0';
  const value=page.locator(`.controls-panel .knob input[data-parameter="${tuning}"]`);const id=await value.getAttribute('data-parameter');
  const minimum=await value.getAttribute('min');await value.fill(minimum);await value.press('Enter');
  await page.waitForFunction(async({id,minimum})=>(await window.testNode.getParameterValues(false,id))[id].value===Number(minimum),{id,minimum});
  await page.evaluate(()=>window.audioProbe.peak=0);await page.locator(`.piano button[data-midi="${auditionNote(product)}"]`).click();
  await page.waitForFunction(()=>window.audioProbe.peak>1e-6);
  await page.setViewportSize({width:390,height:844});
  // ResizeObserver applies cover sizing after the viewport/layout change.
  // The visible stage must fit; its clipped canvas may be wider than the phone.
  await page.waitForFunction(()=>{
   const element=document.querySelector('canvas'),canvas=element.getBoundingClientRect(),stage=document.querySelector('.stage-canvas');
   if(!stage)return canvas.width<=innerWidth;
   const box=stage.getBoundingClientRect(),ratio=getComputedStyle(element).aspectRatio.split('/').map(Number),aspect=ratio.length===2?ratio[0]/ratio[1]:element.width/element.height;
   return Number.isFinite(aspect)&&Math.abs(canvas.width-Math.max(box.width,box.height*aspect))<2&&canvas.height>=box.height-1;
  });
  const mobile=await page.evaluate(()=>{const canvas=document.querySelector('canvas').getBoundingClientRect(),stage=document.querySelector('.stage-canvas'),visible=stage?.getBoundingClientRect()||canvas;return {screen:document.documentElement.scrollWidth,view:innerWidth,canvas:canvas.width,visible:{left:visible.left,right:visible.right},clipped:!stage||getComputedStyle(stage).overflow==='hidden'};});
  assert(mobile.screen<=mobile.view+1,'The HTML editor must fit a mobile screen');
  assert(mobile.visible.left>=-1&&mobile.visible.right<=mobile.view+1&&mobile.clipped,'The visible 3D stage fits the phone and clips its cover canvas');
  // GPU failure must leave DOM playing and parameter controls operational.
  await page.evaluate(()=>(document.querySelector('canvas').getContext('webgl2')||document.querySelector('canvas').getContext('webgl')).getExtension('WEBGL_lose_context').loseContext());
  await page.waitForTimeout(150);await page.evaluate(()=>window.audioProbe.peak=0);await page.locator(`.piano button[data-midi="${auditionNote(product)}"]`).click();
  await page.waitForFunction(()=>window.audioProbe.peak>1e-6);
  await page.selectOption('#view','native');await page.waitForFunction(()=>!document.querySelector('#view').disabled);
  assert.equal(await page.locator('#status').textContent(),'Ready','Renderer switch failed');
  assert.equal((await page.evaluate(id=>window.testNode.getParameterValues(false,id),id))[id].value,Number(minimum));
  assert.equal(await page.evaluate(()=>window.audioProbe.script),0);assert.equal(await page.evaluate(()=>window.audioProbe.worklet),1);
  assert.deepEqual(errors,[]);console.log(JSON.stringify({product:await page.locator('h1').textContent(),...probe,pixels,mobile,sharedAudio:true,webglFallback:true}));
 }finally{await browser.close();server.close();}
})().catch(error=>{console.error(error);process.exitCode=1;server.close();});
