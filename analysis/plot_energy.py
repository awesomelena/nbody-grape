import argparse
import csv
import os
import matplotlib
import matplotlib.pyplot as plt


def setup_style(usetex):
    if usetex:
        matplotlib.rcParams.update({
            "text.usetex": True,
            "font.family": "serif",
        })
    else:
        matplotlib.rcParams.update({
            "font.family": "serif",
            "font.serif": ["cmr10"],
            "mathtext.fontset": "cm",
            "axes.formatter.use_mathtext": True,
            "axes.unicode_minus": False,
        })


def load(path):
    rows = list(csv.DictReader(l for l in open(path) if not l.startswith("#")))
    col = lambda k: [float(r[k]) for r in rows]
    return {k: col(k) for k in ("t", "dE_rel", "r10", "r50", "r90")}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="+")
    ap.add_argument("-o", "--out", default="energy.png")
    ap.add_argument("--usetex", action="store_true")
    a = ap.parse_args()
    setup_style(a.usetex)

    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(8, 7), sharex=True)
    for p in a.files:
        d = load(p)
        name = os.path.splitext(os.path.basename(p))[0].replace("_", "-")
        ax1.semilogy(d["t"], [max(abs(x), 1e-16) for x in d["dE_rel"]], label=name)
        for k, ls in (("r10", ":"), ("r50", "-"), ("r90", "--")):
            ax2.semilogy(d["t"], d[k], ls, label=f"{name}: $r_{{{k[1:]}}}$")
    ax1.set_ylabel(r"$|\Delta E / E_0|$")
    ax2.set_ylabel(r"Lagrangian radii")
    ax2.set_xlabel(r"$t$ [N-body units]")
    ax1.legend(fontsize=8)
    ax2.legend(fontsize=8, ncol=3)
    fig.tight_layout()
    fig.savefig(a.out, dpi=150)
    print(f"written: {a.out}")


if __name__ == "__main__":
    main()