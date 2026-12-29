# Pulso Common

[Open the Common guide](https://lambdawalker.github.io/physical-modeling.pulso.common/) · [All Pulso instruments](https://lambdawalker.github.io/physical-modeling.pulso/)

Reusable C++20 building blocks and offline tools for percussion plug-ins and standalone apps. In the Pulso workspace, `Common/` sits beside `Art/`, Foundry, Madera, Cuero, Dueto, Chispa, Semilla and Surco. Each project builds independently.

[Model + I/O controls and routing](docs/Modeling.md) · [Engine architecture](docs/Engines.md) · [Workspace review and adoption plan](docs/Review.md) · [Small adapter example](examples/adapter.cpp) · [License](LICENSE)

## Try it locally

Use GNU Make, a C++20 compiler and [uv](https://docs.astral.sh/uv/getting-started/installation/). Each script declares its Python version and dependencies inline. From the root of this repository run

```sh
make test
make audit WORKSPACE=..
make compare WORKSPACE=..
```

- `test` builds a tiny adapter and runs the C++ and Python tests. It works with no adjacent instrument projects or audio SDKs.
- `audit` reads sibling DPF projects, checks common literal declarations, and reports byte-identical files and matching C++ declarations. For a machine-readable report run `uv run tools/audit.py .. --json --strict`. A single project directory is also accepted.
- `compare` runs an optional side-by-side check against **trusted** instrument sources with GCC or Clang. It compiles isolated declarations and the reference comparison code in a temporary directory. It does not invoke the instrument makefiles or compile plug-in targets.

Set `CXX` or `UV` to select another compiler or uv executable. Build outputs stay in `build/`. None of these commands installs a plug-in, publishes anything or changes an instrument's sources.

## Responsive native editor workspace

For panel feedback, call `native.focus.enable(tabs, piano, pad)` with the three logical footer frames. Use `native.focus.performance()` for a played shortcut and `native.focus.pulse(panel)` for a handled editor action. Search already signals the controls panel. Include `native.focus.moving()` in the redraw condition until the last fade frame. The [border renderer](include/pm/ui/panel_focus.hpp) follows the same destination rectangles as the compositor. Full-canvas editors keep their own focus behavior. HTML products opt in with `panelFocus: true` in their instrument configuration.

Enable icon hints with `native.tooltip.enabled = true`. Pass a logical-coordinate label lookup to `native.updateTooltip()` during idle processing and repaint when it returns true. Return an empty string over blank space or obscured controls. The workspace handles dice and search automatically. Use `Tooltip::action` for stage switches and the `tooltip()` methods on slots and surface pads. Full-canvas editors call `native.tooltip.paint(brush, canvas, false)` after painting their controls. The pointer must settle for 420 ms before lookup. HTML products can set `iconTooltips: true` and supply an accessible name for each icon button. Keyboard focus shows the hint immediately.

`pm/ui/instrument_layout.hpp` defines the shared portrait and landscape regions, split handles, search and scrolling control grid. `pm/ui/native_workspace.hpp` connects those regions to a product's existing logical editor and parameter catalog. Supply source rectangles for the viewer tools, scene, control panel and piano footer; configure a longer toolbar or a smaller piano footer for pair instruments. Use each product's existing parameter IDs, unit scales and variation/CC mappings in the catalog. Keep commands and specialized editing panels accessible in the legacy panel view.

The native adapter owns search, pointer capture, resizing, concentric knob hit testing and Ctrl-wheel adjustment. The product still owns parameter writes, host automation gestures, camera, MIDI, profiles and the audio engine. `pm/ui/native_cairo.hpp` and `pm/ui/native_software.inc` share the two native compositors. When an execution or studio editor is open, fall back to its existing full-canvas view. The browser and standalone adapters can retain their own presentation.

The native workspace geometry, search, pointer mapping, control editing and held-key routing are exercised by `make test`.

## Include what you need

Add `include/` to the compiler's search path. The MIDI, routing, DSP, geometry, painting and picking headers use the standard library. File dragging and bgfx are optional integrations.

| Include under `pm/` | Responsibility | Caller supplies |
|---|---|---|
| [midi/order.hpp](include/pm/midi/order.hpp) | Order MIDI events by frame, put ordinary CCs before notes at equal times | DPF-compatible event with `frame`, `size` and `data` |
| [midi/file.hpp](include/pm/midi/file.hpp) | Encode a standard single-track MIDI file at 480 PPQ | Timed notes and control changes, tempo, optional minimum track length |
| [audio/event_queue.hpp](include/pm/audio/event_queue.hpp) | Transfer one snapshot of UI events per audio block | Event type and power-of-two capacity |
| [engines/strike/surface.hpp](include/pm/engines/strike/surface.hpp) | Encode a strike and a position on one of several areas | Area enum, area count, XY and action |
| [engines/strike/excitation.hpp](include/pm/engines/strike/excitation.hpp) | Edge overlap, force projection and additive impact pulses | Contact geometry, mode shapes, shear and a caller-owned ring buffer |
| [audio/outputs.hpp](include/pm/audio/outputs.hpp) | Reserve a fixed room pair and map each dry voice to stereo | Voice count, room position, actual output span |
| [dsp/resonators.hpp](include/pm/dsp/resonators.hpp) | Driven resonator, contact noise, two quadrature mode variants | Excitation, frequency, loss, bend and hand sensitivity |
| [dsp/radial_modes.hpp](include/pm/dsp/radial_modes.hpp) | Normalized membrane shape table | Generated with [membrane.py](tools/membrane.py) |
| [dsp/variation.hpp](include/pm/dsp/variation.hpp) | Per-hit variation across the bounded parameter range | Base, limits, depth in percent and a signed random draw |
| [dsp/rack_gestures.inc](include/pm/dsp/rack_gestures.inc) | Variable damping and lip contact | Rack gesture control indices and mode order |
| [dsp/room.hpp](include/pm/dsp/room.hpp) | Four-delay hand-drum room | Rate, size 0–2, send and return mix |
| [ui/geometry.hpp](include/pm/ui/geometry.hpp) | Logical canvas, rectangle and slider transforms | Actual drawable size and layout |
| [ui/controls.hpp](include/pm/ui/controls.hpp) | Rotary controls, numeric entry, CC badges, concentric variation rings and scrollable preset slots | Parameter IDs, display units, MIDI mappings and write callbacks |
| [ui/piano.hpp](include/pm/ui/piano.hpp) | Cuero keyboard, note labels, articulation header, key picking and scrolling | Instrument actions, stroke names, shortcuts and feedback |
| [ui/painter.hpp](include/pm/ui/painter.hpp) | Text alignment, frames, buttons and tracks | Palette and native draw methods |
| [ui/triangles.hpp](include/pm/ui/triangles.hpp) | Closest visible triangle and hit coordinates | Centered projected mesh, positive y up, and its articulation lookup |
| [ui/software_surface.inc](include/pm/ui/software_surface.inc) | Cached fonts, rounded rectangles, antialiased strokes and a pixel buffer | Include after stb_truetype. Use a surface per editor. |
| [ui/bgfx_renderer.hpp](include/pm/ui/bgfx_renderer.hpp) | Offscreen color and depth targets, shaders and readback | bgfx, mesh type, pose and one surface per editor |
| [ui/file_drag.hpp](include/pm/ui/file_drag.hpp) | Native drag of a saved file to the host | [Implementation](src/file_drag.cpp), absolute UTF-8 filename and UI event loop |

### Editing and variation

Use the same `Dial` for painting and hit testing. A vertical drag starts at the current value. A click on the readout or controller badge starts `Entry`. Forward editing keys before handling performance shortcuts. Enter commits once, Escape cancels and Delete on a badge clears the override. Controller numbers 120–127 are reserved for MIDI channel mode. The product owns host gestures, parameter validation, mappings and persistence.

Pass the base and both limits to `varied` in the same units. At 25% on a 0–100 scale, 60 spans 35–85 and 95 spans 70–100. Trimming the interval before drawing avoids bunching hits at a limit. A depth of 0% returns the base and 100% exposes the full range.

Use the amber center for the base value and the teal ring for variation. Each region has its own readout. The value 0% disables variation. Use the same parameter IDs for shortcuts beside the piano and their counterparts in the main panel. Keep discrete gestures, instrument models and transport choices fixed.

[Performance](include/pm/dsp/performance.hpp) provides seeded per-part streams, append-only depth banks, MIDI overrides and bounded offsets. Draw once at contact or at the start of a motion. Carry that offset through the event so continuous modulation still works. The two object racks share [contact sampling](include/pm/dsp/rack_variation.inc). The hand drums, shakers and scrapers keep their own excitation and damping models.

[PointPad](include/pm/ui/point_pad.hpp) shows a compact target beside the keys and an expanded XY view. The amber target is the nominal point. Each teal slider controls one radius as a percentage of the full axis range. Ellipse constrains both offsets to a disk scaled by those radii. Rectangle draws independent bounded offsets. Both collapse to a line when one radius is zero and to the exact target when both are zero. The DSP samples the intersection with the chart at contact, before the instrument maps the point to its physical surface.

### Microphone, effects and camera

Use `pm/dsp/studio.hpp` after synthesis. Construct one `studio::Rack<N>` per instrument outside the callback. Its delay storage is allocated once. The three optional gain trims compensate for differences in spectral balance between instrument families. They stay fixed during playback.

- With per-slot microphones call `begin(sampleRate)` and `prepare(slot, model, cm, degrees)` for each input. Use the original placement gain only in Classic mode. With one global mic call `prepareAll(sampleRate)` to include placement gain.
- Feed each channel through `process(slot, sample, emission)` before panning. See the [model integration sequence](docs/Engines.md#connect-an-instrument-to-model--io) for native components and split returns. The microphone is a crossfade between neutral pickup, moving coil, condenser and ribbon responses. A low cut, tilt EQ and parallel compressor follow it.
- Call `rack.returns(monoSend, leftReturn, rightReturn)` once per frame, including silence. Mix these stereo returns into the room bus in Multi. Existing room controls remain independent. Call `clear()` on reset. All processing is causal.
- Append the first `studio::microphone` parameters from `specs` to the original host list, or all `studio::count` parameters for a global mic. Keep parameter and meter IDs fixed. Set `fxCount` to this prefix length and append `extension(slotCount)`, using one slot for a stereo pair. Use `pm/dsp/studio_parameter.inc` inside the DPF initializer. Pass the same prefix to the studio getter and setter.
- `pm/ui/studio.hpp` shares the panel and camera capture. Pass the platform's named middle button and modifiers before audition handlers. Translate pointer coordinates into logical units. Rebuild the scene and invalidate cached picks when the pose changes. Clear captures on focus loss.

The studio test covers pickup separation, neutral and bypass behavior, echo timing, return decay, reset, camera gestures and numeric editing at the panel. Run `make test` to include it.

#### Recording integration

- Call `emit(slot, scene)` on the actual contact after execution variation. The vectors in `pm/dsp/radiation.hpp` are in centimetres relative to the source with +X right, +Y up, +Z toward the player. Use a representative point for distributed collisions. The two emission sites share the most recent contact on that resonator.
- Set the rack BPM before preparing it. Use `limit(left, right, slot)` after applying master gain on dry stems. The default final argument reserves an independent stereo or room limiter. Disable the limiter with a 0 dB ceiling.
- Allocate one rack outside the audio callback. At run time it uses fixed storage for two fractional delays per pickup, an echo up to three seconds and four precomputed sparse stereo room kernels. Changing rate or resetting invalidates history. Room, alignment, polarity, tempo, silence and A/B have regression coverage in `tests/studio.cpp`.
- Editor snapshots store a mic pair plus shared controls. Per-section slots use `.pulso-recording-v1-SECTION-SLOT.txt` under the user's home directory and are read only on explicit editor actions.

### Virtual studio

**Mics** gives each selected source two microphone paths. On paired engines the controls apply to both channels. A starts on Classic and B starts off. With Radiation enabled, Classic A uses an omnidirectional reference. For placement, select Omni, Cardioid, Supercardioid or Figure 8. The model controls the capsule color independently. Start with Cardioid at 24 cm and a 0° angle. Drag the polar plot horizontally for azimuth and vertically for elevation. Shift-drag changes the distance. These edits move the capsule in the 3D view. Orbiting the camera never changes the mix.

- Azimuth 0° faces the player. Positive angles move right. Elevation +90° is above the source. Angle rotates the capsule off axis. Face away reverses the aim. On the 2D plot the bright dot shows placement and amber indicates negative polarity. In the 3D overlay amber identifies A, teal identifies B and lavender indicates reversed polarity.
- Select a pickup pattern on B to enable the second mic. Try a close dynamic and a more distant ribbon. Mute either channel to hear the other. Flip B changes polarity. With two physical patterns, Align delays each earlier path to the corresponding later arrival. The pair feeds the existing source pan and bus.
- **Shape** controls attack and sustain, drive, a peaking EQ with adjustable frequency and Q, compression and a stereo-linked sample peak limiter. The limiter is off at 0 dB. A negative ceiling enables it. The input compressor is the same control as on Strip.
- **Space** selects Booth, Wood, Stone or Hall. Raise Early for the first wall reflections and IR mix for the later synthetic stereo response. Reverb adds a separate diffuse tail. Set Echo above zero, then choose Free for milliseconds or a tempo division. T means triplet and D means dotted. The clock follows host tempo when available, then the internal tempo or 120 BPM. Bypass FX leaves the microphones and original instrument ambience active.
- **Compare** switches between two editor memories for the current source and shared effects. Switch to B, edit, then click A to return. Copy overwrites the other memory. Level match uses a smoothed RMS estimate for each source before the room returns. It cannot match a muted mic or compensate for a deep polar null. Allow several hits to settle.
- Save and load three user slots separately for All, Mics, Inserts or Space. Saved presets are shared across Pulso editors on the same account. Only the current settings live in host automation. A/B scratch memories last until the editor closes. No operation changes a tuning, note map or execution profile.

With **Radiation** enabled, each capsule receives separate contributions from the parts of the instrument that produce sound. Distance and angle affect their arrival and tone. The drawing compresses long distances. Built-in rooms are synthetic. **Custom IR** uses a WAV you supply.

### Audio callback boundaries

Keep `EventOrder`, DSP state and delay lines in the processor. Use the returned event pointer only for the current block. Sorted input aliases the source. The default 512-event scratch capacity matches the existing DPF adapters. An oversized block passes through intact in its original order. Size the template for any host that can exceed this limit.

```cpp
#include <pm/audio/outputs.hpp>
#include <pm/midi/order.hpp>

// Grouped rack layout. For all 27 pairs of a current Multi rack,
// use Outputs<26, 4> with 13 primary and 13 secondary inputs.
using Ports = pm::audio::Outputs<13, 4>;
static_assert(Ports::channels == 28);
static_assert(Ports::room == 4 && Ports::pair(4) == 5);
```

Indices are zero-based. The 28-channel example covers 13 parts and Room. A current 13-part Multi plug-in declares 54 channels, including the 13 B pairs. Select a template matching the complete layout. Pass the actual output count to `Ports::Block`, then call `valid()` or `clear(frames)` and handle failure before dereferencing stereo pointers. The caller still owns buffers and frame lengths. Keep the existing stereo sum, limiter, note map, CC mapping and product parameter IDs in the instrument. See [the compilable example](examples/adapter.cpp).

DSP sample rates are positive and expressed in Hz. Time constants are in seconds. Contact position and hardness use 0–1. The original tuning and loss conventions are distinct, as described in [the review](docs/Review.md). The room takes about 256 KiB per instance. Allocate it once, set it up at the current rate and size, and clear its state on processor reset.

MIDI export allocates memory and sorts a copy of the input on the editor or offline thread. Use zero-based channels, velocity zero for note release, and add the required end events. Equal ticks retain input order. An empty byte vector indicates invalid input. File destinations, kit formats and drag initiation remain product decisions.

### Optional editor dependencies

`make drag` compiles the platform adapter. On Linux it needs X11 development headers and `-lX11` at link time. Windows uses Ole32, Shell32 and UUID. The macOS implementation resolves Objective-C entry points at runtime. Create and destroy the object on the UI thread and call `poll()` during idle processing.

The bgfx renderer accepts any mesh with `build(pose)` and a flat `triangles` vector of projected `x, y, z, color` vertices. The logical viewport defaults to 604 × 376. Share one renderer per plug-in library, pair each `open()` with `close(&surface)` and supply a separate surface for each editor. The caller provides a 32-bit pixel buffer with space for the requested width × height. The embedded shaders retain their [bgfx notice](third_party/bgfx-LICENSE).

For a standalone renderer smoke test, point `CPPFLAGS` at bgfx headers and `BGFX_LIBS` at compatible, already-built objects. For example, under Linux with a sibling checkout and an existing graphics build

```sh
gfx=../Cuero/Source
make graphics CPPFLAGS="-isystem $gfx/vendor/bgfx/include" \
  BGFX_LIBS="$gfx/build/bgfx.o $gfx/build/bimg.o $gfx/build/bx.o -Wl,--gc-sections -lX11 -ldl -pthread" \
  RUNNER="xvfb-run -a"
```

### Offline tools

```sh
uv run tools/generate_includes.py ../Cuero --out build/cuero --no-fonts
uv run tools/check_vst3.py ../Cuero/bin/*.vst3
uv run tools/check_vst3.py --platform win32 ../Foundry/bin/windows/*.vst3
uv run tools/check_macos.py ../Madera/Source/standalone/out/Madera.app/Contents/MacOS/Madera
```

- [Generate includes](tools/generate_includes.py) generates the engine alias and optional fonts. Pulso editors include `Source/Art.hpp` directly. Earlier releases without that header still get a `mesh.inc` extracted from the old scene. Omit `--no-fonts` to embed the same Latin glyphs using Pillow, fontTools and DejaVu Sans. The destination is explicit. Existing generated files there can be replaced.
- [Check VST3](tools/check_vst3.py) checks names, directories and nonempty modules by default. Use `--load` only on trusted native bundles to initialize each factory in its own subprocess and count classes. Supported layouts are Linux x86-64, Windows x64 and macOS.
- [Check macOS](tools/check_macos.py) verifies executable page hashes for the two-slice, ad hoc signed Mach-O format used by the portable builds. It does not establish publisher identity, notarization or complete app-bundle validity.

## Integration

This repository does not fetch, update or vendor DPF or the bgfx source trees. The only redistributed graphics asset is the small set of compiled example shaders.

## Build a Pulso instrument

Instruments pin [Common](https://github.com/lambdawalker/physical-modeling.pulso.common) and [Art](https://github.com/lambdawalker/physical-modeling.pulso.art) as Git submodules at `Source/vendor/pulso/common` and `Source/vendor/pulso/art`. Use `git submodule update --init --recursive` in a product checkout. The compiler uses these pinned directories even if you have other copies elsewhere.

Each instrument supplies its own entry points, palette, model, parameter map, packaging metadata and acceptance tests. [plugin.mk](mk/plugin.mk) consumes `PRODUCT` and `PRODUCT_MACRO` from the product Makefile. The [build helpers](tools/build/) serve all six products. Invoke them through the product's existing `Source/standalone/setup.sh` and `scripts/build.sh` entry points. The Linux build uses a fresh external `DEPS` folder.

[The reusable build workflow](.github/workflows/build-vst.yml) accepts the product name, lower-case slug, Debian package name and an optional listening guide switch. It builds the stereo and Multi bundles, checks both libraries and exercises the installers on Linux, Windows and macOS with read-only repository permissions. Linux stages the exact sources, required submodules, fonts and VST3 checker as the native-inputs artifact. Windows uses the checker and macOS builds from those source files without a second clone. The instrument owns the gated publication job. For each upgrade, first publish the tested library commit, then update the Common Git link and the workflow's full commit reference together in each adopting instrument. The Art revision is independent.

For the optional `make compare` check, use full instrument checkouts. The tool reads the last local implementation before migration from Git history and compares it with Common, without loading a plug-in.


### Software-rendered instruments

Chispa and [Semilla](https://github.com/lambdawalker/physical-modeling.pulso.shakers) share the 2D software surface with product-specific stages for timbales and shakers. Both set `PULSO_BGFX := 0` before including `mk/plugin.mk` to skip the GPU object build. Each portable app includes its namespaced engine directly and passes `--fonts-only` to the standalone build helper. The default still generates both the voice alias and the fonts.

Products can adopt Common and Art independently. The workspace audit checks each consumer's reusable workflow against its own Common Git link. External SDK version checks still apply.

### Keyboard and execution profiles

[Execution profiles](include/pm/play/execution.hpp) give each instance five editable 128-note layouts. Studio starts with the instrument's live key behavior. Rock, Cha-cha, Salsa and Timba start with twelve suggested assignments at C2 (C4 for the two object racks). The layouts are suggestions for fingering and accents. They do not run a sequencer. A key can follow its layout, be silent or reference a part and a reusable execution. A removed part is silent until it returns.

[KeyEditor](include/pm/ui/key_editor.hpp) uses the same coordinates in the native and portable views. The small buttons occupy a dedicated strip above the playing surface. Each part uses the same color on the selector and the key tips. Keep the note that was pressed separate from the destination part, including for roll releases. Save the integer map and profile fields with the host session. Name storage uses three printable ASCII characters per exact 24-bit integer.

[ExecutionSurface](include/pm/ui/execution_surface.hpp) projects the selected profile onto its instrument. The amber point is the saved offset before CC displacement. The teal footprint uses both radii, the rotation and the shape. Supply a posed capture mesh in logical coordinates and a triangle-to-profile map. All triangles write depth, including unassigned surfaces. Only the routed part supplies editable coordinates. A press can select a new face, then the drag stays on that face until release. Camera navigation stays available during editing. Motion controls without a physical hit location keep their own charts.

At note-on, sample the profile with channel-local displacement. Switches use CC102/103 for the two magnitudes and CC112/113 for their signs (64 and above negate). Bipolar subtracts 64 from CC102/103. Separate subtracts CC112/113 from CC102/103. CC121 restores a neutral pair. A bounded sampler rotates the ellipse or rectangle by the profile angle and rejects hits outside the surface. The profile radii are in chart units (0–127). Zero fixes that local axis. Motion engines interpret the same two axes as travel and hardness or longitudinal and lateral placement.

See [Modeling and capture](docs/Modeling.md) for the model switches, player, mic presets, IR limits and Multi routing.

## Version tags

Run [Tag Pulso Common](.github/workflows/tag-library.yml) from main. Supply a stable tag such as `v1.2.0` and the full commit ID. The workflow tests that exact revision, checks that it belongs to main, then creates an annotated Git tag. Repeating the request for the same commit is safe. A conflicting tag fails.

For commits with a `VERSION` file, use `v` followed by the version in that file. The first two tags are reserved for the commits already used in released instruments.

| Tag | Commit |
| --- | --- |
| v1.0.0 | a01391b1c4d97d00c44a41f5ddcd12028b552666 |
| v1.1.0 | e5dc8e7bfef94a0f2e9fe311969d0f9283dc164f |

Tag each revision once. Use a patch for fixes, a minor version for compatible additions and a major version for breaking changes. Each instrument chooses its own adoption date. The Pulso dependency workflow proposes updates through pull requests.

## Versioned VST3 builds

Set `PULSO_VERSIONED_VST3 := 1` before including `mk/plugin.mk` to build versioned bundle and module names. The processor uses [identity.hpp](include/pm/vst3/identity.hpp) with its DPF version and output layout. Each VST3 class combines the existing instrument brand, one byte for stereo or Multi and three bytes for the version. Keep each version component within 0–255 and release changed binaries under a new version. Existing projects still need the matching older bundle.

The [factory checker](tools/check_vst3.py) loads trusted builds in separate processes and checks the actual VST3 class ID and browser name against the versioned filename. The [Debian hooks](tools/build/debian/) preserve registered older bundles during upgrades unless cleanup is requested. `make test` exercises retention and cleanup with test folders.

## Additional delivery formats

The shared build also produces [CLAP plug-ins](docs/CLAP.md) and
[browser instruments / WAM 2 modules](docs/Web.md). Both use each product's
existing DPF parameter definitions and C++ synthesis engine. Web builds use a
separate lightweight editor; desktop builds retain their existing editor.

### Instrument-owned execution

Foundry 4 opts into `Options::instrumentOwned`. Its mallet, bell and grip model
owns physical contact/material quantities; Common keeps the shared player,
identified auxiliary pad, capture and FX. Other instruments retain the previous
path by default. `strike/contact.hpp` supplies a bounded ballistic contact
sequence. `acoustic::CrossPickup` shares interleaved source histories across
microphones, using one effective distant ray per source/mic pair.

Call `Rack::source` exactly once before distributing a performed source to
local and neighboring microphones, then `process(..., prepared=true)`. This
keeps player timing identical across both paths. Ordinary callers can continue
using `process` without the new arguments. For instrument-owned rooms,
`customIR` selects imported versus synthetic room; `impulse` is their shared
level, while reverb and echo remain explicit effects.
