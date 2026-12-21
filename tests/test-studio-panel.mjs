// SPDX-License-Identifier: MIT
import assert from 'node:assert/strict';
import {mountStudio} from '../web/studio-panel.js';

// Exercise the mounted Bodies panel with the sparse metadata returned by WAM.
class Element {
 constructor(tag){this.tagName=tag;this.children=[];this.dataset={};this.attributes={};this.className='';this.style={setProperty(){}};this.classList={toggle(){},add(){},remove(){}};}
 append(...children){this.children.push(...children);}
 replaceChildren(...children){this.children=children;}
 add(child){this.append(child);}
 setAttribute(key,value){this.attributes[key]=String(value);}
 addEventListener(){}
 matches(selector){
  if(selector.startsWith('.'))return this.className.split(' ').includes(selector.slice(1));
  if(selector.startsWith('[data-'))return Object.hasOwn(this.dataset,selector.slice(6,-1));
  return this.tagName===selector;
 }
 querySelectorAll(selector){return this.children.flatMap(child=>child instanceof Element?[...(child.matches(selector)?[child]:[]),...child.querySelectorAll(selector)]:[]);}
 querySelector(selector){return this.querySelectorAll(selector)[0]??null;}
}
globalThis.document={createElement:tag=>new Element(tag),activeElement:null};
globalThis.Option=class extends Element {constructor(text,value){super('option');this.textContent=text;this.value=value;}};
globalThis.requestAnimationFrame=()=>1;
globalThis.cancelAnimationFrame=()=>{};

const keys=['damper','pressure','rest_part','rest_x','rest_y'];
const fields=Object.fromEntries(keys.map((key,n)=>[key,{id:String(n),label:key}]));
const fullInfo=Object.fromEntries(keys.map((key,n)=>[String(n),{minValue:0,maxValue:key==='rest_part'?3:100}]));
function render(info,fieldsOverride=fields){
 const host=new Element('section'),knobs=[];
 const panel=mountStudio(host,{info,get:()=>0,set(){},knob(id){knobs.push(id);const card=new Element('div'),title=new Element('span');title.className='knob-title';card.append(title);return card;},clearKnobs(){},action(){},choose(){},request(){},refresh(){},report(){}});
 panel.update({fields:fieldsOverride,match:'20',bypass:'21'},0,2);
 panel.setActive(true);
 return {host,knobs,panel};
}
for(const missing of keys){
 const info={...fullInfo};delete info[fields[missing].id];
 const {host,knobs,panel}=render(info);
 assert.equal(host.querySelector('.studio-pad'),null,`Partial metadata must not expose a dead auxiliary pad (${missing})`);
 assert.deepEqual(knobs,[],'An unsupported pad must not leave an isolated pressure control');
 assert.equal(host.querySelectorAll('[data-toggle]').length,2,'Only global header toggles remain');
 panel.dispose();
}
for(const flag of ['hidden','readOnly','enabled']){
 const info={...fullInfo,'2':{...fullInfo['2'],[flag]:flag!=='enabled'}};
 const {host,panel}=render(info);assert.equal(host.querySelector('.studio-pad'),null);panel.dispose();
}
const sparse={...fields};delete sparse.rest_part;
const absent=render({},sparse);assert.equal(absent.host.querySelector('.studio-pad'),null);absent.panel.dispose();
const supported=render(fullInfo);
assert(supported.host.querySelector('.studio-pad'),'Independent auxiliary pads remain available when the product exposes every control');
assert.deepEqual(supported.knobs,['1']);
assert.equal(supported.host.querySelector('select').children.length,3);
supported.panel.dispose();assert.equal(supported.host.children.length,0);
console.log('Studio auxiliary pad respects sparse, hidden and supported parameter metadata');
