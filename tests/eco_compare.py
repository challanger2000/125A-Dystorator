"""Same executable, separate per-instance circuit modes; native internal-rate comparison."""
import array
import math
import os
import re
import statistics
import subprocess
import sys
import tempfile
from pathlib import Path

exe = Path(sys.argv[1]).resolve()

def render(path, factor, case, eco):
    env = os.environ.copy()
    env.pop("DYSTORATOR_ECO_MODEL", None)
    if eco:
        env["DYSTORATOR_ECO_MODEL"] = "1"
    log = subprocess.check_output([str(exe), str(path), str(factor), str(case)], text=True, env=env)
    cpu = float(re.search(r"cpu=([0-9.]+)", log).group(1))
    data = array.array("d")
    data.frombytes(path.read_bytes())
    assert len(data) == int(44100 * factor * 0.75) and all(map(math.isfinite, data))
    return data, cpu

with tempfile.TemporaryDirectory() as tmp:
    for factor in (2, 4, 8):
        totals = [0.0, 0.0]
        for case in range(6):
            times = [[], []]
            oracle = [None, None]
            for rep in range(2):
                for i in ([0, 1] if rep == 0 else [1, 0]):
                    data, cpu = render(Path(tmp)/f"{i}.raw", factor, case, bool(i))
                    times[i].append(cpu)
                    if oracle[i] is None:
                        oracle[i] = data
                    else:
                        assert data.tobytes() == oracle[i].tobytes(), "Mode not deterministic"
            full, eco = oracle
            sig = math.fsum(x*x for x in full)
            err = math.fsum((x-y)**2 for x, y in zip(eco, full))
            peak = max(abs(x-y) for x, y in zip(eco, full))
            residual = 10*math.log10(max(err, 1e-300)/max(sig, 1e-300))
            level = 10*math.log10(max(math.fsum(x*x for x in eco),1e-300)/max(sig,1e-300))
            assert residual < -40 and peak < .03 and abs(level) < .1, (factor,case,residual,peak,level)
            a,b = map(statistics.median,times)
            totals[0]+=a; totals[1]+=b
            print(f"{factor}x case {case}: residual {residual:.2f} dB; peak diff {peak:.6f}; level {level:+.4f} dB; CPU {a:.5f}->{b:.5f}s", flush=True)
        a,b = totals
        print(f"{factor}x total: CPU {a:.4f}->{b:.4f}s ({100*(1-b/a):+.1f}% saved); native circuit only",flush=True)
print("PASS: Eco deviation and deterministic repeat gates")
