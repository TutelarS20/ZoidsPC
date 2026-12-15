"""Find hardcoded GameCube addresses (0x80xxxxxx literals) in the game sources and
resolve each one against zoidR.elf: containing symbol + offset, section, and for
data addresses the bytes there (strings are shown as text).

usage: python -P hard_addrs.py ELF [--src src] [--json out.json] [--verbose]
"""
import argparse
import bisect
import json
import re
import sys
from pathlib import Path

from elftools.elf.elffile import ELFFile

LIT = re.compile(r"\b0x(80[0-9A-Fa-f]{6})\b")
SKIP_DIRS = {"sdk", "runtime", "thp"}


def load(elf_path):
    elf = ELFFile(open(elf_path, "rb"))
    secs = [s for s in elf.iter_sections() if s["sh_addr"] and s["sh_size"]]
    syms = []
    for s in elf.get_section_by_name(".symtab").iter_symbols():
        if s["st_value"] and s["st_info"]["type"] in ("STT_OBJECT", "STT_FUNC", "STT_NOTYPE") and s.name:
            syms.append((s["st_value"], s["st_size"], s.name, s["st_info"]["type"]))
    syms.sort()
    return elf, secs, syms


def section_of(secs, a):
    for s in secs:
        if s["sh_addr"] <= a < s["sh_addr"] + s["sh_size"]:
            return s
    return None


def resolve(secs, syms, keys, a):
    i = bisect.bisect_right(keys, a) - 1
    sec = section_of(secs, a)
    sym = None
    if i >= 0:
        v, sz, name, typ = syms[i]
        if a < v + max(sz, 1) or (sec and section_of(secs, v) is sec and a - v < 0x10000):
            sym = (name, a - v, typ, a < v + max(sz, 1))
    text = None
    if sec is not None and sec["sh_type"] != "SHT_NOBITS":
        data = sec.data()
        o = a - sec["sh_addr"]
        raw = data[o:o + 64]
        z = raw.find(b"\0")
        if z > 0 and all(32 <= c < 127 or c >= 0x80 for c in raw[:z]):
            try:
                text = raw[:z].decode("shift_jis")
            except UnicodeDecodeError:
                text = raw[:z].decode("latin-1")
    return sec.name if sec is not None else None, sym, text


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("elf")
    ap.add_argument("--src", default="src")
    ap.add_argument("--json")
    ap.add_argument("--verbose", action="store_true")
    args = ap.parse_args()
    elf, secs, syms = load(args.elf)
    keys = [s[0] for s in syms]
    rows = []
    for f in sorted(Path(args.src).rglob("*")):
        if f.suffix not in (".c", ".cpp", ".h") or SKIP_DIRS & set(f.relative_to(args.src).parts):
            continue
        for ln, line in enumerate(f.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
            code = line.split("//")[0]
            for m in LIT.finditer(code):
                a = int(m.group(1), 16)
                sec, sym, text = resolve(secs, syms, keys, a)
                rows.append({"file": str(f).replace("\\", "/"), "line": ln, "addr": a, "section": sec,
                             "symbol": sym[0] if sym else None, "offset": sym[1] if sym else None,
                             "inside": sym[3] if sym else False, "text": text, "code": line.strip()[:160]})
    by_file = {}
    for r in rows:
        by_file.setdefault(r["file"], []).append(r)
    by_sec = {}
    for r in rows:
        by_sec[r["section"]] = by_sec.get(r["section"], 0) + 1
    print(f"literals: {len(rows)}  unique addresses: {len({r['addr'] for r in rows})}  files: {len(by_file)}")
    print("by section:", ", ".join(f"{k}={v}" for k, v in sorted(by_sec.items(), key=lambda x: -x[1])))
    for f, rs in sorted(by_file.items(), key=lambda x: -len(x[1])):
        print(f"  {len(rs):4}  {f}")
        if args.verbose:
            for r in rs:
                s = f"{r['symbol']}+0x{r['offset']:X}" if r["symbol"] else "?"
                t = f'  "{r["text"]}"' if r["text"] else ""
                print(f"        {r['line']:6}  0x{r['addr']:08X}  {r['section'] or '-':10} {s}{t}")
    if args.json:
        Path(args.json).write_text(json.dumps(rows, indent=1, ensure_ascii=False), encoding="utf-8")


if __name__ == "__main__":
    main()
