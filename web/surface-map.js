// SPDX-License-Identifier: MIT
// This is the same physical chart transform as pm/ui/surface_map.hpp. Shape
// changes presentation only; all writes use inverse-mapped recipe coordinates.
const tau=2*Math.PI,clamp=(x,lo=0,hi=1)=>Math.max(lo,Math.min(hi,x)),width=x=>Number.isFinite(x)?clamp(x,.001,1):1;
const kind=s=>typeof s?.shape==='number'?['rectangle','disk','annulus','trapezoid','superellipse'][s.shape]:s?.shape||'rectangle';
const inner=s=>Number.isFinite(s?.innerRadius)?clamp(s.innerRadius,0,.999):.8;
const offset=s=>Number.isFinite(s?.angleOffset)?s.angleOffset:0,sign=s=>s?.angleDirection<0?-1:1;
const exponent=s=>Number.isFinite(s?.exponent)?clamp(s.exponent,1,32):2;
function span(s,y){
 const rows=s?.rows||[];for(let i=1;i<rows.length;i++){const [ay,aw]=rows[i-1],[by,bw]=rows[i];if(y>=Math.min(ay,by)&&y<=Math.max(ay,by)&&ay!==by)return width(aw+(bw-aw)*(y-ay)/(by-ay));}
 return width(s?.bottomWidth)+(width(s?.topWidth)-width(s?.bottomWidth))*y;
}
export function surfaceForward(s,x,y,physical=true){
 if(!physical)return {x,y};const shape=kind(s);
 if(shape==='disk'){const bipolar=v=>(127*v-64)/(127*v<64?64:63);return {x:.5+.5*bipolar(x),y:.5+.5*bipolar(y)};}
 if(shape==='annulus'){const r=.5*(inner(s)+(1-inner(s))*(s.radialDirection<0?1-y:y)),a=offset(s)+sign(s)*tau*x;return {x:.5+r*Math.cos(a),y:.5+r*Math.sin(a)};}
 if(shape==='trapezoid')return {x:.5+(x-.5)*span(s,y),y};
 return {x,y};
}
export function surfaceInverse(s,x,y,physical=true){
 if(!physical)return {x:clamp(x),y:clamp(y)};const shape=kind(s);
 if(shape==='disk'){let u=2*x-1,v=2*y-1;const r=Math.hypot(u,v);if(r>1){u/=r;v/=r;}const unipolar=v=>(64+v*(v<0?64:63))/127;return {x:unipolar(u),y:unipolar(v)};}
 if(shape==='annulus'){let a=(Math.atan2(y-.5,x-.5)-offset(s))/sign(s)/tau;a-=Math.floor(a);const v=clamp((2*Math.hypot(x-.5,y-.5)-inner(s))/(1-inner(s)));return {x:a,y:s.radialDirection<0?1-v:v};}
 if(shape==='superellipse'){let u=2*x-1,v=2*y-1;const n=exponent(s),r=(Math.abs(u)**n+Math.abs(v)**n)**(1/n);if(r>1){u/=r;v/=r;}return {x:.5+.5*u,y:.5+.5*v};}
 y=clamp(y);if(shape==='trapezoid')x=.5+(x-.5)/span(s,y);
 return {x:clamp(x),y};
}
export function surfaceContains(s,x,y,physical=true){
 if(x<0||x>1||y<0||y>1)return false;if(!physical)return true;const shape=kind(s),r=2*Math.hypot(x-.5,y-.5);
 if(shape==='superellipse')return Math.abs(2*x-1)**exponent(s)+Math.abs(2*y-1)**exponent(s)<=1;
 if(shape==='disk')return r<=1;if(shape==='annulus')return r<=1&&r>=inner(s);
 return shape!=='trapezoid'||Math.abs(2*x-1)<=span(s,y);
}
export function surfacePath(s,physical=true,size=300){
 const shape=physical?kind(s):'rectangle',circle=r=>`M${size/2+r},${size/2}A${r},${r} 0 1 0 ${size/2-r},${size/2}A${r},${r} 0 1 0 ${size/2+r},${size/2}Z`;
 if(shape==='disk')return circle(size/2);if(shape==='annulus')return circle(size/2)+circle(size/2*inner(s));
 if(shape==='superellipse'){const n=exponent(s),point=a=>{const c=Math.cos(a),v=Math.sin(a);return `${size*(.5+.5*Math.sign(c)*Math.abs(c)**(2/n))},${size*(.5-.5*Math.sign(v)*Math.abs(v)**(2/n))}`;};return 'M'+Array.from({length:129},(_,i)=>point(i*tau/128)).join('L')+'Z';}
 const levels=shape==='trapezoid'?[...new Set([0,1,...(s.rows||[]).map(row=>clamp(row[0]))])].sort((a,b)=>b-a):[1,0];
 const side=(v,right)=>`${size*(.5+(right?.5:-.5)*(shape==='trapezoid'?span(s,v):1))},${size*(1-v)}`;
 return 'M'+levels.map(v=>side(v,false)).join('L')+'L'+levels.slice().reverse().map(v=>side(v,true)).join('L')+'Z';
}
