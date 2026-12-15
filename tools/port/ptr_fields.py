"""Infer which fields of a runtime struct are pointers, from the original game binary.

Reads zoidR.elf (the linked game with symbols and relocations, shipped on the disc),
disassembles every function, and follows registers that hold a pointer to the struct
(function parameters typed as the struct in the decomp sources, or addresses of a global
array of the struct). A word loaded from the struct counts as a pointer field when the
loaded value is later used as an address (load/store base, indexed base, call target) or
passed to a callee parameter that the decomp declares as a pointer.

usage:
  python -P ptr_fields.py --elf zoidR.elf --src src --size 0x1F98 \
      --types ZoidState,ZoidStateV2,GZoid --array Zoid [--json out.json]
"""
import argparse
import json
import re
import sys
from collections import defaultdict
from pathlib import Path

import capstone
from capstone import ppc as cppc
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

R_PPC_ADDR16_LO = 4
R_PPC_ADDR16_HA = 6
R_PPC_EMB_SDA21 = 109

LOADS = {"lwz": 4, "lwzu": 4, "lhz": 2, "lhzu": 2, "lha": 2, "lhau": 2, "lbz": 1, "lbzu": 1,
         "lfs": 4, "lfsu": 4, "lfd": 8, "lfdu": 8, "lmw": 4, "psq_l": 8}
STORES = {"stw": 4, "stwu": 4, "sth": 2, "sthu": 2, "stb": 1, "stbu": 1,
          "stfs": 4, "stfsu": 4, "stfd": 8, "stfdu": 8, "stmw": 4, "psq_st": 8}
INDEXED = {"lwzx", "lhzx", "lhax", "lbzx", "lfsx", "lfdx", "stwx", "sthx", "stbx", "stfsx", "stfdx"}
FLOAT_OPS = {"lfs", "lfsu", "lfd", "lfdu", "stfs", "stfsu", "stfd", "stfdu", "psq_l", "psq_st"}
VOLATILE = [f"r{i}" for i in (0, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12)]


# ---------------------------------------------------------------- decomp signatures
SIG = re.compile(r"(?m)^(?!\s*(?:if|for|while|switch|return|else)\b)[A-Za-z_][\w\s\*]*?\b([A-Za-z_]\w*)\s*\(([^;{}()]*)\)\s*\{")


def parse_signatures(src_root):
    """name -> list of (is_pointer, type_name) per parameter (first definition wins)."""
    sigs = {}
    for path in Path(src_root).rglob("*"):
        if path.suffix not in (".c", ".cpp"):
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        for m in SIG.finditer(text):
            name, params = m.group(1), m.group(2).strip()
            if name in sigs:
                continue
            out = []
            if params and params != "void":
                for p in params.split(","):
                    p = p.strip()
                    if not p or p == "...":
                        continue
                    is_ptr = "*" in p or "[" in p
                    tname = re.sub(r"\b(const|volatile|struct|unsigned|signed)\b", "", p)
                    tname = tname.replace("*", " ").split()
                    out.append((is_ptr, tname[0] if tname else ""))
            sigs[name] = out
    return sigs


# ---------------------------------------------------------------- analysis
class Evidence:
    def __init__(self):
        self.f = defaultdict(lambda: defaultdict(int))  # offset -> kind -> count
        self.where = defaultdict(set)  # (offset, kind) -> functions

    def add(self, off, kind, func):
        self.f[off][kind] += 1
        if len(self.where[(off, kind)]) < 4:
            self.where[(off, kind)].add(func)


def analyze(args):
    elf = ELFFile(open(args.elf, "rb"))
    text = elf.get_section_by_name(".text")
    tbase, tdata = text["sh_addr"], text.data()
    symtab = elf.get_section_by_name(".symtab")
    syms = list(symtab.iter_symbols())
    addr2name = {s["st_value"]: s.name for s in syms if s["st_info"]["type"] == "STT_FUNC"}
    funcs = [(s.name, s["st_value"], s["st_size"]) for s in syms
             if s["st_info"]["type"] == "STT_FUNC" and s["st_size"] and tbase <= s["st_value"] < tbase + len(tdata)]

    array_syms = set(args.array.split(",")) if args.array else set()
    # relocations in .text: instruction address -> (type, symbol name, addend)
    relocs = {}
    for sec in elf.iter_sections():
        if isinstance(sec, RelocationSection) and sec.name == ".rela.text":
            for r in sec.iter_relocations():
                sym = symtab.get_symbol(r["r_info_sym"])
                relocs[r["r_offset"]] = (r["r_info_type"], sym.name, r["r_addend"])

    sigs = parse_signatures(args.src)
    types = set(args.types.split(","))
    size = args.size
    md = capstone.Cs(capstone.CS_ARCH_PPC, capstone.CS_MODE_32 | capstone.CS_MODE_BIG_ENDIAN)
    md.detail = True
    ev = Evidence()
    seeded = 0

    for name, start, fsize in funcs:
        sig = sigs.get(name)
        regs = {}  # reg -> ("Z", off) | ("F", off) | ("HA", sym)
        if sig:
            for i, (is_ptr, tname) in enumerate(sig[:8]):
                if is_ptr and tname in types:
                    regs[f"r{3 + i}"] = ("Z", 0)
                    seeded += 1
        code = tdata[start - tbase:start - tbase + fsize]
        for ins in md.disasm(code, start):
            m = ins.mnemonic.rstrip(".")
            ops = ins.operands
            rel = relocs.get(ins.address) or relocs.get(ins.address + 2)

            def R(op):
                return ins.reg_name(op.reg) if op.type == cppc.PPC_OP_REG else None

            def use_as_address(reg):
                v = regs.get(reg)
                if v and v[0] == "F":
                    ev.add(v[1], "ptr_deref", name)

            # address formation for the global array (lis rX, Zoid@ha ; addi rY, rX, Zoid@l)
            if rel and rel[1] in array_syms:
                rtype, _, addend = rel
                if m in ("lis",) and rtype == R_PPC_ADDR16_HA:
                    regs[R(ops[0])] = ("HA", addend)
                    continue
                if m in ("addi", "ori") and rtype == R_PPC_ADDR16_LO:
                    regs[R(ops[0])] = ("Z", addend % size)
                    continue
                if m in LOADS or m in STORES:
                    off = addend % size
                    kind = "float" if m in FLOAT_OPS else f"{'load' if m in LOADS else 'store'}{LOADS.get(m) or STORES.get(m)}"
                    ev.add(off, kind, name)
                    if m == "lwz":
                        regs[R(ops[0])] = ("F", off)
                    elif m in LOADS:
                        regs.pop(R(ops[0]), None)
                    continue

            if m in LOADS or m in STORES:
                if len(ops) >= 2 and ops[1].type == cppc.PPC_OP_MEM:
                    base = ins.reg_name(ops[1].mem.base)
                    disp = ops[1].mem.disp
                    dst = R(ops[0])
                    use_as_address(base)
                    bv = regs.get(base)
                    if bv and bv[0] == "Z":
                        off = bv[1] + disp
                        width = LOADS.get(m) or STORES.get(m)
                        if m in FLOAT_OPS:
                            ev.add(off, "float", name)
                        else:
                            ev.add(off, f"{'load' if m in LOADS else 'store'}{width}", name)
                        if m in STORES and m == "stw":
                            sv = regs.get(dst)
                            if sv and sv[0] == "Z":
                                ev.add(off, "ptr_store", name)
                    if m in LOADS:
                        if m == "lwz" and bv and bv[0] == "Z":
                            regs[dst] = ("F", bv[1] + disp)
                        elif m != "lmw":
                            regs.pop(dst, None)
                    if m.endswith("u") and bv and bv[0] == "Z":
                        regs[base] = ("Z", bv[1] + disp)
                continue

            if m in INDEXED:
                use_as_address(R(ops[1]))
                use_as_address(R(ops[2]))
                if m.startswith("l"):
                    regs.pop(R(ops[0]), None)
                continue

            if m in ("mr", "or") and len(ops) >= 2 and all(o.type == cppc.PPC_OP_REG for o in ops):
                src = R(ops[1])
                if m == "or" and len(ops) == 3 and R(ops[1]) != R(ops[2]):
                    regs.pop(R(ops[0]), None)
                    continue
                if src in regs:
                    regs[R(ops[0])] = regs[src]
                else:
                    regs.pop(R(ops[0]), None)
                continue

            if m in ("addi", "subi") and len(ops) == 3 and ops[2].type == cppc.PPC_OP_IMM:
                sv = regs.get(R(ops[1]))
                imm = ops[2].imm if m == "addi" else -ops[2].imm
                if sv and sv[0] == "Z":
                    regs[R(ops[0])] = ("Z", sv[1] + imm)
                elif sv and sv[0] == "F":
                    ev.add(sv[1], "ptr_arith", name)
                    regs.pop(R(ops[0]), None)
                else:
                    regs.pop(R(ops[0]), None)
                continue

            if m == "add" and len(ops) == 3:
                a, b = regs.get(R(ops[1])), regs.get(R(ops[2]))
                z = a if a and a[0] == "Z" else b if b and b[0] == "Z" else None
                if z:
                    regs[R(ops[0])] = z
                else:
                    regs.pop(R(ops[0]), None)
                continue

            if m == "mtctr":
                use_as_address(R(ops[0]))
                continue

            if m in ("cmpwi", "cmpw", "cmplw", "cmplwi"):
                for o in ops:
                    v = regs.get(R(o)) if o.type == cppc.PPC_OP_REG else None
                    if v and v[0] == "F":
                        imm = [x.imm for x in ops if x.type == cppc.PPC_OP_IMM]
                        ev.add(v[1], "cmp_zero" if imm == [0] else "int_cmp" if imm else "cmp_reg", name)
                continue

            if m in ("bl",):
                target = ops[0].imm if ops and ops[0].type == cppc.PPC_OP_IMM else None
                callee = addr2name.get(target) or (rel[1] if rel else None)
                csig = sigs.get(callee)
                for i in range(8):
                    v = regs.get(f"r{3 + i}")
                    if v and v[0] == "F" and csig and i < len(csig):
                        ev.add(v[1], "arg_ptr" if csig[i][0] else "arg_int", name)
                for r in VOLATILE:
                    regs.pop(r, None)
                continue

            if m in ("bctrl", "blrl"):
                for r in VOLATILE:
                    regs.pop(r, None)
                continue

            # any other instruction writing a GPR destroys what we knew about it
            if ops and ops[0].type == cppc.PPC_OP_REG and m not in ("stw", "cmpwi", "b", "beq", "bne", "blt", "bgt", "ble", "bge", "blr", "bctr"):
                dst = R(ops[0])
                for o in ops[1:]:
                    v = regs.get(R(o)) if o.type == cppc.PPC_OP_REG else None
                    if v and v[0] == "F":
                        ev.add(v[1], "int_math" if m not in ("rlwinm", "clrlwi", "srawi", "extsh", "extsb") else "bit_math", name)
                regs.pop(dst, None)

    return ev, seeded


def classify(kinds):
    ptr = kinds.get("ptr_deref", 0) + kinds.get("arg_ptr", 0) + kinds.get("ptr_store", 0)
    intish = kinds.get("int_math", 0) + kinds.get("bit_math", 0) + kinds.get("int_cmp", 0) + kinds.get("arg_int", 0)
    if kinds.get("float"):
        return "float" if not ptr else "CONFLICT"
    if ptr and not intish:
        return "pointer"
    if ptr and intish:
        return "CONFLICT"
    w = [k for k in kinds if k.startswith(("load", "store"))]
    return "int" if w else "?"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--elf", required=True)
    ap.add_argument("--src", required=True)
    ap.add_argument("--size", type=lambda s: int(s, 0), required=True)
    ap.add_argument("--types", required=True)
    ap.add_argument("--array", default="")
    ap.add_argument("--json")
    args = ap.parse_args()
    ev, seeded = analyze(args)
    rows = []
    for off in sorted(ev.f):
        if off < 0 or off >= args.size:
            continue
        kinds = dict(ev.f[off])
        rows.append({"offset": off, "class": classify(kinds), "evidence": kinds,
                     "examples": {k: sorted(ev.where[(off, k)]) for k in kinds}})
    counts = defaultdict(int)
    for r in rows:
        counts[r["class"]] += 1
    print(f"seeded params: {seeded}  offsets seen: {len(rows)}  " + "  ".join(f"{k}={v}" for k, v in sorted(counts.items())))
    for r in rows:
        if r["class"] in ("pointer", "CONFLICT"):
            ev_s = ", ".join(f"{k}:{v}" for k, v in sorted(r["evidence"].items()))
            print(f"  0x{r['offset']:04X}  {r['class']:<8}  {ev_s}")
    if args.json:
        Path(args.json).write_text(json.dumps(rows, indent=1), encoding="utf-8")


if __name__ == "__main__":
    sys.exit(main())
