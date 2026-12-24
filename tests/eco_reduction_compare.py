"""Measure incremental Eco changes against v0.1.6 using the same runners.
The native-rate waveforms are compared directly; both use the same rate bridge.
Timing is informational, not a hard gate on shared CI hardware.
"""
import array
import math
import os
import re
import statistics
import subprocess
import sys
import tempfile
from pathlib import Path

executables = [Path(p).resolve() for p in sys.argv[1:]]
env = dict(os.environ, DYSTORATOR_ECO_MODEL="1")
with tempfile.TemporaryDirectory() as tmp:
    for factor in (2, 4, 8):
        totals = [0.0, 0.0]
        for case in range(6):
            times = [[], []]
            oracle = [None, None]
            for rep in range(2):
                for i in ([0, 1] if rep == 0 else [1, 0]):
                    p = Path(tmp) / f"{i}.raw"
                    log = subprocess.check_output(
                        [str(executables[i]), str(p), str(factor), str(case)],
                        text=True, env=env)
                    times[i].append(float(re.search(r"cpu=([0-9.]+)", log).group(1)))
                    data = array.array("d")
                    data.frombytes(p.read_bytes())
                    assert len(data) == int(44100 * factor * .75)
                    assert all(map(math.isfinite, data))
                    if oracle[i] is None:
                        oracle[i] = data
                    else:
                        assert data.tobytes() == oracle[i].tobytes()
            a, b = oracle
            sig = math.fsum(x*x for x in a)
            err = math.fsum((x-y)**2 for x,y in zip(a,b))
            other = math.fsum(x*x for x in b)
            residual = 10*math.log10(max(err,1e-300)/max(sig,1e-300))
            level = 10*math.log10(max(other,1e-300)/max(sig,1e-300))
            peak = max(abs(x-y) for x,y in zip(a,b))
            assert residual < -45 and abs(level) < .1 and peak < .035, (factor,case,residual,level,peak)
            a, b = map(statistics.median, times)
            totals[0] += a
            totals[1] += b
            print(f"{factor}x case {case}: residual {residual:.2f} dBr, peak {peak:.6f}, level {level:+.5f} dB; CPU {a:.5f}->{b:.5f}s", flush=True)
        a,b = totals
        print(f"{factor}x total: CPU {a:.5f}->{b:.5f}s ({100*(1-b/a):+.1f}% saved)", flush=True)
print("PASS: all 18 incremental Eco waveform and repeatability gates")
