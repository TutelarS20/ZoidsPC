"""Build the byte-swap layout of a game data table loaded whole from a file into a global
array (Tea_partsdat <- etc/n_Parts.dat, ...).

Every declaration of the global in the sources may use a different struct ("views"). Each
view is laid out with libclang for the GameCube (powerpc-eabi) and flattened to scalar
leaves; the leaves of all views are merged per byte offset within one record:
  - 1-byte leaves (char arrays, u8/s8) need no swap
  - 2/4-byte leaves are swapped as such; f32 is swapped like s32
  - two views giving one byte different widths is reported as a conflict
Bytes no view covers but that are non-zero in the data file are listed with sample values
so the remaining fields can be decided.

usage: python -P table_schema.py GLOBAL DATAFILE [--c NAME]
  --c NAME   print a C table "static const RawField NAME[]" of {offset, width, count} runs
"""
import argparse
import re
import struct
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import clang.cindex as ci

REPO = Path(__file__).resolve().parents[2]


SCALARS = {"s8", "u8", "s16", "u16", "s32", "u32", "f32", "char", "short", "int", "long"}


def views(name):
    """(file, type spelling) of each declaration of the global NAME"""
    pat = re.compile(r"^\s*(?:extern\s+)?(?:struct\s+)?(\w+)\s+" + re.escape(name) + r"\s*\[", re.M)
    out = []
    for p in list((REPO / "src").rglob("*.c*")) + list((REPO / "include").rglob("*.h")):
        if p.suffix not in (".c", ".cpp", ".h"):
            continue
        t = p.read_bytes().decode("latin-1")
        for m in pat.finditer(t):
            # storage declared as a plain scalar array (ttl_main.cpp: s16 Tea_effectdat[1781])
            # says nothing about the record: its first element would claim offset 0, which is
            # the record's name in n_Effect.dat / n_Bullet.dat
            if m.group(1) in SCALARS:
                continue
            out.append((p, m.group(1)))
    return out


def leaves(path, type_name):
    lang = ["-x", "c++", "-std=gnu++14"] if path.suffix == ".cpp" else ["-x", "c", "-std=gnu11"]
    args = ["--target=powerpc-unknown-eabi", "-nostdinc", "-w", "-fsigned-char", "-ffreestanding",
            "-I", str(REPO / "include"), "-I", str(path.parent), *lang]
    if path.suffix == ".h":
        tu = ci.Index.create().parse("x.c", args=args[:-3] + ["-x", "c", "-std=gnu11"],
                                     unsaved_files=[("x.c", f'#include "{path.name}"\n')])
    else:
        tu = ci.Index.create().parse(str(path), args=args)
    found = None

    def walk(n):
        nonlocal found
        for c in n.get_children():
            if found:
                return
            if c.kind == ci.CursorKind.TYPEDEF_DECL and c.spelling == type_name:
                found = c.underlying_typedef_type.get_canonical()
            elif c.kind in (ci.CursorKind.STRUCT_DECL,) and c.spelling == type_name and c.is_definition():
                found = c.type
            elif c.kind in (ci.CursorKind.NAMESPACE, ci.CursorKind.LINKAGE_SPEC, ci.CursorKind.UNEXPOSED_DECL):
                walk(c)
    walk(tu.cursor)
    if found is None:
        return None, []
    out = []

    def flat(t, base):
        t = t.get_canonical()
        if t.kind == ci.TypeKind.RECORD:
            for f in t.get_fields():
                if f.spelling.startswith("pad"):  # unknown bytes: reported as uncovered
                    continue
                flat(f.type, base + f.get_field_offsetof() // 8)
        elif t.kind == ci.TypeKind.CONSTANTARRAY:
            e = t.element_type.get_canonical()
            es = e.get_size()
            for i in range(t.element_count):
                flat(e, base + i * es)
        else:
            kind = "ptr" if t.kind == ci.TypeKind.POINTER else ("f" if t.kind in (ci.TypeKind.FLOAT, ci.TypeKind.DOUBLE) else "i")
            out.append((base, t.get_size(), kind))
    flat(found, 0)
    return found.get_size(), out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("name")
    ap.add_argument("data")
    ap.add_argument("--c")
    a = ap.parse_args()
    vs = views(a.name)
    with ThreadPoolExecutor(8) as ex:
        res = list(ex.map(lambda v: (v, leaves(*v)), vs))
    sizes = {}
    width = {}   # offset -> (width, source)
    conflicts = []
    covered = set()
    for (path, tname), (size, lv) in res:
        src = f"{path.relative_to(REPO)}:{tname}"
        if size is None:
            print(f"   (no definition of {tname} in {src})")
            continue
        sizes[src] = size
        for off, w, kind in lv:
            if kind == "ptr":
                conflicts.append(f"pointer at 0x{off:X} in {src}")
            if w > 1:
                for b in range(off, off + w):
                    if b in covered and width.get(off, (w,))[0] != w and off not in width:
                        conflicts.append(f"0x{off:X} w{w} in {src} overlaps another field")
                if off in width and width[off][0] != w:
                    conflicts.append(f"0x{off:X}: w{width[off][0]} ({width[off][1]}) vs w{w} ({src})")
                width.setdefault(off, (w, src))
            covered.update(range(off, off + w))
    rec = max(sizes.values()) if sizes else 0
    print(f"{a.name}: views " + ", ".join(f"{s} (0x{z:X})" for s, z in sizes.items()))
    data = Path(a.data).read_bytes()
    nrec = len(data) // rec if rec else 0
    print(f"data {len(data)} bytes = {nrec} records of 0x{rec:X} + {len(data) - nrec * rec}")
    for c in sorted(set(conflicts)):
        print("CONFLICT", c)
    # multi-byte cover overlaps between widths
    owner = {}
    for off, (w, src) in sorted(width.items()):
        for b in range(off, off + w):
            if b in owner and owner[b] != off:
                print(f"CONFLICT 0x{off:X} w{w} ({src}) overlaps field at 0x{owner[b]:X} w{width[owner[b]][0]}")
            owner[b] = off
    # uncovered non-zero bytes
    unc = [b for b in range(rec) if b not in covered]
    runs = []
    for b in unc:
        if any(data[r * rec + b] for r in range(nrec)):
            if runs and runs[-1][1] == b:
                runs[-1][1] = b + 1
            else:
                runs.append([b, b + 1])
    for s, e in runs:
        samples = sorted({data[r * rec + s: r * rec + e].hex() for r in range(nrec)} - {"00" * (e - s)})[:4]
        print(f"uncovered non-zero 0x{s:X}-0x{e - 1:X}: {' '.join(samples)}")
    if a.c:
        items = sorted((o, w) for o, (w, _) in width.items())
        merged = []
        for o, w in items:
            if merged and merged[-1][1] == w and merged[-1][0] + merged[-1][1] * merged[-1][2] == o:
                merged[-1][2] += 1
            else:
                merged.append([o, w, 1])
        print(f"static const RawField {a.c}[] = {{ /* record 0x{rec:X} */")
        line = "   "
        for o, w, n in merged:
            item = f" {{0x{o:X}, {w}, {n}}},"
            if len(line) + len(item) > 100:
                print(line)
                line = "   "
            line += item
        print(line)
        print("};")


if __name__ == "__main__":
    main()
