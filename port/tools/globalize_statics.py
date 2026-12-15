"""Turn file-scope `static` definitions into global ones when another file uses the
variable through `extern` (the decomp splits one original object into several files, and
its hybrid build resolves those externs to the original's local symbol; a normal link
cannot). Reads the JSON from classify_undefined.py.

usage: python -P globalize_statics.py UNDEFINED_JSON [--dry-run]
"""
import json
import re
import sys
from pathlib import Path


def main():
    rows = json.loads(Path(sys.argv[1]).read_text(encoding="utf-8"))
    dry = "--dry-run" in sys.argv
    per_file = {}
    for r in rows:
        if r["kind"] in ("bss", "data") and r["static_in"]:
            if len(r["static_in"]) > 1:
                print(f"  SKIP {r['name']}: static in several files {r['static_in']}")
                continue
            per_file.setdefault(r["static_in"][0], []).append(r["name"])
    total = 0
    for f, names in sorted(per_file.items()):
        p = Path(f)
        text = p.read_bytes().decode("latin-1")
        n = 0
        for name in names:
            pat = re.compile(r"^static(\s+(?:const\s+)?[\w\s\*]+?\b" + re.escape(name) + r"\s*(?:\[[^\]]*\])*\s*(?:=|;))", re.M)
            text, k = pat.subn(r"/* port64: was static */\1", text, count=1)
            if k == 0:
                print(f"  MISS {name} in {f}")
            n += k
        total += n
        print(f"  {n:3}  {f}: {', '.join(names)}")
        if not dry:
            p.write_bytes(text.encode("latin-1"))
    print(f"globalized: {total}")


if __name__ == "__main__":
    main()
