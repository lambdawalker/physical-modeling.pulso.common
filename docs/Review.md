# Review of the four percussion projects

The initial review covers the sibling project trees under `~/music` on 2026-12-18. Foundry, Madera and Cuero were at `11de98f`, `6f05477` and `dac1f7d`. Dueto was an evolving working tree. Re-run [the audit](../tools/audit.py) to see current values. All pair numbers in this table are **one-based** as they appear in a DAW.

| Instrument | Model | Voice slots | Stereo / Multi IDs | Multi output channels | Room pair |
|---|---|---:|---|---:|---:|
| Foundry 3.4.0 | Cowbells | 13 | Fcb1 / Fcm3 | 28 | 5 |
| Madera 1.1.0 | Claves and blocks | 13 | Mdc1 / Mdm1 | 28 | 5 |
| Cuero 1.0.0 | Conga family | 7 | Cur1 / CurM | 16 | 8 |
| Dueto 1.0.0 | Bongos and campana | 3 | Duo1 / DuoM | 8 | 4 |

**Historical layout.** These counts describe the original grouped outputs. The [current bus map](Modeling.md#outputs) includes the B microphones. The original audit assumes one dry pair per slot plus Room. Check an apparent count mismatch against the current adapter and an actual host before changing ports.

## Findings

A content scan found **10 identical whole files** plus **five identical named declarations** across all four projects within the audited paths. Whole files include MIDI ordering, native file drag, shaders, storage includes, the graphics make fragment, the standalone dependency and setup scripts, Mac page verification, and both build driver scripts. The common declarations are `Canvas`, `Rect`, `Track`, `Painter` and the offscreen `Renderer`. These are exact matches. Identical behavior behind different names takes separate review.

All four Git indexes pin the same DPF (`4238e1c7`), bgfx (`991098b5`), bimg (`8ac8ecf8`) and bx (`48c6256c`) revisions. These are the Git links recorded in the parent repositories. Local vendor edits or nested dependencies may differ.

The source check reads literal DPF declarations, group names, slot counts, version strings, output clearing loops and recognizable bus indices. It also checks for duplicate product IDs and URIs. It is deliberately limited to the current source conventions. Computed indices, conditional compilation and saved-host compatibility still require review. Duplicate discovery skips generated includes, builds, vendor code, binary packages, recordings and demos.

## Why the boundaries matter

**Routing.** Foundry and Madera reserve pair five between two groups of dry outputs. Moving it to the end would silently change a DAW mix. The two hand-drum projects place it last. During review, an intermediate Dueto source snapshot declared eight outputs while clearing sixteen and writing to `out[14]` and `out[15]`. Concurrent development corrected this to eight outputs and `out[6]` and `out[7]`. The audit fixture retains the invalid case. The common block adapter rejects a mismatched span before touching it.

**Resonance.** Foundry and Madera use a driven oscillator with a loss factor inside its sine and cosine coefficients and another grip multiplier per step. Their contact noise owns an independent random stream. Cuero and Dueto keep loss separate from a rotating two-dimensional state. Cuero supplies its own sensitivity and excitation band limit. Dueto clears modes at or above 0.485 times the sample rate and caps the pitch correction. Both paths are provided so importing the library need not retune a drum.

**Room.** Cuero and Dueto share the four-line room. Foundry and Madera have a distinct early-reflection and tail path. Their room code stays local. The shared room writes zero for a sleeping return, equivalent to the hand-drum callers' zero-initialized return variables.

**MIDI.** Queues use the same ordinary-CC priority rule. Exporters share SMF encoding while step timing, velocities, hand choices, release duration, note mapping and chains differ. The shared encoder accepts timed events. Preserve fixed-open notes and channel information for the hand drums. Keep the older rack note maps and full-length takes intact. Existing learned-controller behavior and packed kit fields are outside the common layer.

**Editors.** The two software canvas implementations differ in when the instrument populates its pose. Common takes a prepared pose or mesh. Pulso's sibling `Art/` library now supplies the procedural geometry and hand or stick motion. Instruments map their own parameters into each pose and keep control pages, shortcuts and text. X11 and Windows headers live in the optional native source file so they do not introduce macros into the DSP or DPF adapters.

**Packaging.** Product names, manufacturer identifiers, previous install records, user file paths, VST3 IDs, versions and release targets are independent. Keep these in consumers. The first common tools cover include generation, inspection and verification. The duplicated build scripts and installer templates are candidates for a later change with clean-install, upgrade, custom-path and uninstall coverage.

## Suggested migration order

1. Pin the shared project in one consumer. Start with a small adapter for `pm::midi::EventOrder` and the offline checkers. Keep its product identifiers, host parameters, paths and note map unchanged.
2. Compare existing renders, including equal-frame controller changes, choke and transport boundaries. Test old kits, MIDI exports and the existing bus routing in a DAW. For the older racks, assert `pm::audio::Outputs<13,4>::channels == 28` at compile time. For the hand drums use `Outputs<7>` or `Outputs<3>`.
3. Adopt geometry, drawing and file drag separately. Check picking and resize behavior at several scales with multiple editors and with 3D disabled. Migrate DSP per family only after isolated numerical agreement and a full hosted render comparison.
4. Extract packaging after the first consumer works. Keep pinned dependencies and independent release schedules so a single library change cannot silently change all four instruments.

## Evidence from this pass

- The core suite exercised sample ordering, MIDI encoding, output bounds, silent tails, hit tests and scaling. The C++ tests also ran under AddressSanitizer and UndefinedBehaviorSanitizer.
- Isolated reference comparisons passed against all four source trees for event ordering and geometry. Contact noise, both membrane variants and the shared room matched their respective original calculations on the tested inputs at 22.05, 44.1, 48, 96 and 192 kHz.
- The common generator reproduced the four sets of `voice.inc`, `mesh.inc` and `font.inc` byte for byte in a separate output directory.
- All eight primary Linux bundles loaded and reported two factory classes apiece. The extra Foundry graphics-test bundle also loaded. Eight Windows bundles passed file-layout checks. The four existing universal macOS standalone executables and their SDL frameworks passed offline page checks.
- The isolated bgfx smoke test rendered a triangle, shared the context across two surface sizes, and resized one after the other closed. It ran on OpenGL 4.3 under Xvfb. Vulkan, native drag interactions and native Windows/macOS host execution remain untested here.

No consumer was patched, rebuilt, installed, published or switched to this library by this work.
