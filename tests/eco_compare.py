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

def decimate(x, factor):
    # Shared 64*factor+1-tap Blackman-windowed sinc at 18 kHz. Zero-phase
    # offline test filter, not the plug-in oversampler. Trim both boundaries.
    half = 32 * factor
    fc = 18000 / (44100 * factor)
    h = []
    for k in range(-half, half+1):
        sinc = 2*fc if k==0 else math.sin(2*math.pi*fc*k)/(math.pi*k)
        h.append(sinc*(.42+.5*math.cos(math.pi*k/half)+.08*math.cos(2*math.pi*k/half)))
    norm = sum(h)
    h = [v/norm for v in h]
    return [sum(c*v for c,v in zip(h,x[j-half:j+half+1])) for j in range(half,len(x)-half,factor)]

def cabinet(x):
    for typ, f, q, gain in [('hp',80,.7,0),('peak',120,1.2,3),('peak',400,1,-3),('peak',2500,1.5,3),('lp',5000,.9,0)]:
        w=2*math.pi*f/44100; a=math.sin(w)/(2*q); c=math.cos(w); A=10**(gain/40)
        if typ=='hp': b=[(1+c)/2,-(1+c),(1+c)/2]; d=[1+a,-2*c,1-a]
        elif typ=='lp': b=[(1-c)/2,1-c,(1-c)/2];d=[1+a,-2*c,1-a]
        else: b=[1+a*A,-2*c,1-a*A];d=[1+a/A,-2*c,1-a/A]
        b0,b1,b2=[v/d[0] for v in b]; a1,a2=d[1]/d[0],d[2]/d[0]
        z1=z2=0.; y=[]
        for v in x:
            t=b0*v+z1;z1=b1*v-a1*t+z2;z2=b2*v-a2*t;y.append(t)
        x=y
    return x

def metrics(full,eco):
    sig=math.fsum(x*x for x in full);err=math.fsum((x-y)**2 for x,y in zip(eco,full))
    peak=max(abs(x-y) for x,y in zip(eco,full))
    residual=10*math.log10(max(err,1e-300)/max(sig,1e-300))
    level=10*math.log10(max(math.fsum(x*x for x in eco),1e-300)/max(sig,1e-300))
    return residual,peak,level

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
            if factor>=4:
                full,eco=full[:-16],eco[16:]
            full,eco=decimate(full,factor),decimate(eco,factor)
            residual,peak,level=metrics(full,eco)
            cr,cp,cl=metrics(cabinet(full),cabinet(eco))
            # The multirate circuit is deliberately less precise above the
            # guitar cabinet band. Keep a separate unfiltered audio gate.
            assert residual < {2:-40,4:-24,8:-35}[factor] and abs(level)<.15 and peak<.09, (factor,case,residual,peak,level)
            assert cr < -40 and cp<.03 and abs(cl)<.10,(factor,case,cr,cp,cl)
            a,b = map(statistics.median,times)
            totals[0]+=a; totals[1]+=b
            print(f"{factor}x case {case}: residual {residual:.2f} dB; peak diff {peak:.6f}; level {level:+.4f} dB; cabinet residual {cr:.2f} dB; cabinet peak {cp:.6f}; CPU {a:.5f}->{b:.5f}s", flush=True)
        a,b = totals
        print(f"{factor}x total: CPU {a:.4f}->{b:.4f}s ({100*(1-b/a):+.1f}% saved); native circuit only",flush=True)
print("PASS: Eco deviation and deterministic repeat gates")
