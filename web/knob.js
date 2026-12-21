// SPDX-License-Identifier: MIT
// A shared center and annular hit target, with independent WAM parameters.
export function knobGroups(info,pairs){
 const owners=new Map();
 for(const [base,depth]of Object.entries(pairs)){
  if(!info[base]||!info[depth]||base===depth)continue;
  if(owners.has(depth))throw Error('Variation belongs to more than one control: '+depth);
  owners.set(depth,base);
 }
 return Object.keys(info).filter(id=>!owners.has(id)).map(id=>({id,depth:owners.get(pairs[id])===id?pairs[id]:null}));
}
export function valueDecimals(step){
 if(!(step>0))return 2;
 for(let digits=0;digits<6;digits++)if(Math.abs(step*10**digits-Math.round(step*10**digits))<1e-8)return digits;
 return 6;
}
export function createKnob({id,depth,info,get,set,register,cc}){
 const card=document.createElement('article');card.className='knob';card.dataset.base=id;
 const title=document.createElement('span');title.className='knob-title';title.textContent=info[id].label;
 const face=document.createElement('div');face.className=depth?'concentric':'knob-face';
 const readouts=document.createElement('div');readouts.className='knob-readouts';
 const assignments=document.createElement('div');assignments.className='knob-assignments';
 function control(parameter,outer){
  const p=info[parameter],dial=document.createElement('button');dial.type='button';dial.className='dial'+(depth?(outer?' dial-outer':' dial-inner'):'');
  dial.dataset.parameter=parameter;dial.setAttribute('role','slider');dial.setAttribute('aria-label',p.label);dial.setAttribute('aria-valuemin',p.minValue);dial.setAttribute('aria-valuemax',p.maxValue);
  let arc;
  {dial.innerHTML='<svg viewBox="0 0 100 100" aria-hidden="true"><circle class="ring-track" cx="50" cy="50" r="43" pathLength="100"/><circle class="ring-value" cx="50" cy="50" r="43" pathLength="100"/></svg>';arc=dial.querySelector('.ring-value');if(!outer){dial.insertAdjacentHTML('beforeend','<span class="dial-hub"></span><span class="dial-pointer"></span>');}}
  const label=document.createElement('div');label.className=outer?'variation-readout':'base-readout';
  const caption=document.createElement('small');caption.textContent=outer?'Variation ± %':p.units?`Value · ${p.units}`:'Value';
  const input=document.createElement('input');input.type='number';input.min=p.minValue;input.max=p.maxValue;input.step=p.discreteStep||'any';input.setAttribute('aria-label',p.label+' value');input.dataset.parameter=parameter;
  const prefix=document.createElement('span'),unit=document.createElement('span');prefix.className='value-prefix';prefix.textContent=outer?'±':'';unit.className='value-unit';unit.textContent=outer?'%':p.units||'';
  label.append(caption,prefix,input,unit);
  const badge=document.createElement('button');badge.type='button';badge.className='cc-badge';badge.dataset.cc=parameter;
  const ccPrefix=document.createElement('span'),ccNumber=document.createElement('span');ccPrefix.className='cc-prefix';ccPrefix.textContent='CC ';badge.append(ccPrefix,ccNumber);badge.classList.add(outer?'variation-cc':'base-cc');
  badge.onclick=()=>cc.open(parameter);badge.onkeydown=e=>{if(e.key==='Delete'){e.preventDefault();cc.open(parameter);}};
  if(cc)assignments.append(badge);readouts.append(label);face.append(dial);
  let pointer=null,origin=0,start=0,dragParameter=parameter,dragInfo=p;
  const release=()=>{pointer=null;card.classList.remove('shift-variation');};
  const widget={update(value){
   const v=Number(value??p.defaultValue),t=Math.max(0,Math.min(1,(v-p.minValue)/(p.maxValue-p.minValue)));
   if(document.activeElement!==input)input.value=Number(v.toFixed(p.discreteStep>0?valueDecimals(p.discreteStep):2));
   dial.style.setProperty('--angle',`${-135+t*270}deg`);dial.setAttribute('aria-valuenow',v);dial.setAttribute('aria-valuetext',outer?`±${v}%`:`${v} ${p.units||''}`);
   if(cc){const number=cc.read(parameter);badge.hidden=number===-2;ccNumber.textContent=number>=0?number:'--';badge.classList.toggle('unassigned',number<0);badge.setAttribute('aria-label',`${p.label}: ${number>=0?'CC '+number:'unassigned CC'}. Assign controller`);}
   input.style.setProperty('--digits',Math.max(1,String(input.value).length));
   if(arc)arc.style.strokeDasharray=`${t*75} 100`;
  },cancel:release};
  register(parameter,widget);
  dial.onpointerdown=e=>{if(e.button!==0||pointer!==null)return;e.preventDefault();dial.focus({preventScroll:true});pointer=e.pointerId;origin=e.clientY;dragParameter=!outer&&depth&&e.shiftKey?depth:parameter;dragInfo=info[dragParameter];start=get(dragParameter)??dragInfo.defaultValue;card.classList.toggle('shift-variation',dragParameter!==parameter);dial.setPointerCapture(pointer);};
  dial.onpointermove=e=>{if(e.pointerId===pointer)set(dragParameter,start+(origin-e.clientY)*(dragInfo.maxValue-dragInfo.minValue)/160);};
  for(const type of ['pointerup','pointercancel','lostpointercapture'])dial['on'+type]=e=>{if(e.pointerId===pointer)release();};
  dial.onblur=release;
  dial.oncontextmenu=e=>{e.preventDefault();release();set(parameter,outer?0:p.defaultValue);};
  dial.onkeydown=e=>{const step=p.discreteStep||(p.maxValue-p.minValue)/100;if(['ArrowUp','ArrowRight','ArrowDown','ArrowLeft','Home','End'].includes(e.key)){e.preventDefault();set(parameter,e.key==='Home'?p.minValue:e.key==='End'?p.maxValue:(get(parameter)??p.defaultValue)+(['ArrowUp','ArrowRight'].includes(e.key)?step:-step));}};
  input.onchange=()=>{if(Number.isFinite(input.valueAsNumber))set(parameter,input.valueAsNumber);else input.value=get(parameter);};
  input.onkeydown=e=>{if(e.key==='Enter')input.blur();else if(e.key==='Escape'){e.preventDefault();input.value=get(parameter);input.blur();}};
  widget.update(get(parameter));
 }
 // Paint the outer hit target behind the center. Pointer capture keeps a
 // gesture on its original ring even when a finger crosses the center.
 if(depth)control(depth,true);control(id,false);
 // Read the base first, while preserving the outer-first painting order.
 if(depth){readouts.prepend(readouts.lastChild);assignments.prepend(assignments.lastChild);}
 card.append(title,assignments,face,readouts);return card;
}
