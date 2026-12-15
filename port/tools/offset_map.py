"""Translate GameCube byte offsets inside a struct to the field there and its 64-bit offset.
For raw accesses like *(HSD_JObj **)((u8 *)zoid + 0x1260).

usage: python -P offset_map.py SOURCE_FILE TYPE OFFSET [OFFSET...]

The GameCube layout comes from the pristine tree (--orig, default port-work/orig), since the
port's sources carry 64-bit paddings; fields are matched by name.
"""
import sys
from pathlib import Path

import clang.cindex as ci

REPO = Path(__file__).resolve().parents[2]
ORIG = REPO.parent / "port-work" / "orig"


def find(path, type_name, target, repo=REPO):
    lang = ["-x", "c++", "-std=gnu++14"] if path.suffix == ".cpp" else ["-x", "c", "-std=gnu11"]
    args = [f"--target={target}", "-nostdinc", "-w", "-fsigned-char", "-ffreestanding", "-I", str(repo / "include"),
            "-I", str(path.parent), *lang]
    if "x86_64" in target:
        args += ["-include", str(REPO / "include/pc_compat.h")]
    tu = ci.Index.create().parse(str(path), args=args)
    res = None

    def walk(n):
        nonlocal res
        for c in n.get_children():
            if res:
                return
            if c.kind == ci.CursorKind.TYPEDEF_DECL and c.spelling == type_name:
                res = c.underlying_typedef_type.get_canonical()
            elif c.kind == ci.CursorKind.STRUCT_DECL and c.spelling == type_name and c.is_definition():
                res = c.type
            elif c.kind in (ci.CursorKind.NAMESPACE, ci.CursorKind.LINKAGE_SPEC, ci.CursorKind.UNEXPOSED_DECL):
                walk(c)
    walk(tu.cursor)
    return res


def flat(t, base=0, name=""):
    """yields (offset, size, path) for scalar leaves; arrays expanded"""
    t = t.get_canonical()
    if t.kind == ci.TypeKind.RECORD:
        for f in t.get_fields():
            yield from flat(f.type, base + f.get_field_offsetof() // 8, f"{name}.{f.spelling}" if name else f.spelling)
    elif t.kind == ci.TypeKind.CONSTANTARRAY:
        e = t.element_type.get_canonical()
        for i in range(t.element_count):
            yield from flat(e, base + i * e.get_size(), f"{name}[{i}]")
    else:
        yield base, t.get_size(), name


def main():
    path = (REPO / sys.argv[1]).resolve()
    tname = sys.argv[2]
    a = find(ORIG / sys.argv[1], tname, "powerpc-unknown-eabi", ORIG)
    b = find(path, tname, "x86_64-w64-windows-gnu")
    la = list(flat(a))
    lb = {p: o for o, s, p in flat(b)}
    for s in sys.argv[3:]:
        off = int(s, 0)
        hits = [(o, sz, p) for o, sz, p in la if o <= off < o + sz]
        if not hits:
            print(f"0x{off:X}: (none)")
            continue
        o, sz, p = hits[0]
        inner = off - o
        print(f"0x{off:X}: {p}{f' +{inner}' if inner else ''} (size {sz})  -> 64-bit 0x{lb.get(p, -1) + inner:X}")


if __name__ == "__main__":
    main()
