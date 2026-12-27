# 125A Dystorator

Independent development of a compact, CPU-efficient 5150/6505-style amp simulator, based on the open-source component-level model from **Djenty Donkey 1.0.0** (SteveAsAConstant). Read [START-HERE.md](START-HERE.md) before development.

## Development VST3 (0.1.11; Windows x64 only)

A separate 125A plugin shell around the precision-first DSP: Clean/Blue/Red, original tone stack and power supply, Precision Drive/TS9, single-band gate, original built-in cabinet, WAV/AIFF IR loading with loudness matching, and host state/automation for 25 retained controls. Cabinet samples are embedded in project state. The MONO/STEREO buttons are persisted independent choices. Mono uses one amp, averaging stereo input and duplicating it to a stereo output; Stereo independently processes L and R on a stereo input/output layout, matching two mono amps. A mono-input layout always uses one amp. Select Draft 2x, Standard 4x (default) or Reference 8x (original rate policy) as the maximum oversampling factor; actual factor follows host sample rate. All three choices prepare a new configuration in the background and switch at constant host latency. 2x trades fidelity for CPU and is intended for work-in-progress listening. 1x was evaluated but rejected, and is not exposed or processed in the plugin. On literal zero input each nonlinear circuit sleeps independently after two seconds and a sufficiently quiet amp tail; the cabinet continues to run.

Emulation preserves v0.1.4 component calculations. Eco uses faster approximations of the same network. Removed stages (multiband loop gate, transpose, 1176, 10-band EQ, phaser, delay, reverb) are not present. VST3 wrapper and distinct GUI are development-only; no Studio One validation or release claim.

- [CPU optimization measurements](docs/PRECISION-FIRST-20261223.md)
- [Oversampling measurements](docs/OVERSAMPLING-20261223.md)
- [Integration scope and limitations](docs/PLUGIN-20261223.md)
- [Mono routing and idle fix](docs/CPU-IDLE-20261223.md)

Windows build (Visual Studio 2022, CMake 3.22+):
```sh
cmake -S . -B build -A x64 -DDYSTORATOR_VST3=ON
cmake --build build --config Release --target Dystorator_VST3 dystorator_host_test
ctest --test-dir build -C Release -R dystorator_host_test --output-on-failure
```
The pinned JUCE 8.0.4 dependency is fetched by CMake. No ASIO SDK or standalone app required. Native C++ tests can still be built without JUCE by leaving the plugin option off.

The development workflow builds the Windows VST3, runs core/processor tests and uploads a complete test package. The old `main`/archive branch is untouched.

## Attribution and license

Derived from [SteveAsAConstant/djenty-donkey](https://github.com/SteveAsAConstant/djenty-donkey) version 1.0.0, originally licensed under GNU AGPLv3. Copyright in original work remains with its original authors. The repository link may no longer be publicly accessible. The source archive's README stated GNU AGPLv3; its source-file inventory did not contain a standalone LICENSE file, so an unmodified GNU AGPLv3 license text accompanies this branch. See [LICENSE](LICENSE) and [original third-party notices](installer/THIRD-PARTY-NOTICES.txt).

The original amp and other component models are the basis of this development. The initial clean baseline is commit `a90cfcc6f8b3fb86445f751c3efb52570472e25b`; subsequent solver/math changes and validation are documented. No original GUI or artwork is reused here.

5150, 6505, Peavey, EVH, Precision Drive, Ibanez and TS9 are trademarks of their respective owners; the project is not affiliated with or endorsed by them.

Previous circuit kernel optimization (v0.1.2): [CPU-KERNELS-20261223.md](docs/CPU-KERNELS-20261223.md).

Stereo routing and selectable preview quality (introduced in v0.1.3): [STEREO-QUALITY-20261223.md](docs/STEREO-QUALITY-20261223.md).

- Live switching and real-time deadline investigation: [LIVE-SWITCH-20261223.md](docs/LIVE-SWITCH-20261223.md).

### v0.1.7 Eco circuit (experimental)
Separate Eco/Emulation selection; Emulation preserves v0.1.6. Eco retains the conditional local small-signal power circuit and half-rate power circuit at 4x/8x. BLUE/RED now split the six-tube preamp into three coupled two-tube networks; backward intergroup loading is evaluated one oversampled sample later. CLEAN is unchanged. The preamp retains the selected rate. All circuit components and controls remain. Oversampling and channel mode are independent. See docs/ECO-CIRCUIT-20261223.md.

### v0.1.8 — Windows compiler optimization
Unchanged DSP source and settings; tested MSVC precise floating-point mode. The strict v0.1.7 build remains the parity oracle for both Eco and Emulation. See [CPU-COMPILER-20261226.md](docs/CPU-COMPILER-20261226.md).

### v0.1.9 — Dystopia amp interface
Original black/silver amp-head artwork with a large serpent and red tubes, native chickenhead knobs and LED buttons. Fixed compact 1000 x 668 interface. All 25 host parameters, DSP, routing, latency and project-state format remain unchanged. The channel selector is now three buttons. Artwork is embedded and decoded/scaled once per editor; no tube/snake animation. See [GUI-DYSTOPIA-20261227.md](docs/GUI-DYSTOPIA-20261227.md).

### v0.1.10 — rendered controls and signal-flow layout
121 original 3-D chickenhead renders replace the flat vector knobs. Fixed studio lighting for every rotation; embedded transparent frame banks are decoded once, then selected by the native slider position. Input/Gate/Drive are left of the amp, Cabinet/Output right of it. Window 1340 x 560. No DSP, parameters, latency or state-format changes. See [GUI-CONTROLS-20261227.md](docs/GUI-CONTROLS-20261227.md).


### v0.1.11 — alternate Studio interface
Warm-grey metal, matte black 3-D round controls, petrol accents and amber meters. Gain and Master have visual priority. The previous Dystopia view remains available through the appearance button. Both views are 1340 x 560 and follow the actual signal order. Appearance is a local GUI preference, outside project state; audio processing and all 25 host parameters are unchanged from v0.1.10. See [GUI-STUDIO-20261227.md](docs/GUI-STUDIO-20261227.md).
