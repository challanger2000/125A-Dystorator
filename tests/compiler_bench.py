"""Isolated Windows compiler experiment; no product or user audio."""
from pathlib import Path
import hashlib, os, re, statistics, subprocess, sys, tempfile
root=Path(sys.argv[1]).resolve()
names=['parity_probe','compiler_precise','compiler_ltcg','compiler_precise_ltcg']
if (root/'compiler_pgo.ready').exists():names.append('compiler_pgo')
with tempfile.TemporaryDirectory() as td:
    raw=Path(td)/'out.raw'
    parity={n:True for n in names}
    for eco in (True,False):
        env=os.environ.copy()
        env.pop('DYSTORATOR_ECO_MODEL',None)
        if eco:env['DYSTORATOR_ECO_MODEL']='1'
        for fac in (2,4,8):
            totals={n:0. for n in names}
            for case in range(6):
                times={n:[] for n in names}
                hashes={}
                for rep in range(3):
                    order=names[rep:]+names[:rep]
                    for n in order:
                        r=subprocess.check_output([str(root/(n+'.exe')),str(raw),str(fac),str(case)],text=True,env=env)
                        t=float(re.search(r'cpu=([0-9.]+)',r).group(1))
                        d=raw.read_bytes();assert len(d)==int(44100*fac*.75)*8
                        h=hashlib.sha256(d).hexdigest()
                        if n in hashes and hashes[n]!=h:parity[n]=False
                        hashes[n]=h;times[n].append(t)
                for n in names:
                    totals[n]+=statistics.median(times[n])
                    if hashes[n]!=hashes[names[0]]:parity[n]=False
                print('Eco' if eco else 'Emulation',fac,case,[(n,statistics.median(times[n]),hashes[n]==hashes[names[0]]) for n in names],flush=True)
            print('TOTAL','Eco' if eco else 'Emulation',fac,[(n,totals[n],100*(1-totals[n]/totals[names[0]])) for n in names],flush=True)
    print('BIT PARITY',parity,flush=True)
