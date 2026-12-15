"""Dump initialized data symbols of zoidR.elf: big-endian words, floats, strings and the
relocations inside them (which word points at which symbol).

usage: python -P dump_data.py ELF NAME [NAME ...]
"""
import struct
import sys
from collections import defaultdict

from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection


def main():
    elf = ELFFile(open(sys.argv[1], "rb"))
    symtab = elf.get_section_by_name(".symtab")
    by_name = defaultdict(list)
    for s in symtab.iter_symbols():
        if s.name:
            by_name[s.name].append(s)
    relocs = {}
    for sec in elf.iter_sections():
        if isinstance(sec, RelocationSection):
            target = elf.get_section(sec["sh_info"])
            for r in sec.iter_relocations():
                sym = symtab.get_symbol(r["r_info_sym"])
                name = sym.name or elf.get_section(sym["st_shndx"]).name
                relocs[r["r_offset"]] = (name, r["r_addend"] + (sym["st_value"] if not sym.name else 0) * 0, sym["st_value"])
    for name in sys.argv[2:]:
        for s in by_name.get(name, []):
            sec = elf.get_section(s["st_shndx"])
            addr, size = s["st_value"], s["st_size"]
            data = sec.data()[addr - sec["sh_addr"]: addr - sec["sh_addr"] + size]
            print(f"== {name}  {sec.name} 0x{addr:08X} size=0x{size:X} {s['st_info']['bind']}")
            for o in range(0, size, 4):
                w = data[o:o + 4]
                if len(w) < 4:
                    print(f"   +{o:03X}  {w.hex()}")
                    continue
                v = struct.unpack(">I", w)[0]
                f = struct.unpack(">f", w)[0]
                rel = relocs.get(addr + o)
                extra = f"  -> {rel[0]}+0x{rel[1]:X}" if rel else ""
                fs = f"  f={f:g}" if 1e-6 < abs(f) < 1e7 else ""
                print(f"   +{o:03X}  0x{v:08X}{fs}{extra}")


if __name__ == "__main__":
    main()
