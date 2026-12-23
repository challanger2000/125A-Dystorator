"""Reproducible core parity test; requires C++17 compiler and Python 3, no third-party modules.
Check out the frozen baseline separately and pass its Source directory.
Optional --di-dir contains private oversampled-f64 mono RAWs guitar1-4.raw,
guitar1-8.raw, guitar2-4.raw, guitar2-8.raw, at least 0.75 seconds each.
Never put user recordings or generated raw renders in the repository.
"""
import argparse
import array
import math
from pathlib import Path
import subprocess
import tempfile

def read_raw(path):
    a = array.array("d")
    a.frombytes(path.read_bytes())
    return a

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--reference", type=Path, required=True, help="frozen upstream Source directory")
    parser.add_argument("--candidate", type=Path, default=Path(__file__).resolve().parents[1] / "Source")
    parser.add_argument("--compiler", default="g++")
    parser.add_argument("--di-dir", type=Path)
    args = parser.parse_args()
    probe = Path(__file__).with_name("parity_probe.cpp").resolve()
    with tempfile.TemporaryDirectory() as d:
        tmp = Path(d)
        programs = {}
        for label, src, options in [
            ("original", args.reference, []),
            ("optimized", args.candidate, []),
            ("exact_power", args.candidate, ["-DDYSTORATOR_REFERENCE_POWER=1"]),
        ]:
            exe = tmp / (label + ".exe")
            subprocess.run([args.compiler, "-std=c++17", "-O3", "-DNDEBUG", "-ffp-contract=off",
                            *options, "-I", str(src), str(probe), "-o", str(exe)], check=True)
            programs[label] = exe
        for factor in (4, 8):
            for case in range(6):
                renders = {}
                for label, exe in programs.items():
                    raw = tmp / (label + ".raw")
                    cmd = [str(exe), str(raw), str(factor), str(case)]
                    if args.di_dir and case:
                        cmd.append(str(args.di_dir / f"guitar{1+case%2}-{factor}.raw"))
                    subprocess.run(cmd, check=True)
                    renders[label] = raw.read_bytes()
                if renders["exact_power"] != renders["original"]:
                    raise ValueError(f"{factor=} {case=}: solver-only output is not bit-identical")
                a = array.array("d"); a.frombytes(renders["original"])
                b = array.array("d"); b.frombytes(renders["optimized"])
                assert len(a) == len(b) == int(44100*factor*0.75)
                peak = max(abs(x-y) for x,y in zip(a,b))
                residual = math.sqrt(sum((x-y)**2 for x,y in zip(a,b))/max(1e-300,sum(x*x for x in a)))
                db = 20*math.log10(max(1e-300,residual))
                print(f"{factor=} {case=} solver exact; combined peak residual {peak:.3g}, RMS relative {db:.1f} dB")
                if not (math.isfinite(peak) and peak<1e-7 and db<-160):
                    raise ValueError("precision gate failed")

if __name__ == "__main__":
    main()
