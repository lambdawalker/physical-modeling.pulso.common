// SPDX-License-Identifier: MIT
// Each ring must edit its own real WAM parameter and survive automation/recall.
const {chromium}=require('playwright'),http=require('node:http'),fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const root=path.resolve(process.argv[2]);
const server=http.createServer((req,res)=>{const file=path.resolve(root,'.'+req.url.split('?')[0]);if(!file.startsWith(root+path.sep))return res.writeHead(403).end();fs.readFile(file,(e,data)=>{if(e)return res.writeHead(404).end();res.setHeader('Content-Type',file.endsWith('.css')?'text/css':file.endsWith('.js')?'text/javascript':file.endsWith('.wasm')?'application/wasm':'text/html');res.end(data);});});
(async()=>{await new Promise(r=>server.listen(0,'127.0.0.1',r));const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--no-sandbox','--autoplay-policy=no-user-gesture-required','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
try{const page=await browser.newPage({viewport:{width:390,height:844},hasTouch:true}),errors=[];page.on('pageerror',e=>errors.push(e.message));
 await page.addInitScript(()=>{const Node=AudioWorkletNode;window.AudioWorkletNode=class extends Node{constructor(...args){super(...args);window.testNode=this;}};});
 await page.goto(`http://127.0.0.1:${server.address().port}/index.html?view=html`);await page.locator('#start').click();await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready',null,{timeout:60000});
 const definitions=await page.evaluate(async()=>({pairs:(await import('./knob-pairs.js')).default,info:await window.testNode.getParameterInfo()}));
 const used=new Set();for(const [base,depth]of Object.entries(definitions.pairs)){assert(definitions.info[base]&&definitions.info[depth],'Both mapped parameters exist');assert.equal(definitions.info[depth].minValue,0);assert.equal(definitions.info[depth].maxValue,100);assert(!used.has(depth),'No variation is attached twice');used.add(depth);}
 const name=await page.locator('h1').textContent();await page.getByRole('button',{name:'All',exact:true}).click();
 const [base,depth]=({Foundry:['0','10'],Madera:['0','10'],Cuero:['1','8'],Dueto:['1','8'],Chispa:['0','37'],Semilla:['0','36'],Surco:['0','43']})[name];
 const card=page.locator(`.knob[data-base="${base}"]`);await card.locator('.concentric').waitFor({timeout:5000});
 const inner=card.locator('.dial-inner'),outer=card.locator('.dial-outer');assert.equal(await outer.getAttribute('data-parameter'),depth);
 const read=()=>page.evaluate(async ids=>await window.testNode.getParameterValues(false,...ids),[base,depth]);
 await outer.scrollIntoViewIfNeeded();
 const before=await read();const b=await outer.boundingBox();await page.mouse.move(b.x+b.width/2,b.y+6);await page.mouse.down();await page.mouse.move(b.x+b.width/2,b.y-26,{steps:4});await page.mouse.up();await page.waitForTimeout(180);
 let after=await read();assert.equal(after[base].value,before[base].value);assert(after[depth].value>before[depth].value,'Outer ring changes variation only');
 const varied=after[depth].value;const c=await inner.boundingBox();await page.mouse.move(c.x+c.width/2,c.y+c.height/2);await page.mouse.down();await page.mouse.move(c.x+c.width/2,c.y+c.height/2-24,{steps:4});await page.mouse.up();await page.waitForTimeout(180);
 after=await read();assert.notEqual(after[base].value,before[base].value);assert.equal(after[depth].value,varied,'Inner ring must not move variation');
 const input=card.locator(`input[data-parameter="${depth}"]`);await input.fill('23');await input.press('Enter');await page.waitForTimeout(150);assert.equal((await read())[depth].value,23);
 await input.fill('77');await input.press('Escape');assert.equal((await read())[depth].value,23,'Escape cancels the edit');
 await outer.focus();await page.keyboard.press('Home');await page.waitForTimeout(100);assert.equal((await read())[depth].value,0);await page.keyboard.press('End');await page.waitForTimeout(100);assert.equal((await read())[depth].value,100);
 await page.evaluate(async id=>window.testNode.setParameterValues({[id]:{id,value:31,normalized:false}}),depth);await page.waitForFunction(id=>Number(document.querySelector(`input[data-parameter="${id}"]`).value)===31,depth);
 const saved=await page.evaluate(()=>window.testNode.getState());await input.fill('4');await input.press('Enter');await page.evaluate(state=>window.testNode.setState(state),saved);await page.waitForFunction(id=>Number(document.querySelector(`input[data-parameter="${id}"]`).value)===31,depth);
 // A real browser touch gesture crosses the center without switching rings.
 await outer.scrollIntoViewIfNeeded();const touchBox=await outer.boundingBox(),cdp=await page.context().newCDPSession(page);
 const point={x:touchBox.x+touchBox.width/2,y:touchBox.y+8,id:1};
 await cdp.send('Input.dispatchTouchEvent',{type:'touchStart',touchPoints:[point]});await cdp.send('Input.dispatchTouchEvent',{type:'touchMove',touchPoints:[{...point,y:point.y+32}]});await cdp.send('Input.dispatchTouchEvent',{type:'touchEnd',touchPoints:[]});
 await page.waitForTimeout(150);assert.equal((await read())[depth].value,11,'Touch remains captured by outer ring across the center');
 await input.fill('31');await input.press('Enter');await page.waitForFunction(async id=>(await testNode.getParameterValues(false,id))[id].value===31,depth);
 await page.locator('input[type=search]').fill(await outer.getAttribute('aria-label'));await page.waitForTimeout(100);assert.equal(await page.locator(`.dial-outer[data-parameter="${depth}"]`).count(),1,'Searching variation finds its paired control once');
 await page.selectOption('#view','native');await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');assert.equal((await read())[depth].value,31);await page.selectOption('#view','html');await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');assert.equal((await read())[depth].value,31);
 // Heterogeneous kits can expose a physical base control with a retired depth.
 // Render each active slot, including Dueto's bell, against real presentation data.
 const visible=await page.evaluate(async()=>{const {visibleParameters}=await import('./parameter-ui.js');return visibleParameters(await testNode.getParameterInfo(),await testNode.editorRequest('presentation'));});
 const slots=page.locator('.slot-strip .slot-card[aria-label^="Select "]'),activeCount=await slots.count();for(let i=0;i<activeCount;i++){await slots.nth(i).click();await page.getByRole('button',{name:'All',exact:true}).click();const rendered=await page.locator('.knobs [data-parameter],.knobs [data-cc]').evaluateAll(nodes=>nodes.map(n=>n.dataset.parameter??n.dataset.cc));for(const id of rendered)assert(visible[id],`Hidden parameter ${id} must not have a control or CC assignment`);}
 assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth+1));assert.deepEqual(errors,[]);
 if(process.env.SCREENSHOT)await page.screenshot({path:process.env.SCREENSHOT,fullPage:true});console.log(JSON.stringify({product:name,independentRings:true,typing:true,automation:true,recall:true,mobile:true}));
}finally{await browser.close();server.close();}})().catch(e=>{console.error(e);process.exitCode=1;server.close();});
