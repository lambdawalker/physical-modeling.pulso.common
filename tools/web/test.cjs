// SPDX-License-Identifier: MIT
const {auditionNote}=require('./test-note.cjs');
// Real browser integration: no mocked AudioWorklet, DSP or WAM SDK.
const {chromium}=require('playwright');
const http=require('node:http'),fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const root=path.resolve(process.argv[2]);
const server=http.createServer((req,res)=>{
    const file=path.resolve(root,'.'+decodeURIComponent(req.url.split('?')[0]));
    if(!file.startsWith(root+path.sep)){res.writeHead(403).end();return;}
    fs.readFile(file,(err,bytes)=>{if(err){res.writeHead(404).end();return;}res.setHeader('Content-Type',file.endsWith('.js')?'text/javascript':file.endsWith('.wasm')?'application/wasm':file.endsWith('.html')?'text/html':'application/json');res.end(bytes);});
});
(async()=>{
    await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
    const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--no-sandbox','--autoplay-policy=no-user-gesture-required']});
    try {
        const page=await browser.newPage();const errors=[];page.on('pageerror',e=>errors.push(e.message));
        await page.goto(`http://127.0.0.1:${server.address().port}/wam.html`);
        await page.locator('#start').click();
        await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready',null,{timeout:60000});
        const note=auditionNote(JSON.parse(fs.readFileSync(path.join(root,'descriptor.json'),'utf8')).name);
        const result=await page.evaluate(async(note)=>{
            const {default:Pulso}=await import('./index.js');
            const {initializeWamHost}=await import('./sdk/index.js');
            const context=new AudioContext();await context.resume();const [group]=await initializeWamHost(context);
            const a=await Pulso.createInstance(group,context),b=await Pulso.createInstance(group,context);
            const state=await a.audioNode.getState(),ids=Object.keys(state.parameterValues),info=await a.audioNode.getParameterInfo();
            const {visibleParameters}=await import('./parameter-ui.js');
            const visible=visibleParameters(info,await a.audioNode.editorRequest('presentation'));
            const id=ids.find(id=>visible[id]&&info[id].minValue<info[id].maxValue),p=info[id];
            if(!id)throw Error('No visible writable parameter');
            const original=state.parameterValues[id].value,target=original===p.minValue?p.maxValue:p.minValue;
            await a.audioNode.setParameterValues({[id]:{id,value:target,normalized:false}});
            const changed=(await a.audioNode.getParameterValues(false,id))[id].value===target;
            const isolated=(await b.audioNode.getParameterValues(false,id))[id].value===original;
            await a.audioNode.setState(state);
            const recalled=(await a.audioNode.getParameterValues(false,id))[id].value===original;
            const analyser=context.createAnalyser();analyser.fftSize=2048;a.audioNode.connect(analyser);analyser.connect(context.destination);
            a.audioNode.scheduleEvents({type:'wam-midi',time:context.currentTime+.03,data:{bytes:[144,note,110]}});
            let peak=0;const data=new Float32Array(2048);
            for(let i=0;i<20;i++){await new Promise(r=>setTimeout(r,20));analyser.getFloatTimeDomainData(data);for(const v of data){if(!Number.isFinite(v))throw Error('Nonfinite audio');peak=Math.max(peak,Math.abs(v));}}
            a.audioNode.destroy();b.audioNode.destroy();await context.close();return {peak,changed,isolated,recalled,parameters:ids.length};
        },note);
        assert(result.peak>1e-6,'MIDI must produce audio');assert(result.changed,'Visible parameter must respond to edits');assert(result.isolated);assert(result.recalled);assert.deepEqual(errors,[]);
        console.log(JSON.stringify(result));
    } finally {await browser.close();server.close();}
})().catch(e=>{console.error(e);server.close();process.exitCode=1;});
