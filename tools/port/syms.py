"""Print symbols of zoidR.elf matching names or a regex, with address and size.
Optionally divide the size by an element size to check array lengths.

usage: python -P syms.py ELF name[:0xELEMSIZE] ... [--re REGEX]
"""
import re
import sys

from elftools.elf.elffile import ELFFile


def main():
    elf = ELFFile(open(sys.argv[1], "rb"))
    want, rx = {}, None
    args = sys.argv[2:]
    if "--re" in args:
        i = args.index("--re")
        rx = re.compile(args[i + 1])
        args = args[:i] + args[i + 2:]
    for a in args:
        n, _, sz = a.partition(":")
        want[n] = int(sz, 0) if sz else None
    for s in elf.get_section_by_name(".symtab").iter_symbols():
        if s.name in want or (rx and rx.search(s.name)):
            size = s["st_size"]
            e = want.get(s.name)
            extra = f"  = {size / e:.2f} x 0x{e:X}" if e else ""
            print(f"{s.name:24} 0x{s['st_value']:08X}  size=0x{size:X}  {s['st_info']['type']}{extra}")


if __name__ == "__main__":
    main()
