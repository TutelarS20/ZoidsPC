"""Type-free reachability for GameCube HSD archives: splits the data section at every
pointer target and follows every pointer slot from the public roots. Slots in regions no
pointer path reaches are dead data (exporter leftovers): the game cannot read them, so
the extractor may ignore them. Prints the dead slot count per file.

usage: python -P hsd_reach.py FILE_OR_DIR [--list FILE]
"""
import bisect
import struct
import sys
from pathlib import Path


def analyze(b):
    fsize, dsize, nrel, npub, next_ = struct.unpack(">5I", b[:20])
    if fsize != len(b):
        return None
    data = b[0x20:0x20 + dsize]
    ro = 0x20 + dsize
    relocs = sorted(struct.unpack(f">{nrel}I", b[ro:ro + 4 * nrel]))
    sym = ro + 4 * nrel
    roots = [struct.unpack(">I", b[sym + 8 * i:sym + 8 * i + 4])[0] for i in range(npub)]
    target = {r: struct.unpack(">I", data[r:r + 4])[0] for r in relocs if r + 4 <= dsize}
    bounds = sorted(set(target.values()) | set(roots) | {dsize})

    def region(a):
        return bounds[bisect.bisect_right(bounds, a) - 1] if a >= bounds[0] else -1

    live = set()
    work = [region(r) for r in roots]
    while work:
        g = work.pop()
        if g in live or g < 0:
            continue
        live.add(g)
        end = bounds[bisect.bisect_right(bounds, g)] if bisect.bisect_right(bounds, g) < len(bounds) else dsize
        i = bisect.bisect_left(relocs, g)
        while i < len(relocs) and relocs[i] < end:
            t = target.get(relocs[i])
            if t is not None:
                work.append(region(t))
            i += 1
    dead = [r for r in relocs if region(r) not in live]
    return nrel, dead


def main():
    p = Path(sys.argv[1])
    files = [p] if p.is_file() else sorted(f for f in p.rglob("*.dat"))
    tot = dead_tot = 0
    for f in files:
        r = analyze(f.read_bytes())
        if not r:
            continue
        n, dead = r
        tot += n
        dead_tot += len(dead)
        if p.is_file():
            print(f"{f.name}: {n} pointers, {len(dead)} dead: {', '.join(hex(d) for d in dead[:12])}{' ...' if len(dead) > 12 else ''}")
    if not p.is_file():
        print(f"{len(files)} files, {tot} pointers, {dead_tot} in dead regions")


if __name__ == "__main__":
    main()
