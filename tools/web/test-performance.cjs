// SPDX-License-Identifier: MIT
const {auditionNote}=require('./test-note.cjs');
// Actual UI/DSP, with deterministic MIDI ports in place of physical USB hardware.
const {chromium}=require('playwright'),http=require('node:http'),fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const root=path.resolve(process.argv[2]);
const server=http.createServer((req,res)=>{const file=path.resolve(root,'.'+req.url.split('?')[0]);if(!file.startsWith(root+path.sep))return res.writeHead(403).end();fs.readFile(file,(e,data)=>{if(e)return res.writeHead(404).end();res.setHeader('Content-Type',file.endsWith('.css')?'text/css':file.endsWith('.js')?'text/javascript':file.endsWith('.wasm')?'application/wasm':'text/html');res.end(data);});});
(async()=>{await new Promise(r=>server.listen(0,'127.0.0.1',r));const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--no-sandbox','--autoplay-policy=no-user-gesture-required','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
try{const page=await browser.newPage({viewport:{width:1280,height:1000},hasTouch:true}),errors=[];page.on('pageerror',e=>errors.push(e.message));
 await page.addInitScript(()=>{
  const Node=AudioWorkletNode;window.AudioWorkletNode=class extends Node{constructor(...args){super(...args);window.testNode=this;const meter=args[0].createAnalyser();this.connect(meter);window.audioPeak=0;const buffer=new Float32Array(meter.fftSize);setInterval(()=>{meter.getFloatTimeDomainData(buffer);for(const v of buffer)window.audioPeak=Math.max(window.audioPeak,Math.abs(v));},10);}};
  class Input extends EventTarget{constructor(id){super();this.id=id;this.name='Keyboard '+id;this.state='connected';}async open(){}async close(){}emit(bytes){const e=new Event('midimessage');e.data=new Uint8Array(bytes);this.dispatchEvent(e);}}
  window.ports=[new Input('A'),new Input('B')];window.midiAccess=new EventTarget();window.midiAccess.inputs=new Map(ports.map(p=>[p.id,p]));window.midiRequests=0;
  Object.defineProperty(navigator,'requestMIDIAccess',{configurable:true,value:async options=>{window.midiRequests++;window.midiOptions=options;if(window.denyMidi)throw new DOMException('Denied','NotAllowedError');return window.midiAccess;}});
 });
 await page.goto(`http://127.0.0.1:${server.address().port}/index.html?view=html`);await page.locator('#start').click();await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready',null,{timeout:60000});
 const product=await page.locator('h1').textContent(),note=auditionNote(product);
 const [base,depth]=({Foundry:['0','10'],Madera:['0','10'],Cuero:['1','8'],Dueto:['1','8'],Chispa:['0','37'],Semilla:['0','36'],Surco:['0','43']})[product];
 await page.evaluate(()=>{window.messages=[];const original=testNode.scheduleEvents.bind(testNode);testNode.scheduleEvents=(...events)=>{window.messages.push(...events.filter(e=>e.type==='wam-midi').map(e=>e.data.bytes));return original(...events);};});
 const messages=()=>page.evaluate(()=>window.messages),clear=()=>page.evaluate(()=>{window.messages=[];});
 const read=()=>page.evaluate(async ids=>testNode.getParameterValues(false,...ids),[base,depth]);
 await page.getByRole('button',{name:'All',exact:true}).click();const card=page.locator(`.knob[data-base="${base}"]`);
 const before=await read();await card.locator('.dial-inner').scrollIntoViewIfNeeded();let box=await card.locator('.dial-inner').boundingBox();await page.mouse.move(box.x+box.width/2,box.y+box.height/2);await page.keyboard.down('Shift');await page.mouse.down();await page.keyboard.up('Shift');await page.mouse.move(box.x+box.width/2,box.y+box.height/2-32,{steps:4});await page.mouse.up();await page.waitForTimeout(200);
 let after=await read();assert.equal(after[base].value,before[base].value);assert(after[depth].value>before[depth].value,'Shift latches variation for the whole drag');
 const ccBox=await card.locator('.knob-assignments').boundingBox();box=await card.locator('.concentric').boundingBox();assert(ccBox.y+ccBox.height<=box.y+2,'CC strip sits above the two arcs');
 assert.equal(await card.locator('.ring-value').count(),2);assert.equal(await page.locator('.piano button').count(),128);
 // Hover alone enables native shortcuts, with no focus stealing or duplicate events.
 await page.locator('canvas').hover();await clear();await page.keyboard.press('q');let played=(await messages()).filter(v=>(v[0]&240)===144&&v[2]);assert.equal(played.length,1);assert.equal(played[0][1],note);
 await page.locator('.piano').hover();await clear();await page.keyboard.press('q');assert.equal((await messages()).filter(v=>(v[0]&240)===144&&v[2]).length,1);
 await page.locator('h1').hover();await clear();await page.keyboard.press('q');assert.equal((await messages()).filter(v=>(v[0]&240)===144&&v[2]).length,0,'Outside hover area stays silent');
 await page.locator('input[type=search]').focus();await page.locator('canvas').hover();await clear();await page.keyboard.type('q');assert.equal((await messages()).filter(v=>(v[0]&240)===144&&v[2]).length,0,'Typing fields win over hover');assert.equal(await page.locator('input[type=search]').inputValue(),'q');await page.locator('input[type=search]').fill('');await page.locator('input[type=search]').blur();
 await page.locator('canvas').hover();await clear();await page.keyboard.down('q');await page.keyboard.down('q');await page.locator('h1').hover();await page.keyboard.up('q');assert.equal((await messages()).filter(v=>(v[0]&240)===144&&v[2]).length,1,'No repeated notes');
 // Only selected physical inputs route to the running worklet; hot-unplug panics.
 await page.locator('#midi').click();assert.equal(await page.evaluate(()=>window.midiRequests),1);assert.deepEqual(await page.evaluate(()=>window.midiOptions),{sysex:false});await page.selectOption('#midi-input','A');await clear();await page.evaluate(n=>{ports[1].emit([0x90,n,110]);ports[0].emit([0x92,n,110]);ports[0].emit([0xb2,71,64]);ports[0].emit([0x82,n,0]);},note);await page.waitForTimeout(150);assert.deepEqual(await messages(),[[0x92,note,110],[0xb2,71,64],[0x82,note,0]]);
 await page.evaluate(()=>{ports[0].state='disconnected';midiAccess.inputs.delete('A');midiAccess.dispatchEvent(new Event('statechange'));});assert((await messages()).some(v=>v[1]===120),'Disconnect releases sound');
 await page.locator('#midi').click();await clear();await page.evaluate(n=>ports[1].emit([0x90,n,110]),note);assert.equal((await messages()).length,0,'Disconnected handler removed');
 await page.evaluate(()=>window.denyMidi=true);await page.locator('#midi').click();assert.match(await page.locator('#midi-status').textContent(),/denied/i);await page.evaluate(()=>{delete navigator.requestMIDIAccess;Object.defineProperty(navigator,'requestMIDIAccess',{value:undefined,configurable:true});});await page.locator('#midi').click();assert.match(await page.locator('#midi-status').textContent(),/unavailable/i);
 // Exercise the same C++ mouse adapter compiled by the VST, not a DOM imitation.
 await page.selectOption('#view','native');await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');await page.evaluate(async id=>testNode.setParameterValues({[id]:{id,value:10,normalized:false}}),depth);await page.waitForTimeout(180);const old=await read(),canvas=await page.locator('canvas').boundingBox();
 // Target the first workspace knob at its rendered grid center.
 const [w,h]=await page.locator('#viewport.native canvas').evaluate(c=>[c.width,c.height]);
 const left=Math.floor(w*.58)+10,panel=w-left-8,columns=Math.max(1,Math.floor((panel-24)/128));
 const cell=Math.floor((panel-23)/columns);
 const x=canvas.x+(left+5+Math.floor((cell-4)/2))*canvas.width/w;
 const y=canvas.y+(66+(['Semilla','Surco'].includes(product)?80:product==='Madera'?44:42)+66)*canvas.height/h;
 await page.mouse.move(x,y);await page.keyboard.down('Shift');await page.mouse.down();await page.keyboard.up('Shift');await page.mouse.move(x,y-32*canvas.height/800,{steps:4});await page.mouse.up();await page.waitForTimeout(200);after=await read();assert.equal(after[base].value,old[base].value,'Native base stays fixed');assert(after[depth].value>old[depth].value,'Native Shift drag moves depth');
 await page.selectOption('#view','html');await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready');await page.setViewportSize({width:390,height:844});await page.locator('.piano button[data-midi="'+note+'"]').scrollIntoViewIfNeeded();await clear();const key=await page.locator('.piano button[data-midi="'+note+'"]').boundingBox(),cdp=await page.context().newCDPSession(page);const touch={x:key.x+key.width/2,y:key.y+key.height-10,id:1};await cdp.send('Input.dispatchTouchEvent',{type:'touchStart',touchPoints:[touch]});await page.waitForTimeout(220);await cdp.send('Input.dispatchTouchEvent',{type:'touchMove',touchPoints:[{...touch,x:touch.x-70}]});await cdp.send('Input.dispatchTouchEvent',{type:'touchEnd',touchPoints:[]});assert.equal((await messages()).filter(v=>(v[0]&240)===144&&v[2]).length,0,'Swiping piano does not sound a key');
 // A stationary touch still plays once on release, even after a long hold.
 await page.locator('.piano button[data-midi="'+note+'"]').scrollIntoViewIfNeeded();const tapBox=await page.locator('.piano button[data-midi="'+note+'"]').boundingBox(),tap={x:tapBox.x+tapBox.width/2,y:tapBox.y+tapBox.height-10,id:2};await clear();await cdp.send('Input.dispatchTouchEvent',{type:'touchStart',touchPoints:[tap]});await page.waitForTimeout(220);assert.equal((await messages()).filter(v=>(v[0]&240)===144&&v[2]).length,0);await cdp.send('Input.dispatchTouchEvent',{type:'touchEnd',touchPoints:[]});assert.equal((await messages()).filter(v=>(v[0]&240)===144&&v[2]).length,1,'Stationary touch plays on release');
 assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth+1));assert.deepEqual(errors,[]);
 if(process.env.SCREENSHOT){await page.evaluate(()=>scrollTo(0,0));await page.screenshot({path:process.env.SCREENSHOT});}
 console.log(JSON.stringify({product,nativeShift:true,htmlShift:true,hoverTyping:true,webMidi:true,midiHotplug:true,touchScroll:true}));
}finally{await browser.close();server.close();}})().catch(e=>{console.error(e);process.exitCode=1;server.close();});
