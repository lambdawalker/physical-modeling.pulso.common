// SPDX-License-Identifier: MIT
// Shared audible-note fixture: Cuero intentionally restricts incoming MIDI to C4–F4
// in its first playable octave; do not use the old note 36 in audio assertions.
function auditionNote(product) {
 return product==='Cuero'?48:['Foundry','Madera'].includes(product)?60:36;
}
module.exports={auditionNote};
