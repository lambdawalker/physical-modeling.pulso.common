// SPDX-License-Identifier: MIT
// A graphical editor must not move audio processing onto the UI thread.
const {chromium}=require('playwright');
const assert=require('node:assert/strict'),http=require('node:http'),fs=require('node:fs'),path=require('node:path');
let server;
(async()=>{
 let url=process.argv[2];
 if(!url.startsWith('http')){const root=path.resolve(url);server=http.createServer((req,res)=>{const file=path.resolve(root,'.'+req.url.split('?')[0]);if(!file.startsWith(root+path.sep)){res.writeHead(403).end();return;}fs.readFile(file,(e,b)=>{if(e){res.writeHead(404).end();return;}res.setHeader('Content-Type',file.endsWith('.js')?'text/javascript':file.endsWith('.wasm')?'application/wasm':'text/html');res.end(b);});});await new Promise(r=>server.listen(0,'127.0.0.1',r));url='http://127.0.0.1:'+server.address().port+'/index.html';}
 const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--no-sandbox','--autoplay-policy=no-user-gesture-required'],proxy:process.env.TEST_PROXY?{server:process.env.TEST_PROXY}:undefined});
 try{
  const page=await browser.newPage({ignoreHTTPSErrors:true});page.on('pageerror',e=>console.error(e));page.on('console',m=>{if(m.type()==='error')console.error(m.text());});
  await page.addInitScript(()=>{window.audioBackends={script:0,worklet:0};const create=AudioContext.prototype.createScriptProcessor;AudioContext.prototype.createScriptProcessor=function(...args){window.audioBackends.script++;return create.apply(this,args)};const Node=AudioWorkletNode;window.AudioWorkletNode=class extends Node{constructor(...args){super(...args);window.audioBackends.worklet++}};});
  await page.goto(url);await page.locator('#start').click();
  await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready',null,{timeout:60000});
  const result=await page.evaluate(()=>window.audioBackends);
  assert.equal(result.script,0,'The 3D editor must not create a main-thread audio processor');
  assert(result.worklet>0,'The editor must retain AudioWorklet audio');
  console.log(result);
 }finally{await browser.close();server?.close()}
})().catch(error=>{console.error(error);process.exitCode=1});
