# Start here — 125A Dystorator clean restart

**Status: v0.1.4 development Windows VST3 integration, NOT a release.**

- Previous Dystorator stays on `main`; backup `archive/pre-restart-2026-12-23`, commit `88aa19a002e2f439e4ff1c9006c5deefb415f05f`.
- Source baseline is the owner's saved Djenty Donkey 1.0.0 source archive (SteveAsAConstant/djenty-donkey, GNU AGPLv3).
- Only amp-related DSP, input gate, drives, cabinet reference/IR gain matching and relevant technical references/tests carried forward. Circuit equations remain unchanged. Reference preserves the original 8x rate policy; optional lower caps are selectable at prepare time, not live. The first solver/math optimization is documented in [PRECISION-FIRST-20261223.md](docs/PRECISION-FIRST-20261223.md). These are native-core measurements, not DAW qualification.
- The old shell and UI have not been reused. A distinct VST3 host shell and GUI now expose the retained 25 parameters; quality and embedded IR state are also saved. Removed FX have no DSP or parameters.
- Native 2x/4x/8x/16x screening and CPU comparison: [OVERSAMPLING-20261223.md](docs/OVERSAMPLING-20261223.md). Keep 8x reference at 44.1 kHz; 4x Economy is the default. 2x is an optional draft mode (higher aliasing). 1x was rejected after screening. Mono is default; true stereo is selectable. Both choices are saved and applied on host preparation, deliberately not automated. The Windows build and integration checks are configured in the dev workflow.
- See [PLUGIN-20261223.md](docs/PLUGIN-20261223.md) and [CPU-IDLE-20261223.md](docs/CPU-IDLE-20261223.md) for implemented scope, tests, and limits. See [STEREO-QUALITY-20261223.md](docs/STEREO-QUALITY-20261223.md) for v0.1.3 routing and oversampling. Do not merge this branch to main or publish a release before Windows/DAW validation.

- Live switching and real-time deadline investigation: [LIVE-SWITCH-20261223.md](docs/LIVE-SWITCH-20261223.md).
