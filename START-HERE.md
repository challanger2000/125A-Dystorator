# Start here — 125A Dystorator clean restart

**Status: development, core only, NOT a release.**

- Previous Dystorator stays on `main`; backup `archive/pre-restart-2026-12-23`, commit `88aa19a002e2f439e4ff1c9006c5deefb415f05f`.
- Source baseline is the owner's saved Djenty Donkey 1.0.0 source archive (SteveAsAConstant/djenty-donkey, GNU AGPLv3).
- Only amp-related DSP, input gate, drives, cabinet reference/IR gain matching and relevant technical references/tests carried forward. Circuit equations remain unchanged. The default oversampling behavior remains the original reference; an opt-in capped-4x economy selection is implemented at prepare time, not live. The first solver/math optimization is documented in [PRECISION-FIRST-20261223.md](docs/PRECISION-FIRST-20261223.md). These are native-core measurements, not DAW qualification.
- The previous plugin shell, preset namespace, UI, installers, workflows and stereo infrastructure are intentionally deferred, not silently imported. The removed FX have no active DSP or parameters in this core-only stage.
- Native 2x/4x/8x/16x screening and CPU comparison: [OVERSAMPLING-20261223.md](docs/OVERSAMPLING-20261223.md). Keep 8x reference at 44.1 kHz; 4x is optional, 2x is not offered at 44.1 kHz. Next: integrate the host shell and validate the actual oversampler and block processing before exposing the quality control. Do not silently downgrade quality.
- Only after a qualified core: integrate VST3 host shell and independently tested IR, state, automation and stereo routing; new distinct 125A GUI. Do not merge this branch to main or publish a release before Windows/DAW validation.
