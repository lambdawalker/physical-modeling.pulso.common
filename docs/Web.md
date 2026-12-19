# Browser instruments and WAM 2

Pulso compiles the existing stereo DPF adapter and C++ engine to WebAssembly.
The shared bridge uses the pinned DPF `PluginExporter` internal API, so DPF
upgrades must run the native/Wasm comparison and WAM tests. Each worklet owns
its own Wasm instance and fixed 64 MiB memory. Graphics and native audio device
code are not linked. Audio is generated locally, with no rendering service.

## Build and play

Activate **Emscripten 4.0.22**. Clone `https://github.com/webaudiomodules/sdk`
and check out `d425ee7ec0479b2a2ee0940374242356997b8ba6` (SDK 0.0.12).
From an instrument checkout, initialize `Source/DPF`,
`Source/vendor/pulso/common` and `Source/vendor/pulso/art`, then run:

```bash
scripts/web.sh --sdk /path/to/wam-sdk
uv run -m http.server --directory dist/web/Foundry 8000
```

Replace Foundry with the product name. Open `http://localhost:8000/index.html`
and press **Start instrument**. Foundry and Madera start at MIDI note 60;
the other instruments start at 36. Use **Stop all sound** for panic.

The directory is self-contained, including the SDK. Deploy it over HTTPS
with `.js` served as JavaScript and `.wasm` as `application/wasm`. Shared
memory is disabled, so cross-origin isolation headers are not required.
When loading from another site's WAM host, enable CORS for the module and all
its dependencies. A WAM 2 host loads `index.js` and calls the usual
`createInstance(groupId, audioContext, initialState)` interface.

## First web edition

- Stereo audio, sample-timed WAM MIDI, parameter automation, basic transport.
- Existing engine parameters and ranges, searchable controls, playable keys,
  touch input and optional hardware MIDI (browser permission/support required).
- JSON presets and WAM state tagged with the exact instrument version. State
  is rejected when its product/version differs. Native VST3/CLAP project state
  is not a web preset file.
- Separate instances own separate engine state. Explicit lifecycle cleanup and
  panic on page blur, hidden tab, and MIDI device changes.

This edition does not expose native 3D editing, imported room impulse files,
Multi output routing, MIDI-file import/export, or offline/PWA caching. The
parameter UI is intentionally a first playable editor, not desktop UI parity.
Hardware latency, polyphony and battery cost need device/browser measurement;
64 MiB per loaded instrument is significant on mobile. Native CPU meters are
not browser performance measurements.

## Verification

`node tools/web/test-engine.mjs /path/to/web/Product` runs real compiled DSP
and the WAM processor under a minimal worklet harness. It verifies independent
instances, state recall, finite nonzero audio and a MIDI event at sample 32.
It is not a browser test. `tools/web/compare.py` compares that render with a
native shared library built from the same bridge and product adapter.

`node tools/web/test.cjs /path/to/web/Product` uses Playwright Chromium to load
the actual page, AudioWorklet, two WAM instances, parameter state and audio.
CI runs this test and uploads a versioned `Product-X.Y.Z-Web-WAM.zip` alongside
native packages. Browser failures fail the package job. Safari, Firefox,
hardware MIDI, third-party hosts and mobile devices need separate acceptance.

Emscripten and the WAM SDK are pinned in the reusable workflow. Preserve
upstream notices when packaging. `sdk/package.json` records the SDK's MIT
license declaration; its RingBuffer license is included verbatim.
