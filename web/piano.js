// SPDX-License-Identifier: MIT
// Native labels and execution routes, presented as accessible HTML keys.
export function mountPiano(root,view,product,{configureOnKey=false}={}){
 const piano=root.querySelector('.piano'),first=root.querySelector('.first-note'),velocity=root.querySelector('.velocity'),abort=new AbortController();
 const on=(el,type,fn,options={})=>el.addEventListener(type,fn,{...options,signal:abort.signal});
 piano.tabIndex=0;const track=document.createElement('div');track.className='piano-track';piano.append(track);
 let labels=[];const gestures=new Map(),typing=new Set();const active=new Map(),pulses=new Map(),buttons=[],names=['C','C♯','D','D♯','E','F','F♯','G','G♯','A','A♯','B'];
 const black=n=>[1,3,6,8,10].includes(n%12),whiteWidth=42,blackWidth=28;let whites=0;
 function light(note){for(const [index,button]of buttons.entries())if(labels[index]?.midi===note)button.classList.toggle('held',[...active.values()].includes(note));}
 function midi(status,note,value){const kind=status&240,key=`${status&15}:${note}`;if(kind===0x90&&value){active.set(key,note);light(note);}else if(kind===0x80||kind===0x90){active.delete(key);light(note);}else if(kind===0xb0&&(note===120||note===123)){active.clear();for(const b of buttons)b.classList.remove('held');}}
 function start(index){const label=labels[index];if(!label||!view.selectPiano(index))return false;view.midi(0x90,label.midi,Math.max(1,Math.min(127,Number(velocity.value)||100)));return true;}
 function stop(note){view.midi(0x80,note,0);}
 function cancel(id){const g=gestures.get(id);if(!g)return;clearTimeout(g.timer);if(g.started)stop(g.note);gestures.delete(id);}
 function tap(index){if(!start(index))return;const note=labels[index].midi;clearTimeout(pulses.get(note));pulses.set(note,setTimeout(()=>{pulses.delete(note);stop(note);},80));}
 for(let index=0;index<128;index++){
  const sharp=black(index),button=document.createElement('button');button.type='button';button.className=sharp?'black':'white';button.dataset.index=index;
  button.style.left=(whites*whiteWidth-(sharp?blackWidth/2:0))+'px';button.style.width=(sharp?blackWidth:whiteWidth)+'px';if(!sharp)whites++;
  button.innerHTML='<span class="piano-note"></span><span class="piano-stroke"></span><span class="piano-shortcut"></span>';
  on(button,'pointerdown',e=>{if(e.button!==0)return;const g={id:e.pointerId,index,note:labels[index]?.midi,x:e.clientX,y:e.clientY,started:false};gestures.set(e.pointerId,g);button.setPointerCapture(e.pointerId);
   // Touch must remain silent until release: a delayed move/cancel event on a
   // busy phone can arrive after a hold timer and turn a swipe into a note.
   // Mouse and hardware/computer keyboards retain held-note behavior.
   if(e.pointerType!=='touch')g.timer=setTimeout(()=>{if(gestures.has(g.id))g.started=start(index);},120);
  });
  on(button,'pointermove',e=>{const g=gestures.get(e.pointerId);if(g&&(Math.abs(e.clientX-g.x)>7||Math.abs(e.clientY-g.y)>7))cancel(e.pointerId);});
  on(button,'pointerup',e=>{const g=gestures.get(e.pointerId);if(!g)return;clearTimeout(g.timer);gestures.delete(e.pointerId);if(g.started)stop(g.note);else tap(index);});
  for(const type of ['pointercancel','lostpointercapture'])on(button,type,e=>cancel(e.pointerId));
  on(button,'keydown',e=>{if(![' ','Enter'].includes(e.key))return;e.preventDefault();e.stopPropagation();if(!e.repeat&&start(index))typing.add(index);});
  const releaseKey=()=>{if(typing.delete(index))stop(labels[index].midi);};
  on(button,'keyup',e=>{if([' ','Enter'].includes(e.key)){e.preventDefault();e.stopPropagation();releaseKey();}});
  on(button,'blur',releaseKey);
  buttons.push(button);track.append(button);
 }
 track.style.width=whites*whiteWidth+'px';
 function update(){const previous=labels;labels=view.piano();for(const label of labels){const b=buttons[label.index];if(!b)continue;
  const old=previous[label.index];if(old&&old.midi===label.midi&&old.shortcut===label.shortcut&&old.color===label.color&&old.flags===label.flags&&old.stroke===label.stroke)continue;
  const phrase=!!(label.flags&1),unused=!!(label.flags&2),lit=!!(label.flags&4),chosen=!!(label.flags&8),add=unused&&label.shortcut==='+';
  b.classList.toggle('phrase',phrase);b.classList.toggle('unused',unused);b.classList.toggle('chosen',chosen);b.classList.toggle('lit',lit);b.classList.toggle('add-part',add);
  b.style.setProperty('--part-color','#'+label.color.toString(16).padStart(6,'0'));b.dataset.midi=label.midi;
  b.setAttribute('aria-disabled',String(unused&&!add&&!configureOnKey));
  const name=names[label.midi%12]+(Math.floor(label.midi/12)-1);
  if(configureOnKey)b.title='Ctrl-click to edit · touch: hold';
  b.setAttribute('aria-label',`${add?'Add instrument and play':unused?'Unassigned':'Play'} ${name}, MIDI ${label.midi}${label.stroke?', '+label.stroke:''}${label.shortcut?', key '+label.shortcut:''}`);
  b.querySelector('.piano-note').textContent=unused?'':name;b.querySelector('.piano-stroke').textContent=label.stroke;b.querySelector('.piano-shortcut').textContent=label.shortcut;
 }}
 function scroll(){const note=Math.max(0,Math.min(127,Math.round(Number(first.value)||0)));first.value=note;piano.scrollLeft=Math.max(0,parseFloat(buttons[note].style.left));}
 first.max=127;first.value=({Foundry:54,Madera:54,Cuero:30,Dueto:30,Chispa:35,Semilla:35,Surco:30})[product]??36;
 on(first,'change',scroll);on(root.querySelector('.piano-tools'),'focusout',()=>requestAnimationFrame(()=>{if(piano.clientWidth)scroll();}));for(const [selector,delta]of [['.octave-down',-12],['.octave-up',12]])on(root.querySelector(selector),'click',()=>{first.value=Number(first.value)+delta;scroll();});
 function release(){for(const id of [...gestures.keys()])cancel(id);typing.clear();for(const [note,timer]of pulses){clearTimeout(timer);stop(note);}pulses.clear();for(const note of new Set(active.values()))stop(note);active.clear();for(const b of buttons)b.classList.remove('held');}
 on(window,'blur',release);on(document,'visibilitychange',()=>{if(document.hidden)release();});
 view.addKeyboardArea(piano);update();scroll();
 return {update,midi,release,dispose(){release();abort.abort();}};
}
