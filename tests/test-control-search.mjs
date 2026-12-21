import assert from 'node:assert/strict';
import {matchControls} from '../web/control-search.js';
import {knobGroups} from '../web/knob.js';
import {visibleParameters} from '../web/parameter-ui.js';
const info={a:{label:'Distance'},b:{label:'Distance'},c:{label:'Level'},v:{label:'Level variation'}};
const entries=[{id:'a'},{id:'b'},{id:'c',depth:'v'}],owners={a:{slot:0,mic:'A'},b:{slot:1,mic:'B'}},categories={a:['Mics'],b:['Mics'],c:['FX','Mix']};
const find=(query,all=false,count=2)=>matchControls({entries,info,owners,categories,query,all,count,slot:0}).map(x=>x.id);
assert.deepEqual(find('mics'),['a']);assert.deepEqual(find('MICS',true),['a','b']);assert.deepEqual(find('mics',true,1),['a']);assert.deepEqual(find('FX level'),['c']);assert.deepEqual(find('variation'),['c']);assert.deepEqual(find('hidden'),[]);
// A physical control may retain an old pair whose depth is now profile-owned.
// The shell must use these validated entries for both search and construction.
const metadata={99:{label:'Firm'},106:{label:'Firm variation'},121:{label:'Span'},334:{label:'Span variation'},123:{label:'Snap'},336:{label:'Snap variation'},1:{label:'Size'},8:{label:'Size variation'}};
const presentation=Object.fromEntries(Object.keys(metadata).map(id=>[id,{hidden:['106','334','336'].includes(id)}]));
const visible=visibleParameters(metadata,presentation),groups=knobGroups(visible,{99:'106',121:'334',123:'336',1:'8'}),depths=new Map(groups.map(({id,depth})=>[id,depth]));
for(const id of ['99','121','123'])assert.equal(depths.get(id),null,'Retired depth must not create a ring or CC assignment');
assert.equal(depths.get('1'),'8','Active variation remains paired');
assert.equal(groups.some(({id})=>['106','334','336','8'].includes(id)),false);
console.log('Category/name/variation matching and current/all active owner filtering passed');
