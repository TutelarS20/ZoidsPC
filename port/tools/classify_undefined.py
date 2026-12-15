"""Classify the symbols the native link cannot resolve, using zoidR.elf.

For each undefined symbol: function or data, section (.bss/.sbss = zero data;
.data/.sdata/.rodata/.sdata2 = initialized data that must be recreated), size, and
whether a game source already defines it as a file-scope `static` (so only the
linkage is wrong).

usage: python -P classify_undefined.py ELF BUILD_LOG [--src src] [--json out.json]
"""
import argparse
import json
import re
from collections import Counter, defaultdict
from pathlib import Path

from elftools.elf.elffile import ELFFile

SDK_GAME_SPLIT = re.compile(r"/src/sdk/")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("elf")
    ap.add_argument("log")
    ap.add_argument("--src", default="src")
    ap.add_argument("--json")
    args = ap.parse_args()

    log = Path(args.log).read_text(encoding="utf-8", errors="replace")
    undef = defaultdict(set)  # name -> referencing objects
    cur = None
    for line in log.splitlines():
        m = re.search(r"undefined symbol: (.+)$", line)
        if m:
            cur = m.group(1).strip()
            undef.setdefault(cur, set())
            continue
        m = re.search(r">>> referenced by .*?\(?([^/\\()]+\.(?:c|cpp))(?:\.obj)?", line)
        if m and cur:
            undef[cur].add(m.group(1))

    elf = ELFFile(open(args.elf, "rb"))
    syms = defaultdict(list)
    for s in elf.get_section_by_name(".symtab").iter_symbols():
        if s.name:
            syms[s.name].append(s)
    secname = {i: s.name for i, s in enumerate(elf.iter_sections())}

    # file-scope static definitions in the game sources
    statics = defaultdict(list)
    st = re.compile(r"^static\s+(?:const\s+)?[\w\s\*]+?\b(\w+)\s*(?:\[[^\]]*\])*\s*(?:=|;)", re.M)
    for f in Path(args.src).rglob("*"):
        if f.suffix in (".c", ".cpp"):
            for m in st.finditer(f.read_text(encoding="utf-8", errors="replace")):
                statics[m.group(1)].append(str(f).replace("\\", "/"))

    rows = []
    for name, refs in sorted(undef.items()):
        cands = syms.get(name, [])
        s = next((c for c in cands if c["st_info"]["bind"] == "STB_GLOBAL"), cands[0] if cands else None)
        if s is None:
            kind, sec, size, bind = "missing", None, 0, None
        else:
            typ = s["st_info"]["type"]
            sec = secname.get(s["st_shndx"]) if isinstance(s["st_shndx"], int) else str(s["st_shndx"])
            size, bind = s["st_size"], s["st_info"]["bind"]
            if typ == "STT_FUNC" or (sec == ".text"):
                kind = "func"
            elif sec in (".bss", ".sbss", ".sbss2"):
                kind = "bss"
            elif sec == "SHN_ABS":
                kind = "abs"
            else:
                kind = "data"
        sdk_refs = all("sdk" in r or r.startswith(("HSD_", "hsd")) for r in refs) if refs else False
        rows.append({"name": name, "kind": kind, "section": sec, "size": size, "bind": bind,
                     "local_copies": len(cands), "static_in": statics.get(name, []),
                     "refs": sorted(refs)[:6]})
    c = Counter(r["kind"] for r in rows)
    print(f"undefined: {len(rows)}  " + "  ".join(f"{k}={v}" for k, v in c.most_common()))
    print(f"  defined static in a game source: {sum(1 for r in rows if r['static_in'])}")
    for k in ("data", "bss", "abs", "missing"):
        items = [r for r in rows if r["kind"] == k]
        if items:
            print(f"-- {k}")
            for r in items:
                st = f"  static in {r['static_in'][0]}" if r["static_in"] else ""
                print(f"   {r['name']:32} {r['section'] or '-':8} 0x{r['size']:<6X} {r['bind'] or ''}{st}")
    print("-- func: " + " ".join(r["name"] for r in rows if r["kind"] == "func"))
    if args.json:
        Path(args.json).write_text(json.dumps(rows, indent=1), encoding="utf-8")


if __name__ == "__main__":
    main()
