// SPDX-License-Identifier: MIT
// Presentation policy is separate from WAM state: hidden profile/mapping words
// must remain serializable, but must never become musical controls or results.
export function visibleParameter(id,presentation){
 const item=presentation?.[id];
 return !!item&&!item.hidden&&!item.readOnly;
}
export function visibleParameters(info,presentation){
 return Object.fromEntries(Object.entries(info).filter(([id])=>visibleParameter(id,presentation)));
}
