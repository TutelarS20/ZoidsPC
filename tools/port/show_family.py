"""Show a family's fields next to the binary evidence, for an offset window.

usage: python -P show_family.py LAYOUT_DIR Name1,Name2:0xSIZE EVIDENCE_JSON [0xFROM 0xTO]
"""
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from layoutlib import load_views  # noqa: E402


def main():
    root, fam, evp = sys.argv[1], sys.argv[2], sys.argv[3]
    lo = int(sys.argv[4], 0) if len(sys.argv) > 4 else 0
    hi = int(sys.argv[5], 0) if len(sys.argv) > 5 else 1 << 30
    names, size = fam.split(":")
    rows = {r["offset"]: r for r in json.loads(Path(evp).read_text(encoding="utf-8"))}
    for v in load_views(root, set(names.split(",")), int(size, 0)):
        print(f"-- {v[0]} {v[1]}")
        for o, t, n in v[4]:
            if lo <= o < hi:
                print(f"   0x{o:04X}  {t} {n}")
    print("-- evidence")
    for o in sorted(rows):
        if lo <= o < hi:
            r = rows[o]
            print(f"   0x{o:04X}  {r['class']:8} {r['evidence']}  e.g. {sorted({f for v in r['examples'].values() for f in v})[:3]}")


if __name__ == "__main__":
    main()
