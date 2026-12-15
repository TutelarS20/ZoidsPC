"""List pointer <-> 32-bit integer conversions in the game sources (they build with -w).

Re-runs every game translation unit from build-pc/compile_commands.json with -fsyntax-only,
-w removed and only the warnings that catch a 64-bit pointer squeezed through a u32/s32:
  -Wpointer-to-int-cast  (u32)ptr
  -Wint-to-pointer-cast  (T *)u32
  -Wshorten-64-to-32     u32 x = ptr - ptr, ... (noisy; --shorten to include)
Prints file:line: message, grouped by file; --summary prints counts only.

usage: python -P ptr_trunc.py [--shorten] [--summary] [--filter SUBSTR]
"""
import argparse
import json
import re
import shlex
import subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
WARN = ["-Wpointer-to-int-cast", "-Wint-to-pointer-cast", "-Wvoid-pointer-to-int-cast"]
LINE = re.compile(r"^(.*?):(\d+):\d+: warning: (.*) \[(-W[\w-]+)\]$")


def run(entry, extra):
    # the command string is kept whole (paths with spaces are quoted Windows-style)
    cmd = entry["command"]
    cmd = re.sub(r" -o \S+", " ", cmd)
    cmd = re.sub(r" (-w|-c|-W[\w=-]+)(?= )", " ", cmd)
    cmd += " -fsyntax-only -Wno-everything " + " ".join(extra)
    r = subprocess.run(cmd if __import__("os").name == "nt" else shlex.split(cmd), cwd=entry["directory"],
                       capture_output=True, text=True, errors="replace")
    res = []
    for line in r.stderr.splitlines():
        m = LINE.match(line)
        if m:
            res.append((Path(m.group(1)).resolve(), int(m.group(2)), m.group(3), m.group(4)))
    return res


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--shorten", action="store_true")
    ap.add_argument("--summary", action="store_true")
    ap.add_argument("--filter", default="")
    a = ap.parse_args()
    db = json.loads((REPO / "build-pc/compile_commands.json").read_text())
    db = [e for e in db if "/src/" in e["file"].replace("\\", "/") and a.filter in e["file"].replace("\\", "/")]
    extra = WARN + (["-Wshorten-64-to-32"] if a.shorten else [])
    seen = set()
    with ThreadPoolExecutor(12) as ex:
        for res in ex.map(lambda e: run(e, extra), db):
            for item in res:
                seen.add(item)
    byfile = {}
    for f, ln, msg, w in sorted(seen):
        byfile.setdefault(f, []).append((ln, msg, w))
    total = sum(len(v) for v in byfile.values())
    for f, items in sorted(byfile.items(), key=lambda kv: -len(kv[1]) if a.summary else 0):
        rel = f.relative_to(REPO) if REPO in f.parents else f
        if a.summary:
            print(f"{len(items):5}  {rel}")
            continue
        for ln, msg, w in items:
            print(f"{rel}:{ln}: {msg} [{w}]")
    print(f"{total} warnings in {len(byfile)} files")


if __name__ == "__main__":
    main()
