// SPDX-License-Identifier: MIT
import {performanceKeys} from './performance-keys.js';
import createEditor from './editor.js';
import {createStage} from './webgl-stage.js';
export async function mountNativeEditor(plugin,canvas,{report=console.error,onFileRequest=()=>{},sceneOnly=false,onSnapshot=()=>{},onFrame=()=>{},onMidi=()=>{},onLayout=()=>{}}={}){
 const node=plugin.audioNode,context=plugin.audioContext;
 const abort=new AbortController();const on=(target,event,fn,options={})=>target.addEventListener(event,fn,{...options,signal:abort.signal});
 const midi=(s,k,v)=>{node.scheduleEvents({type:'wam-midi',time:context.currentTime+.005,data:{bytes:[s,k,v]}});onMidi(s,k,v);};
 let pianoKeys=[];
 const editor=await createEditor({
  onParameter:(id,value)=>node.setParameterValues({[id]:{id:String(id),value,normalized:false}}).catch(report),
  onPiano:(index,midi,shortcut,part,color,flags,stroke)=>{pianoKeys[index]={index,midi,shortcut:shortcut?String.fromCharCode(shortcut):'',part,color,flags,stroke};},
  onMidi:midi,onState:(key,value)=>node.editorRequest('state',{key,value}).catch(report),onFileRequest,
  onStatus:report,onLayout,
  preRun:[module=>{module.ENV.HOME='/home/web';module.FS.mkdirTree('/home/web');module.FS.mount(module.FS.filesystems.IDBFS,{},'/home/web');module.addRunDependency('library');module.FS.syncfs(true,error=>{if(error)report(error);module.removeRunDependency('library');});}],
 });
 let width=matchMedia('(max-width:700px)').matches?840:1120,height=width*5/7;
 canvas.width=width;canvas.height=height;editor._pulso_ui_scene_mode(Number(sceneOnly));editor._pulso_ui_init(width,height,context.sampleRate);
 let disposed=false,pointerFrame=false,sceneVisible=true,sceneInView=true,lastValues,frame=0,lastFrame=0,revision=-1,image;
 // Keep the editor and audio instance alive across window and orientation changes.
 const resize=sceneOnly?null:new ResizeObserver(()=>{
  const w=Math.max(560,Math.min(1600,Math.round(canvas.parentElement.clientWidth)));
  const h=innerHeight>innerWidth?Math.max(w+1,Math.min(1600,Math.round(w*1.45))):Math.max(520,Math.round(w*5/7));
  if(disposed||w===width&&h===height)return;
  width=canvas.width=w;height=canvas.height=h;revision=-1;
  editor._pulso_ui_resize(w,h);
 });
 resize?.observe(canvas.parentElement);
 if(resize)on(window,'resize',()=>{resize.unobserve(canvas.parentElement);resize.observe(canvas.parentElement);});
 const visibility=sceneOnly?new IntersectionObserver(entries=>{
  // Layout can queue offscreen and onscreen transitions in one batch.
  // Apply them in order so an earlier hidden rect cannot freeze a visible stage.
  for(const entry of entries)sceneInView=entry.isIntersecting;
 }):null;
 // Track the visible aperture, not the enlarged cover canvas. Resizing and
 // scrolling must suspend only when the actual stage leaves the viewport.
 visibility?.observe(canvas.closest('.stage-canvas')||canvas);
 const graphics=sceneOnly?null:canvas.getContext('2d',{alpha:false});
 const stage=sceneOnly?createStage(canvas,report):null;
 const update=async()=>{
  try{const values=await node.editorRequest('snapshot');if(disposed)return;
   for(let i=0;i<values.length;i++)if(!lastValues||values[i]!==lastValues[i])editor._pulso_ui_parameter(i,values[i]);
   lastValues=values;onSnapshot(values);
  }catch(error){if(!disposed)report(error);}
 };
 await update();
 let snapshotTimer;
 const poll=async()=>{if(disposed)return;if(!document.hidden)await update();if(!disposed)snapshotTimer=setTimeout(poll,100);};
 snapshotTimer=setTimeout(poll,100);
 const render=now=>{
  if(disposed)return;frame=requestAnimationFrame(render);
  // Present native pointer feedback on the next display refresh. Keep
  // the normal frame limit for idle animation and the HTML editor's 3D view.
  if(document.hidden||(!pointerFrame&&now-lastFrame<33))return;
  pointerFrame=false;
  lastFrame=now;if(sceneOnly&&(!sceneVisible||!sceneInView)){editor._pulso_ui_idle();return;}const began=performance.now();
  const next=editor._pulso_ui_frame();
  if(sceneOnly){stage?.draw(editor);onFrame(performance.now()-began,stage?.api||'No GPU');return;}
  if(next===revision)return;revision=next;
  const w=editor._pulso_ui_width(),h=editor._pulso_ui_height();if(!w||!h)return;
  if(!image||image.width!==w||image.height!==h)image=new ImageData(w,h);
  const ptr=editor._pulso_ui_pixels();image.data.set(editor.HEAPU8.subarray(ptr,ptr+w*h*4));
  graphics.putImageData(image,(width-w)/2,(height-h)/2);onFrame(performance.now()-began,'Native canvas');
 };
 frame=requestAnimationFrame(render);
 const mods=e=>(e.shiftKey?1:0)|(e.ctrlKey?2:0)|(e.altKey?4:0)|(e.metaKey?8:0);
 const point=e=>{const rect=canvas.getBoundingClientRect(),u=(e.clientX-rect.left)/rect.width,v=(e.clientY-rect.top)/rect.height;
  if(sceneOnly)return [(editor._pulso_ui_scene_x()+u*editor._pulso_ui_scene_width())*width/1120,(editor._pulso_ui_scene_y()+v*editor._pulso_ui_scene_height())*height/800];
  return [u*width,v*height];};
 let pointer=null;
 on(canvas,'pointerdown',e=>{if(pointer!==null)return;e.preventDefault();pointer=e.pointerId;canvas.setPointerCapture(pointer);canvas.focus({preventScroll:true});editor._pulso_ui_mouse(...point(e),[1,3,2][e.button]||1,1,mods(e));});
 // The canvas can lose hover without losing DOM focus. Let the editor
 // dismiss automatic search and the outline without cancelling a drag.
 on(canvas,'pointerleave',()=>{if(!sceneOnly&&pointer===null)editor._pulso_ui_motion(-1,-1,0);});
 on(canvas,'pointermove',e=>{if(pointer!==null&&pointer!==e.pointerId)return;if(!sceneOnly&&pointer===null)pointerFrame=true;editor._pulso_ui_motion(...point(e),mods(e));});
 on(canvas,'pointerup',e=>{if(pointer!==e.pointerId)return;editor._pulso_ui_mouse(...point(e),[1,3,2][e.button]||1,0,mods(e));pointer=null;});
 for(const event of ['pointercancel','lostpointercapture'])on(canvas,event,()=>{if(pointer!==null){pointer=null;editor._pulso_ui_focus(0);}});
 on(canvas,'wheel',e=>{e.preventDefault();editor._pulso_ui_scroll(...point(e),-e.deltaX/100,-e.deltaY/100,mods(e));},{passive:false});
 on(canvas,'contextmenu',e=>e.preventDefault());
 const typing=performanceKeys({send:(key,press,mod)=>editor._pulso_ui_key(key,press,mod),blur:()=>editor._pulso_ui_focus(0)});typing.add(canvas);
 on(canvas,'blur',()=>{typing.release();editor._pulso_ui_focus(0);});
 on(canvas,'focus',()=>editor._pulso_ui_focus(1));
 const syncTimer=setInterval(()=>editor.FS.syncfs(false,error=>{if(error)report(error);}),5000);
 return {editor,get logicalWidth(){return width;},update,midi,setSceneVisible(visible){visible=!!visible;if(sceneVisible===visible)return;sceneVisible=visible;typing.release();editor._pulso_ui_focus(0);if(visible)editor._pulso_ui_scene_mode(Number(sceneOnly));},addKeyboardArea:typing.add,releaseKeyboard:typing.release,piano(){pianoKeys=[];editor._pulso_ui_piano();return pianoKeys;},selectPiano:index=>!!editor._pulso_ui_piano_select(index),dispose(){visibility?.disconnect();typing.dispose();disposed=true;resize?.disconnect();abort.abort();clearInterval(syncTimer);clearTimeout(snapshotTimer);cancelAnimationFrame(frame);editor._pulso_ui_focus(0);editor._pulso_ui_destroy();editor.FS.syncfs(false,error=>{if(error)report(error);});stage?.dispose();}};
}
