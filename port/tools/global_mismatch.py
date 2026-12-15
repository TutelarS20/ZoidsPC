"""Find global variables whose declarations disagree between files on the 64-bit port.

The decomp declares the same global in many files, often with different types (s32 in
one file, a pointer in another; u8[] here, a struct there). On the GameCube this was
harmless whenever the sizes matched; on 64-bit a 4-byte definition written through an
8-byte pointer declaration corrupts its neighbour. This parses every game/HSD file with
libclang (64-bit target) and reports names whose declarations have different sizes, or
pointer vs integer types of the same size.

usage: python -P global_mismatch.py [--repo .] [--json out.json]
"""
import argparse
import json
import re
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import clang.cindex as ci

HSD_DIRS = ("animation archive audio bytecode camera class constraint controller debug display_object "
            "fog hash id initialize joint light list material math memory object particle performance "
            "polygon random render_state shadow texture texture_expression util video world").split()


def sources(repo):
    for p in sorted((repo / "src").rglob("*")):
        if p.suffix not in (".c", ".cpp"):
            continue
        parts = p.relative_to(repo / "src").parts
        if parts[0] in ("runtime", "thp"):
            continue
        if parts[0] == "sdk" and (len(parts) < 2 or parts[1] not in HSD_DIRS or p.name.endswith("_ps.c")):
            continue
        yield p
    yield from sorted((repo / "port/game").glob("*.c"))


def scan(path, repo):
    lang = ["-x", "c++", "-std=gnu++14"] if path.suffix == ".cpp" else ["-x", "c", "-std=gnu11"]
    args = ["--target=x86_64-w64-windows-gnu", "-nostdinc", "-w", "-fsigned-char", "-ffreestanding",
            "-include", str(repo / "include/pc_compat.h"), "-I", str(repo / "include"), "-I", str(path.parent),
            "-Dmain=zoids_main", *lang]
    idx = ci.Index.create()
    tu = idx.parse(str(path), args=args)
    out = []

    def walk(node):
        for c in node.get_children():
            if c.kind == ci.CursorKind.LINKAGE_SPEC or c.kind == ci.CursorKind.NAMESPACE:
                walk(c)
            elif c.kind == ci.CursorKind.VAR_DECL and c.location.file and Path(c.location.file.name).resolve() == path.resolve():
                if c.storage_class == ci.StorageClass.STATIC:
                    continue
                t = c.type
                size = t.get_size()
                canon = t.get_canonical()
                is_ptr = canon.kind == ci.TypeKind.POINTER
                elem = None
                if canon.kind in (ci.TypeKind.INCOMPLETEARRAY, ci.TypeKind.CONSTANTARRAY):
                    elem = canon.get_array_element_type().get_canonical().kind == ci.TypeKind.POINTER
                out.append({"name": c.spelling, "type": t.spelling, "size": size, "ptr": is_ptr,
                            "elem_ptr": elem, "def": c.is_definition(), "file": str(path.relative_to(repo)).replace("\\", "/"),
                            "line": c.location.line})
    walk(tu.cursor)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", default=".")
    ap.add_argument("--json")
    args = ap.parse_args()
    repo = Path(args.repo).resolve()
    files = list(sources(repo))
    decls = defaultdict(list)
    with ThreadPoolExecutor(8) as ex:
        for res in ex.map(lambda p: scan(p, repo), files):
            for d in res:
                decls[d["name"]].append(d)
    bad = []
    for name, ds in sorted(decls.items()):
        sizes = {d["size"] for d in ds if d["size"] > 0}
        kinds = {d["ptr"] for d in ds if d["size"] in (4, 8)}
        elem = {d["elem_ptr"] for d in ds if d["elem_ptr"] is not None}
        if len(sizes) > 1 or (len(kinds) > 1) or len(elem) > 1:
            bad.append((name, ds))
    print(f"files: {len(files)}  globals: {len(decls)}  mismatched: {len(bad)}")
    for name, ds in bad:
        print(f"-- {name}")
        for d in sorted(ds, key=lambda d: (not d["def"], d["file"])):
            print(f"   {'DEF ' if d['def'] else 'ext '} {d['size']:>7}  {d['type']:40} {d['file']}:{d['line']}")
    if args.json:
        Path(args.json).write_text(json.dumps({n: ds for n, ds in bad}, indent=1), encoding="utf-8")


if __name__ == "__main__":
    main()
