import argparse
import csv
import matplotlib.pyplot as plt

def load(path):
    rows = list(csv.DictReader(l for l in open(path) if not l.startswith("#")))
    col = lambda k: [float(r[k]) for r in rows]
    return {k: col(k) for k in ("t", "dE_rel", "r10", "r50", "r90")}

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="+")
    ap.add_argument("-o", "--out", default="energy.png")
    a = ap.parse_args()

    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(8, 7), sharex=True)
    for p in a.files:
        d = load(p)
        ax1.semilogy(d["t"], [max(abs(x), 1e-16) for x in d["dE_rel"]], label=p)
        for k, ls in (("r10", ":"), ("r50", "-"), ("r90", "--")):
            ax2.semilogy(d["t"], d[k], ls, label=f"{p} {k}")
    ax1.set_ylabel("|dE / E0|")
    ax2.set_ylabel("Lagrangian radii")
    ax2.set_xlabel("t [N-body units]")
    ax1.legend(fontsize=8)
    ax2.legend(fontsize=7, ncol=2)
    fig.tight_layout()
    fig.savefig(a.out, dpi=150)
    print(f"written: {a.out}")

if __name__ == "__main__":
    main()