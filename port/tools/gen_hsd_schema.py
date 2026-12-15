"""Generate the HSD archive schema used by the data extractor.

Parses the decomp's HSD headers with libclang twice: for the GameCube (powerpc-eabi,
32-bit big-endian: the layout of the data on disc) and for the 64-bit port (the layout
the game expects in memory). Every struct reachable from the archive roots is emitted
with both layouts into port/extract/hsd_schema.inc, plus port/game/hsd_schema_check.c,
which the game build compiles to assert the 64-bit offsets still match the headers.

usage: python -P port/tools/gen_hsd_schema.py [--repo .]
"""
import argparse
from pathlib import Path

import clang.cindex as ci

HEADERS = ["joint.h", "dobj.h", "pobj.h", "mobj.h", "tobj.h", "aobj.h", "fobj.h", "jobj.h", "robj.h", "spline.h",
           "texp.h", "fog.h", "lobj.h", "cobj.h", "wobj.h", "model_archive.h", "port64/hsd_sets.h"]
ROOTS = ["ModelAnimationTable", "ModelAnimation", "HSD_JObjDesc"]
# fields the headers declare as void * that point to a known struct in archive data
RETYPE = {
    ("HSD_MObjDesc", "texdesc"): "HSD_TObjDesc",
    ("HSD_MatAnim", "texanim"): "HSD_TexAnim",
    ("HSD_JObjDesc__u", "spline"): "HSD_Spline",
    # declared as descriptor ** (the game reads only the first word); really {desc, anims}
    ("ModelAnimationTable", "camera"): "HSD_CameraSet",
    ("ModelAnimationTable", "fog"): "HSD_FogSet",
}
# pointers to data the GX layer reads in GameCube byte order: copied, never swapped
RAW = {("HSD_TlutDesc", "lut")}
TARGET32 = "powerpc-unknown-eabi"


def scalar_elem(t):
    """Element size to byte-swap a buffer of t with: the scalar size, the common size of a
    struct made only of same-size scalars (Vec3: 4), 0 for bytes / void / functions (copied
    raw), None for structs with mixed field sizes or pointers."""
    t = t.get_canonical()
    while t.kind == ci.TypeKind.CONSTANTARRAY:
        t = t.get_array_element_type().get_canonical()
    if t.kind == ci.TypeKind.RECORD:
        sizes = set()
        for f in t.get_fields():
            e = scalar_elem(f.type)
            if e is None or f.type.get_canonical().kind == ci.TypeKind.POINTER:
                return None
            sizes.add(e)
        return sizes.pop() if len(sizes) == 1 else None
    if t.kind == ci.TypeKind.POINTER:
        return None
    if t.kind in (ci.TypeKind.VOID, ci.TypeKind.FUNCTIONPROTO, ci.TypeKind.FUNCTIONNOPROTO) or t.get_size() <= 1:
        return 0
    return t.get_size()
TARGET64 = "x86_64-w64-windows-gnu"

# field kinds (keep in sync with port/extract/hsd_convert.c)
F_SCALAR, F_STRUCT, F_PTR, F_PTRPTR, F_BLOB = range(5)
KIND_NAMES = ["F_SCALAR", "F_STRUCT", "F_PTR", "F_PTRPTR", "F_BLOB"]


def parse(repo, target):
    src = "\n".join(f'#include "{h}"' for h in HEADERS)
    tu = ci.Index.create().parse("schema.c", args=[f"--target={target}", "-nostdinc", "-w", "-x", "c", "-std=gnu11",
                                                   f"-I{repo}/include", "-fsigned-char", "-ffreestanding"],
                                 unsaved_files=[("schema.c", src)])
    errs = [str(d) for d in tu.diagnostics if d.severity >= 3]
    if errs:
        raise SystemExit(f"{target}: " + "\n".join(errs[:10]))
    named = {}

    def walk(n):
        for c in n.get_children():
            if c.kind in (ci.CursorKind.STRUCT_DECL, ci.CursorKind.UNION_DECL) and c.is_definition() and c.spelling:
                named.setdefault(c.spelling, c.type)
            elif c.kind == ci.CursorKind.TYPEDEF_DECL:
                ut = c.underlying_typedef_type.get_canonical()
                if ut.kind == ci.TypeKind.RECORD and ut.get_declaration().is_definition():
                    named.setdefault(c.spelling, ut)
    walk(tu.cursor)
    return named


def record_name(t, parent, field):
    d = t.get_declaration()
    if d.spelling and not d.is_anonymous():
        return d.spelling
    return f"{parent}__{field}"


class Schema:
    def __init__(self, named):
        self.named = named
        self.types = {}   # name -> dict
        self.order = []

    def add(self, name, t):
        if name in self.types:
            return
        d = t.get_declaration()
        info = {"name": name, "ctype": t.get_canonical().spelling, "size": t.get_size(), "align": t.get_align(),
                "union": d.kind == ci.CursorKind.UNION_DECL, "fields": [], "anon": d.is_anonymous() or not d.spelling}
        self.types[name] = info
        self.order.append(name)
        for f in t.get_fields():
            if f.is_bitfield():
                raise SystemExit(f"bitfield {name}.{f.spelling} not supported")
            off = f.get_field_offsetof() // 8
            ft = f.type.get_canonical()
            count = 1
            if ft.kind == ci.TypeKind.CONSTANTARRAY:
                count = ft.get_array_size()
                ft = ft.get_array_element_type().get_canonical()
                while ft.kind == ci.TypeKind.CONSTANTARRAY:   # flatten multi-dim scalar arrays
                    count *= ft.get_array_size()
                    ft = ft.get_array_element_type().get_canonical()
            fi = {"name": f.spelling or "(anon)", "off": off, "count": count, "type": None, "elem": ft.get_size()}
            retype = RETYPE.get((name, f.spelling))
            if retype:
                assert ft.kind == ci.TypeKind.POINTER, (name, f.spelling)
                fi.update(kind=F_PTR, type=retype)
                self.add(retype, self.named[retype])
            elif ft.kind == ci.TypeKind.RECORD:
                sub = record_name(ft, name, f.spelling)
                fi.update(kind=F_STRUCT, type=sub)
                self.add(sub, ft)
            elif ft.kind == ci.TypeKind.POINTER:
                pt = ft.get_pointee().get_canonical()
                raw = (name, f.spelling) in RAW
                if pt.kind == ci.TypeKind.RECORD and pt.get_size() > 0 and scalar_elem(pt) is None:
                    sub = record_name(pt, name, f.spelling)
                    fi.update(kind=F_PTR, type=sub)
                    self.add(sub, pt)
                elif pt.kind == ci.TypeKind.POINTER:
                    ppt = pt.get_pointee().get_canonical()
                    if ppt.kind == ci.TypeKind.RECORD and ppt.get_size() > 0 and scalar_elem(ppt) is None:
                        sub = record_name(ppt, name, f.spelling)
                        fi.update(kind=F_PTRPTR, type=sub)
                        self.add(sub, ppt)
                    else:
                        fi.update(kind=F_PTRPTR, type=None, elem=0 if raw else (scalar_elem(ppt) or 0))
                else:
                    fi.update(kind=F_BLOB, elem=0 if raw else (scalar_elem(pt) or 0))
            else:
                fi.update(kind=F_SCALAR)
            info["fields"].append(fi)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", default=".")
    args = ap.parse_args()
    repo = Path(args.repo).resolve()
    s32 = Schema(parse(repo.as_posix(), TARGET32))
    s64 = Schema(parse(repo.as_posix(), TARGET64))
    for r in ROOTS:
        s32.add(r, s32.named[r])
        s64.add(r, s64.named[r])
    assert s32.order == s64.order, "type closure differs between targets"
    idx = {n: i for i, n in enumerate(s32.order)}

    out = ["/* Generated by port/tools/gen_hsd_schema.py from the HSD headers. Do not edit. */", "",
           "enum {"]
    out += [f"    T_{n}," for n in s32.order]
    out += ["    T_COUNT", "};", "", "static const HsdField hsd_fields[] = {"]
    types = []
    nf = 0
    for n in s32.order:
        a, b = s32.types[n], s64.types[n]
        first = nf
        for fa, fb in zip(a["fields"], b["fields"]):
            assert fa["name"] == fb["name"] and fa["kind"] == fb["kind"] and fa["count"] == fb["count"], (n, fa, fb)
            t = f"T_{fa['type']}" if fa["type"] else "-1"
            # scalars: byte size; blobs / pointer arrays of blobs: element size to swap with (0 = raw)
            uses_elem = fa["kind"] in (F_SCALAR, F_BLOB) or (fa["kind"] == F_PTRPTR and not fa["type"])
            elem = fa["elem"] if uses_elem else 0
            assert not uses_elem or fa["elem"] == fb["elem"], (n, fa, fb)
            out.append(f'    {{"{fa["name"]}", 0x{fa["off"]:X}, 0x{fb["off"]:X}, {KIND_NAMES[fa["kind"]]}, {elem}, {fa["count"]}, {t}}}, /* {n} */')
            nf += 1
        types.append(f'    {{"{n}", 0x{a["size"]:X}, 0x{b["size"]:X}, {b["align"]}, {int(a["union"])}, {first}, {nf - first}}},')
    out += ["};", "", "static const HsdType hsd_types[T_COUNT] = {"] + types + ["};", ""]
    (repo / "port/extract").mkdir(exist_ok=True)
    (repo / "port/extract/hsd_schema.inc").write_text("\n".join(out), encoding="utf-8")

    chk = ["/* Generated by port/tools/gen_hsd_schema.py. Fails to compile when the HSD headers no longer",
           "   match the schema the data extractor was built with (rerun the generator). */",
           "#include \"types.h\""] + [f'#include "{h}"' for h in HEADERS] + ["",
           "#define CHECK(c) _Static_assert(c, #c)"]
    for n in s64.order:
        t = s64.types[n]
        if t["anon"]:
            continue
        ct = t["ctype"]
        chk.append(f"CHECK(sizeof({ct}) == 0x{t['size']:X});")
        for f in t["fields"]:
            if f["name"] != "(anon)":
                chk.append(f"CHECK(__builtin_offsetof({ct}, {f['name']}) == 0x{f['off']:X});")
    (repo / "port/game/hsd_schema_check.c").write_text("\n".join(chk) + "\n", encoding="utf-8")
    print(f"types: {len(s32.order)}  fields: {nf}")
    for n in s32.order:
        a, b = s32.types[n], s64.types[n]
        print(f"   {n:32} 0x{a['size']:<4X} -> 0x{b['size']:<4X} {'union' if a['union'] else ''}")


if __name__ == "__main__":
    main()
