# v0.1.3 — user-selectable stereo and oversampling

Baseline v0.1.2 (2379d16d075269f16cd0ae188dcd3620ecbe58fe). No topology, component, tube, network, solver tolerance or circuit model changes. Preserve reference 8x and Economy 4x. Low caps trade fidelity for CPU; do not claim alias-free operation or reference equivalence at different rates.

## Routing and recall

- MONO (default) runs one channel chain, mono input unchanged. On a stereo bus, average L/R before input gain/gate/amp; duplicate final mono output. v0.1.2 discarded R, so an L-only stereo-bus signal is now 6 dB lower at the amp input, while equal L/R retain their level. True stereo avoids the downmix.
- STEREO on a stereo input/output bus runs two full independent AmpSim, gate, gain and cabinet histories with the same controls. Mono input still runs one amp, duplicated only if a stereo output is requested by the host. Stereo-to-mono host layout remains unsupported. Idle status is the conjunction of the active circuits; each may sleep/wake independently.
- Mode and quality are nonautomatable saved state properties, applied by the next host prepareToPlay, not by the audio callback. Preparation settles the full modeled circuit and updates latency; no allocations or heavy reconfiguration due to clicking mode/quality during playback. GUI indicates the active factor and M/S, pending Reactivate or mono-only bus. Old economy property is migrated to 4x/8x; old projects without stereo property default to Mono.
- 2x, 4x, 8x use the original IIR oversampling method. Each setting caps the original automatic reference factor. 1x was screened but rejected and removed after owner review. The AmpSim wrapper is restored byte-for-byte to v0.1.2; only the rate-policy cap is new. Any experimental saved request for 1x migrates to 2x.

## Native 44.1 kHz screening

Core-only, Linux g++ O3, -ffp-contract=off, same component DSP as 0.1.2. All 15 expanded smoke tests (four rates, three channels and common checks), all 24 synthetic parity-probe renders (six scenarios per rate) and all 24 coherent sine stress renders at 1x/2x/4x/8x passed finite/nonzero bounds as applicable. Single screening parity workload totaling 4.5 s of generated input per rate: internal CPU approximately 0.60, 1.27, 1.49, 2.52 s at 1x, 2x, 4x, 8x. Setup and JUCE oversampling excluded. Timings are workload-dependent; difficult nonlinear stimuli can require more solver iterations at lower rates. No DAW CPU prediction.

Coherent-sine stress screening as in OVERSAMPLING-20261223.md, common offline decimation (1x no decimation), nonharmonic in-band power dB relative to total. Includes physical modulation; not a pure aliasing measure or a subjective listening test.

| Input Hz / Vpeak | 1x | 2x | 4x | 8x |
|---|---:|---:|---:|---:|
| 997 / .25 | -20.75 | -33.26 | -49.67 | -56.11 |
| 2003 / .25 | -16.63 | -27.20 | -47.43 | -55.19 |
| 3991 / .25 | -11.64 | -24.31 | -41.86 | -54.67 |
| 4999 / .25 | -13.86 | -24.18 | -41.49 | -50.51 |
| 2003 / .75 | -16.54 | -26.31 | -44.43 | -52.88 |
| 4999 / .75 | -8.90 | -19.52 | -38.31 | -51.57 |

High-gain harmonics are especially affected at 1x/2x. 1x has been rejected, 2x is expressly a preview mode. Economy 4x remains default, Reference 8x remains the original rate and best option for final export. The legitimate numerical effects of time discretization differ at each rate; no model simplification or approximated functions added.

Windows workflow runs same-runner strict bitwise v0.1.2-v0.1.3 circuit parity (4x/8x), expanded native tests, direct original 8x wrapper test, actual stereo vs two independent mono processors at all three supported rates, state/IR/crossfade/idle/fault checks and GUI snapshot. Verify the resulting HOST-TEST and CPU-COMPARE files before delivery. Studio Pro practice test remains open.

## Final 1x decision

Two private DI excerpts with control/pedal changes: native internal processing times totaled 0.280 s at 1x, 0.351 s at 2x, 0.559 s at 4x, and 1.280 s at 8x. 1x had much greater waveform deviation (-15 to -21 dB relative RMS versus 8x); 2x approximately -28 to -33 dB. A low-rate rerun of injected internal fault tests passed all strict criteria at 2x; 1x missed four tight band-deviation criteria (0.18 V, about 0.0018 digital FS before cab and output gain). All tested outputs remained finite and bounded. The owner directed removal of 1x. The supported native smoke suite now tests 2x, 4x, 8x (12 checks); 1x remains only in offline research probes/reports, not the plugin.
