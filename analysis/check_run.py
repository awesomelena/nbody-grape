import argparse
import csv
import sys

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("csv")
    ap.add_argument("--max-de", type=float, default=1e-5, help="max allowed |dE/E0|")
    a = ap.parse_args()

    with open(a.csv) as f:
        header = [l.strip() for l in f if l.startswith("#")]
    with open(a.csv) as f:
        rows = list(csv.DictReader(l for l in f if not l.startswith("#")))
    if not rows:
        print("fail: there are no lines in CSV (integ_run doesn't work?)")
        return 1

    last = rows[-1]
    de = max(abs(float(r["dE_rel"])) for r in rows)
    blocks, nforce, ndtmin = int(last["n_blocks"]), int(last["n_force"]), int(last["n_dtmin"])
    print("\n".join(header))
    print(f"t_end        = {float(last['t']):g}  ({len(rows)} output moments)")
    print(f"max |dE/E0|   = {de:.3e}   (threshold {a.max_de:.0e})")
    print(f"blocks        = {blocks},  bodies computed = {nforce},  avg N_act = {nforce / max(blocks, 1):.1f}")
    print(f"r10/r50/r90   = {last['r10']} / {last['r50']} / {last['r90']},  r_c = {last['rc']}")
    ok = True
    if de > a.max_de:
        print("fail: energy error is above the threshold")
        ok = False
    if ndtmin:
        print(f"warning: requested step size is {ndtmin} times smaller than dt_min (close encounters? too little eps?)")
        ok = False
    print("ok" if ok else "not ok")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())