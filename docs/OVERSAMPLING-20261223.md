# Oversampling screening — 2026-12-23 (0.0.3)
 
**Decision:** keep the original automatically chosen oversampling as Reference (8x at 44.1/48 kHz). An opt-in Economy selection caps this policy at 4x. No 2x at 44.1 kHz. No new approximation to the preamp, power amp, pedals, or component parameters is adopted in this step.
 
## 1. Native CPU comparison at 44.1 kHz

Using the previous precision-first core (0.0.2), the same six 0.75-second input/parameter cases (synthetic case 0, private guitar DI for 1–5) as the parity suite, alternating 4x and 8x. CPU seconds measured using std::clock during internal sample processing, excluding setup/supply settling, file I/O and oversampling filters. Linux g++, O3, strict FP, no fast-math. A single pass; not a statistical Windows or DAW benchmark.

| Case | 4x CPU s | 8x CPU s |
|---|---:|---:|
| 0 Clean | 0.1451 | 0.2478 |
| 1 Blue | 0.2502 | 0.4677 |
| 2 Red | 0.3287 | 0.5390 |
| 3 Clean + boost / switches | 0.2022 | 0.3799 |
| 4 Blue + TS9 / switches | 0.3054 | 0.5379 |
| 5 Red + Precision Drive / switches | 0.2556 | 0.4531 |
| Total (4.5 s of input) | 1.4872 | 2.6254 |

4x requires 43.35% less CPU time than 8x in this core-only comparison. 8x processes 1,587,600 samples; 4x processes 793,800. Both cases use unchanged component equations. This is not a prediction of DAW performance. The previous [precision-first comparison](PRECISION-FIRST-20261223.md) found on its six cases a maximum 0.03 dB octave-band energy change after offline decimation (4x vs 8x); the time-domain difference was -40.2 to -63.9 dB RMS relative to 8x.

## 2. High-frequency nonlinear screening

RED channel, gain 0.69, master 0.46, bass/mid/treble 0.5/0.5/0.6, presence/resonance 0.5/0.5, boost off, input in volts; same shared-rail settling as the original wrapper. Each of six deterministic coherent-sine cases runs after 0.35 seconds of excitation, followed by 1 second recorded at 2x/4x/8x/16x. All 24 recordings were finite. Decimation to 44.1 kHz uses a common offline 120 dB Kaiser filter specification (20 kHz passband; 21.5 kHz stopband), not JUCE. Hann FFT, integrated 20 Hz–20 kHz energy outside the nearest harmonic +/-3 Hz, relative to total in-band energy (dB). Physical supply modulation and numerical residuals also contribute: **not a pure aliasing measure**.

| Input Hz | Peak V | 2x | 4x | 8x | 16x |
|---:|---:|---:|---:|---:|---:|
| 997 | .25 | -33.26 | -49.67 | -56.11 | -64.15 |
| 2003 | .25 | -27.20 | -47.43 | -55.19 | -64.72 |
| 3991 | .25 | -24.31 | -41.86 | -54.67 | -64.21 |
| 4999 | .25 | -24.18 | -41.49 | -50.51 | -64.76 |
| 2003 | .75 | -26.31 | -44.43 | -52.88 | -64.50 |
| 4999 | .75 | -19.52 | -38.31 | -51.57 | -63.16 |

The 4x nonharmonic indicator is 6.44–13.26 dB higher than 8x. In addition, the analysis script checks folded high-harmonic bins excluding expected harmonics and nearby 120 Hz sidebands, and compares the same bins at 16x. For the strongest 4999 Hz test, that indicator was -38.32 dB at 4x and -51.78 dB at 8x. The extreme coherent-sine stimulus is a stress test, not a typical guitar DI. 16x is a higher-rate comparator, not proof of alias-free output.

Reproduce on Linux or a suitable Python/C++ development environment:
 
```sh
g++ -std=c++17 -O3 -DNDEBUG -ffp-contract=off -I Source tests/oversampling_probe.cpp -o build/oversampling_probe
mkdir -p build/alias
for f in 2 4 8 16; do build/oversampling_probe build/alias "$f"; done
python tests/analyze_oversampling.py build/alias
```
 
NumPy/SciPy required for offline analysis only. Raw samples are native little-endian doubles on the tested machine. No user recordings are in the repository.

## 3. Other tested approaches — deliberately not adopted

- Quadratic guarded Newton predictor: reduced iteration counts but no consistent speed advantage; changed output by as much as approximately -100 dB RMS relative to the baseline on the tested cases. Not accepted.
- Near-machine-precision softplus approximation for the power-tube screen model: up to about 4.44e-16 relative error in the math microtest and -214.6 dB or lower relative RMS difference in three amp cases. The whole-core timing benefit was inconsistent across cases despite faster isolated evaluations; no new approximation adopted.
- Precomputed pedal coefficients: 2,880,000 output samples across two pedals matched bit-for-bit, but three alternating runs showed no reliable speed advantage. No code change retained.

## 4. Implementation / limits

`AmpQuality::Reference` is default and exactly preserves the previous rate policy. `AmpQuality::Economy` is opt-in and caps the original policy at four times the host rate; at 88.2 kHz or higher, it does not lower the original automatic factor further. `AmpSim::prepare` accepts this selection and exposes the applied factor. Eight native policy cases pass. Rebuilt and passed 9/9 core smoke cases, all 19 fault-recovery checks, 41,088 solver/row-product comparisons, and 2,113,536 fixed-power precision evaluations. Actual circuit DSP files are unchanged from 0.0.2.

The selection is a preparation-time choice, not a callback-safe live switch. Future host integration must reinitialize safely and notify the host of changed latency; no instantaneous switch is claimed. The optional JUCE reference test has been extended to compare both modes for aliasing and CPU. JUCE is not available in the current native environment; the updated wrapper/test has **not** been built or executed here. VST3, cabinet plus amp, host automation, latency reporting, Windows and studio real-time behavior remain unqualified. Do not release or silently enable Economy before these checks.
