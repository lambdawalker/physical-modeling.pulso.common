// SPDX-License-Identifier: MIT
// Draw Art's projected triangles directly on the GPU; the native picker uses
// the same geometry and camera. No framebuffer texture or pixel readback.
export function createStage(canvas,report){
 const options={alpha:false,antialias:false,powerPreference:'low-power'};
 const gl=canvas.getContext('webgl2',options)||canvas.getContext('webgl',options);
 if(!gl){report('3D is unavailable. HTML controls and piano remain playable.');return null;}
 const v2=typeof WebGL2RenderingContext!=='undefined'&&gl instanceof WebGL2RenderingContext;
 let program,buffer,revision=-1,lost=false;
 const compile=(type,source)=>{const shader=gl.createShader(type);gl.shaderSource(shader,source);gl.compileShader(shader);if(!gl.getShaderParameter(shader,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(shader));return shader;};
 function setup(){
  const vertex=compile(gl.VERTEX_SHADER,`${v2?'#version 300 es\n':''}precision highp float; ${v2?'in':'attribute'} vec3 position; ${v2?'in':'attribute'} vec4 color; uniform vec2 size; uniform float nearDepth; ${v2?'out':'varying'} vec4 tint; void main(){gl_Position=vec4(position.xy*2.0/size,((position.z-nearDepth)/(1.0-nearDepth))*2.0-1.0,1.0);tint=color;}`);
  const fragment=compile(gl.FRAGMENT_SHADER,`${v2?'#version 300 es\n':''}precision mediump float; ${v2?'in':'varying'} vec4 tint; uniform bool overlay; ${v2?'out vec4 pixel;':''}void main(){if(overlay==(tint.a>0.9))discard;${v2?'pixel':'gl_FragColor'}=tint;}`);
  program=gl.createProgram();gl.attachShader(program,vertex);gl.attachShader(program,fragment);gl.linkProgram(program);gl.deleteShader(vertex);gl.deleteShader(fragment);
  if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program));
  buffer=gl.createBuffer();revision=-1;
 }
 try{setup();}catch(error){report(error);return null;}
 const onLost=e=>{e.preventDefault();lost=true;report('3D paused: GPU context lost. Piano and controls still work.');};
 const onRestore=()=>{try{setup();lost=false;report('3D restored');}catch(error){report(error);}};
 canvas.addEventListener('webglcontextlost',onLost);canvas.addEventListener('webglcontextrestored',onRestore);
 return {api:v2?'WebGL 2':'WebGL',draw(editor){
  if(lost)return;
  const next=editor._pulso_ui_scene_revision(),w=editor._pulso_ui_scene_width(),h=editor._pulso_ui_scene_height();
  // Bound mobile fill cost independently of the display's device-pixel ratio.
  const cw=Math.max(1,Math.round(canvas.clientWidth*Math.min(devicePixelRatio,1.5))),ch=Math.round(cw*h/w);
  if(next===revision&&canvas.width===cw&&canvas.height===ch)return;revision=next;
  if(canvas.width!==cw||canvas.height!==ch){canvas.width=cw;canvas.height=ch;}canvas.style.aspectRatio=`${w}/${h}`;
  gl.viewport(0,0,cw,ch);gl.clearColor(.06,.085,.095,1);gl.depthMask(true);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
  gl.useProgram(program);gl.bindBuffer(gl.ARRAY_BUFFER,buffer);
  const count=editor._pulso_ui_scene_count(),ptr=editor._pulso_ui_scene_vertices();
  const bytes=editor.HEAPU8.subarray(ptr,ptr+count*16),vertices=new Float32Array(bytes.buffer,bytes.byteOffset,count*4);
  // Native depth testing accepts negative projected depths and rejects z>=1.
  // Extend only the near plane, retaining that far cutoff and depth ordering.
  let nearDepth=0;for(let i=2;i<vertices.length;i+=4)if(Number.isFinite(vertices[i]))nearDepth=Math.min(nearDepth,vertices[i]);
  if(nearDepth<0)nearDepth-=Math.max(1,Math.abs(nearDepth))*1.e-5;
  gl.uniform1f(gl.getUniformLocation(program,'nearDepth'),nearDepth);
  gl.bufferData(gl.ARRAY_BUFFER,bytes,gl.DYNAMIC_DRAW);
  const pos=gl.getAttribLocation(program,'position'),color=gl.getAttribLocation(program,'color');
  gl.enableVertexAttribArray(pos);gl.vertexAttribPointer(pos,3,gl.FLOAT,false,16,0);gl.enableVertexAttribArray(color);gl.vertexAttribPointer(color,4,gl.UNSIGNED_BYTE,true,16,12);
  gl.uniform2f(gl.getUniformLocation(program,'size'),w,h);gl.enable(gl.DEPTH_TEST);gl.depthFunc(gl.LESS);gl.disable(gl.BLEND);
  const overlay=gl.getUniformLocation(program,'overlay');gl.uniform1i(overlay,0);gl.drawArrays(gl.TRIANGLES,0,count);
  gl.enable(gl.BLEND);gl.blendFunc(gl.SRC_ALPHA,gl.ONE_MINUS_SRC_ALPHA);gl.depthMask(false);gl.uniform1i(overlay,1);gl.drawArrays(gl.TRIANGLES,0,count);gl.depthMask(true);
 },dispose(){canvas.removeEventListener('webglcontextlost',onLost);canvas.removeEventListener('webglcontextrestored',onRestore);if(!lost){gl.deleteBuffer(buffer);gl.deleteProgram(program);}gl.getExtension('WEBGL_lose_context')?.loseContext();}};
}
