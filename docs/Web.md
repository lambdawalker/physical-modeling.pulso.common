# Browser instruments and WAM 2

The browser package includes two entry points. `index.html` runs the native
portable editor, C++ sound engine and procedural Art models through SDL 2 and
WebAssembly. `wam.html` provides the accessible parameter editor backed by
AudioWorklet; a WAM 2 host continues to load `index.js`.

## Build and play

Activate **Emscripten 4.0.22**. Clone `https://github.com/webaudiomodules/sdk`
and check out `d425ee7ec0479b2a2ee0940374242356997b8ba6` (SDK 0.0.12).
Initialize `Source/DPF`, `Source/vendor/pulso/common`, `Source/vendor/pulso/art`
and `Source/vendor/bgfx`. The latter supplies the pinned font rasterizer;
the browser does not build bgfx or require a GPU. On Linux install DejaVu fonts
(`fonts-dejavu-core`), then run from an instrument checkout:

```bash
scripts/web.sh --sdk /path/to/wam-sdk
uv run -m http.server --directory dist/web/Foundry 8000
```

Replace Foundry with the product name. Open `http://localhost:8000/index.html`
and press **Start instrument**. The page needs HTTP(S), not a `file:` URL.
Serve `.js` as JavaScript and `.wasm` as `application/wasm`. No cross-origin
isolation headers are required. All sound and drawing run on the device.

## Native editor in the browser

The build compiles each product's existing `Source/standalone/main.cpp`,
Panel, Draw and Art adapter. Its native controls, profiles, keyboard mappings,
3D models, picking, animation, microphone controls and secondary panels are
shared with the desktop portable editor. The browser uses the software
renderer, not a separately maintained approximation of the instruments.

- Click the piano or a playable surface; use the typing shortcuts printed on
  the keys. Drag controls or click their readouts to enter values. The native
  editor handles CC assignment, variation, slot selection and execution maps.
- Use the camera gestures displayed on the stage. The 3D switch retains the
  native flat-view fallback. Touch uses SDL's primary-pointer emulation.
- **Connect MIDI** requires browser support, HTTPS/localhost and permission.
  MIDI reaches the same native engine queue as on-screen performance.
- **Stop sound** silences and pauses the audio device; **Resume audio** resumes
  it. Hidden pages pause audio and throttle the editor loop. Window blur sends
  panic. Returning from a hidden tab respects a manually paused device.
- **Import WAV** sends a file up to 32 MiB to the native measured-impulse loader.
  Format validation and interpretation remain with that loader.
- Native MIDI export downloads a file instead of dragging an operating-system
  pathname into another application.
- Kits saved using the native Library live in browser storage. Compact editors'
  execution maps are checkpointed every five seconds. Browser storage is
  origin-local and may be unavailable or cleared; it is not a desktop folder.
- Small screens scroll the full editor horizontally. **Full screen** expands
  the viewport; it does not change the instrument's logical hit coordinates.

The adapter yields the native event loop using Asyncify. SDL's browser audio
backend currently uses ScriptProcessor on the main thread. Heavy rendering
can interrupt audio on slower devices. This is a standalone browser editor,
not the editor returned by WAM `createGui()`. It is stereo; native Multi output
routing, desktop file drag-and-drop and offline/PWA installation are not
provided. Desktop CPU meters are not browser performance measurements.

`tools/web/editor.py` stages a temporary platform adapter and fonts without
rewriting product sources. It verifies the MIDI callback and persistence hook
markers, failing the build if upstream code changes them. Those hooks must be
reviewed whenever a standalone adapter changes.

## WAM entry point

A WAM 2 host loads `index.js` and uses
`createInstance(groupId, audioContext, initialState)`. Each worklet owns its
own Wasm instance and fixed 64 MiB memory. The bridge uses DPF's pinned
`PluginExporter` API; DPF upgrades must run native/Wasm comparison tests.
Enable CORS for the module and dependencies when embedding from another site.

The WAM editor retains searchable controls, touch/computer keys, hardware MIDI,
sample-timed MIDI, automation, basic transport and version-specific JSON
presets. Native VST3/CLAP state and native browser kit files are not WAM presets.
Its `createGui()` does not yet embed the native 3D editor or import impulses.

## Verification

`node tools/web/test-editor.cjs /path/to/web/Product` exercises the real native
editor in Chromium: nonempty canvas, keyboard audio, finite samples, camera
interaction, and a 390-pixel viewport. It observes the real SDL audio callback;
it does not substitute a sound engine or renderer.

`node tools/web/test.cjs /path/to/web/Product` tests real AudioWorklet audio,
independent WAM instances and state recall. `test-engine.mjs` checks compiled
DSP, state and sample-timed MIDI under a minimal worklet harness, while
`compare.py` compares the render with the same native bridge.

The reusable packaging workflow runs both browser tests and distributes the
editor and WAM together in `Product-X.Y.Z-Web-WAM.zip`. Product Pages builds
publish the same editor at `play/`. Safari, Firefox, physical MIDI devices and
real mobile audio performance require separate acceptance testing. Keep the
included product, Art, Common, DPF, SDL, stb, DejaVu and SDK notices intact.
