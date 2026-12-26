"""Compare baseline and candidate parity-probe executables on the same machine.

No private DI required: deterministic built-in input, all six scenarios,
2x, 4x and 8x. Alternating order minimizes directional timing bias.
Never average host and core percentages or extrapolate to the user's DAW.
"""
import argparse
import os
import re
import statistics
import subprocess
import tempfile
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("--repeats", type=int, default=3)
    parser.add_argument("--di-dir", type=Path)
    parser.add_argument("--eco", action="store_true", help="Compare Eco instead of Emulation")
    args = parser.parse_args()
    if args.repeats < 1:
        raise ValueError("repeats must be positive")
    executables = [args.baseline.resolve(), args.candidate.resolve()]
    with tempfile.TemporaryDirectory() as temp:
        t = Path(temp)
        for factor in (2, 4, 8):
            totals = [0.0, 0.0]
            print(f"{'Eco' if args.eco else 'Emulation'} {factor}x, {args.repeats} alternating repetitions", flush=True)
            for case in range(6):
                times = [[], []]
                oracle = None
                for rep in range(args.repeats):
                    for idx in ([0, 1] if rep % 2 == 0 else [1, 0]):
                        raw = t / f"case-{idx}.raw"
                        cmd = [str(executables[idx]), str(raw), str(factor), str(case)]
                        if args.di_dir and case:
                            cmd.append(str(args.di_dir / f"guitar{1+case%2}-{factor}.raw"))
                        env = os.environ.copy()
                        env.pop("DYSTORATOR_ECO_MODEL", None)
                        if args.eco:
                            env["DYSTORATOR_ECO_MODEL"] = "1"
                        log = subprocess.check_output(cmd, text=True, env=env)
                        m = re.search(r"cpu=([0-9.]+)", log)
                        if not m:
                            raise ValueError(log)
                        times[idx].append(float(m.group(1)))
                        data = raw.read_bytes()
                        assert len(data) == int(44100 * factor * 0.75) * 8
                        if oracle is None:
                            oracle = data
                        elif oracle != data:
                            raise ValueError(f"{factor}x case {case}: output not bit-identical")
                a, b = [statistics.median(v) for v in times]
                totals[0] += a
                totals[1] += b
                print(f"  case {case}: baseline {a:.6f}s, candidate {b:.6f}s, bit-identical", flush=True)
            a, b = totals
            print(f"  total: {a:.6f}s -> {b:.6f}s; time saved {100*(1-b/a):.2f}%", flush=True)
    print("PASS: all 18 cases bit-identical; timings are benchmark observations, not DAW CPU readings.")


if __name__ == "__main__":
    main()
