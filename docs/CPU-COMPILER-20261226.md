# v0.1.8 Windows CPU optimization

No circuit, device model, oversampling filter, Eco approximation, channel routing, parameter, plugin ID, latency, or state format changes. The entire DSP directory is identical to v0.1.7. The only production behavior change is compiling the Windows core and wrapper with MSVC `/fp:precise` rather than `/fp:strict`. No fast-math or explicit FP contraction is enabled. Strict remains selectable via `-DDYSTORATOR_MSVC_STRICT_FP=ON`.

## Isolated Windows experiment

Same Windows-2022 runner, six deterministic scenarios at 44.1 kHz, each at 2x/4x/8x in both models, three alternating repetitions. All five compiler configurations produced identical output files in every case (36 scenarios, 5,556,600 internal-rate samples per configuration). CPU seconds during the native processing loop, excluding preparation, host callbacks and JUCE oversampling.

| Model | Rate | Strict seconds | Precise seconds | CPU time saved |
|---|---:|---:|---:|---:|
| Eco | 2x | 0.500 | 0.452 | 9.6% |
| Eco | 4x | 0.760 | 0.680 | 10.5% |
| Eco | 8x | 1.445 | 1.301 | 10.0% |
| Emulation | 2x | 0.784 | 0.689 | 12.1% |
| Emulation | 4x | 1.374 | 1.212 | 11.8% |
| Emulation | 8x | 2.553 | 2.245 | 12.1% |

Strict LTCG and strict PGO saved only about 1–3%; precise+LTCG was essentially equal to precise. They are not adopted. Isolated experiment: commit ea7f3b9c8341d72e08c52c0378b1d47c9770efb3, Actions run 51988418466. The product workflow independently checks both Eco and Emulation against frozen strict v0.1.7 and runs all existing native/integration checks.

## Actual guitar DI regression (previous v0.1.7 versus v0.1.6)

Local Linux GCC native comparison of the prior releases, RED, fixed controls, six four-second mono excerpts drawn from both independent stereo channels of the supplied recording; three alternating repetitions, medians summed. Same resampler, before plugin wrapper. Relative RMS difference after common offline resampling and fallback cabinet; not subjective audibility.

| Rate | Eco CPU seconds v0.1.6 | v0.1.7 | Saved | Worst post-cab difference |
|---|---:|---:|---:|---:|
| 2x | 4.124311 | 2.919826 | 29.2% | -71.5 dBr |
| 4x | 5.709031 | 4.648373 | 18.6% | -77.8 dBr |
| 8x | 10.085196 | 8.578602 | 14.9% | -83.1 dBr |

This is a distinct experiment, not a combined Windows/DAW benchmark. No recording is in the repo. No extrapolation to a DAW CPU reading.

## Additional screening, not adopted

Tried lower power-circuit rate at Draft, omitting grid-cathode capacitors, alternate tube LUTs, float and FMA matrix evaluation, wider SIMD, fixed-shape and fused matrix products, local affine preamp shortcuts, wider Newton acceptance, slower power supply updates and a linear power-stage approximation. None demonstrated a sufficiently reliable combination of speed and waveform fidelity on the supplied guitar signal; all were discarded.

Native scheduling experiment with a nonwaiting speculative stereo worker: maintaining an independent authoritative right-channel state enables immediate serial fallback if the worker has not completed. A fixed extra block of latency allows useful completion rates; fixed RED/constant-control proof, not integrated in production. No claimed release-quality multicore implementation or deadline guarantee.

The existing plugin's true stereo paths and host latency remain unchanged. Actual Studio One/Fender Studio Pro CPU and realtime behavior remain subject to testing on the target system.
