"""Inspect a GameCube HSD archive: words around an offset of the data section, marking
pointer slots (relocation entries) and what points at each word.

usage: python -P hsd_dump.py FILE OFFSET [WORDS]      (OFFSET in hex, data-relative)
       python -P hsd_dump.py FILE --roots
"""
import struct
import sys
from collections import defaultdict


def load(path):
    b = open(path, "rb").read()
    fsize, dsize, nrel, npub, next_ = struct.unpack(">5I", b[:20])
    data = b[0x20:0x20 + dsize]
    rel_off = 0x20 + dsize
    relocs = set(struct.unpack(f">{nrel}I", b[rel_off:rel_off + 4 * nrel]))
    sym = rel_off + 4 * nrel
    strs = sym + 8 * (npub + next_)
    roots = []
    for i in range(npub):
        off, name = struct.unpack(">2I", b[sym + 8 * i:sym + 8 * i + 8])
        roots.append((b[strs + name:b.index(b"\0", strs + name)].decode("latin-1"), off))
    refs = defaultdict(list)
    for r in relocs:
        refs[struct.unpack(">I", data[r:r + 4])[0]].append(r)
    return data, relocs, roots, refs


def main():
    data, relocs, roots, refs = load(sys.argv[1])
    if sys.argv[2] == "--roots":
        for n, o in roots:
            print(f"{n:30} 0x{o:X}")
        return
    off = int(sys.argv[2], 16) & ~3
    words = int(sys.argv[3]) if len(sys.argv) > 3 else 16
    for a in range(off, min(off + 4 * words, len(data)), 4):
        v = struct.unpack(">I", data[a:a + 4])[0]
        f = struct.unpack(">f", data[a:a + 4])[0]
        mark = "PTR" if a in relocs else "   "
        by = " <- " + ",".join(f"0x{r:X}" for r in sorted(refs[a])) if a in refs else ""
        fs = f"{f:.4g}" if 1e-4 < abs(f) < 1e7 else ""
        print(f"  0x{a:06X}: {v:08X} {mark} {fs:>10}{by}")


if __name__ == "__main__":
    main()
