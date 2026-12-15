"""Rewrite every definition of a struct family (and the families it embeds) with a
64-bit-correct body, from the offset map computed by layout64.py.

Fields keep their names, types and order. Explicit `u8 zp_gap_XXXX[n]` members are
inserted where the 64-bit offset map leaves room (pointer growth and alignment), byte
blobs are resized to cover the same bytes in the 64-bit map, and 4-byte integers that
sit in a pointer slot become pointer-sized integers.

usage:
  python -P emit64.py emit   --layouts DIR --family ZoidState,ZoidStateV2:0x1F98 \
      --evidence data/zoidstate_ptrs.json --root REPO [--dry-run]
  python -P emit64.py verify --layouts DIR --layouts64 DIR64 --family ... --evidence ...
"""
import argparse
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from layout64 import Solver, apply_evidence, split_type, count, SCALARS  # noqa: E402
from layoutlib import load_views, is_pointer_type  # noqa: E402

INT4 = {"s32": "__INTPTR_TYPE__", "int": "__INTPTR_TYPE__", "long": "__INTPTR_TYPE__", "BOOL": "__INTPTR_TYPE__",
        "u32": "__UINTPTR_TYPE__", "unsigned int": "__UINTPTR_TYPE__", "unsigned long": "__UINTPTR_TYPE__"}
BYTE = {"u8", "s8", "char", "unsigned char", "signed char"}


def scalar_size(base):
    return SCALARS.get(base.replace("struct ", "").strip())


def declare(t, name, dims_override=None, base_override=None):
    """C declaration for dumped type string t."""
    if "(*" in t:
        return t.replace("(*", f"(*{name}", 1)
    base, dims = split_type(t)
    if base_override:
        base = base_override
    if dims_override is not None:
        dims = dims_override
    sep = "" if base.endswith("*") else " "
    return f"{base}{sep}{name}" + "".join(f"[0x{d:X}]" if d > 9 else f"[{d}]" for d in dims)


class ExtMap:
    """Family offset map extended past the struct end as an array of the struct."""
    def __init__(self, fam):
        self.fam = fam

    def __getitem__(self, o):
        f = self.fam
        k, r = divmod(o, f.size32)
        return k * f.size64 + f.map[r]


def field_decl(fam, solver, m, ptrs, off, t, name, start, problems, where, passive):
    """(declaration, 64-bit size) for one dumped field, or (None, None) with a problem recorded."""
    base, dims = split_type(t)
    n = count(dims)
    if "(*" in t or is_pointer_type(base):
        if passive and not all(off + 4 * i in ptrs for i in range(n)):
            problems.append(f"{where}: pointer {name} @0x{off:X} is not a pointer slot of {fam.key}")
            return None, None
        return declare(t, name) + ";", 8 * n
    b = base.replace("struct ", "").strip()
    es = scalar_size(b)
    if es is None:
        sub = solver.families.get((b, solver_size(solver, fam, b)))
        if sub is None or sub.map is None:
            problems.append(f"{where}: no family for embedded '{b}' ({name})")
            return None, None
        if sub.align64 == 8 and start % 8:
            problems.append(f"{where}: embedded {name} @0x{off:X} would be misaligned in 64-bit")
            return None, None
        return declare(t, name) + ";", n * sub.size64
    length = es * n
    end = off + length
    slots = [p for p in ptrs if off <= p < end]
    if m[end - 1] + 1 - m[off] == length and not slots:
        return declare(t, name) + ";", length
    if b in BYTE:
        if len(dims) == 2:
            a, e = dims
            sizes = {m[off + (i + 1) * e] - m[off + i * e] for i in range(a)}
            if len(sizes) != 1:
                problems.append(f"{where}: {name}[{a}][{e}] elements differ in 64-bit size {sorted(sizes)}")
                return None, None
            e64 = sizes.pop()
            return declare(t, name, [a, e64]) + ";", a * e64
        span = m[end] - m[off]
        if not dims and span != 1:
            problems.append(f"{where}: single byte {name} @0x{off:X} spans {span}")
            return None, None
        return declare(t, name, [span] if dims else None) + ";", span
    if es == 4 and b in INT4 and all(off + 4 * i in ptrs for i in range(n)):
        return declare(t, name, base_override=INT4[b]) + ";", 8 * n
    problems.append(f"{where}: {t} {name} @0x{off:X} covers pointer slots {[hex(s) for s in slots]}")
    return None, None


def gen_body(fam, solver, fields, problems, where, size32=None, passive=False):
    """64-bit body lines for one definition. Passive views (unreliable headers) never fail:
    a field that does not fit the real layout becomes a byte blob over the same bytes."""
    m = ExtMap(fam)
    size32 = size32 or fam.size32
    ptrs = {p + k * fam.size32 for p in fam.ptrs for k in range(size32 // fam.size32 + 1)}
    target = fam.size64 if size32 == fam.size32 else (m[size32] + fam.align64 - 1) & ~(fam.align64 - 1)
    out, cur = [], 0
    for idx, (off, t, name) in enumerate(fields):
        start = m[off]
        if start < cur:
            problems.append(f"{where}: {name} @0x{off:X} overlaps previous field in 64-bit map")
            return None
        before = len(problems)
        line, size = field_decl(fam, solver, m, ptrs, off, t, name, start, problems, where, passive)
        nxt = fields[idx + 1][0] if idx + 1 < len(fields) else size32
        room = (m[nxt] if nxt < size32 else target) - start
        if passive and line is not None and size > room:
            line = None  # its 64-bit type is bigger than the bytes the real layout gives it
        if line is None:
            if not passive:
                return None
            del problems[before:]
            size = room
            line = f"u8 {name}[0x{size:X}]; /* port64: was '{t}', does not fit the real layout */"
        if start > cur:
            out.append(f"u8 zp_gap_{off:04X}[0x{start - cur:X}];")
        out.append(line)
        cur = start + size
    if cur > target:
        problems.append(f"{where}: fields end at 0x{cur:X} past size64 0x{target:X}")
        return None
    if cur < target:
        out.append(f"u8 zp_gap_end[0x{target - cur:X}];")
    return out


def keep_struct_keyword(body, original):
    """clang dumps print C++ pointer types without 'struct'; put it back where the original
    definition had it, since 'struct X *' also declares X when X is not declared yet."""
    tagged = set(re.findall(r"\bstruct\s+(\w+)\s*\*", original))
    out = []
    for line in body:
        mm = re.match(r"(\w+)(\s*\*)", line)
        if mm and mm.group(1) in tagged:
            line = "struct " + line
        out.append(line)
    return out


def solver_size(solver, fam, name):
    for (n, sz), f in solver.families.items():
        if n == name and f is not fam:
            return sz
    return None


# ------------------------------------------------------------- source rewriting
def find_sites(root, name):
    """Yield (path, open_brace_index, close_brace_index) of each definition of `name`."""
    pat_tail = re.compile(r"\}\s*" + re.escape(name) + r"\s*;")
    pat_head = re.compile(r"\bstruct\s+" + re.escape(name) + r"\s*\{")
    for path in list((root / "src").rglob("*")) + list((root / "include").rglob("*")):
        if path.suffix not in (".c", ".cpp", ".h") or "sdk" in path.relative_to(root).parts:
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        found = set()
        for mm in pat_head.finditer(text):
            o = mm.end() - 1
            c = match_brace(text, o)
            if c:
                found.add((o, c))
        for mm in pat_tail.finditer(text):
            c = mm.start()
            o = match_brace_back(text, c)
            if o is not None:
                found.add((o, c))
        for o, c in sorted(found):
            yield path, o, c


def match_brace(text, o):
    depth = 0
    for i in range(o, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return i
    return None


def match_brace_back(text, c):
    depth = 0
    for i in range(c, -1, -1):
        if text[i] == "}":
            depth += 1
        elif text[i] == "{":
            depth -= 1
            if depth == 0:
                return i
    return None


def site_fields(layouts, path, root, name, size32):
    """32-bit dumped fields of the definition in `path` (from that file's dump)."""
    rel = str(path.relative_to(root)).replace("\\", "_").replace("/", "_")
    for v in load_views(layouts, {name}, size32):
        if v[0] == rel:
            return v[4]
    return None


def all_families(solver):
    seen = {}
    for f in solver.families.values():
        seen[id(f)] = f
    return list(seen.values())


def setup(args):
    names, size = args.family.split(":")
    s = Solver(args.layouts)
    fam = s.add_family(names.split(","), int(size, 0))
    if args.evidence:
        apply_evidence(fam, args.evidence)
    for spec in args.embed or []:
        s.add_array_embed(fam, spec)
    s.resolve(fam)
    return s, fam


def cmd_emit(args):
    root = Path(args.root)
    solver, top = setup(args)
    problems, edits = [], {}
    for fam in all_families(solver):
        if fam.problems:
            problems += [f"{fam.key}: {p}" for p in fam.problems]
            continue
        for name in sorted(fam.names):
            for path, o, c in find_sites(root, name):
                fields = site_fields(args.layouts, path, root, name, fam.size32)
                if fields is None:
                    continue  # a different-size struct with the same name, or no dump for this file
                where = f"{path.relative_to(root)}:{name}"
                body = gen_body(fam, solver, fields, problems, where)
                if body is None:
                    continue
                edits.setdefault(path, []).append((o, c, body, name, fam.size32, fam.size64))
    for spec in args.passive or []:
        name, size = spec.split(":")
        size = int(size, 0)
        m = ExtMap(top)
        target = top.size64 if size == top.size32 else (m[size] + top.align64 - 1) & ~(top.align64 - 1)
        for path, o, c in find_sites(root, name):
            fields = site_fields(args.layouts, path, root, name, size)
            if fields is None:
                continue
            where = f"{path.relative_to(root)}:{name} (passive 0x{size:X})"
            body = gen_body(top, solver, fields, problems, where, size32=size, passive=True)
            if body is not None:
                edits.setdefault(path, []).append((o, c, body, name, size, target))
    for p in problems:
        print("!", p)
    total = 0
    for path, items in edits.items():
        text = path.read_text(encoding="utf-8", errors="replace")
        for o, c, body, name, s32, s64 in sorted(items, key=lambda x: -x[0]):
            body = keep_struct_keyword(body, text[o:c])
            text = text[:o + 1] + "\n" + "".join(f"    {line}\n" for line in body) + text[c:]
            total += 1
        for o, c, body, name, s32, s64 in items:
            text = re.sub(r"(sizeof\(" + re.escape(name) + r"\)\s*==\s*)0x" + f"{s32:X}" + r"\b",
                          lambda mm, v=s64: mm.group(1) + f"0x{v:X}", text, flags=re.I)
        print(f"{'would rewrite' if args.dry_run else 'rewrote'} {len(items):2} definitions in {path.relative_to(root)}")
        if not args.dry_run:
            path.write_text(text, encoding="utf-8")
    print(f"definitions: {total}  problems: {len(problems)}")
    return 1 if problems else 0


def cmd_verify(args):
    """Check that every field of every 64-bit view sits where the map says."""
    solver, top = setup(args)
    bad = 0
    for fam in all_families(solver):
        checked = matched = 0
        v32 = {(v[0], v[1]): v for v in fam.views}
        for src, name, size64, al, fields64 in load_views(args.layouts64, fam.names, fam.size64):
            v = v32.get((src, name))
            if not v:
                continue
            matched += 1
            f32 = {n: off for off, t, n in v[4]}
            for off64, t, n in fields64:
                if n.startswith("zp_gap"):
                    continue
                if n in f32:
                    checked += 1
                if n in f32 and fam.map[f32[n]] != off64:
                    bad += 1
                    print(f"! {src}:{name}.{n}: 64-bit offset 0x{off64:X}, map says 0x{fam.map[f32[n]]:X}")
        print(f"{fam.key}: 64-bit views matched {matched}, fields checked {checked}")
    m = ExtMap(top)
    for spec in args.passive or []:
        name, size = spec.split(":")
        size = int(size, 0)
        checked = matched = 0
        v32 = {v[0]: v for v in load_views(args.layouts, {name}, size)}
        for src, n64, size64, al, fields64 in load_views(args.layouts64, {name}):
            v = v32.get(src)
            if not v:
                continue
            matched += 1
            f32 = {n: off for off, t, n in v[4]}
            for off64, t, n in fields64:
                if n.startswith("zp_gap") or n not in f32:
                    continue
                checked += 1
                if m[f32[n]] != off64:
                    bad += 1
                    print(f"! passive {src}:{name}.{n}: 64-bit offset 0x{off64:X}, map says 0x{m[f32[n]]:X}")
        print(f"passive {name}:0x{size:X}: 64-bit views matched {matched}, fields checked {checked}")
    print("verify:", "OK" if not bad else f"{bad} mismatches")
    return 1 if bad else 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("mode", choices=["emit", "verify"])
    ap.add_argument("--layouts", required=True)
    ap.add_argument("--layouts64")
    ap.add_argument("--family", required=True)
    ap.add_argument("--evidence")
    ap.add_argument("--root", default=".")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--embed", action="append", help="Name:0xSIZE@0xOFF*COUNT/0xSTRIDE")
    ap.add_argument("--passive", action="append", help="Name:0xSIZE view rewritten from the family map without adding pointer slots")
    args = ap.parse_args()
    return cmd_emit(args) if args.mode == "emit" else cmd_verify(args)


if __name__ == "__main__":
    sys.exit(main())
