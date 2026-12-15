"""Survey the extracted disc: file types, and for HSD archives (.dat) the public root
symbols they export (each root name = a data type the extractor has to convert).

HSD archive layout (big-endian):
  0x00 file_size, 0x04 data_size, 0x08 nb_reloc, 0x0C nb_public, 0x10 nb_extern,
  0x14 version[4], 0x18 pad[8]; then data[data_size], reloc u32[nb_reloc],
  public {u32 offset, u32 name}[nb_public], extern {..}[nb_extern], string table.

usage: python -P survey_disc.py FILES_DIR [--json out.json]
"""
import argparse
import json
import struct
from collections import Counter, defaultdict
from pathlib import Path


def parse_hsd(b):
    if len(b) < 0x20:
        return None
    fsize, dsize, nrel, npub, next_ = struct.unpack(">5I", b[:0x14])
    if fsize != len(b) or 0x20 + dsize + 4 * nrel + 8 * (npub + next_) > fsize:
        return None
    rel_off = 0x20 + dsize
    sym_off = rel_off + 4 * nrel
    str_off = sym_off + 8 * (npub + next_)
    names = []
    for i in range(npub + next_):
        off, name = struct.unpack(">2I", b[sym_off + 8 * i: sym_off + 8 * i + 8])
        s = b[str_off + name: b.index(b"\0", str_off + name)].decode("latin-1")
        names.append((s, off, i < npub))
    return {"data_size": dsize, "nb_reloc": nrel, "public": [n for n, o, p in names if p],
            "extern": [n for n, o, p in names if not p]}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("root")
    ap.add_argument("--json")
    args = ap.parse_args()
    root = Path(args.root)
    by_ext = Counter()
    size_ext = Counter()
    roots = Counter()
    root_files = defaultdict(list)
    not_hsd = Counter()
    report = {}
    for f in sorted(root.rglob("*")):
        if not f.is_file():
            continue
        ext = f.suffix.lower() or "(none)"
        by_ext[ext] += 1
        size_ext[ext] += f.stat().st_size
        b = f.read_bytes()
        h = parse_hsd(b)
        rel = str(f.relative_to(root)).replace("\\", "/")
        if h:
            for n in h["public"]:
                roots[n] += 1
                if len(root_files[n]) < 3:
                    root_files[n].append(rel)
            report[rel] = h
        else:
            not_hsd[ext] += 1
    total = sum(size_ext.values())
    print(f"files: {sum(by_ext.values())}  total {total / 2**20:.0f} MB  HSD archives: {len(report)}")
    print("-- by extension (count, MB, not-HSD count)")
    for e, n in by_ext.most_common():
        print(f"   {e:8} {n:5}  {size_ext[e] / 2**20:8.1f}  {not_hsd[e]:5}")
    print(f"-- HSD public roots ({len(roots)} names)")
    for n, c in roots.most_common():
        print(f"   {c:5}  {n:40} e.g. {', '.join(root_files[n])}")
    if args.json:
        Path(args.json).write_text(json.dumps(report, indent=1), encoding="utf-8")


if __name__ == "__main__":
    main()
