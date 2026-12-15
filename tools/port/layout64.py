"""Compute one 32-bit -> 64-bit offset map per struct family and regenerate every
definition of the family from it, so all per-file views agree on the 64-bit layout.

A family is every definition of the given struct names with a given 32-bit size.
Pointer slots come from (a) pointer fields declared in any view, (b) pointers inside
embedded struct fields (recursively, per array element) and (c) binary evidence
(ptr_fields.py JSON). Each pointer grows from 4 to 8 bytes and is 8-aligned; every
other byte keeps its size. 4-byte fields stay 4-aligned because offsets only ever
shift by multiples of 4.

usage:
  python -P layout64.py report --layouts DIR --family ZoidState,ZoidStateV2:0x1F98 \
      [--evidence zoidstate_ptrs.json]
"""
import argparse
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from layoutlib import load_views, is_pointer_type  # noqa: E402

SCALARS = {"u8": 1, "s8": 1, "char": 1, "unsigned char": 1, "signed char": 1, "bool": 1, "BOOL": 4,
           "u16": 2, "s16": 2, "short": 2, "unsigned short": 2,
           "u32": 4, "s32": 4, "int": 4, "unsigned int": 4, "long": 4, "unsigned long": 4, "f32": 4, "float": 4,
           "f64": 8, "double": 8, "u64": 8, "s64": 8, "long long": 8, "unsigned long long": 8,
           "GXColor": 4, "Vec": 12, "Vec3": 12, "Mtx": 48}
ALIGN8_SCALARS = {"f64", "double", "u64", "s64", "long long", "unsigned long long"}


def split_type(t):
    """'HSD_JObj *[8]' -> ('HSD_JObj *', [8]); 'u8[8][160]' -> ('u8', [8, 160])."""
    dims = [int(d, 0) for d in re.findall(r"\[(\w+)\]", t)]
    base = re.sub(r"\[\w+\]", "", t).strip()
    return base, dims


def count(dims):
    n = 1
    for d in dims:
        n *= d
    return n


class Family:
    def __init__(self, names, size32):
        self.names, self.size32 = names, size32
        self.views = []
        self.ptrs = set()       # 32-bit offsets of 4-byte pointer slots
        self.anchors = set()    # offsets that must be 8-aligned (8-byte scalars, embedded 8-aligned structs)
        self.embeds = {}        # offset -> (Family, count)
        self.map = None
        self.size64 = None
        self.align64 = 4
        self.problems = []

    @property
    def key(self):
        return f"{'/'.join(sorted(self.names))}:0x{self.size32:X}"


class Solver:
    def __init__(self, layouts):
        self.layouts = layouts
        self.families = {}  # (name, size32) -> Family

    def family_for(self, name, size32):
        k = (name, size32)
        if k not in self.families:
            fam = Family({name}, size32)
            fam.views = load_views(self.layouts, {name}, size32)
            self.families[k] = fam
        return self.families[k]

    def add_family(self, names, size32):
        fam = Family(set(names), size32)
        fam.views = load_views(self.layouts, set(names), size32)
        for n in names:
            self.families[(n, size32)] = fam
        return fam

    def add_array_embed(self, fam, spec):
        """spec 'Name:0xSIZE@0xOFF*COUNT/0xSTRIDE': COUNT copies of family Name placed every STRIDE bytes."""
        m = re.match(r"(\w+):(0x[0-9A-Fa-f]+|\d+)@(0x[0-9A-Fa-f]+|\d+)\*(\d+)/(0x[0-9A-Fa-f]+|\d+)$", spec)
        if not m:
            raise SystemExit(f"bad --embed spec: {spec}")
        name, size, off, n, stride = m.group(1), int(m.group(2), 0), int(m.group(3), 0), int(m.group(4)), int(m.group(5), 0)
        sub = self.family_for(name, size)
        if not sub.views:
            raise SystemExit(f"--embed: no layout dump for {name} (0x{size:X})")
        self.resolve(sub)
        if sub.align64 == 8 and off + n * stride < fam.size32:
            fam.anchors.add(off + n * stride)
        for i in range(n):
            b = off + i * stride
            fam.ptrs.update(b + p for p in sub.ptrs)
            fam.anchors.update(b + a for a in sub.anchors)
            if sub.align64 == 8:
                fam.anchors.add(b)

    def resolve(self, fam, stack=()):
        if fam.map is not None:
            return
        if fam in stack:
            fam.problems.append("recursive embedding")
            return
        for src, sname, sz, al, fields in fam.views:
            for off, t, name in fields:
                base, dims = split_type(t)
                n = count(dims)
                if t.startswith(("union", "struct (unnamed", "struct (anonymous", "union (")):
                    fam.problems.append(f"{src}: unsupported member '{t} {name}' @0x{off:X}")
                    continue
                if "(*)" in t or "(" in base:
                    fam.ptrs.add(off)  # function pointer (single)
                    continue
                if is_pointer_type(base):
                    for i in range(n):
                        fam.ptrs.add(off + 4 * i)
                    continue
                b = base.replace("struct ", "").strip()
                if b in SCALARS:
                    if b in ALIGN8_SCALARS:
                        for i in range(n):
                            fam.anchors.add(off + 8 * i)
                    continue
                # embedded struct value: find its family by size from this view's dump
                esize = self.embedded_size(src, b)
                if esize is None:
                    fam.problems.append(f"{src}: unknown size of embedded '{b}' ({name} @0x{off:X})")
                    continue
                sub = self.family_for(b, esize)
                if not sub.views:
                    fam.problems.append(f"{src}: no layout dump for '{b}'")
                    continue
                self.resolve(sub, stack + (fam,))
                fam.embeds.setdefault(off, (sub, n))
                if sub.align64 == 8 and off + n * sub.size32 < fam.size32:
                    # each element is padded to its 64-bit size, so what follows the array starts 8-aligned
                    fam.anchors.add(off + n * sub.size32)
                for i in range(n):
                    base_off = off + i * sub.size32
                    for p in sub.ptrs:
                        fam.ptrs.add(base_off + p)
                    for a in sub.anchors:
                        fam.anchors.add(base_off + a)
                    if sub.align64 == 8:
                        fam.anchors.add(base_off)
        self.build_map(fam)

    def embedded_size(self, src, tname):
        for v in load_views(self.layouts, {tname}):
            if v[0] == src:
                return v[2]
        return None

    def build_map(self, fam):
        m = [0] * (fam.size32 + 1)
        pos = 0
        o = 0
        bad = sorted(p for p in fam.ptrs if p % 4)
        if bad:
            fam.problems.append("unaligned pointer offsets: " + ", ".join(f"0x{p:X}" for p in bad))
        while o < fam.size32:
            if o in fam.ptrs:
                pos = (pos + 7) & ~7
                for k in range(4):
                    m[o + k] = pos + k  # interior bytes map into the low half
                pos += 8
                o += 4
                fam.align64 = 8
                continue
            if o in fam.anchors:
                pos = (pos + 7) & ~7
                fam.align64 = 8
            m[o] = pos
            pos += 1
            o += 1
        size64 = (pos + fam.align64 - 1) & ~(fam.align64 - 1)
        m[fam.size32] = size64
        fam.map, fam.size64 = m, size64
        # embedded families must keep their own internal map
        for off, (sub, n) in fam.embeds.items():
            for i in range(n):
                b = off + i * sub.size32
                for k in range(sub.size32):
                    if m[b + k] - m[b] != sub.map[k]:
                        fam.problems.append(f"embedded {sub.key} #{i} @0x{b:X} breaks its map at +0x{k:X}")
                        break

    def report(self, fam):
        print(f"{fam.key}: views={len(fam.views)} size64=0x{fam.size64:X} align64={fam.align64} "
              f"ptr_slots={len(fam.ptrs)} anchors={len(fam.anchors)}")
        for p in fam.problems[:20]:
            print("   !", p)


# ptr_fields evidence: these classes become pointer slots
def apply_evidence(fam, path):
    rows = json.loads(Path(path).read_text(encoding="utf-8"))
    added = []
    for r in rows:
        ev = r["evidence"]
        ptrish = ev.get("ptr_deref", 0) + ev.get("arg_ptr", 0) + ev.get("ptr_store", 0)
        if r["class"] == "pointer" or (r["class"] == "CONFLICT" and not ev.get("float") and ptrish >= 10 * (ev.get("arg_int", 0) + ev.get("int_math", 0) + 1) / 10):
            if r["offset"] not in fam.ptrs:
                added.append(r["offset"])
            fam.ptrs.add(r["offset"])
    return added


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("mode", choices=["report"])
    ap.add_argument("--layouts", required=True)
    ap.add_argument("--family", required=True, help="Name1,Name2:0xSIZE")
    ap.add_argument("--evidence")
    args = ap.parse_args()
    names, size = args.family.split(":")
    s = Solver(args.layouts)
    fam = s.add_family(names.split(","), int(size, 0))
    if args.evidence:
        # evidence must be in before the map is built
        added = apply_evidence(fam, args.evidence)
        print(f"binary evidence: {len(added)} pointer slots")
    s.resolve(fam)
    for f in {id(f): f for f in s.families.values()}.values():
        if f is not fam:
            s.report(f)
    s.report(fam)


if __name__ == "__main__":
    main()
