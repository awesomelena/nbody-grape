# todo
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tb" / "common"))
import formats as F 


def table_entries():
    raise NotImplementedError("todo: calculate table")


def main():
    entries = table_entries()
    assert len(entries) == F.RSQRT_ENTRIES
    # todo


if __name__ == "__main__":
    main()