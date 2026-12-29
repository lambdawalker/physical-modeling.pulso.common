// SPDX-License-Identifier: MIT
// Use the live accessible names, including controls rebuilt by the execution
// editor. One delegated listener set covers the whole instrument instance.
export function iconHint(button){
 if(!button||button.matches('[role=slider],[data-cell]')||button.closest('.piano'))return '';
 const on=button.getAttribute('aria-pressed')==='true';
 if(button.dataset.command==='hands')return on?'Hide hands':'Show hands';
 if(button.dataset.command==='vibration')return (on?'Disable':'Enable')+' vibration animation';
 if(button.matches('.surface-physical'))return on?'Show square coordinate map':'Show physical surface';
 if(button.matches('.surface-settings'))return button.getAttribute('aria-expanded')==='true'?'Close variation settings':'Edit strike variation';
 if(button.matches('.surface-audition'))return button.closest('dialog')?'Audition draft (Space)':'Play selected point (Space)';
 if(button.matches('[data-variation]'))return button.dataset.variation==='0'?'Use elliptical strike variation':'Use rectangular strike variation';
 if(button.matches('[data-surface]'))return button.title||button.getAttribute('aria-label');
 if(button.matches('.slot-card')&&!button.textContent.includes('+'))return '';
 if(!button.querySelector('svg')&&/[a-z]/i.test(button.textContent))return '';
 return button.getAttribute('aria-label')||button.title||'';
}

export function bindIconTooltips(root,signal){
 const bubble=document.createElement('div');
 bubble.className='pulso-icon-tip';
 bubble.setAttribute('role','tooltip');
 bubble.setAttribute('popover','manual');
 let active=null,timer,previousTitle;
 const on=(node,type,listen,capture=false)=>node.addEventListener(type,listen,{signal,capture});
 function hide(){
  clearTimeout(timer);
  bubble.remove();
  if(active&&previousTitle&&!active.title)active.title=previousTitle;
  active=null;
 }
 function show(button,keyboard){
  if(button===active)return;
  hide();
  const text=iconHint(button);
  if(!text)return;
  active=button;
  previousTitle=button.title;
  // Suppress the second, browser-provided popup while the custom one is active.
  if(previousTitle)button.removeAttribute('title');
  const reveal=()=>{
   if(!button.isConnected||!button.getClientRects().length){hide();return;}
   bubble.textContent=text;
   (button.closest('dialog')||document.body).append(bubble);
   bubble.showPopover?.();
   const r=button.getBoundingClientRect(),w=bubble.offsetWidth,h=bubble.offsetHeight;
   bubble.style.left=Math.max(6,Math.min(innerWidth-w-6,r.left+(r.width-w)/2))+'px';
   bubble.style.top=Math.max(6,r.bottom+8+h<innerHeight-6?r.bottom+8:r.top-h-8)+'px';
  };
  if(keyboard)reveal();
  else timer=setTimeout(reveal,420);
 }
 const buttonFor=e=>e.target.closest?.('button,summary');
 on(root,'pointerover',e=>{
  if(e.pointerType==='touch'||e.buttons)return;
  const b=buttonFor(e);
  if(b&&!b.contains(e.relatedTarget))show(b,false);
 });
 on(root,'pointerout',e=>{if(active&&!active.contains(e.relatedTarget))hide();});
 on(root,'focusin',e=>{const b=buttonFor(e);if(b?.matches(':focus-visible'))show(b,true);});
 on(root,'focusout',hide);
 on(root,'pointerdown',hide,true);
 on(root,'pointercancel',hide);
 on(root,'close',hide,true);
 on(document,'keydown',hide,true);
 on(window,'scroll',hide,true);
 on(window,'resize',hide);
 on(window,'blur',hide);
 signal.addEventListener('abort',hide,{once:true});
}
