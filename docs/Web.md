# Browser instruments and WAM 2

All browser views use the same C++ DSP in an AudioWorklet. `index.html` offers
**Native UI** and an experimental **HTML + WebGL** view. Switching views keeps
the same audio node and parameter values. `wam.html` retains the original
plain HTML editor; WAM 2 hosts load `index.js`.

## Build and play

Activate **Emscripten 4.0.22** and provide a native C++20 compiler (`c++`,
or override `HOST_CXX`) to generate control-pair metadata. Clone `https://github.com/webaudiomodules/sdk`
and check out `d425ee7ec0479b2a2ee0940374242356997b8ba6` (SDK 0.0.12).
Initialize `Source/DPF`, `Source/vendor/pulso/common`, `Source/vendor/pulso/art`
and `Source/vendor/bgfx`. bgfx supplies the pinned font rasterizer; the browser
does not build bgfx. On Linux install `fonts-dejavu-core`, then run from an
instrument checkout:

```bash
scripts/web.sh --sdk /path/to/wam-sdk
uv run -m http.server --directory dist/web/Foundry 8000
```

Replace Foundry with the product name. Open `http://localhost:8000/index.html`
and press **Start instrument**. HTTP(S) is required. Serve `.js` as JavaScript
and `.wasm` as `application/wasm`; serve `.css` as `text/css`. No cross-origin isolation headers are needed.

Use `?view=native` or `?view=html` for a direct comparison link. The View menu
switches without restarting audio or applying defaults. Save/load JSON presets
in the header works in both views. These presets are product/version-specific.

## Native editor

`tools/web/editor.py` compiles `Source/Editor.cpp` with the small browser DPF UI
adapter in `web/ui/`. It reuses Panel, Draw, Art, profiles, keyboard mappings,
CC controls, surface picking, animation and secondary panels. The UI module
contains no DSP engine, SDL audio device or ScriptProcessor. Its callbacks
send parameters, MIDI and native gestures to the WAM node. A 10 Hz bulk snapshot
returns parameters and meters; visible drawing is capped at approximately 30 Hz.
The portable software renderer still costs CPU, so a slow phone can have a
sluggish native view even though audio no longer runs on the rendering thread.

- Click the piano or a visible surface. Use the typing shortcuts printed on
  the keys while hovering the canvas. Numeric readouts accept typed values.
  Shift-drag the inner knob to adjust its outer variation ring.
- Camera navigation uses the native editor's controls. Native 3D off retains
  its flat view. Pointer coordinates scale into the same logical canvas.
- The native Library stores kits under `/home/web` in origin-local IndexedDB.
  Storage is synchronized every five seconds and when changing views. Browser
  storage can be cleared; save external presets for a durable copy.
- MIDI export downloads files instead of dragging desktop paths.
- Small screens scroll the full native editor horizontally.

## HTML / WebGL preview

The alternate view uses concentric HTML knobs: amber center for the base value,
teal outer ring for variation, with independently editable readouts. Drag either
vertically, use arrow keys/Home/End, or type a value (Enter commits; Escape
cancels). Shift-dragging the inner knob adjusts variation; the target stays
latched until release, even if Shift is released first. This also works in the
native VST and standalone editors. The compact CC strip sits above the arcs;
base and variation readouts share a line below. Right-click resets the base to its default or variation to zero.
Parameter pairs come from the native Controls.hpp mappings at build time;
searching either member finds the pair once. Unpaired parameters retain single
knobs. Each assignable value and variation has its own clickable **CC --** or
**CC number** badge. The dialog accepts CC 0–119; **Restore factory** (or Delete
in the controller field) uses the original UI's reset behavior. Escape cancels.
Assignment and collision handling run through the native panel, preserving its
routing format and preset recall. Unsupported targets do not show a badge.
Chispa, Semilla and Surco retain their native distinction between transient MIDI
overrides and saved knob values; a CC can affect the sound without rewriting
the saved value.

The default layout on portrait phones uses two columns, four cards per page, a compact foldable 3D
stage and a bottom piano with octave buttons. Camera controls open from the
stage's Camera menu. Preset files, WAV import, full screen and rendering
metrics live under **More**. The piano hides while editing a numeric field so
it does not compete with the phone keyboard. Desktop retains 12 cards per page.
Rotating or resizing the screen updates the bank without recreating audio.

Foundry supplies its own responsive layout: a profile selector and bell strip,
resizable stage and controls in landscape, and stacked sections in portrait.
Collapsing 3D expands the controls; in portrait it also hides the adjacent
performance dock. The piano remains available. Hidden or offscreen WebGL scenes
pause drawing while MIDI, parameter updates and audio continue.

Products can provide `web/product-editor.js` (a default mount function) and
`web/product-*.css`/`.js` assets. The builder copies those assets and supplies a
null mount for products using the default editor. Product browser adapters can
override `browserLayout` and `browserAction` to expose native profile, selection
and audition behavior through the shared bridge. Keep instrument parameter
policy in the product and reuse the shared knob, CC, piano and native scene
modules. A product's optional `web/test-layout.cjs` runs in the browser CI job.

The HTML piano uses the native instrument's pitches, stroke symbols, computer
shortcuts, phrase keys and instrument colors. Dim keys are unassigned; **+**
adds a part only where the native editor supports it. Swipe to scroll without
sounding keys. Hover the piano or 3D scene to play with the computer keyboard;
text, value and CC editing take priority. Leaving the play area releases held
computer keys. Keyboard navigation can also focus either play area.

The view also provides searchable
parameter groups, a touch piano and camera buttons. It fits narrow screens.
At most 12 control cards are mounted at once, including for instruments
with thousands of mapping parameters. All exposed writable parameters can be
found using search or All. Enum parameters currently show numeric IDs; full
native profile pickers, pattern editing, execution-map editing and the kit
Library remain available in Native UI.

Art still generates and projects the instrument mesh in C++. The browser
uploads its packed vertices to WebGL 2, falling back to WebGL 1, and draws
opaque triangles plus translucent microphone overlays. It does not upload a
software-rendered canvas as a texture. The existing native scene picker and
gesture logic consume the same coordinates. Rasterization moves to the GPU;
mesh construction and interaction still run on the main thread.

GPU loss leaves HTML controls, the piano and audio operational. The view tries
to restore its buffers when the context returns. If WebGL is unavailable, use
the HTML piano or switch to Native UI. Drawing resolution is capped at 1.5×
CSS pixels. The displayed CPU milliseconds measure UI update/upload time, not
GPU time, end-to-end audio latency or a device benchmark.

## Shared audio and files

The visible **Connect MIDI** control requires browser support, HTTPS/localhost
and permission (no SysEx access is requested). Choose all inputs or one device;
connections update when devices are plugged in or removed. **Disconnect MIDI**
removes input listeners and releases notes. Permission denial and unsupported
browsers leave the on-screen controls usable.
**Stop sound** sends panic and pauses audio; **Resume audio** restarts it.
Hidden pages pause audio and rendering; returning respects a manual pause.
Window blur releases held notes. **Import WAV** sends a file up to 32 MiB to the
native measured-impulse loader. Format validation remains in that loader;
large imports can briefly interrupt audio while they are decoded.

A WAM host loads `index.js` using `createInstance(groupId, audioContext,
initialState)`. Each instance owns fixed 64 MiB Wasm DSP memory. The bridge
uses DPF's pinned `PluginExporter`; upgrades require native/Wasm comparison.
Enable CORS on all modules when embedding across sites. WAM `createGui()`
still returns the plain HTML editor. Native VST3/CLAP state and browser kit
files are distinct from WAM JSON presets. Browser output is stereo. Multi
routing, desktop drag-and-drop and offline/PWA installation are not provided.

## Verification

- `node tools/web/test-editor.cjs /path/to/web/Product`: real Chromium native
  keyboard/surface sound, rendered pixels, orbit, HTML controls, unchanged
  audio node/settings across view switches, mobile width and GPU-loss fallback.
  Set `WEBGL1=1` to force the fallback. No substituted audio engine is used.
- `test-audio-isolation.cjs`: rejects any main-thread ScriptProcessor and
  requires AudioWorklet. Accepts a built directory or deployed URL.
- `test-concentric.cjs`: real WAM values behind both rings, mouse/touch capture,
  typed values, keyboard endpoints, automation, preset recall and view switching.
- `test-cc-portrait.cjs`: independent CC assignments, 0/119 endpoints, invalid
  input, collisions, factory reset, preset/view recall, and 320/390/430 px
  portrait layouts. `test-cc-midi.mjs` renders the actual Wasm engine using
  browser-assigned routes and checks both controllers change its sound.
- `test-performance.cjs`: native and HTML Shift-drag, hover shortcuts and edit
  priority, key-repeat/release, native piano labels, touch scrolling and MIDI
  input selection/disconnection/permission errors. It runs the actual UI/DSP
  with simulated MIDI ports; it does not certify USB hardware or Android.
- `test.cjs`: real WAM audio, independent instances and state recall.
- `test-engine.mjs`: compiled DSP, state and sample-timed MIDI; `compare.py`
  compares the same bridge compiled natively.
- `compare-engines.mjs old-directory new-directory`: compares identical MIDI
  renders at 44.1, 48 and 96 kHz against a previous browser engine.

The reusable packaging workflow ships all views in `Product-X.Y.Z-Web-WAM.zip`.
Product Pages deploys them at `play/`. Actual Android Chrome performance,
Safari, Firefox and physical MIDI devices need separate acceptance testing.
Keep all bundled license notices intact.

Touch piano notes start on release, so a swipe remains silent even on a busy
phone. Mouse presses and computer or hardware MIDI keys support held notes.
