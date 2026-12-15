"""Print field offsets of real structs on the GameCube (powerpc-eabi) and the 64-bit port,
to fix local struct copies that pad up to a field.

usage: python -P real_offsets.py TYPE [TYPE...]     (types from the HSD / game headers)
"""
import sys
from pathlib import Path

import clang.cindex as ci

HEADERS = ["jobj.h", "joint.h", "dobj.h", "pobj.h", "mobj.h", "tobj.h", "aobj.h", "fobj.h", "robj.h", "lobj.h",
           "cobj.h", "fog.h", "wobj.h", "class.h", "object.h", "model_archive.h", "archive.h"]


def layouts(repo, target):
    src = "\n".join(f'#include "{h}"' for h in HEADERS if (repo / "include" / h).exists())
    tu = ci.Index.create().parse("x.c", args=[f"--target={target}", "-nostdinc", "-w", "-x", "c", "-std=gnu11",
                                              f"-I{repo}/include", "-ffreestanding"], unsaved_files=[("x.c", src)])
    types = {}

    def walk(n):
        for c in n.get_children():
            if c.kind == ci.CursorKind.TYPEDEF_DECL:
                types.setdefault(c.spelling, c.underlying_typedef_type.get_canonical())
            elif c.kind == ci.CursorKind.STRUCT_DECL and c.is_definition() and c.spelling:
                types.setdefault(c.spelling, c.type)
    walk(tu.cursor)
    return types


def flat(t, base=0, prefix=""):
    for f in t.get_fields():
        off = base + f.get_field_offsetof() // 8
        ft = f.type.get_canonical()
        name = prefix + f.spelling
        if ft.kind == ci.TypeKind.RECORD and f.spelling in ("parent", "head", "object", "obj"):
            yield from flat(ft, off, name + ".")
        else:
            yield name, off, ft.get_size()


def main():
    repo = Path(__file__).resolve().parents[2]
    a = layouts(repo, "powerpc-unknown-eabi")
    b = layouts(repo, "x86_64-w64-windows-gnu")
    for t in sys.argv[1:]:
        if t not in a:
            print(f"?? {t}")
            continue
        print(f"{t}: 0x{a[t].get_size():X} -> 0x{b[t].get_size():X}")
        for (n, o32, s32), (_, o64, _s) in zip(flat(a[t]), flat(b[t])):
            print(f"   0x{o32:04X} -> 0x{o64:04X}  {n} ({s32})")


if __name__ == "__main__":
    main()
