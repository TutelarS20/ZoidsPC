"""Find raw byte-offset accesses into a struct family, using clang's AST (libclang).

Reports three things for every game source file:
  offsets   (u8 *)p + LITERAL where p has a family type (pointer, array or &element).
            A chain like (u8 *)Zoid + i * sizeof(ZoidState) + 0x20 is also found
            (flagged 'var').
  overlays  casts from a family pointer to some other struct pointer, (X *)zoid, so X
            is another view of the same object
  globals   declarations of the given global arrays (for example Zoid) and their types

usage:
  python -P raw_offsets.py --root REPO --types ZoidState,ZoidStateV2,ZoidStateV3,GZoid \
      --globals Zoid [--json out.json] [--files src/zoid/zoid.cpp ...]
"""
import argparse
import json
import sys
from pathlib import Path

import clang.cindex as ci
from clang.cindex import CursorKind as K, TypeKind as T

BYTE_TYPES = {"u8", "s8", "char", "unsigned char", "signed char"}
SKIP = {K.PAREN_EXPR, K.UNEXPOSED_EXPR}


def strip(c):
    while c is not None and c.kind in SKIP:
        kids = list(c.get_children())
        if len(kids) != 1:
            break
        c = kids[0]
    return c


def record_name(t):
    """Name of the struct a type points to / is an array of, else None."""
    t = t.get_canonical()
    if t.kind == T.POINTER:
        t = t.get_pointee().get_canonical()
    elif t.kind in (T.CONSTANTARRAY, T.INCOMPLETEARRAY):
        t = t.element_type.get_canonical()
    else:
        return None
    if t.kind == T.RECORD:
        name = t.get_declaration().spelling
        return name.rsplit("::", 1)[-1] if name else None
    return None


def is_byte_ptr(t):
    t = t.get_canonical()
    if t.kind != T.POINTER:
        return False
    p = t.get_pointee().get_canonical()
    return p.kind in (T.CHAR_S, T.CHAR_U, T.UCHAR, T.SCHAR)


def binop(c):
    """Operator spelling of a BINARY_OPERATOR cursor."""
    try:
        op = c.binary_operator  # libclang >= 17
        return {"BO_Add": "+", "BO_Sub": "-"}.get(op.name, op.name)
    except AttributeError:
        kids = list(c.get_children())
        lhs_end = kids[0].extent.end.offset
        for tok in c.get_tokens():
            if tok.extent.start.offset >= lhs_end and tok.kind.name == "PUNCTUATION":
                return tok.spelling
        return None


def literal_value(c):
    c = strip(c)
    if c is None or c.kind != K.INTEGER_LITERAL:
        return None
    toks = list(c.get_tokens())
    if not toks:
        return None
    s = toks[0].spelling.rstrip("uUlL")
    try:
        return int(s, 0) if not (s.startswith("0") and s[1:2].isdigit()) else int(s, 8)
    except ValueError:
        return None


def family_base(c, types):
    """If c is a cast to a byte pointer of a family-typed expression, return the family name."""
    c = strip(c)
    if c is None or c.kind != K.CSTYLE_CAST_EXPR or not is_byte_ptr(c.type):
        return None
    kids = [k for k in c.get_children() if k.kind != K.TYPE_REF]
    if not kids:
        return None
    inner = strip(kids[-1])
    name = record_name(inner.type)
    return name if name in types else None


def analyze_file(index, path, args, root):
    lang = ["-x", "c++", "-std=gnu++14"] if path.suffix == ".cpp" else ["-x", "c", "-std=gnu11"]
    cargs = ["--target=x86_64-pc-windows-gnu", "-fsigned-char", "-nostdinc", "-w", *lang,
             "-include", str(root / "include" / "pc_compat.h"), "-I", str(root / "include"), "-I", str(path.parent)]
    tu = index.parse(str(path), args=cargs)
    types = set(args.types.split(","))
    globals_ = set(args.globals.split(",")) if args.globals else set()
    rel = str(path.relative_to(root)).replace("\\", "/")
    offsets, overlays, decls = [], [], []

    def loc(c):
        lc = c.location
        return lc.line, lc.column

    def walk(c, parents=()):
        if c.location.file and Path(c.location.file.name).resolve() != path.resolve() and c.kind != K.TRANSLATION_UNIT:
            # only analyze code in this file (headers are analyzed through their own users' code)
            if c.kind not in (K.TRANSLATION_UNIT,):
                return
        if c.kind == K.VAR_DECL and c.spelling in globals_:
            decls.append({"file": rel, "line": c.location.line, "name": c.spelling, "type": c.type.spelling,
                          "record": record_name(c.type)})
        if c.kind == K.BINARY_OPERATOR and binop(c) in ("+", "-"):
            kids = list(c.get_children())
            if len(kids) == 2:
                lhs, rhs = kids
                val = literal_value(rhs)
                if val is not None:
                    fam = family_base(lhs, types)
                    var = False
                    if fam is None:
                        # ((u8 *)base + variable) + LITERAL
                        l2 = strip(lhs)
                        if l2 is not None and l2.kind == K.BINARY_OPERATOR and binop(l2) == "+":
                            k2 = list(l2.get_children())
                            if len(k2) == 2 and literal_value(k2[1]) is None:
                                fam = family_base(k2[0], types)
                                var = fam is not None
                    if fam is not None:
                        r = strip(rhs)
                        tok = list(r.get_tokens())[0]
                        access = None
                        for p in reversed(parents):
                            if p.kind in SKIP:
                                continue
                            if p.kind == K.CSTYLE_CAST_EXPR:
                                access = p.type.spelling
                            break
                        offsets.append({"access": access, "file": rel, "line": tok.location.line, "col": tok.location.column,
                                        "offset": tok.extent.start.offset, "text": tok.spelling,
                                        "value": val if binop(c) == "+" else -val, "family": fam, "var": var,
                                        "macro": tok.location.file is None or Path(tok.location.file.name).resolve() != path.resolve()})
        if c.kind == K.CSTYLE_CAST_EXPR:
            target = record_name(c.type)
            if target and target not in types and c.type.get_canonical().kind == T.POINTER:
                kids = [k for k in c.get_children() if k.kind != K.TYPE_REF]
                if kids:
                    src = record_name(strip(kids[-1]).type)
                    if src in types:
                        size = c.type.get_canonical().get_pointee().get_size()
                        overlays.append({"file": rel, "line": c.location.line, "from": src, "to": target, "size64": size})
        for k in c.get_children():
            walk(k, parents + (c,))

    walk(tu.cursor)
    return offsets, overlays, decls


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=".")
    ap.add_argument("--types", required=True)
    ap.add_argument("--globals", default="")
    ap.add_argument("--files", nargs="*")
    ap.add_argument("--json")
    args = ap.parse_args()
    root = Path(args.root).resolve()
    files = [root / f for f in args.files] if args.files else sorted(
        p for p in (root / "src").rglob("*") if p.suffix in (".c", ".cpp") and "sdk" not in p.relative_to(root).parts
        and "runtime" not in p.relative_to(root).parts and "thp" not in p.relative_to(root).parts)
    index = ci.Index.create()
    all_off, all_ov, all_decl = [], [], []
    for f in files:
        o, v, d = analyze_file(index, f, args, root)
        all_off += o
        all_ov += v
        all_decl += d
    print(f"files: {len(files)}  raw offsets: {len(all_off)} (with variable part: {sum(x['var'] for x in all_off)}, "
          f"inside macros: {sum(x['macro'] for x in all_off)})  overlay casts: {len(all_ov)}")
    by_file = {}
    for x in all_off:
        by_file[x["file"]] = by_file.get(x["file"], 0) + 1
    for f, n in sorted(by_file.items(), key=lambda kv: -kv[1]):
        print(f"  {n:4}  {f}")
    ovs = {}
    for x in all_ov:
        ovs.setdefault((x["to"], x["size64"]), set()).add(x["file"])
    print("overlay types (cast from a family pointer):")
    for (name, size), fs in sorted(ovs.items()):
        print(f"  {name:28} sizeof64=0x{size:X}  in {', '.join(sorted(fs))}")
    print("global declarations:")
    for d in all_decl:
        print(f"  {d['file']}:{d['line']}  {d['type']}  -> {d['record']}")
    if args.json:
        Path(args.json).write_text(json.dumps({"offsets": all_off, "overlays": all_ov, "globals": all_decl}, indent=1), encoding="utf-8")


if __name__ == "__main__":
    sys.exit(main())
