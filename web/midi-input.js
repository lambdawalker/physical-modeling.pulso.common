// SPDX-License-Identifier: MIT
// User-initiated Web MIDI permission, device selection and hot-plug cleanup.
export function connectMidiUI({button,select,status,send,panic,canPlay=()=>true}){
 let access=null,busy=false,disposed=false;const attached=new Map();
 const describe=()=>{const names=[...attached.keys()].map(port=>port.name||'MIDI input');status.textContent=names.length?`MIDI ready · ${names.join(', ')}`:'MIDI enabled · connect an input device';};
 function detach(port){const handler=attached.get(port);if(!handler)return;port.removeEventListener('midimessage',handler);attached.delete(port);port.close?.().catch(()=>{});}
 function update(){if(!access||disposed)return;
  const inputs=[...access.inputs.values()].filter(port=>port.state==='connected'),chosen=select.value||'all';
  select.replaceChildren(new Option('All MIDI inputs','all'),...inputs.map(port=>new Option(port.name||'MIDI input',port.id)));
  select.value=inputs.some(port=>port.id===chosen)?chosen:'all';select.disabled=!inputs.length;
  let removed=false;
  for(const port of attached.keys())if(!inputs.includes(port)||(select.value!=='all'&&port.id!==select.value)){detach(port);removed=true;}
  if(removed)panic();
  for(const port of inputs){if(attached.has(port)||(select.value!=='all'&&port.id!==select.value))continue;
   const handler=e=>{if(!canPlay())return;const data=e.data,s=data?.[0],kind=s&240;if(!(s>=128&&s<240))return;const length=kind===0xc0||kind===0xd0?2:3;if(data.length<length||data[1]>127||(length===3&&data[2]>127))return;send(s,data[1],length===3?data[2]:0);};
   attached.set(port,handler);port.addEventListener('midimessage',handler);
   port.open?.().catch(error=>{if(!disposed)status.textContent='MIDI input could not open: '+error.message;});
  }
  describe();
 }
 function disconnect(){if(access)access.removeEventListener('statechange',update);for(const port of [...attached.keys()])detach(port);access=null;select.replaceChildren(new Option('All MIDI inputs','all'));select.disabled=true;button.textContent='Connect MIDI';button.setAttribute('aria-pressed','false');status.textContent='MIDI disconnected';panic();}
 button.onclick=async()=>{
  if(busy)return;if(access){disconnect();return;}busy=true;button.disabled=true;
  try{
   if(!globalThis.isSecureContext)throw Error('Web MIDI needs HTTPS or localhost.');
   if(!navigator.requestMIDIAccess)throw Error('Web MIDI is unavailable in this browser. The on-screen piano still works.');
   const next=await navigator.requestMIDIAccess({sysex:false});if(disposed)return;access=next;
   access.addEventListener('statechange',update);button.textContent='Disconnect MIDI';button.setAttribute('aria-pressed','true');update();
  }catch(error){status.textContent=error.name==='NotAllowedError'||error.name==='SecurityError'?'MIDI access was denied. Allow MIDI in the browser site settings and try again.':error.message;}
  finally{busy=false;if(!disposed)button.disabled=false;}
 };
 select.onchange=()=>{panic();update();};
 return {dispose(){disposed=true;disconnect();button.onclick=select.onchange=null;}};
}
