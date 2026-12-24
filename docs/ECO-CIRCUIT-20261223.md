# Independent experimental Eco circuit

- Full Emulation remains the default. Prior projects without the new state property recall Emulation.
- Eco is per amp/instance, independent of oversampling and mono/stereo; it runs the same components, gain stages, coupling capacitors, power supply, negative feedback, speaker model and tone controls.
- Eco uses linear rather than cubic interpolation for the existing softplus table, a second-order rather than fifth-order local polynomial for the fast fixed exponent, and a table for grid/screen softplus. It accepts a convergent final Newton step below 0.3 weighted volts instead of 0.03. It still applies the final step and correction to currents. The solver fallback remains.
- No profiles, downsampling of subcircuits, removal of devices, or separate noise behavior. Full Emulation uses the unchanged high-precision math and thresholds.
- Switching Eco/Emulation uses the existing background preparation, short fade, and constant reported host latency. No new work is delegated to a deadline-sensitive stereo worker.
- Local native screening, 44.1 kHz, six scenarios (three channels, two DI recordings, boost and control changes), 2x/4x/8x: 2,778,300 internal-rate Emulation outputs bit-identical against 0.1.4; worst Eco residual ~-58.6 dB after common offline antialias filtering, not bit-identical. These are native-core measurements, not DAW observations.
- Two alternating repetitions over six actual/DI cases: 2x 20.2% and 4x 22.4% less core CPU time for the math/solver candidate. In a separate synthetic test with the integrated source: 25.8% (2x), 21.4% (4x), 14.9% (8x), all gates passed. Native fault recovery passed in both modes, including extreme finite inputs. Timing depends on CPU, compiler, buffer, signal and control settings. No promised DAW CPU reading.
- Prior exploratory power-amp rate splitting caused larger differences and was rejected. Supply-rate decimation was not selected, because additional timing benefits were inconsistent.
- Windows host, GUI, live transitions, offline recall and deadline measurements must pass CI before a new package. Actual Studio Pro realtime load still needs verification on the user's system.


## v0.1.6 — power circuit reduction (development)

The preamp (all channels, gain network, tone stack, tube types) stays at the
selected oversampling rate. Eco retains the v0.1.5 approximate tube math and
adds an adaptive local affine model of the coupled power amp: at a converged
operating point the device derivatives and linear DK matrix define a cached
state-space response. Small variations in the input/source-history and screen
voltages use one matrix-vector product rather than repeated nonlinear device
evaluation and Newton elimination. Screen currents use local slopes. On leaving
the voltage neighbourhood, touching a grid conduction knee, changing the
circuit matrix or tubes, or on fault recovery, the original Eco nonlinear
solver is used. Physical reactive states and sag remain stateful. This is
not a snapshot or a static waveshaper.

With Eco and actual oversampling factor >=4, the power amp alone runs at
half the preamp rate, with 17-tap halfbands and averaged preamp load current
on the shared supply. At 2x both circuits retain 2x. The extra fixed latency
is included in the host compensation budget across modes. Emulation is not
multirate and never enters the affine cache path. No new parameters or
preset schema changes.

Native six-case 44.1 kHz comparison (synthetic input and two DI excerpts;
two alternating repetitions), relative to v0.1.5 Eco: approximately 9%, 23%,
25% less CPU time at 2x, 4x, 8x. Relative to v0.1.5 Emulation: approximately
24%, 36%, 45%. These are sample-work benchmarks, not DAW CPU readings.
Worst audio-band RMS waveform residual at 4x: -29.5 dBr before cabinet,
-49.3 dBr after the built-in cabinet model. At 8x: -42.6 dBr before cabinet,
-56.1 dBr after cabinet. At 2x the extra affine approximation makes a much
smaller difference. Delay aligned before measuring. Eco is intentionally
not a sample-identical profile, especially cabinet bypass/external IR.
Use Emulation + Reference for maximum fidelity or final export.

The Windows workflow tests Emulation bit parity, audio-band/cabinet Eco
deviation, deterministic repeatability and host/stereo/latency integration.
A DAW session with multiple instances on the user's actual system remains
necessary to characterize deadline headroom. No guarantee of 8x stereo
real-time operation.

## v0.1.7 — preamp partition (development)

BLUE/RED Eco now use three simultaneous two-tube DK solves instead of one
six-tube solve. R6/C2 and R32/C57 are the two high-resistance partition
boundaries. Each retains the RC coupling, grid leak, and an equivalent
backward grid/Miller loading term, updated one oversampled sample later.
Forward drive is evaluated in the current sample. All six nonlinear tube
models, local feedback, coupling and bypass caps, tone controls, tube
variation and shared rail currents remain active. The split networks accept
a final convergent step below 1.2 weighted volts (previous Eco: 0.3); they
apply that step, and retry current finite sources if the accepted solution
fails validation. CLEAN and the full Emulation solve are unchanged.
Noise remains active when selected; exact Eco noise sequence is not identical.
Channel transitions transfer both copies of the C2 boundary state.

No extra forward signal delay, new rate, preset parameter or host latency.
All v0.1.6 power-amp approximations remain unchanged. The additional Eco
approximation is not bit-identical; it does not prove equivalence to a
physical amp or universal inaudibility. Emulation is the preserved reference.
The same-run Windows ECO-REDUCTION report measures raw internal-rate waveform
deviation and CPU time against v0.1.6 for all six scenarios at 2x/4x/8x.
The fault recovery test injects failures directly in each active split
network at both draft and reference internal rates. CPU is an observation,
not a real-time guarantee or an expected DAW meter percentage.
