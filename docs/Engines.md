# Percussion engines

A cowbell needs one position at impact. A maraca needs the history of a moving hand and the grains still in flight. A güiro needs the distance a scraper travels across ridges. Each instrument can choose a time model and event type that fits its sound.

## Shared code

Use the smallest set of headers the instrument needs. Each VST owns its voice lifetime, MIDI assignments, tuning, saved parameters and mapping from the rendered geometry to physical coordinates.

| Layer | What belongs here |
| --- | --- |
| [audio](../include/pm/audio) and [midi](../include/pm/midi) | Event transport, MIDI ordering and dry/room output routing. No dependency on a particular synthesis model. |
| [dsp](../include/pm/dsp) | Building blocks such as resonators, variation, noise and room response. Engines can combine these or use their own filters. |
| [engines/strike](../include/pm/engines/strike) | A discrete point of contact, the distribution of a blow across modes and the force during the contact interval. |
| Instrument repository | Material and profile data, measured responses, controller maps, gestures and host integration. |

Keep future reusable motion or scraping algorithms in sibling directories under `pm/engines/`. A family can use the audio and DSP headers directly. There is no required voice base class or shared list of articulations.

## Connect an instrument to Model + I/O

1. Configure the [rack](../include/pm/dsp/studio.hpp) with `options.setup(family, modelStart, multi)`. Append the [model parameters](../include/pm/dsp/model_parameter.inc) after existing controls. Keep inapplicable offsets reserved. The hidden meter outputs report spectrum bands, peak frequency and impulse readiness.
2. Call `perform(part)` on a played stroke. The [player](../include/pm/dsp/modelling.hpp) supplies a gesture and the rack latches the contact and material response. Apply those values through the native voice. A rebound, a grain landing or a ridge crossing belongs to the original stroke.
3. Supply the performed source pose with `emit`. Prepare the rack for the current rate and pass the native sample and its `Emission` to `process`. [Field paths](../include/pm/dsp/field.hpp) propagate contact, body, shell and port to each capsule. Any residual between the sample and component sum goes to the body. A closed instrument may have a silent port.
4. Use `options.grouped()` to distinguish the first-pair mix from split output. When `options.split()` is true, write `capsuleA` and `capsuleB` separately. Call `returns` once per frame to include both built-in effects and imported convolution. Keep the [room index](Modeling.md#outputs) stable.
5. Feed `monitor` once per sample, including silence. It advances the player clock as well as the [spectrum](../include/pm/dsp/capture.hpp). Do this with the editor closed too.

Run `make test` at the Common root. [Model tests](../tests/models.cpp) exercise the shared components. The [workspace regression check](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/escenario.md#regression-checks) also runs every instrument adapter at the engine level.

## Discrete strikes

Foundry uses one resonating shell per bell. Its controller map and 3D picker resolve to the same point. A tap snapshots the point, action and velocity. New blows add forces to the shell while earlier vibrations decay.

```cpp
#include <pm/audio/event_queue.hpp>
#include <pm/engines/strike/surface.hpp>

enum class Area { defaultStroke, head, rim };
using Point = pm::engines::strike::Point<Area, 2>;
using Hit = pm::engines::strike::Strike<Point>;
pm::audio::EventQueue<Hit, 32> auditions;
```

Area zero reserves the default stroke. Number the other areas consecutively. Keep their IDs stable when adding a surface. The optional 32-bit editor message supports up to 15 areas, X and Y from 0 to 127, a 7-bit action and a 7-bit velocity. The queue carries typed events directly.

[Excitation](../include/pm/engines/strike/excitation.hpp) takes signed mode shapes from the instrument. Project the blow using the stick angle in radians. Pass contact length in samples, total impulse, shear and the per-mode lateral response to `addPulse`. It accumulates the integrated half-sine in a fixed ring, limiting the duration to one ring. Consume and clear each frame once. Use the same distance units for edge clearance and projected reach.

## Continuous motion

Semilla already models packets of grains and their collisions in its own [rattle engine](https://github.com/lambdawalker/physical-modeling.pulso.shakers/blob/main/Source/Rattle.hpp). A future güiro could integrate signed travel each sample and excite its body when the scraper crosses a ridge. Keep pressure, direction changes and fractional travel between blocks.

```cpp
#include <pm/audio/event_queue.hpp>

struct Scrape { float speed, pressure; };
pm::audio::EventQueue<Scrape, 64> controls;
```

For either example, use one producer and one consumer. Check the return value of `push` for a full queue. Drain once per block with a bounded, allocation-free callback. Keep host MIDI on its sample timeline. The UI queue snapshots pending events and defers later arrivals to the next block.

Run `make test` to exercise both event types, overflow, wraparound, deferred arrivals, point encoding and impulse conservation with overlapping contacts. See [tests/engines.cpp](../tests/engines.cpp).

### Hand gestures

Cuero and Dueto use [gesture::Bank](../include/pm/engines/strike/gestures.hpp)
for their hand drums. A gesture defines the contact footprint, impulse and
noise. The drum supplies the location, material, damping hand and release
envelope. Press applies that envelope to existing motion without an impact.

CC110 selects a gesture on the drum channel. Direct notes 16–22 play flat
fingers, palm, heel, fingertips, slap, press and rub. Dueto adds thumb on
23. Direct keys leave the selection unchanged, so recorded takes and
edited steps can reproduce a gesture even after the dial moves. CC26 and
the original notes keep their instrument-specific meanings. The campana
continues to use stick strokes. Motion and scraping engines need none of
these mappings.
