# Pulso modeling and capture

[Common](../README.md) · [Signal path](Engines.md#connect-an-instrument-to-model--io) · [Pulso feature guide](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/roadmap.md)

Open **Model + I/O** beside **Mic + FX**. Audition one part and move a mic around it. Use the Multi VST3 build to expose extra stereo pairs in the DAW. The standard build and standalone always play one stereo mix.

## Start with one variable

Play the same note at a fixed velocity. Set the native variation rings to zero, turn off **Humanize**, **Two hands** and **Alternate**, and keep **Profiles** fixed. Native gesture or kit variation can still affect a take. Repeat the phrase before and after changing a control.

| Page | Try this | When to listen |
| --- | --- | --- |
| Bodies | Move the damper with Pressure above zero | During an existing tail |
| Contact | Increase Touch time with Contact enabled | On the next attack |
| Player | Enable Profiles and compare Precise with Relaxed | Across a repeated phrase |
| Outputs | Apply Live stage, then mute and restore B under Mics | While auditioning the two pickups |
| Inspect | Switch modes without changing the note | Watch the diagram while listening to the same sound |

## Bodies and contact

Each available model has its own automatable switch. Radiation, sympathetic response, contact, material, persistence and the positional damper start enabled where supported. A new damper has zero pressure. Select the part, drag the point in the normalized X/Y pad and drag Pressure upward during a ringing note. It changes the losses of modes according to the contact position. The original choke, hand pressure and grip controls still work.

| Product | Energy and interaction | Contact and material |
| --- | --- | --- |
| Foundry | Bell modes, opening and coupled rack | Striker, angle, metal wall and temperature |
| Cuero | Membranes and adjacent drums | Hand or implement, tension, humidity and shell |
| Dueto | Coupled heads and separate metal bell | Skin on the pair, metal on the bell |
| Chispa | Two heads with cross-excitation | Tension and steel wall |
| Madera | Wood modes with rack transfer where mounted | Grain angle, wall, wear and humidity |
| Semilla | Grain impacts and the original shell and grip decay | Effective impact of the moving grain bed and shell |
| Surco | Tool travel, ridge events, friction, lift and grip | Scraper tip and ridged body |

Semilla and Surco omit the extra sympathetic, persistent and positional damper models. Re-triggering a shake or scrape preserves its native motion. Neither engine treats a grain or ridge crossing as a new hand stroke. Switch off Persistence on a struck part to restart its resonant bank on the next hit. Sympathetic response respects the existing mount strength and the number of sounding parts.

Radiation draws from the native impact and modal signals. Contact, radiating plate, lateral wall and opening contributions travel separately to the capsules. Closed bodies use their own components. Physical coefficients are relative adjustments around the native voices. The contact controls describe effective moving mass, elasticity, width, incidence, duration and rebound. Material edits affect subsequent attacks. They are approximations, not measured properties of a specific instrument.

### Control ranges

| Controls | Range | Initial setting |
| --- | --- | --- |
| Mass, Diameter | 4–150 g, 2–50 mm | 42 g, 13 mm |
| Elasticity, Rebound | 0–100% each | 52%, 26% |
| Angle, Touch time | 0–80°, 0.1–8 ms | 18°, 0.65 ms |
| Humidity, Temperature | 10–95%, −10–45 °C | 50%, 21 °C |
| Wear, Grain | 0–100%, 0–90° | 8%, 20° |
| Wall, Tension | 50–180%, 50–160% | 100%, 100% |
| Damper X, Y, Pressure | 0–100% each | 50%, 50%, 0% on Part 1 |

The [family rules](../include/pm/dsp/modelling.hpp) hide unused controls. Metal profiles ignore grain and humidity. On Dueto, Tension affects the two membranes while Wall affects the campana. The pad sets one resting contact independently from the strike location saved on a key.

## Player

Humanize and Profiles start on with the Experienced profile. Click the profile to cycle through Precise, Relaxed, Aggressive, Experienced and Beginner. The shared timing and placement error is seeded for repeatable renders. Timing can delay a live attack by up to 7 ms. Two hands and Alternate start off. Short gaps favor alternating hands and a new phrase leads with the right. With Two hands active, adjust strength, scatter and touch separately. Semilla keeps its explicit left and right gestures. Surco keeps its single tool and authored direction. Neither substitutes automatic alternation.

### What a hand controls

**Two hands** assigns the following settings. It does not create a second note or add a MIDI channel.

| Setting | Left | Right | Range or choices |
| --- | --- | --- | --- |
| Strength | 94% | 100% | 50–130% |
| Scatter | 24% | 14% | 0–100% |
| Touch | Soft | Balanced | Balanced, Soft, Sharp |

With **Alternate** off, the shared player assigns odd-numbered parts to the left and even ones to the right, counting from 1. With Alternate on, the first hit leads right, gaps below 340 ms alternate, gaps above 650 ms lead right again and intermediate gaps follow the part. This timing rule does not calculate travel distance. Hand scatter can still vary the aim with Humanize off. Profiles changes the playing style independently of the execution profile attached to a MIDI key.

## Outputs

A new Multi instance enables independent outs with **One mix** selected. Click the route to cycle. Disabling independent outs always restores the first pair while preserving the selected mode.

| Mode | What to connect |
| --- | --- |
| One mix | Pair 1 carries the entire mix. Other pairs are silent. |
| By instrument | Each native part's two capsules feed its original pair. Connect the Room pair for wet returns. |
| By mic | Original pairs carry A. The new B pairs follow all original buses in part order. Room stays separate. |

Activate B in **Mic + FX → Mics** or recall **Live stage**. Close, Overhead and Live stage write the current strip on demand. Pickup 3D starts off. Its lobes show sensitivity, with a different color for reverse polarity. Classic uses an omni reference. Compact instruments share the mic controls across both parts. Per-part inserts and stereo nonlinear processing mean the summed stems can differ from the stereo render.

| Product | Primary part pairs | Room | Secondary pickup pairs |
| --- | --- | --- | --- |
| Foundry and Madera | 1–4, 6–14 | 5 | 15–27 |
| Cuero | 1–7 | 8 | 9–15 |
| Dueto | 1–3 | 4 | 5–7 |
| Chispa, Semilla and Surco | 1–2 | 3 | 4–5 |

The previous indices stay in place. Rescan the updated Multi plug-in to discover new buses. For a session created before the routing control, choose By instrument to recover the previous routing. Back up an existing project before resaving it.

### Record a pair

**Close** sets A to cardioid and **Overhead** sets A to omni. Both turn off B. **Live stage** uses two cardioids. These presets write the current mic setup, so save a custom setup first. The three compact products (Chispa, Semilla and Surco) share the settings across their two signals. Their audio outputs remain separate in split modes.

For a visual check, enable **Pickup 3D** and rotate the capsule under **Mic + FX → Mics**. The [Art overlay](https://github.com/lambdawalker/physical-modeling.pulso.art/blob/main/README.md#microphone-directivity) shows relative sensitivity, including the reversed rear lobe of a figure eight. Positioning another object in front of a mic does not add acoustic occlusion.

### Load a room response

**Custom IR** starts off. Choose **Import WAV** in Outputs in the VST3 editor. In the standalone, drop the file on the window. Wait for **Measured IR ready**, enable **Custom IR**, then adjust **IR level** (0–100%, initially 22%). Keep Bypass FX off. In a split route, listen on Room. This path is independent of **Space → IR mix**, which controls a built-in synthetic response.

Import a mono or stereo RIFF WAV with 16, 24 or 32 bit PCM or 32 bit floating point samples at 8–384 kHz. The convolution return uses up to four seconds or 196,608 resampled frames, whichever is shorter. It adds 512 samples of wet predelay. Keep the original file available and reimport after changing sample rate. Drag IR level vertically. An unavailable file leaves the return silent.

## Inspect

Spectrum and Modes 3D start enabled. Inspect displays the mix before the final output limiter, highlights local peaks and measures the strongest FFT bin. Its slow-motion diagram uses the membrane radial functions for drums and approximate body shapes for other parts. It is a mode illustration, separate from the instrument's live mesh. Choose the Dueto bell with Part 3. The analyzer groups a 2,048-sample window into 32 bands between 30 Hz and 20 kHz, limited by the sample rate. At 48 kHz, FFT bins are about 23 Hz apart. The peak may be a harmonic. Use it to find a region of interest, then compare an isolated clip in the [offline modeling lab](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/escenario.md#compare-and-listen).

**Mode** steps back and **Next** steps forward through 16 diagrams. On Dueto, the Part selector in Bodies also targets the damper. Set Pressure to zero before switching parts if you want to compare diagrams without moving an active mute.
