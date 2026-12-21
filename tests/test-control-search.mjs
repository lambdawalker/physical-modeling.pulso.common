import assert from 'node:assert/strict';
import {matchControls} from '../web/control-search.js';
const info={a:{label:'Distance'},b:{label:'Distance'},c:{label:'Level'},v:{label:'Level variation'}};
const entries=[{id:'a'},{id:'b'},{id:'c',depth:'v'}],owners={a:{slot:0,mic:'A'},b:{slot:1,mic:'B'}},categories={a:['Mics'],b:['Mics'],c:['FX','Mix']};
const find=(query,all=false,count=2)=>matchControls({entries,info,owners,categories,query,all,count,slot:0}).map(x=>x.id);
assert.deepEqual(find('mics'),['a']);assert.deepEqual(find('MICS',true),['a','b']);assert.deepEqual(find('mics',true,1),['a']);assert.deepEqual(find('FX level'),['c']);assert.deepEqual(find('variation'),['c']);assert.deepEqual(find('hidden'),[]);
console.log('Category/name/variation matching and current/all active owner filtering passed');
