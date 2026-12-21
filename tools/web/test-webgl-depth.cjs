// SPDX-License-Identifier: MIT
// Exercise the production stage shader against native's unbounded near depth.
const {chromium}=require('playwright'),fs=require('node:fs'),http=require('node:http'),path=require('node:path'),assert=require('node:assert/strict');
const base=path.resolve(process.argv[2]||path.join(__dirname,'../../web'));
const html=`<!doctype html><style>canvas{width:100px;height:100px}</style><canvas></canvas><script type="module">
import {createStage} from '/webgl-stage.js';
window.checkDepth=forceWebGL1=>{
 const old=document.querySelector('canvas'),canvas=document.createElement('canvas');old.replaceWith(canvas);
 const get=canvas.getContext.bind(canvas);if(forceWebGL1)canvas.getContext=(name,...args)=>name==='webgl2'?null:get(name,...args);
 const errors=[],stage=createStage(canvas,e=>errors.push(String(e)));if(!stage)throw Error(errors.join('; '));
 const triangles=[
  [[-20,-20,-.5],[20,-20,-.5],[0,20,-.5],0xff141ef0],
  [[-50,-50,.4],[50,-50,.4],[50,50,.4],0xffe62814],
  [[-50,-50,.4],[50,50,.4],[-50,50,.4],0xffe62814],
  [[-45,-45,1.2],[-15,-45,1.2],[-45,-15,1.2],0xff14e61e]
 ];
 const buffer=new ArrayBuffer(triangles.length*3*16),view=new DataView(buffer);let offset=0;
 for(const triangle of triangles)for(const vertex of triangle.slice(0,3)){for(let i=0;i<3;i++)view.setFloat32(offset+i*4,vertex[i],true);view.setUint32(offset+12,triangle[3],true);offset+=16;}
 const editor={HEAPU8:new Uint8Array(buffer),_pulso_ui_scene_revision:()=>1,_pulso_ui_scene_width:()=>100,_pulso_ui_scene_height:()=>100,_pulso_ui_scene_count:()=>triangles.length*3,_pulso_ui_scene_vertices:()=>0};
 stage.draw(editor);const gl=get(forceWebGL1?'webgl':'webgl2')||get('webgl');
 const pixel=(x,y)=>{const p=new Uint8Array(4);gl.readPixels(x,y,1,1,gl.RGBA,gl.UNSIGNED_BYTE,p);return [...p];};
 const result={api:stage.api,foreground:pixel(50,50),far:pixel(10,10),background:pixel(80,80),errors,error:gl.getError()};stage.dispose();return result;
};
</script>`;
const server=http.createServer((req,res)=>{if(req.url==='/'){res.setHeader('Content-Type','text/html');return res.end(html);}if(req.url!=='/webgl-stage.js')return res.writeHead(404).end();res.setHeader('Content-Type','text/javascript');res.end(fs.readFileSync(path.join(base,'webgl-stage.js')));});
(async()=>{await new Promise(r=>server.listen(0,'127.0.0.1',r));const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--no-sandbox','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});try{const page=await browser.newPage({viewport:{width:400,height:300},deviceScaleFactor:1}),errors=[];page.on('pageerror',e=>errors.push(e.message));await page.goto('http://127.0.0.1:'+server.address().port);await page.waitForFunction(()=>!!window.checkDepth);for(const force of [false,true]){const r=await page.evaluate(force=>checkDepth(force),force);assert.equal(r.api,force?'WebGL':'WebGL 2');assert.equal(r.error,0);assert.deepEqual(r.errors,[]);assert.deepEqual(r.foreground.slice(0,3),[240,30,20],'Negative foreground remains visible and occludes later positive geometry');assert.deepEqual(r.far.slice(0,3),[20,40,230],'Geometry beyond native far cutoff stays clipped');assert.deepEqual(r.background.slice(0,3),[20,40,230]);}assert.deepEqual(errors,[]);console.log('WebGL1/2 negative near depths, foreground occlusion and native far clipping passed');}finally{await browser.close();server.close();}})().catch(e=>{console.error(e);server.close();process.exitCode=1;});
