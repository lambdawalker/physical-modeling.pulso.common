# Native-backed HTML panels

`web/studio-panel.js` and `web/recording-panel.js` render the shared Studio and Mic + FX workflows. They accept native schema data, the instrument's get/set/knob functions, native action dispatch, and lifecycle callbacks. `web/ui/studio-panels.hpp` exports the same native IDs, choices, presets, analysis meters, mode geometry and microphone polar response. No second DSP or parameter bank lives in these components.

`panel-ui.js` handles abortable DOM events, selectors, toggles, tab keyboard navigation, and native-file download/persistence. `control-search.js` provides category/name matching, current/all owner scope, hover typing, Escape/clear and Ctrl-wheel ergonomics. `instrument-controls.css` and `panels.css` provide shared styles; each product supplies layout/branding and keeps its physical profile semantics in its own repository.

Cuero uses all these components. The Studio defaults preserve Foundry terminology for migration; conga adapters supply `noun: 'drum'`, body/contact navigation and explanatory text. Microphone A polarity and delay are optional capabilities, so products do not expose nonexistent controls. Native action IDs 36 and 40–46 implement the existing recording preset and A/B workflow; products must reserve those IDs when using the adapter.

Profiles remain instrument-specific. Reuse views only where the state and workflow are actually shared. Never infer hidden/internal parameter visibility from its label: filter parameter metadata with `visibleParameters` before creating ordinary controls or search entries.
