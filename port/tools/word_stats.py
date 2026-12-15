"""Guess the field types of a fixed-layout big-endian file format from many samples.

For every 4-byte aligned word, looks at its values across all files and prints a guess:
  zero      always 0
  s32/u32   upper half sign-extension only (0x0000xxxx / 0xFFFFxxxx) and lower half varies
  f32       values that read as sane floats (exponent in range, not tiny integers)
  s16x2     both halves vary independently
  bytes     looks like text or byte flags
Consecutive words with the same guess are merged into one line.

usage: python -P word_stats.py DIR GLOB [--start 0xOFS] [--end 0xOFS] [--stride N --count K]
"""
import argparse
import struct
from pathlib import Path


def classify(vals):
    if all(v == 0 for v in vals):
        return "zero"
    hi = [v >> 16 for v in vals]
    lo = [v & 0xFFFF for v in vals]
    printable = all(all(32 <= b < 127 or b == 0 or b >= 0x81 for b in v.to_bytes(4, "big")) for v in vals)
    nz = [v for v in vals if v]
    floats_ok = all(0x30000000 <= (v & 0x7FFFFFFF) <= 0x4C000000 for v in nz)
    if all(h in (0, 0xFFFF) for h in hi) and all((h == 0xFFFF) == bool(l & 0x8000) for h, l in zip(hi, lo)):
        return "s32"
    if floats_ok and any((v & 0x7FFFFFFF) >= 0x3F000000 for v in nz) and all(v & 0xFFFF == 0 or True for v in nz):
        # integers >= 0x30000000 are rare in this game's data; floats have varied low bits
        return "f32"
    if all(l == 0 for l in lo) and any(hi):
        return "s16 0"
    if printable and any(any(32 <= b < 127 for b in v.to_bytes(4, "big")) for v in vals):
        return "text"
    if all(((v >> 24) & 0xFF) in (0, 0xFF) and ((v >> 8) & 0xFF) in (0, 0xFF) for v in vals):
        return "s16x2?"
    return "bytes"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("dir")
    ap.add_argument("glob")
    ap.add_argument("--start", type=lambda s: int(s, 0), default=0)
    ap.add_argument("--end", type=lambda s: int(s, 0), default=None)
    ap.add_argument("--examples", type=int, default=3)
    ap.add_argument("--stride", type=lambda s: int(s, 0), default=0, help="record size: fold COUNT records")
    ap.add_argument("--count", type=int, default=1)
    a = ap.parse_args()
    files = [p.read_bytes() for p in sorted(Path(a.dir).rglob(a.glob))]
    n = min(len(f) for f in files)
    end = min(a.end or n, n)
    print(f"{len(files)} files, common size 0x{n:X}")
    prev = None
    run_start = a.start
    rows = []
    for ofs in range(a.start, end - 3, 4):
        vals = [struct.unpack_from(">I", f, ofs + k * a.stride)[0] for f in files for k in range(a.count)
                if ofs + k * a.stride + 4 <= len(f)]
        c = classify(vals)
        ex = sorted(set(vals), key=lambda v: -vals.count(v))[:a.examples]
        rows.append((ofs, c, ex))
    i = 0
    while i < len(rows):
        j = i
        while j + 1 < len(rows) and rows[j + 1][1] == rows[i][1]:
            j += 1
        ofs, c, ex = rows[i]
        rel = f" (+0x{ofs - a.start:03X})" if a.stride else ""
        span = f"0x{ofs:04X}-0x{rows[j][0] + 3:04X}{rel}"
        exs = " ".join(f"{v:08X}" for v in ex)
        print(f"{span}  {c:7} {'' if c == 'zero' else exs}")
        i = j + 1


if __name__ == "__main__":
    main()
