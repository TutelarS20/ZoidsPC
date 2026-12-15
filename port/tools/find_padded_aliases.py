"""Find local struct copies that reach pointer fields through byte padding sized for the
GameCube ("u8 field_00[0x2C]; HSD_CObj *cobj;"): on the 64-bit port the padding still
spans 0x2C bytes while the real struct's earlier fields grew, so the pointer lands at the
wrong offset. Lists every game struct with a byte-array field followed by a pointer.

usage: python -P find_padded_aliases.py [--repo .] [--filter TEXT]
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import clang.cindex as ci


def scan(path, repo):
    lang = ["-x", "c++", "-std=gnu++14"] if path.suffix == ".cpp" else ["-x", "c", "-std=gnu11"]
    args = ["--target=x86_64-w64-windows-gnu", "-nostdinc", "-w", "-fsigned-char", "-ffreestanding",
            "-include", str(repo / "include/pc_compat.h"), "-I", str(repo / "include"), *lang]
    tu = ci.Index.create().parse(str(path), args=args)
    out = []
    seen = set()

    def walk(n):
        for c in n.get_children():
            if c.kind in (ci.CursorKind.LINKAGE_SPEC, ci.CursorKind.NAMESPACE, ci.CursorKind.UNEXPOSED_DECL):
                walk(c)
            elif c.kind == ci.CursorKind.STRUCT_DECL and c.is_definition() and c.location.file and \
                    Path(c.location.file.name).resolve() == path.resolve():
                fields = list(c.type.get_fields())
                pad_before_ptr = False
                had_pad = False
                for f in fields:
                    ft = f.type.get_canonical()
                    if ft.kind == ci.TypeKind.CONSTANTARRAY and ft.get_array_element_type().get_size() == 1 and ft.get_array_size() >= 8:
                        had_pad = True
                    elif ft.kind == ci.TypeKind.POINTER and had_pad:
                        pad_before_ptr = True
                key = (c.spelling, c.location.line)
                if pad_before_ptr and key not in seen:
                    seen.add(key)
                    desc = []
                    for f in fields:
                        ft = f.type.get_canonical()
                        off = f.get_field_offsetof() // 8
                        desc.append(f"{f.spelling}@0x{off:X}:{f.type.spelling}")
                    out.append((str(path.relative_to(repo)).replace("\\", "/"), c.location.line, c.spelling or "(anon)", desc))
    walk(tu.cursor)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", default=".")
    ap.add_argument("--filter", default="")
    args = ap.parse_args()
    repo = Path(args.repo).resolve()
    files = [p for p in sorted((repo / "src").rglob("*")) if p.suffix in (".c", ".cpp")
             and p.relative_to(repo / "src").parts[0] not in ("sdk", "runtime", "thp")]
    with ThreadPoolExecutor(8) as ex:
        results = [r for res in ex.map(lambda p: scan(p, repo), files) for r in res]
    n = 0
    for f, line, name, desc in results:
        text = " ".join(desc)
        if args.filter and args.filter not in text and args.filter not in name:
            continue
        n += 1
        print(f"{f}:{line} {name}")
        print("    " + "  ".join(desc))
    print(f"-- {n} structs")


if __name__ == "__main__":
    main()
