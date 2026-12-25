import sys
from math import isqrt
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tb" / "common"))
import formats as F

TAB_FRAC = 22
D_BITS = 13


def g(p, k):
    # round(2^22 / sqrt(2^p * (1 + k/512))), only integers
    num = 1 << (2 * TAB_FRAC + 2 + F.RSQRT_INDEX_BITS)
    den = ((1 << F.RSQRT_INDEX_BITS) + k) << p
    return (isqrt(num // den) + 1) // 2


def table_entries():
    out = []
    for p in (0, 1):
        for k in range(1 << F.RSQRT_INDEX_BITS):
            out.append((g(p, k), g(p, k) - g(p, k + 1)))   # (y0, d)
    return out


def write(path, text):
    if not path.exists() or path.read_text() != text:
        path.write_text(text)
        print(f"gen: {path.relative_to(ROOT)}")


def main():
    entries = table_entries()
    assert len(entries) == F.RSQRT_ENTRIES
    assert all(0 <= d < (1 << D_BITS) for _, d in entries)

    n = len(entries)
    y0 = ", ".join(str(y) for y, _ in entries)
    d = ", ".join(str(d) for _, d in entries)
    write(ROOT / "model/include/rsqrt_table.h",
          "#ifndef RSQRT_TABLE_H\n#define RSQRT_TABLE_H\n#include <stdint.h>\n\n"
          f"#define RSQRT_TAB_FRAC {TAB_FRAC}\n"
          f"static const uint32_t rsqrt_y0[{n}] = {{ {y0} }};\n"
          f"static const uint32_t rsqrt_d[{n}] = {{ {d} }};\n\n#endif\n")
    write(ROOT / "rtl/arith/rsqrt_table.mem",
          "".join(f"{(y << D_BITS) | d:09x}\n" for y, d in entries))


if __name__ == "__main__":
    main()