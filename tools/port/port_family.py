"""Run the whole 64-bit conversion for one struct family, from a JSON config.

Steps: 32-bit dumps of every view (from a pristine checkout, so already-converted
embedded structs do not pollute the "original" layouts), pointer evidence from the
binary, layout map + rewrite of every definition, 64-bit dumps + verify, then raw
offset scan + rewrite.

config (tools/port/families/<name>.json):
  {
    "family": "WeaponState3,Weapon3,TgtWeapon:0x6D8",
    "passive": ["WeaponState:0x624"],
    "embed": [],
    "array": "sWeapon",
    "prefix": "WS"
  }

usage:
  python -P port_family.py CONFIG --orig ORIG_CHECKOUT --work WORKDIR --elf zoidR.elf [--root .] [--dry-run]
"""
import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).parent
CLANG = r"C:\Program Files\LLVM\bin\clang.exe"
PY = [sys.executable, "-P"]


def dump(struct, repo, outdir, bits64=False):
    """clang record-layout dump of every game file / header that defines `struct`."""
    repo, outdir = Path(repo), Path(outdir)
    outdir.mkdir(parents=True, exist_ok=True)
    inc = repo / "include"
    pat = re.compile(r"^\}\s*" + re.escape(struct) + r"\s*;", re.M)
    head = re.compile(r"\bstruct\s+" + re.escape(struct) + r"\s*\{")
    target = ["--target=x86_64-pc-windows-gnu"] if bits64 else ["--target=i686-pc-windows-gnu", "-m32", "-malign-double"]
    n = 0
    for f in sorted(list((repo / "src").rglob("*")) + list(inc.rglob("*"))):
        if f.suffix not in (".c", ".cpp", ".h") or "sdk" in f.relative_to(repo).parts:
            continue
        text = f.read_text(encoding="utf-8", errors="replace")
        if not (pat.search(text) or head.search(text)):
            continue
        lang = ["-std=gnu++14", "-x", "c++"] if f.suffix == ".cpp" else ["-std=gnu11", "-x", "c"]
        res = subprocess.run([CLANG, *target, "-fsigned-char", "-nostdinc", "-w", "-fsyntax-only",
                              "-include", str(inc / "pc_compat.h"), "-I", str(inc), "-I", str(f.parent), *lang,
                              "-Xclang", "-fdump-record-layouts-complete", str(f)],
                             capture_output=True, text=True, encoding="utf-8", errors="replace")
        rel = str(f.relative_to(repo)).replace("\\", "_").replace("/", "_")
        (outdir / f"{struct}--{rel}.txt").write_text(res.stdout, encoding="utf-8")
        n += 1
    return n


def family_args(cfg, layouts, evidence):
    a = ["--layouts", str(layouts), "--family", cfg["family"]]
    if evidence:
        a += ["--evidence", str(evidence)]
    for e in cfg.get("embed", []):
        a += ["--embed", e]
    for p in cfg.get("passive", []):
        a += ["--passive", p]
    return a


def names_of(cfg):
    names = cfg["family"].split(":")[0].split(",")
    names += [p.split(":")[0] for p in cfg.get("passive", [])]
    names += [e.split(":")[0] for e in cfg.get("embed", [])]
    return list(dict.fromkeys(names))


def run(cmd, check=True):
    print("  $", " ".join(str(c) for c in cmd[2:4]), "...")
    res = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8", errors="replace")
    out = res.stdout + res.stderr
    if check and res.returncode != 0 and "problems:" not in out and "verify:" not in out:
        print(out)
        raise SystemExit(f"step failed: {cmd[2]}")
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("config")
    ap.add_argument("--orig", required=True)
    ap.add_argument("--work", required=True)
    ap.add_argument("--elf", required=True)
    ap.add_argument("--root", default=".")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--skip-evidence", action="store_true")
    args = ap.parse_args()
    cfg = json.loads(Path(args.config).read_text(encoding="utf-8-sig"))
    key = Path(args.config).stem
    work = Path(args.work) / key
    l32, l64 = work / "layouts32", work / "layouts64"
    root = Path(args.root)

    print(f"[{key}] 1. 32-bit dumps from {args.orig}")
    names = names_of(cfg)
    dumped = set()
    for n in names:
        dump(n, args.orig, l32)
        dumped.add(n)

    print(f"[{key}] 2. pointer evidence from the binary")
    evidence = work / "ptrs.json"
    fam_names, fam_size = cfg["family"].split(":")
    if not args.skip_evidence:
        out = run([*PY, str(HERE / "ptr_fields.py"), "--elf", args.elf, "--src", str(root / "src"),
                   "--size", fam_size, "--types", fam_names + "," + ",".join(p.split(":")[0] for p in cfg.get("passive", [])),
                   "--array", cfg.get("array", ""), "--json", str(evidence)])
        print("   ", out.strip().splitlines()[0])

    print(f"[{key}] 3. map + rewrite")
    for attempt in range(6):
        out = run([*PY, str(HERE / "emit64.py"), "emit", *family_args(cfg, l32, evidence if evidence.exists() else None),
                   "--root", str(root), "--dry-run"], check=False)
        missing = set(re.findall(r"(?:unknown size of embedded|no layout dump for) '(\w+)'", out)) - dumped
        if not missing:
            break
        for n in missing:
            print(f"    dumping embedded {n}")
            dump(n, args.orig, l32)
            dumped.add(n)
    problems = [l for l in out.splitlines() if l.startswith("!")]
    print("   ", out.strip().splitlines()[-1])
    for p in problems:
        print("   ", p)
    if problems or args.dry_run:
        return 1 if problems else 0
    out = run([*PY, str(HERE / "emit64.py"), "emit", *family_args(cfg, l32, evidence), "--root", str(root)])
    print("   ", out.strip().splitlines()[-1])

    print(f"[{key}] 4. 64-bit dumps + verify")
    for n in dumped:
        dump(n, root, l64, bits64=True)
    out = run([*PY, str(HERE / "emit64.py"), "verify", *family_args(cfg, l32, evidence), "--layouts64", str(l64)], check=False)
    for line in out.strip().splitlines():
        print("   ", line)
    if "verify: OK" not in out:
        return 1

    print(f"[{key}] 5. raw offsets")
    raw = work / "raw.json"
    types = ",".join(names_of(cfg))
    out = run([*PY, str(HERE / "raw_offsets.py"), "--root", str(root), "--types", types,
               "--globals", cfg.get("array", ""), "--json", str(raw)])
    print("   ", "\n    ".join(out.strip().splitlines()[:12]))
    prefix = cfg.get("prefix", key.upper())
    out = run([*PY, str(HERE / "rewrite_offsets.py"), *family_args(cfg, l32, evidence), "--offsets", str(raw),
               "--prefix", prefix, "--header", f"include/port64/{key}_offsets.h", "--root", str(root)])
    print("   ", "\n    ".join(out.strip().splitlines()))
    return 0


if __name__ == "__main__":
    sys.exit(main())
