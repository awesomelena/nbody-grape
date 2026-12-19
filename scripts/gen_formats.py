import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parent.parent
HEADER = "generated from config/formats.yaml (scripts/gen_formats.py)."


def flatten(cfg):
    out = {}
    for sec, fields in cfg.items():
        for key, val in fields.items():
            out[f"{sec}_{key}".upper()] = int(val)
    return out


def derived(c):
    d = {}
    d["SF_BITS"] = 1 + c["SF_EXP_BITS"] + c["SF_MAN_BITS"]
    d["SF_SIG_BITS"] = c["SF_MAN_BITS"] + 1  
    d["RSQRT_INTERP_BITS"] = c["SF_MAN_BITS"] - c["RSQRT_INDEX_BITS"]
    d["RSQRT_ENTRIES"] = 2 << c["RSQRT_INDEX_BITS"] 
    # todo
    return d


def emit_c(c):
    lines = [f"/* {HEADER} */", "#ifndef NBM_FORMATS_H", "#define NBM_FORMATS_H", ""]
    lines += [f"#define NBM_{k} {v}" for k, v in c.items()]
    lines += ["", "#endif", ""]
    return "\n".join(lines)


def emit_sv(c):
    lines = [f"// {HEADER}", "package nbody_formats_pkg;"]
    lines += [f"  localparam int {k} = {v};" for k, v in c.items()]
    lines += ["endpackage", ""]
    return "\n".join(lines)


def emit_py(c):
    lines = [f"# {HEADER}"]
    lines += [f"{k} = {v}" for k, v in c.items()]
    return "\n".join(lines) + "\n"


def main():
    cfg_path = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "config/formats.yaml"
    c = flatten(yaml.safe_load(cfg_path.read_text()))
    c.update(derived(c))
    targets = {
        ROOT / "model/include/nbm_formats.h": emit_c(c),
        ROOT / "rtl/pkg/nbody_formats_pkg.sv": emit_sv(c),
        ROOT / "tb/common/formats.py": emit_py(c),
    }
    for path, text in targets.items():
        path.parent.mkdir(parents=True, exist_ok=True)
        if not path.exists() or path.read_text() != text: 
            path.write_text(text)
            print(f"gen: {path.relative_to(ROOT)}")


if __name__ == "__main__":
    main()