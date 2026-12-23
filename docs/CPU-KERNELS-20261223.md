# v0.1.2 — CPU optimization of the circuit kernels

Baseline: v0.1.1, commit 503077fadabf25a69c6a16715a9610ecde5be47d.
No change to the 5150 topology, tubes, component values, supply, controls,
oversampling stages, cabinet, mono routing, latency or idle policy.
No fast-math, relaxed solver tolerances or approximated functions added.

Changes:
- Cache the exact transpose of the port matrix on each matrix rebuild.
  SIMD accumulators operate on independent rows in the original order.
  The Newton residual skips exactly zero currents only if K is finite.
  A non-finite matrix still follows the original IEEE arithmetic.
- Compute the Newton voltage update with contiguous columns, preserving
  each operation's order. Specialize the common plates-only active mask
  (no grid conduction). Pivot rules and convergence criteria unchanged.
- Compute reactive-state and output-node sums in the same matrix traversal;
  the old trial-output path is still available. No allocation in the sample
  loop. Matrices and storage are prepared at the existing rebuild sites.
- The VST3 power amp omits five diagnostic-only voltage taps; the speaker
  output and all feedback/reactive states are still computed. The
  diagnostics remain available to offline test instances.

Native screening: Linux g++, O3, -ffp-contract=off, same compiler/options.
Six 0.75 s cases at 4x and 8x, two alternating repeats; input synthetic case
0, private guitar DI in cases 1–5. Clean/Blue/Red, pedals, control/channel
changes. Final candidate with diagnostics disabled versus v0.1.1 with
diagnostics enabled: all 2,381,400 internal samples bit-identical.
Aggregate median processing CPU time 4.560455 s -> 4.099205 s (10.11% saved).
Individual cases fluctuate and some were slower. Earlier matrix-only
screenings gave 8.81% and 1.27% aggregate savings respectively; the fused
state/output traversal gave 7.75% in its comparison. A Horner reexpression
of the tube interpolation gave only a small, inconsistent speed advantage
and changed numerical rounding; not adopted. Private audio not distributed.
These are core-only benchmarks, not JUCE or Studio Pro timing.

The Windows workflow builds the unchanged baseline and updated parity
probe on the same runner, using the same strict floating-point options.
`CPU-COMPARE.txt` reports median of three alternating synthetic-input
runs per case and requires byte-identical internal audio. The existing
processor/GUI integration and fault tests must also pass.
