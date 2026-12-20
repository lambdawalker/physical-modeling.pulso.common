// SPDX-License-Identifier: MIT
// One accessible editor for both rings. Routes are owned by the native panel.
export function createCCAssignment(root,{info,read,assign,report}){
 const dialog=document.createElement('dialog');dialog.className='cc-dialog';
 dialog.innerHTML=`<form><h2></h2><p>Assign a MIDI controller from 0 to 119.</p><label>Controller number <input name="cc" type="number" inputmode="numeric" min="0" max="119" step="1" required></label><p class="cc-error" role="alert"></p><div class="cc-actions"><button type="submit">Assign</button><button type="button" data-reset>Restore factory</button><button type="button" data-cancel>Cancel</button></div><small>Assigning a controller replaces its existing custom route. Delete restores this control’s factory mapping.</small></form>`;
 root.append(dialog);const input=dialog.querySelector('input'),error=dialog.querySelector('.cc-error');let target;
 const close=()=>dialog.close();
 async function commit(cc){try{await assign(target,cc);close();}catch(e){error.textContent=e.message||String(e);report?.(e);}}
 dialog.querySelector('form').onsubmit=e=>{e.preventDefault();const cc=input.valueAsNumber;if(Number.isInteger(cc)&&cc>=0&&cc<120)commit(cc);};
 dialog.querySelector('[data-reset]').onclick=()=>commit(-1);
 dialog.querySelector('[data-cancel]').onclick=close;
 input.onkeydown=e=>{if(e.key==='Delete'){e.preventDefault();commit(-1);}};
 return {read,open(id){target=id;const cc=read(id);dialog.querySelector('h2').textContent=info[id].label+' · MIDI CC';input.value=cc>=0?cc:'';error.textContent='';dialog.showModal();input.focus();input.select();}};
}
