# Pulso modeling and capture

Open **Model + I/O** beside **Mic + FX**. Audition one part and move a mic around it. Use the Multi VST3 build to expose extra stereo pairs in the DAW. The standard build and standalone always play one stereo mix.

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

## Player

Humanize and Profiles start on with the Experienced profile. Click the profile to cycle through Precise, Relaxed, Aggressive, Experienced and Beginner. The shared timing and placement error is seeded for repeatable renders. Timing can delay a live attack by up to 7 ms. Two hands and Alternate start off. Short gaps favor alternating hands and a new phrase leads with the right. With Two hands active, adjust strength, scatter and touch separately. Semilla keeps its explicit left and right gestures. Surco keeps its single tool and authored direction. Neither substitutes automatic alternation.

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

**Custom IR** starts off. Import a mono or stereo RIFF WAV with 16, 24 or 32 bit PCM or 32 bit floating point samples. Drop the file onto a standalone window. The convolution return uses up to four seconds or 196,608 resampled frames, whichever is shorter. It adds 512 samples of wet predelay. Keep the original file available and reimport after changing sample rate. Drag IR level vertically. An unavailable file leaves the return silent.

## Inspect

Spectrum and Modes 3D start enabled. Inspect displays the mix before the final output limiter, highlights local peaks and measures the strongest FFT bin. Its slow-motion diagram uses the membrane radial functions for drums and approximate body shapes for other parts. It is a mode illustration, separate from the instrument's live mesh. Choose the Dueto bell with Part 3. Lab imports, comparison, suggestions, blind tests and regression runs are explicit actions in the Pulso workspace tools.

