# Start here — 125A Dystorator clean restart

**Status: development, core only, NOT a release.**

- Previous Dystorator stays on `main`; backup `archive/pre-restart-2026-12-23`, commit `88aa19a002e2f439e4ff1c9006c5deefb415f05f`.
- Source baseline is the owner's saved Djenty Donkey 1.0.0 source archive (SteveAsAConstant/djenty-donkey, GNU AGPLv3).
- Only amp-related DSP, input gate, drives, cabinet reference/IR gain matching and relevant technical references/tests carried forward. The physical amplifier solver and oversampling wrapper are unchanged; CPU savings are **not** claimed.
- The previous plugin shell, preset namespace, UI, installers, workflows and stereo infrastructure are intentionally deferred, not silently imported. The removed FX have no active DSP or parameters in this core-only stage.
- Next: benchmark exact reference and investigate efficient alternatives against fixed-level DI and controlled excitation. Keep all original amp controls meaningful. Target 44.1 kHz, configurable quality; compare gain, dynamics, spectra, transient response and aliasing before selecting architecture.
- Only after a qualified core: integrate VST3 host shell and independently tested IR, state, automation and stereo routing; new distinct 125A GUI. Do not merge this branch to main or publish a release before Windows/DAW validation.
