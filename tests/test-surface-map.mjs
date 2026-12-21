// SPDX-License-Identifier: MIT
import assert from 'node:assert/strict';
import {surfaceForward,surfaceInverse,surfaceContains,surfacePath} from '../web/surface-map.js';
const shapes=[{shape:0},{shape:1},{shape:2,innerRadius:.82,angleOffset:Math.PI/2,angleDirection:1,radialDirection:-1},{shape:3,topWidth:.3,bottomWidth:.95,rows:[[1,.3],[.8,.45],[.1,1],[0,.95]]},{shape:4,exponent:2/.17}];
for(const shape of shapes)for(const physical of [false,true]){
 for(let i=1;i<20;i++)for(let j=1;j<20;j++){
  const x=i/20,y=j/20,p=surfaceForward(shape,x,y,physical);
  if(!surfaceContains(shape,p.x,p.y,physical))continue;
  const back=surfaceInverse(shape,p.x,p.y,physical);assert(Math.abs(back.x-x)<1e-10&&Math.abs(back.y-y)<1e-10);
 }
 assert(surfacePath(shape,physical).endsWith('Z'));
}
const [rectangle,,rim,bell]=shapes;
assert(!surfaceContains(rim,.5,.5));assert(surfaceContains(rim,.5,.99));
assert(surfaceForward(rim,0,0).y>surfaceForward(rim,0,1).y);
assert(Math.abs(surfaceForward(bell,0,.8).x-.275)<1e-12);
assert(Math.abs(surfaceInverse(bell,.275,.8).x)<1e-12);
assert.notEqual(surfacePath(bell,true),surfacePath(bell,false),'Shape toggle changes the actual displayed outline');
assert.equal(surfacePath(bell,false),surfacePath(rectangle),'Raw view is the rectangular parameter chart');
assert(surfacePath(rim).split('M').length===3,'Annulus clip includes its hole');
const vertices=[...surfacePath(bell).matchAll(/[ML]([^MLZ]+)/g)].map(m=>m[1].split(',').map(Number));
assert(vertices.some(([x,y])=>Math.abs(x-82.5)<1e-10&&Math.abs(y-60)<1e-10),'Bell outline retains intermediate mesh rows');
console.log('Surface chart round trips, physical outlines and raw view passed');
