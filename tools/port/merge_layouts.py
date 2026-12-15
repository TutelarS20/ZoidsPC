"""Merge every 32-bit view of a struct (from clang -fdump-record-layouts-complete dumps)
into one field map, so the struct can be rebuilt once with 64-bit-safe pointers.

usage: python -I merge_layouts.py <layouts_dir> <StructName> [<StructName> ...]
"""
import re
import sys
from collections import defaultdict
from pathlib import Path

ROW = re.compile(r"^\s*(\d+)(?::(\d+)-(\d+))? \|( +)(.*)$")


def parse_blocks(text):
    """Yield (struct_name, size, [ (offset, type, name), ... ]) for every dumped top-level record."""
    for block in text.split("*** Dumping AST Record Layout")[1:]:
        lines = block.strip("\r\n").splitlines()
        m = ROW.match(lines[0])
        if not m:
            continue
        head = m.group(5).strip()
        name = head.split()[-1]
        size = re.search(r"\[sizeof=(\d+)", block)
        fields = []
        for line in lines[1:]:
            r = ROW.match(line)
            if not r:
                continue
            depth = (len(r.group(4)) - 1) // 2
            if depth != 1:
                continue
            body = r.group(5).strip()
            # "type name" ; type may contain spaces and '*'
            parts = body.rsplit(" ", 1)
            if len(parts) != 2:
                continue
            fields.append((int(r.group(1)), parts[0], parts[1]))
        yield name, int(size.group(1)) if size else None, fields


def is_pad(name):
    return bool(re.match(r"^(pad|reserved|gap|us_pad|unk)[_\w]*$", name))


def is_pointer(ftype):
    return "*" in ftype or "(*)" in ftype


WANT_SIZE = None


def main():
    global WANT_SIZE
    if sys.argv[-1].startswith('size='):
        WANT_SIZE = int(sys.argv.pop()[5:], 0)
    root = Path(sys.argv[1])
    wanted = set(sys.argv[2:])
    views = []  # (file, struct, size, fields)
    for path in sorted(root.glob("*.txt")):
        text = path.read_text(encoding="utf-8", errors="replace")
        seen = set()
        for name, size, fields in parse_blocks(text):
            if name in wanted and (WANT_SIZE is None or size == WANT_SIZE) and (name, size, len(fields)) not in seen:
                seen.add((name, size, len(fields)))
                views.append((path.stem.split("--", 1)[-1], name, size, fields))

    sizes = sorted({v[2] for v in views})
    print(f"views: {len(views)}  sizes(32-bit): {[hex(s) for s in sizes if s]}")
    by_off = defaultdict(lambda: defaultdict(set))  # off -> (type,name) -> files
    for file, _, _, fields in views:
        for off, ftype, fname in fields:
            if not is_pad(fname):
                by_off[off][(ftype, fname)].add(file)

    conflicts = 0
    pointers = []
    for off in sorted(by_off):
        entries = by_off[off]
        types = {t for t, _ in entries}
        ptr_flags = {is_pointer(t) for t in types}
        if True in ptr_flags:
            pointers.append(off)
        if len(ptr_flags) > 1:
            conflicts += 1
            print(f"  PTR/NONPTR CONFLICT @0x{off:04X}: " + "; ".join(f"{t} {n}" for t, n in entries))
    print(f"named offsets: {len(by_off)}  pointer offsets: {len(pointers)}  pointer/non-pointer conflicts: {conflicts}")

    # coverage: bytes named by at least one view
    size = max(s for s in sizes if s)
    covered = bytearray(size)
    for file, _, _, fields in views:
        for i, (off, ftype, fname) in enumerate(fields):
            end = fields[i + 1][0] if i + 1 < len(fields) else size
            if not is_pad(fname) and not (re.match(r"^(u8|s8|char)\[", ftype) and re.match(r"^(field_|reserved)", fname)):
                for b in range(off, min(end, size)):
                    covered[b] = 1
    gaps, start = [], None
    for b in range(size + 1):
        c = covered[b] if b < size else 1
        if not c and start is None:
            start = b
        elif c and start is not None:
            gaps.append((start, b))
            start = None
    unknown = sum(e - s for s, e in gaps)
    print(f"size 0x{size:X}: named {size - unknown} bytes, unknown {unknown} bytes in {len(gaps)} gaps")
    print("largest unknown gaps:", ", ".join(f"0x{s:04X}-0x{e:04X}" for s, e in sorted(gaps, key=lambda g: g[0] - g[1])[:12]))
    print("pointer fields:", ", ".join(f"0x{o:04X}" for o in pointers))


if __name__ == "__main__":
    main()


