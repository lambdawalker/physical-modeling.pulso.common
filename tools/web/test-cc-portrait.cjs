// SPDX-License-Identifier: MIT
// Real native routing through the HTML badges, MIDI, recall and phone layout.
const {chromium}=require('playwright'),http=require('node:http'),fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const root=path.resolve(process.argv[2]);
const server=http.createServer((req,res)=>{const file=path.resolve(root,'.'+req.url.split('?')[0]);if(!file.startsWith(root+path.sep))return res.writeHead(403).end();fs.readFile(file,(e,data)=>{if(e)return res.writeHead(404).end();res.setHeader('Content-Type',file.endsWith('.css')?'text/css':file.endsWith('.js')?'text/javascript':file.endsWith('.wasm')?'application/wasm':'text/html');res.end(data);});});
(async()=>{await new Promise(r=>server.listen(0,'127.0.0.1',r));const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--no-sandbox','--autoplay-policy=no-user-gesture-required','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
try{const page=await browser.newPage({viewport:{width:390,height:844},hasTouch:true}),errors=[];page.on('pageerror',e=>errors.push(e.message));
 await page.addInitScript(()=>{const Node=AudioWorkletNode;window.AudioWorkletNode=class extends Node{constructor(...args){super(...args);window.testNode=this;}};});
 await page.goto(`http://127.0.0.1:${server.address().port}/index.html?view=html`);await page.locator('#start').click();await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready',null,{timeout:60000});
 const product=await page.locator('h1').textContent();const [base,depth]=({Foundry:['0','10'],Madera:['0','10'],Cuero:['1','8'],Dueto:['1','8'],Chispa:['0','37'],Semilla:['0','36'],Surco:['0','43']})[product];
 await page.getByRole('button',{name:'All',exact:true}).click();
 const badge=id=>page.locator(`button[data-cc="${id}"]`),dialog=page.locator('.cc-dialog');
 // Read the actual visible defaults before custom mappings are assigned. Some
 // instruments route factory CCs only to live execution inputs, not body knobs.
 const defaults=await page.locator('button[data-cc]').evaluateAll(nodes=>nodes.map(n=>({id:n.dataset.cc,text:n.textContent})));
 const restoreTarget=defaults.find(n=>/^CC \d+$/.test(n.text))||defaults.find(n=>n.id===base);
 assert(restoreTarget,'A retained control supports controller assignment');
 async function assign(id,cc){await badge(id).click();await dialog.locator('input').fill(String(cc));await dialog.getByRole('button',{name:'Assign',exact:true}).click();await dialog.waitFor({state:'hidden'});await page.waitForFunction(({id,cc})=>document.querySelector(`[data-cc="${id}"]`).textContent===`CC ${cc}`,{id,cc});}
 const transient=['Chispa','Semilla','Surco'].includes(product);
 const read=()=>page.evaluate(async ids=>window.testNode.getParameterValues(false,...ids),[base,depth]);
 const send=async(cc,value)=>{await page.evaluate(({cc,value})=>window.testNode.scheduleEvents({type:'wam-midi',data:{bytes:[0xb0,cc,value]}}),{cc,value});await page.waitForTimeout(220);};
 await assign(base,71);await assign(depth,72);
 await send(71,100);const before=await read();await send(72,25);const after=await read();assert.equal(after[base].value,before[base].value,'Variation CC must not move base');if(!transient)assert(Math.abs(after[depth].value-25/127*100)<.01,'Variation uses actual MIDI routing');else assert.equal(after[depth].value,before[depth].value,'Native transient CC leaves saved patch unchanged');
 await send(71,20);if(!transient)assert.notEqual((await read())[base].value,before[base].value,'Base CC drives the engine');
 const saved=await page.evaluate(()=>window.testNode.getState());
 const render=require('node:child_process').spawnSync(process.execPath,[path.join(__dirname,'test-cc-midi.mjs'),root],{input:JSON.stringify(saved),encoding:'utf8'});assert.equal(render.status,0,render.stderr);console.log(render.stdout.trim());
 await assign(depth,71);assert.equal(await badge(base).textContent(),'CC --','Custom controller collision removes old target');
 await badge(depth).click();await dialog.locator('input').fill('120');await dialog.getByRole('button',{name:'Assign',exact:true}).click();assert(await dialog.isVisible(),'Reject channel-mode CC');await page.keyboard.press('Escape');assert.equal(await badge(depth).textContent(),'CC 71');
 await badge(depth).click();await dialog.getByRole('button',{name:'Restore factory'}).click();await dialog.waitFor({state:'hidden'});assert.equal(await badge(depth).textContent(),'CC --');
 await page.evaluate(state=>window.testNode.setState(state),saved);await page.waitForFunction(id=>document.querySelector(`[data-cc="${id}"]`).textContent==='CC 72',depth);
 await page.selectOption('#view','native');await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');await page.selectOption('#view','html');await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');await page.getByRole('button',{name:'All',exact:true}).click();assert.equal(await badge(base).textContent(),'CC 71');assert.equal(await badge(depth).textContent(),'CC 72');
 // Real endpoints, including CC0 (which is not the unassigned sentinel).
 await assign(depth,0);await send(0,127);if(!transient)assert.equal((await read())[depth].value,100);await assign(depth,119);await send(119,0);if(!transient)assert.equal((await read())[depth].value,0);
 await badge(depth).click();await dialog.locator('input').press('Delete');await dialog.waitFor({state:'hidden'});assert.equal(await badge(depth).textContent(),'CC --');
 // Prefer a real factory route when the instrument exposes one; never restore
 // a retired parameter just to satisfy a historical test ID.
 const factoryId=restoreTarget.id;
 const label=await page.evaluate(async id=>(await window.testNode.getParameterInfo())[id].label,factoryId);
 await page.locator('input[type=search]').fill(label);await assign(factoryId,89);await badge(factoryId).click();await dialog.getByRole('button',{name:'Restore factory'}).click();await dialog.waitFor({state:'hidden'});assert.equal(await badge(factoryId).textContent(),restoreTarget.text,'Reset restores native factory route');
 await page.getByRole('button',{name:'All',exact:true}).click();
 const productLayout=await page.locator('.foundry-instrument,.cuero-instrument,.pulso-product').count()>0;
 const allControlCount=await page.locator('.controls-panel .knob').count();
 if(productLayout)assert(allControlCount>0,'All exposes the instrument’s retained shared controls');
 for(const width of [320,390,430]){await page.setViewportSize({width,height:844});await page.evaluate(()=>scrollTo(0,0));await page.waitForTimeout(150);assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth+1),'No page overflow at '+width);
  if(productLayout){assert.equal(await page.locator('.controls-panel .knob').count(),allControlCount,'Phone keeps all shared controls without pagination');await badge(base).scrollIntoViewIfNeeded();assert(await badge(base).isVisible());await page.locator('.piano-dock').scrollIntoViewIfNeeded();}
  const box=await page.locator('.piano-dock').boundingBox();assert(box.y>=0&&box.y+box.height<=845,'Keyboard stays reachable');
  if(!productLayout){assert.equal(await page.locator('.knob').count(),4);const control=await badge(base).boundingBox();assert(control.y+control.height<=box.y+1,'First CC badges fit above the piano');}
 }
 await page.locator('.stage-panel>summary').click();assert.equal(await page.locator('.stage-panel').getAttribute('open'),null);await page.locator(await page.locator('.stage-restore').count()?'.stage-restore':'.stage-panel>summary').click();
 await page.locator('.piano-bar summary').click();await page.locator('.first-note').focus();assert(await page.locator('.first-note').isVisible(),'Keyboard settings remain visible while typing');await page.locator('.first-note').fill('36');await page.locator('.first-note').press('Tab');await page.locator('.piano-bar summary').click();
 // Restoring the hidden piano's viewport completes on the next animation frame.
 await page.waitForFunction(()=>Math.abs(document.querySelector('.piano').scrollLeft-parseFloat(document.querySelector('.piano [data-index="36"]').style.left))<1);
 const offset=await page.locator('.piano').evaluate(el=>el.scrollLeft);await page.getByRole('button',{name:'Next octave',exact:true}).click();assert((await page.locator('.piano').evaluate(el=>el.scrollLeft))>offset);
 await page.setViewportSize({width:1280,height:900});await page.waitForTimeout(150);assert.equal(await page.locator('.controls-panel .knob').count(),productLayout?allControlCount:12,'Desktop keeps the complete shared-control set');assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth+1));
 assert.deepEqual(errors,[]);if(process.env.SCREENSHOT){await page.setViewportSize({width:390,height:844});await page.evaluate(()=>scrollTo(0,0));await page.screenshot({path:process.env.SCREENSHOT});}
 console.log(JSON.stringify({product,independentCC:true,collisions:true,reset:true,recall:true,portrait:[320,390,430],desktop:true}));
}finally{await browser.close();server.close();}})().catch(e=>{console.error(e);process.exitCode=1;server.close();});
