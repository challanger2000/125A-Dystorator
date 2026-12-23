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
