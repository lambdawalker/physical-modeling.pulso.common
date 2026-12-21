// SPDX-License-Identifier: MIT
import assert from 'node:assert/strict';
import {executionSchemaKey,executionFieldGroups,executionCurvePath,executionPositionPath} from '../web/execution-editor.js';
import {valueDecimals} from '../web/knob.js';
const state={note:36,groups:['Motion','Velocity'],action:-1,position:null,specs:[
 {name:'Travel',min:0,max:100,step:1,group:0,variation:1,selector:-1,enabled:true},
 {name:'Travel variation',min:0,max:100,step:1,group:0,variation:-1,selector:-1,enabled:true},
 {name:'Velocity',min:1,max:127,step:1,group:1,variation:3,selector:4,enabled:false},
 {name:'Velocity variation',min:0,max:100,step:1,group:1,variation:-1,selector:-1,enabled:true},
 {name:'Velocity source',min:0,max:1,step:1,group:1,variation:-1,selector:-1,choices:['From MIDI','Fixed'],enabled:true} ]};
assert.deepEqual(executionFieldGroups(state).map(g=>g.fields.map(f=>f.id)),[[0],[2]]);
const initial=executionSchemaKey(state);state.specs[2].enabled=true;assert.equal(executionSchemaKey(state),initial,'Conditional state must not rebuild controls during a drag');
state.specs[0].name='Stick angle';assert.notEqual(executionSchemaKey(state),initial,'A heterogeneous bank must rebuild its labels and ranges');
const hand={...state,position:{x:0,y:1,xVariation:2,yVariation:3,rotation:4,shape:5,face:6,disk:true,normalized:[64,64,5,8,0,0]}};
const handKey=executionSchemaKey(hand);hand.position.normalized[0]=65;hand.position.disk=false;assert.equal(executionSchemaKey(hand),handKey,'Position movement and face clipping only update the chart');
assert(executionPositionPath(hand.position).startsWith('M'));assert(executionPositionPath(hand.position).endsWith('Z'));
assert.equal(executionPositionPath(null),'');
const curve={xMax:100,yMin:-2,yMax:2,points:[[0,0],[25,2],[100,-2]]};
assert.equal(executionCurvePath(curve),'M0.000,55.000L75.000,5.000L300.000,105.000','Graph uses actual time samples and signed physical values');
assert.equal(executionCurvePath({...curve,points:[[0,0],[NaN,2],[100,0]]}),'M0.000,55.000M300.000,55.000','Invalid samples do not connect across a missing segment');
assert.equal(executionCurvePath({...curve,xMax:0}),'');
assert.equal(valueDecimals(1),0);assert.equal(valueDecimals(.25),2);assert.equal(valueDecimals(.001),3);assert.equal(valueDecimals(0),2);
console.log('Execution descriptor grouping, heterogeneous schemas and physical curve paths passed');
