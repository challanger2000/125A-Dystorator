# Start here — 125A Dystorator clean restart

**Status: v0.1.11 development Windows VST3 integration, NOT a release.**

- Previous Dystorator stays on `main`; backup `archive/pre-restart-2026-12-23`, commit `88aa19a002e2f439e4ff1c9006c5deefb415f05f`.
- Source baseline is the owner's saved Djenty Donkey 1.0.0 source archive (SteveAsAConstant/djenty-donkey, GNU AGPLv3).
- Only amp-related DSP, input gate, drives, cabinet reference/IR gain matching and relevant technical references/tests carried forward. Emulation preserves the original component calculations. Reference preserves the original 8x rate policy; optional lower caps switch after background preparation. The first solver/math optimization is documented in [PRECISION-FIRST-20261223.md](docs/PRECISION-FIRST-20261223.md). These are native-core measurements, not DAW qualification.
- The old shell and UI have not been reused. A distinct VST3 host shell and GUI now expose the retained 25 parameters; quality and embedded IR state are also saved. Removed FX have no DSP or parameters.
- Native 2x/4x/8x/16x screening and CPU comparison: [OVERSAMPLING-20261223.md](docs/OVERSAMPLING-20261223.md). Keep 8x reference at 44.1 kHz; 4x Standard is the default. 2x is an optional draft mode (higher aliasing). 1x was rejected after screening. Mono is default; true stereo is selectable. All mode choices are saved and can be changed live after background preparation, deliberately not automated. The Windows build and integration checks are configured in the dev workflow.
- See [PLUGIN-20261223.md](docs/PLUGIN-20261223.md) and [CPU-IDLE-20261223.md](docs/CPU-IDLE-20261223.md) for implemented scope, tests, and limits. See [STEREO-QUALITY-20261223.md](docs/STEREO-QUALITY-20261223.md) for v0.1.3 routing and oversampling. Do not merge this branch to main or publish a release before Windows/DAW validation.

- Live switching and real-time deadline investigation: [LIVE-SWITCH-20261223.md](docs/LIVE-SWITCH-20261223.md).

- Experimental Eco circuit path: [ECO-CIRCUIT-20261223.md](docs/ECO-CIRCUIT-20261223.md). Emulation is the default, with existing project compatibility. Eco and oversampling/channel mode switch independently. No 1x.

- v0.1.8: Windows compiler optimization only. See [CPU-COMPILER-20261226.md](docs/CPU-COMPILER-20261226.md). Both models must match strict v0.1.7 bit-for-bit in the Windows core suite.

- v0.1.9 Dystopia GUI: native working controls on the approved original snake/amp artwork; fixed 1000 x 668. All audio-processing files and 25 parameter IDs are unchanged from v0.1.8. See [GUI-DYSTOPIA-20261227.md](docs/GUI-DYSTOPIA-20261227.md).

- v0.1.10: original rendered 3-D chickenhead controls, left-to-right signal-flow layout, fixed 1340 x 560. The audio path is unchanged from v0.1.9. See [GUI-CONTROLS-20261227.md](docs/GUI-CONTROLS-20261227.md).


### v0.1.11 — alternate Studio interface
Warm-grey metal, matte black 3-D round controls, petrol accents and amber meters. Gain and Master have visual priority. The previous Dystopia view remains available through the appearance button. Both views are 1340 x 560 and follow the actual signal order. Appearance is a local GUI preference, outside project state; audio processing and all 25 host parameters are unchanged from v0.1.10. See [GUI-STUDIO-20261227.md](docs/GUI-STUDIO-20261227.md).
