# 125A Dystorator

Independent development of a compact, CPU-efficient 5150/6505-style amp simulator, based on the open-source component-level model from **Djenty Donkey 1.0.0** (SteveAsAConstant). Read [START-HERE.md](START-HERE.md) before development.

## Precision-first DSP development (0.0.3, not a VST3 yet)

Retained: Clean/Blue/Red preamp, power amp and supply, gain and tone controls, Precision Drive and TS9, single-band input gate, built-in cabinet filter and cabinet IR loudness-matching utilities. The original JUCE amp wrapper remains an 8x reference at 44.1 kHz by default; its circuit equations, component values, Newton convergence criteria and oversampling filter remain unchanged. An optional 4x-capped Economy setting is available at prepare time; the higher-aliasing 2x mode is not offered at 44.1 kHz. See [oversampling measurements](docs/OVERSAMPLING-20261223.md). The solver arithmetic is reorganized without changing operation order, and two fixed-exponent powers use a high-precision table. See [CPU optimization measurements](docs/PRECISION-FIRST-20261223.md).

Removed from the working tree: loop multiband gate, transpose, 1176, 10-band EQ, phaser, delay, reverb, old plugin shell and GUI. Full original reference is preserved in the saved source archive; previous Dystorator history is on the archive branch. The IR loader, final plugin host/state/presets, stereo processing, GUI and host-side quality selection are planned, not implemented in this new branch.

Native smoke checks (CMake 3.22+, C++17):
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The original NAM comparison utilities require separately obtained NAM captures, not bundled. The JUCE amp-path reference test is opt-in via `-DDYSTORATOR_JUCE_REFERENCE=ON`; it downloads pinned JUCE 8.0.4. No VST3 packaging, real Windows host validation, or realtime qualification is implied.

## Attribution and license

Derived from [SteveAsAConstant/djenty-donkey](https://github.com/SteveAsAConstant/djenty-donkey) version 1.0.0, originally licensed under GNU AGPLv3. Copyright in original work remains with its original authors. The repository link may no longer be publicly accessible. The source archive's README stated GNU AGPLv3; its source-file inventory did not contain a standalone LICENSE file, so an unmodified GNU AGPLv3 license text accompanies this branch. See [LICENSE](LICENSE) and [original third-party notices](installer/THIRD-PARTY-NOTICES.txt).

The original amp and other component models are the basis of this development. The initial clean baseline is commit `a90cfcc6f8b3fb86445f751c3efb52570472e25b`; subsequent solver/math changes and validation are documented. No original GUI or artwork is reused here.

5150, 6505, Peavey, EVH, Precision Drive, Ibanez and TS9 are trademarks of their respective owners; the project is not affiliated with or endorsed by them.
