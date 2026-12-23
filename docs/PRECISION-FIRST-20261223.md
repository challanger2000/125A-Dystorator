# Precision-first CPU optimization — 2026-12-23

**Scope:** first native DSP optimization round. Not a VST3, not a Windows/ASIO benchmark, not realtime qualification. Original healthy circuit output is the primary reference, not a previous simplified Dystorator model.

Reference: frozen clean restart `a90cfcc6f8b3fb86445f751c3efb52570472e25b`, based on the saved original Djenty Donkey 1.0.0 archive. Physical circuit values, 5150 topology, tone stack, control ranges, 8x oversampling at 44.1 kHz, solver tolerances, step limits and retry/fault handling remain unchanged.

## Changes retained
- Specialize Gaussian pivot/elimination columns at the common small dimensions; preserve pivot order, per-row operation order and rounding. Reorganize independent port products and reconstruction. Tested with FP contraction disabled.
- Compute positive powers at fixed exponents (12AX7 0.4 and 6L6 1.35) with a 256-entry mantissa table, exponent scale table and fifth-order binomial correction. Outside the tested normal exponent range, use the original `exp(p*log(x))`; an exact-power build (`DYSTORATOR_REFERENCE_POWER`) uses that original expression throughout. Existing exact circuit-reference paths remain available. No fast-math.
- Table initialization during prepare/DC setup. No per-sample allocation.
- An additional atan approximation was tried and rejected: no consistent performance gain, so the original atan remains.

## Native results

Linux/g++ C++17, -O3 -DNDEBUG -ffp-contract=off, same compiler/options, AMD EPYC test environment. Core only, before host-rate resampling and cabinet. A 0.75 s fixed deterministic signal per case (one synthetic, others drawn from two private DI recordings oversampled offline with the same resampler for both variants). Three channels, changes in tone controls, relay/crunch switching, drive models, 4x and 8x. The DI recordings and raw audio outputs are not redistributed. The comparisons are against the unchanged source at the corresponding rate, not a cross-rate comparison.

- Solver-only: all 12 core renders bit-identical, 2,381,400 internal samples total. The final exact-power build passed the complete 12-case reproduction script bit-for-bit.
- Combined: all 12 finite; maximum absolute sample error 7.99e-11 relative to digital full scale; worst RMS difference relative to its original render -211.73 dB (8x BLUE). 4x worst -221.42 dB. One additional AVX2-targeted RED render also -225.25 dB.
- 41,088 deterministic randomized port solver/matrix-vector comparisons: bit-identical.
- 2,113,536 fixed-exponent evaluations: maximum relative error 5.22e-15 / 1.55e-14.
- 19/19 upstream fault and extreme signal test cases PASS.
- Final core smoke 9/9 PASS. Native checks compiled directly with g++; CMake/JUCE and a Windows toolchain were not available in this environment.

### CPU time (8x; median of 2 alternating runs per case, 0.75 s input each)

| Scenario | Original seconds | Optimized seconds |
|---|---:|---:|
| Clean | 0.316630 | 0.317741 |
| Blue | 0.547253 | 0.488263 |
| Red | 0.642043 | 0.572983 |
| Clean + PD, controls/channel change | 0.403100 | 0.363782 |
| Blue + TS9, controls/channel change | 0.668484 | 0.584484 |
| Red + PD, controls/channel change | 0.680160 | 0.624258 |
| Sum | 3.257669 | 2.951511 |

9.4% less measured aggregate process CPU time. Individual timings fluctuate with the shared environment; Clean alone did not improve in this sample. The comparison probe retains both drive models but runs only the specified pedal in these individual scenarios. This does not claim performance of the original JUCE wrapper with both pedals running, actual Windows VST3, or Studio One on i9-11900K. The native probe does not run JUCE filters or host/cabinet processing. Do not extrapolate directly from these timings to DAW meter percentages.

## Reproduction
- Native CTest targets: core_smoke, math_precision, solver_equivalence, fault_recovery.
- tests/compare_parity.py compiles the baseline and both variants, comparing the original samples to the exact-power and optimized paths. Pass a separately checked-out baseline Source path. Use optional private DI data or the embedded synthetic excitation.
- An unoptimized source branch and the original source archive are preserved. No release before host verification, extensive sonic testing, selectable oversampling, and meaningful further CPU improvements.

### Exploratory 4x versus 8x (not a release-mode decision)
The six original-core 4x and 8x renders were decimated to 44.1 kHz using the same offline polyphase method, discarding the first and last 20 ms. Across octave bands 80 Hz to 10.24 kHz, the largest integrated band-energy difference was 0.030 dB. The time-domain RMS difference was -40.2 to -63.9 dB relative to the 8x render. This supports investigating optional 4x realtime quality, but it does not prove inaudibility on every guitar setting or measure aliasing of the actual JUCE filters. 8x remains unchanged; do not lower reference quality silently.
