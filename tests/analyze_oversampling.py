"""Offline alias/inharmonic screening for oversampling_probe raw output.
Requires numpy/scipy (developer tooling). No JUCE/VST3 or in-DAW claim.
The 120 Hz physical supply modulation is included in the conservative
inharmonic-energy indicator; it is NOT automatically counted as aliasing.
"""
import argparse
from pathlib import Path
import numpy as np
from scipy.signal import firwin, kaiserord, resample_poly

BASE = 44100
CASES = [(997,25),(2003,25),(3991,25),(4999,25),(2003,75),(4999,75)]
FACTORS = [1,2,4,8,16]

def filtered(raw, factor):
    # 120 dB Kaiser low pass; passband to 20 kHz and stopband starts
    # at 21.5 kHz, ahead of the target Nyquist. Same physical filter
    # specification at every rate; offline, not the production filter.
    if factor==1:return raw
    rate=BASE*factor
    taps,beta=kaiserord(120.,1500./(rate/2))
    if taps%2==0:taps+=1
    h=firwin(taps,20750.,window=("kaiser",beta),fs=rate)
    y=resample_poly(raw,1,factor,window=h,padtype="line")
    if len(y)!=BASE:raise ValueError(f"expected exactly 1 s; got {len(y)}")
    return y

def spectrum(y):
    return abs(np.fft.rfft(y*np.hanning(len(y))))**2

def make_mask(f0, freqs, supply=False):
    mask=np.zeros(freqs.size,dtype=bool)
    for k in range(1, int(20000//f0)+1):
        for offset in ([0] if not supply else range(-8,9)):
            center=k*f0+120*offset
            mask|=abs(freqs-center)<=3
    return mask

def db(p,ref):
    return 10*np.log10(max(1e-300,float(p))/max(1e-300,float(ref)))

def main():
    a=argparse.ArgumentParser(description=__doc__)
    a.add_argument("directory",type=Path)
    p=a.parse_args().directory
    freqs=np.arange(BASE//2+1)
    band=(freqs>=20)&(freqs<=20000)
    print("Hz / Vpeak | 1x | 2x | 4x | 8x | 16x   (nonharmonic dB relative to in-band total)")
    for f0,amp in CASES:
        powers={}
        for factor in FACTORS:
            y=np.fromfile(p/f"f{factor}-{f0}-{amp}.raw",dtype="<f8")
            if len(y)!=BASE*factor or not np.isfinite(y).all():raise ValueError("invalid render")
            powers[factor]=spectrum(filtered(y,factor))
        keep=band&~make_mask(f0,freqs)
        line=[db(pow[keep].sum(),pow[band].sum()) for pow in powers.values()]
        print(f"{f0:4d} / {amp/100:.2f} | "+" | ".join(f"{n:7.2f}" for n in line))
        # Folded components at high harmonic orders, excluding harmonics and
        # nearby 120-Hz physical supply sidebands. Compare with 16x at same
        # bins. It is an indicator, not an exhaustive alias-power estimator.
        for factor in (1,2,4,8):
            fs=factor*BASE
            mask=np.zeros(freqs.size,dtype=bool)
            for k in range(int(fs/(2*f0))+1,201):
                fold=abs((k*f0+fs/2)%fs-fs/2)
                if 20<=fold<=20000:mask|=abs(freqs-fold)<=2
            mask&=band&~make_mask(f0,freqs,True)
            if np.any(mask):
                x=powers[factor]; r=powers[16]
                print(f"  {factor}x folded-bin indicator {db(x[mask].sum(),x[band].sum()):.2f} dB; same bins at 16x {db(r[mask].sum(),r[band].sum()):.2f} dB")
if __name__=="__main__":main()
