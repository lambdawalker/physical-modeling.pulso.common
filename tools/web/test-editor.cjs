// SPDX-License-Identifier: MIT
// Exercise the real native editor, SDL events, Wasm DSP and browser audio.
const {chromium}=require('playwright');
const http=require('node:http'),fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const root=path.resolve(process.argv[2]);
const server=http.createServer((req,res)=>{
 const file=path.resolve(root,'.'+decodeURIComponent(req.url.split('?')[0]));
 if(!file.startsWith(root+path.sep)){res.writeHead(403).end();return;}
 fs.readFile(file,(error,bytes)=>{if(error){res.writeHead(404).end();return;}
 res.setHeader('Content-Type',file.endsWith('.js')?'text/javascript':file.endsWith('.wasm')?'application/wasm':file.endsWith('.html')?'text/html':'application/json');res.end(bytes);});
});
(async()=>{
 await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
 const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--no-sandbox','--autoplay-policy=no-user-gesture-required']});
 try{
  const page=await browser.newPage({viewport:{width:1280,height:1100}}),errors=[];
  page.on('pageerror',error=>errors.push(error.message));
  await page.addInitScript(()=>{
   window.audioProbe={peak:0,frames:0,finite:true};
   const original=AudioContext.prototype.createScriptProcessor;
   AudioContext.prototype.createScriptProcessor=function(...args){
    const node=original.apply(this,args);let handler;
    Object.defineProperty(node,'onaudioprocess',{set(fn){
     if(handler)node.removeEventListener('audioprocess',handler);
     handler=event=>{fn(event);const data=event.outputBuffer.getChannelData(0);window.audioProbe.frames+=data.length;for(const value of data){window.audioProbe.finite&&=Number.isFinite(value);window.audioProbe.peak=Math.max(window.audioProbe.peak,Math.abs(value));}};
     node.addEventListener('audioprocess',handler);
    }});return node;
   };
  });
  await page.goto(`http://127.0.0.1:${server.address().port}/index.html`);
  await page.locator('#start').click();
  await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready',null,{timeout:60000});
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
   await page.mouse.click(bounds.x+sx/1120*bounds.width,bounds.y+sy/800*bounds.height);
   await page.waitForTimeout(100);
   if(await page.evaluate(()=>window.audioProbe.peak>1e-6)){surfaceAudio=true;break;}
  }
  assert(surfaceAudio,'Picking a visible model surface must produce audio');
  // Include the asynchronous storage checkpoint, not just initial loading.
  await page.waitForTimeout(5200);
  await page.setViewportSize({width:390,height:844});
  const mobile=await page.evaluate(()=>({screen:document.documentElement.scrollWidth,view:innerWidth,canvas:document.querySelector('canvas').getBoundingClientRect().width}));
  assert(mobile.screen<=mobile.view+1,'The editor must scroll inside its viewport');assert(mobile.canvas>=840);
  assert.deepEqual(errors,[]);console.log(JSON.stringify({product:await page.locator('h1').textContent(),...probe,pixels,mobile}));
 }finally{await browser.close();server.close();}
})().catch(error=>{console.error(error);process.exitCode=1;server.close();});
