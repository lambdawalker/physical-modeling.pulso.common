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
 depth=depth!==id&&info[depth]?depth:null;
 const card=document.createElement('article');card.className='knob pulso-knob';card.dataset.base=id;
 const title=document.createElement('span');title.className='knob-title';title.textContent=info[id].label;
 const face=document.createElement('div');face.className=depth?'concentric':'knob-face';
 const readouts=document.createElement('div');readouts.className='knob-readouts';
 const assignments=document.createElement('div');assignments.className='knob-assignments';
 function control(parameter,outer){
  const p=info[parameter],dial=document.createElement('button');dial.type='button';dial.className='dial '+(outer?'dial-outer':'dial-inner');
  dial.dataset.parameter=parameter;dial.setAttribute('role','slider');dial.setAttribute('aria-label',p.label);dial.setAttribute('aria-valuemin',p.minValue);dial.setAttribute('aria-valuemax',p.maxValue);
  let arc;
  {const size=outer?56:34,center=size/2,radius=outer?24:15.5;dial.innerHTML=`<svg viewBox="0 0 ${size} ${size}" aria-hidden="true" focusable="false"><circle class="ring-track" cx="${center}" cy="${center}" r="${radius}" pathLength="100"/><circle class="ring-value" cx="${center}" cy="${center}" r="${radius}" pathLength="100"/>${outer?'<polygon class="variation-needle" points="28,7 26,10.5 30,10.5"/>':''}</svg>`;arc=dial.querySelector('.ring-value');if(!outer){dial.insertAdjacentHTML('beforeend','<span class="dial-hub"></span><span class="dial-pointer"></span>');}}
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
  dial.onpointerdown=e=>{if(e.button!==0||pointer!==null||dial.disabled||card.classList.contains('control-inactive'))return;e.preventDefault();dial.focus({preventScroll:true});pointer=e.pointerId;origin=e.clientY;dragParameter=!outer&&depth&&e.shiftKey?depth:parameter;dragInfo=info[dragParameter];start=get(dragParameter)??dragInfo.defaultValue;card.classList.toggle('shift-variation',dragParameter!==parameter);dial.setPointerCapture(pointer);};
  dial.onpointermove=e=>{if(e.pointerId===pointer)set(dragParameter,start+(origin-e.clientY)*(dragInfo.maxValue-dragInfo.minValue)/160);};
  for(const type of ['pointerup','pointercancel','lostpointercapture'])dial['on'+type]=e=>{if(e.pointerId===pointer)release();};
  dial.onblur=release;
  dial.oncontextmenu=e=>{e.preventDefault();release();if(!dial.disabled&&!card.classList.contains('control-inactive'))set(parameter,outer?0:p.defaultValue);};
  dial.onkeydown=e=>{if(dial.disabled||card.classList.contains('control-inactive'))return;const key=!outer&&depth&&e.shiftKey?depth:parameter,q=info[key],step=q.discreteStep||(q.maxValue-q.minValue)/100;if(['ArrowUp','ArrowRight','ArrowDown','ArrowLeft','Home','End'].includes(e.key)){e.preventDefault();set(key,e.key==='Home'?q.minValue:e.key==='End'?q.maxValue:(get(key)??q.defaultValue)+(['ArrowUp','ArrowRight'].includes(e.key)?step:-step));}};
  input.onchange=()=>{if(Number.isFinite(input.valueAsNumber))set(parameter,input.valueAsNumber);else input.value=get(parameter);};
  input.onkeydown=e=>{if(e.key==='Enter')input.blur();else if(e.key==='Escape'){e.preventDefault();e.stopPropagation();input.value=get(parameter);input.blur();}};
  widget.update(get(parameter));
 }
 // Paint the outer hit target behind the center. Pointer capture keeps a
 // gesture on its original ring even when a finger crosses the center.
 if(depth)control(depth,true);control(id,false);
 // Read the base first, while preserving the outer-first painting order.
 if(depth){readouts.prepend(readouts.lastChild);if(cc)assignments.prepend(assignments.lastChild);}
 card.append(title,assignments,face,readouts);
 card.addEventListener('wheel',e=>{if(!e.ctrlKey||!e.deltaY)return;e.stopPropagation();if(card.classList.contains('control-inactive'))return;const key=e.shiftKey?depth:id,q=info[key],dial=key===depth?face.querySelector('.dial-outer'):face.querySelector('.dial:not(.dial-outer)');if(!q||dial?.disabled)return;e.preventDefault();set(key,(get(key)??q.defaultValue)-Math.sign(e.deltaY)*(q.discreteStep||(q.maxValue-q.minValue)/100));},{passive:false});
 return card;
}
