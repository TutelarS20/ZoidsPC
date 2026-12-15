"""List every dumped view of the given struct names: source, 32-bit size, field count,
and the non-scalar member types (embedded structs and pointers).

usage: python -P list_views.py LAYOUT_DIR Name [Name ...]
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from layoutlib import load_views  # noqa: E402

SIMPLE = ("u8", "s8", "u16", "s16", "u32", "s32", "f32", "f64", "char", "int")


def main():
    root, names = sys.argv[1], sys.argv[2:]
    for n in names:
        for src, name, size, align, fields in load_views(root, {n}):
            other = sorted({t for _, t, _ in fields if not t.startswith(SIMPLE)})
            print(f"{n:16} {src:36} 0x{size:X}  fields={len(fields):3}  {', '.join(other)[:100]}")


if __name__ == "__main__":
    main()
