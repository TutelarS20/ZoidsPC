"""Find functions whose declarations disagree between files on struct-by-value versus
pointer parameters, float versus integer, or pointer versus 32-bit integer parameters at a
position (or return values).
On PowerPC floats go in FPRs and integers in GPRs, so a prototype listing them in another
order still worked; on x64 each position has one slot.

Metrowerks passes structs by value as a pointer to a copy, so on the GameCube a function
defined with "GXColor *color" works when a caller's prototype says "GXColor color". On x64
a small struct travels in a register, and the callee then reads the colour bytes as an
address. Reports each function name with the declarations that disagree.

usage: python -P param_mismatch.py [--repo .]
"""
import argparse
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


FLOATS = (ci.TypeKind.FLOAT, ci.TypeKind.DOUBLE, ci.TypeKind.LONGDOUBLE)


def kind(t):
    t = t.get_canonical()
    if t.kind == ci.TypeKind.RECORD:
        return "struct"
    if t.kind in (ci.TypeKind.POINTER, ci.TypeKind.LVALUEREFERENCE, ci.TypeKind.CONSTANTARRAY,
                  ci.TypeKind.INCOMPLETEARRAY):  # array parameters decay to pointers
        return "ptr"
    if t.kind in FLOATS:
        return "float"
    if t.kind == ci.TypeKind.VOID:
        return "void"
    return "int" if t.get_size() == 8 else "int32"  # integers and enums


def scan(path, repo):
    lang = ["-x", "c++", "-std=gnu++14"] if path.suffix == ".cpp" else ["-x", "c", "-std=gnu11"]
    args = ["--target=x86_64-w64-windows-gnu", "-nostdinc", "-w", "-fsigned-char", "-ffreestanding",
            "-include", str(repo / "include/pc_compat.h"), "-I", str(repo / "include"), "-I", str(path.parent),
            "-Dmain=zoids_main", *lang]
    tu = ci.Index.create().parse(str(path), args=args)
    out = []
    rel = str(path.relative_to(repo)).replace("\\", "/")

    def walk(n):
        for c in n.get_children():
            if c.kind in (ci.CursorKind.LINKAGE_SPEC, ci.CursorKind.NAMESPACE, ci.CursorKind.UNEXPOSED_DECL):
                walk(c)
            elif c.kind == ci.CursorKind.FUNCTION_DECL and c.location.file and c.linkage != ci.LinkageKind.INTERNAL:
                ft = c.type
                if ft.kind != ci.TypeKind.FUNCTIONPROTO:
                    continue
                params = [(kind(a), a.spelling) for a in ft.argument_types()]
                ret = (kind(ft.get_result()), ft.get_result().spelling)
                where = str(Path(c.location.file.name)).replace("\\", "/")
                where = where.split("ZoidsVSTwo/")[-1]
                out.append((c.spelling, ret, params, c.is_definition(), f"{where}:{c.location.line}", rel))
            elif c.kind == ci.CursorKind.FUNCTION_DECL:
                pass
            # declarations inside function bodies are rare in this code base; skipped
    walk(tu.cursor)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", default=".")
    args = ap.parse_args()
    repo = Path(args.repo).resolve()
    decls = defaultdict(dict)
    with ThreadPoolExecutor(8) as ex:
        for res in ex.map(lambda p: scan(p, repo), list(sources(repo))):
            for name, ret, params, is_def, where, tu in res:
                decls[name][where] = (ret, params, is_def)
    bad = 0
    for name, ds in sorted(decls.items()):
        items = list(ds.items())
        n = max(len(p) for (_, (r, p, d)) in items)
        problems = []
        for i in range(-1, n):
            kinds = {}
            for where, (r, p, d) in items:
                k = r if i < 0 else (p[i] if i < len(p) else None)
                if k:
                    kinds.setdefault(k[0], []).append((where, k[1], d))
            # struct by value vs pointer (Metrowerks passes a pointer to a copy), or float vs
            # integer (separate register files on PowerPC, positional slots on x64)
            # pointer vs an integer narrower than a pointer: the callee reads a full 64-bit slot,
            # of which the caller wrote only the low half (stack arguments, returned values)
            ints = {"int", "int32"}
            if (("struct" in kinds and "ptr" in kinds) or ("float" in kinds and len(set(kinds) - {"void"} - ints) + bool(set(kinds) & ints) > 1)
                    or ("ptr" in kinds and "int32" in kinds)):
                problems.append((i, kinds))
        if problems:
            bad += 1
            print(f"-- {name}")
            for i, kinds in problems:
                print(f"   {'return' if i < 0 else f'param {i}'}:")
                for k, lst in kinds.items():
                    for where, sp, d in lst:
                        print(f"      {'DEF' if d else 'dcl'} {k:6} {sp:30} {where}")
    print(f"functions with parameter mismatches: {bad}")


if __name__ == "__main__":
    main()
