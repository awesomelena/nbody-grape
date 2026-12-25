import argparse
import csv
import itertools
import os
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NBODY = ROOT / "ref" / "nbody"
OUT = ROOT / "runs" / "dse"


def rng(spec):
    a, _, b = spec.partition("-")
    return list(range(int(a), int(b or a) + 1))


def run(n, tend, seed, backend, env_extra, out_csv):
    env = dict(os.environ, **{k: str(v) for k, v in env_extra.items()})
    cmd = [str(NBODY), "--n", str(n), "--seed", str(seed), "--tend", str(tend),
           "--backend", backend, "--out", str(out_csv)]
    subprocess.run(cmd, check=True, env=env)


def last_row(path):
    rows = [r for r in csv.DictReader(l for l in open(path) if not l.startswith("#"))]
    return rows[-1] if rows else None


def dsp_estimate(man_bits):
    sig = man_bits + 1
    per_mul = 1 if sig <= 17 else 2
    n_mul = 20                      # todo
    return n_mul * per_mul + 1      


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--n", type=int, default=512)
    ap.add_argument("--tend", type=float, default=2.0)
    ap.add_argument("--seeds", default="1-4")
    ap.add_argument("--man", default="12,14,16,18,20,23")
    ap.add_argument("--idx", default="9")
    a = ap.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    seeds = rng(a.seeds)

    with open(OUT / "sweep.csv", "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["backend", "man_bits", "index_bits", "seed", "dE_rel", "r10", "r50", "dsp_per_chain", "n_blocks", "n_force"])
        for s in seeds:                                     # reference
            p = OUT / f"ref_s{s}.csv"
            run(a.n, a.tend, s, "ref", {}, p)
            r = last_row(p)
            w.writerow(["ref", "", "", s, r and r["dE_rel"], r and r["r10"], r and r["r50"], "", r and r["n_blocks"], r and r["n_force"]])
        for m, ib, s in itertools.product(map(int, a.man.split(",")), map(int, a.idx.split(",")), seeds):
            p = OUT / f"model_m{m}_i{ib}_s{s}.csv"
            run(a.n, a.tend, s, "model", {"NBM_MAN_BITS": m, "NBM_RSQRT_INDEX_BITS": ib}, p)
            r = last_row(p)
            w.writerow(["model", m, ib, s, r and r["dE_rel"], r and r["r10"], r and r["r50"], dsp_estimate(m), r and r["n_blocks"], r and r["n_force"]])
    print(f"zapisano: {OUT / 'sweep.csv'}")
    # todo


if __name__ == "__main__":
    main()