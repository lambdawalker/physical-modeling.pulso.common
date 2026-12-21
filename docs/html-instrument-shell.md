# Native-backed HTML instrument layout

`web/instrument-editor.js` owns the reusable product layout: stage, slot strip,
parameter search, concentric knobs and CC assignments, Studio, recording, piano,
responsive layout, and camera persistence. Products supply native metadata and
actions, not a second copy of their audio or serialization model.

```js
import {mountInstrument} from './instrument-editor.js';
import {mountExecutionEditor} from './execution-editor.js';
import {mountWorkbench} from './instrument-workbench.js';

export const mount = (plugin, root, options) => mountInstrument(plugin, root, options, {
  product: 'Example', noun: 'drum', plural: 'drums',
  tabs: ['All', 'Play', 'Body', 'Studio', 'Player', 'Microphones', 'FX',
         'Room', 'Outputs', 'Inspect', 'Library', 'MIDI'],
  workPages: ['Library', 'MIDI'],
  surfaces: [{id: 1, label: 'Head', round: true}],
  mountExecution: mountExecutionEditor,
  mountWorkbench: (host, opts) => mountWorkbench(host, opts, {
    product: 'example', pages: ['Library', 'MIDI'],
    factoryKits: [{id: 0, label: 'Original', action: 2}]
  })
});
```

## Native layout contract

`_pulso_ui_layout` emits slot/count/max, preset `profile`, catalog, camera,
Studio and recording payloads. The catalog contains native parameter IDs in
`groups`, search `categories`, per-slot `owners`, discrete `choices`, and preset
`profiles` (`{id,name}`). Only IDs allowed by native presentation metadata appear
in controls or search. Keep removed host IDs hidden and inert, without shifting
the IDs of retained parameters.

Camera state is `{yaw,pitch,zoom,x,y,focus}`. Portrait temporarily focuses the
selected instrument; returning to landscape restores its previous camera. Camera
and collapsed-stage state are saved under a per-product storage key.

Optional `aim:{x,y,face,round}` is a local audition position, distinct from each
key's saved execution. Omit `surfaces` for instruments whose execution is a
trajectory rather than a point. `surfaces` can be a function of the current
layout for mixed instrument families. `profileNote` selects the relevant key
when entering the editor from a panel. `key` is forwarded intact to the shared
[execution editor](execution-editor.md).

The shell's action defaults follow the Cuero adapter: select 0, count 1, preset
2, stepPreset 3, position 4, velocity 5, surface 6, audition 7, focus 8, reset 9,
vibration 10, hands 11, orbit 12, zoom 13, pan 14, profile 20, learnTarget 71,
visiblePanel 90. Override these by name through `config.actions`; `null` disables
an unsupported command. `studioPages` and `recordingPages` map tab names to shared
panel names. `config.studio` customizes construction/contact links and descriptions.

## Library, step and MIDI tools

`instrument-workbench.js` renders only pages listed in `config.pages`. Match
those names in the shell's `workPages`. Native `work` metadata supplies slot,
bar, step, cells, recipes, controller status and messages. Product-owned actions
perform all changes and export MIDI; JavaScript never maintains another score.

Set `stepsPerSlot` and `stepsPerBar` for products with native sequencing. Cells
are `{art,velocity,ms}` in slot-major order. `arrange` lists native parameter IDs;
`strokes` labels the recipe choices. `stepMeter` is an optional one-based native
playback meter ID. Action defaults are cell 50, recipe 51, velocity 52, timing 53,
copyPattern 54, bar 56, kitSlot 60, kit 61, exportMidi 62, and learn 70.

Preset-only products supply `factoryKits` and omit `storageDir`. Products with
native kit files supply `storageDir`, optional `kitSlots`, and save/load action
values (default 1/2). Imports are bounded and restore the previous file on
failure; native parsers must validate the entire document before applying any
parameter writes. Kit formats must include execution state if the native kit
workflow promises full instrument recall. `extraImports` supports existing
product file workflows without inventing a parallel format.

`midiActions` exposes existing native recording/transport operations as
`{label,action,id,active,activeLabel}`. `active` names a boolean in native `work`.
Set `midiExport:true` to download the bytes supplied by native
`Module.pulsoDownload`, and `midiNote` for instrument-specific instructions.
Both MIDI and Library actions may attach
`download:{property,filename,type}` to download native bytes when an action
finishes. Native recording actions must clear that property when starting a new
take and fill it only when the take is complete, avoiding stale downloads.
Setting an unsupported action such as `learn` or `timing` to `null` omits it.

Every shared panel uses the same `get/set` and action bridge as the native
interface. Graphs are drawn from native meter/geometry or execution previews;
they are not decorative copies of native graphs.
