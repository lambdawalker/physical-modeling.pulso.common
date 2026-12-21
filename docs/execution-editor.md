# Physical execution editor

The shared native and HTML editors operate on a product-owned C++ draft. A field edit, position gesture, or audition never writes host parameters. Save invokes the product's validated `Draft::save`; cancel discards the draft. Each product owns its physical recipe, factory definitions, legacy import, append-only host IDs, profile bank boundaries, and audio-thread audition snapshot.

## Descriptors

Include `pm/play/execution_model.hpp` and describe local recipe field indices with `pm::execution::Spec`:

```cpp
Spec velocity{"Velocity", "", 1, 127, 110, 1, "velocity", 1,
              VelocityVariation, nullptr, 0, false, VelocitySource};
Spec source{"Velocity source", "", 0, 1, 0, 1, "velocity-source", 1,
            -1, velocityNames, 2}; // {"From MIDI", "Fixed"}
Schema schema{specs, Fields, groupNames, GroupCount,
              {X, Y, XVariation, YVariation, Rotation, Shape, Face}, Action};
```

`Spec` order is `name, unit, lo, hi, initial, group, symbol, step, variation, choices, choiceCount, toggle, selector, hint`. Trailing members have defaults. `variation` shares a concentric control with its parent. `selector` is the source selector associated with a numeric control. `Recipe::enabled(field)` decides each control's active state, independently for the base value, variation, and selector. Groups, choice labels, units, and numeric steps come from the product. No field order or hand anatomy is implied by the editor.

Omit `Schema::position` for continuous-motion instruments without a strike coordinate chart. A position uses the declared X/Y ranges, percentage variation, degrees of rotation, ellipse/rectangle shape, and optional face. Existing `Book::type(part)` supplies circular versus rectangular playing surfaces. Native scene picks use `ExecutionSurface`'s visible-surface map and cannot edit through an occluding instrument.

`Preview` contains a title, axis-unit labels, `xMax`, `yMax`, physical `Point{x,y}` samples, and optional `yMin`. The renderer respects sample times and signed values; it never synthesizes an envelope from labels. `Book::preview(recipe)` is required. Optional `Book::previews(recipe)` supplies multiple real curves; HTML displays all, and clicking the native graph cycles them.

## Product adapter

Instantiate `pm::ui::ExecutionEditor<Book,Draft>` from `pm/ui/execution_editor.hpp`. Its `choose`, `ensure`, `selection`, `point`, `project`, `paint`, `down`, `move`, and `type` methods follow the native key-editor workflow. `scroll(x,y,delta,control,shift,book)` needs the Book for the current descriptor. Close a captured pointer by setting `drag=-1`. The owning editor consumes `audition`, snapshots `draft.recipe`, and resets the flag after dispatch.

Book supplies:

- `schema(part)`, `profileCount()` (or `profileCount(part)`), `layoutCount()`, `layoutUsed(layout)`.
- `name(Route, char*)`, `layoutName(layout, char*)`, `type(part)`, `slots`, and `kind`. Names must fit 128 bytes. Optional `partName(part)` supplies a product label.
- `preview(recipe)` and optionally `previews(recipe)`.

Draft supplies the Cuero-compatible members `note`, `part`, `profile`, `layout`, `mode`, `recipe`, `copy`, `copyLayout`, `dirty`, `silent`, `name`, `layoutName`, `error`; and `load(book,note,selected)`, `select(book,profile)`, `assign(book,part,profile)`, `edit(field,value)`, `affected(book,callback)`, `save(book,write)`.

Recipe supplies `operator[](field)`, `enabled(field)`, and `project()`.

`assign` must preserve an unsaved recipe when moving to another part sharing its bank, and reload a compatible recipe when crossing heterogeneous bank kinds. `affected` must compare bank identity as well as profile index. Save must validate names, duplicate names, available profile/layout slots, and routing before emitting any write. `pm::execution::WritePlan` can stage writes for an atomic validation decision. A successful write changes host state through the existing product writer; it is not an audio-thread operation.

Profile counts are dynamic. A scraper may expose 48 profiles while another instrument exposes 16. The shared editor does not encode routes or assume a factory/user boundary.

## Browser bridge

Include `web/ui/execution-editor.hpp` in the Wasm editor. In `browserLayout`, call:

```cpp
pm::ui::browser::execution(keyEditor, book);
// Add key: Module.pulsoExecution to the existing Module.onLayout payload.
```

In `browserAction`, route commands through:

```cpp
if (pm::ui::browser::executionAction(keyEditor, book, action, value, other,
                                    writeParameter, selectedPart)) {
    flushDraftAudition();
    repaint();
    return;
}
```

Import `mountExecutionEditor` from `execution-editor.js`, load `execution-editor.css`, and supply it as the shared instrument shell's `config.mountExecution`. The returned object accepts `receive(rawLayout)` and `dispose()`. Ctrl-click, Ctrl+Enter, and touch hold open the same native draft. Metadata is rebuilt when a heterogeneous schema changes, while value-only updates preserve pointer capture.

| Action | Arguments | Effect |
| --- | --- | --- |
| 20 | MIDI note, or -1 | Begin/cancel |
| 21 | part, profile | Assign compatible bank/profile |
| 22 | layout | Select layout |
| 23 | mode | Select controller mode |
| 24 | field, value | Edit enabled draft field |
| 26 | copy profile, copy layout | Choose shared edit or copy |
| 27 / 28 | word index, packed ASCII | Profile/layout copy name |
| 29 | — | Validate and save |
| 30 | — | Request draft audition |
| 31 | enabled | Enter/leave scene position editor |
| 32 | silent | Enable/disable key |
| 37 | X, Y | Place draft position |

Names use eight 24-bit words (up to 24 printable ASCII characters). Actions 33–36 remain available to the surrounding instrument shell. The bridge publishes fewer than 16 arguments in each `EM_ASM` call.

## Standalone persistence

`pm::play::LocalExecution<LegacyLibrary,CanonicalFirst,CanonicalEnd>` in `pm/play/standalone.hpp` replaces the legacy-only `LocalMap` where physical profiles need persistence:

```cpp
state.load(settingsDirectory, writeByHostId, cleanCanonical);
state.save(readByHostId, cleanCanonical);
```

Version 2 stores both the legacy bank and canonical bank, preserving data needed for migration. When no v2 exists, load falls back to `execution-v1.txt`. Parsing validates the whole file and rejects extra data before writing any values. Save validates a complete snapshot, uses round-trip float precision, then replaces the target with a temporary file. A malformed existing file disables saving for that instance so it is not silently overwritten. Passing a null directory disables I/O for tests.

## Compliant contact

`pm::engines::strike::Contact` extends the existing strike contact header while preserving `resolveContacts`. It integrates a unilateral spring/damper in SI units: penetration and velocity are positive into the receiver, and negative acceleration withdraws the implement. It returns nonnegative mean force and records impulse. Product code owns surface bounds, physical material parameters, modal transfer, tangential motion, and contact lifetime. The integrator has bounded substeps and explicit force limits; it does not choose recipes or schedule impacts.

## Checks

`make test` includes descriptor/native interaction tests, signed/time-aware graph tests, standalone migration and malformed-file tests, and contact force/passivity tests across 8–192 kHz. Product CI should additionally run its actual Wasm schema and audition tests against this shared bridge.


## Physical surface maps

`pm::execution::Surface` describes physical presentation separately from the
recipe's ellipse/rectangle scatter field. Optional `Book.surface(part, face)`
returns the current instrument geometry. Existing Books retain their disk or
rectangle fallback. Fields in aggregate order:

- `shape`: `SurfaceShape::rectangle`, `disk`, `annulus`, `trapezoid`, or `superellipse`.
- `topWidth`, `bottomWidth`: relative widths in the enclosing square.
- `innerRadius`, `angleOffset` (radians), `angleDirection`, `radialDirection`:
  annular chart geometry. X travels around the ring; Y travels from inner to
  outer radius, reversed when `radialDirection` is negative.
- `rows`: `{y,width}` samples in consecutive ascending or descending Y order.
  Trapezoid width interpolates each actual mesh segment. Use these for bell
  folds and rolled lips instead of approximating all faces with one trapezoid.
- `exponent`: superellipse exponent. Exponent 2 is a symmetric disk; wood
  surfaces can supply the exponent of their actual mesh.

`pm::ui::SurfaceMap` and `web/surface-map.js` implement matching forward,
inverse, containment, and outline operations on normalized coordinates with Y
up. The membrane disk preserves bipolar MIDI center 64. A symmetric 63.5
center uses superellipse exponent 2. Physical-view toggling changes no recipe
values or host parameters. All pointer writes pass through the inverse map.

The HTML execution editor uses the same `mountSurfacePad` as main audition
maps: left scatter/variation/physical controls, right S1/S2 surface buttons,
physical outline, X/Y readouts, and a variation popup. Surface labels remain
available in button titles and accessible names. `web/ui/surface-map.hpp`
provides `pm::ui::browser::surface(descriptor)`, replacing `Module.pulsoSurface`
with a fresh serializable object. Main adapters can attach copies to
`layout.aim.surfaces` with their existing action IDs and labels. Execution
surface IDs stay recipe field values.

Native `pm::ui::SurfacePad` owns view/drag state only. Set `box`, then supply
`State{geometry,face,count,x,y,vx,vy,rotation,rectangle}` to `paint`, `down`,
`move`, and `scroll`. `up` releases drag. Face is a zero-based surface index;
X/Y use 0–127, variation uses percent. Callbacks receive
`(Event,value,other)`, where Event is Position, Face, Variation, Rotation,
Shape, or Audition. Products translate these local events into their draft or
local audition state; the widget has no host parameter IDs.

A valid execution-scene click places and auditions the isolated draft. Drag
updates position without firing additional strikes. Depth-occluded hardware
and other instruments are not playable hits. Append `Schema.sceneAudition=true`
for products with a scene but no spatial profile fields: they receive audition
without position edits or surface-map controls. Camera gestures remain product
owned. Shared portable canvases invoke optional
`Workshop.projectExecution(canvas,pose,threeD,paint)` during HTML scene-only capture
with `paint=false`, rebuilding the picking guide without painting into a
framebuffer. The native drawing path may use `paint=true`.

Polar raster overlays use premultiplied packed RGB: `blendPattern` combines a
48/255 coverage triangle without making overlapping translucent triangles
opaque. Cairo consumes the raster directly; RGB/antialiasing backends call
`compositeRGB(source,destination)` before discarding alpha or averaging samples.
