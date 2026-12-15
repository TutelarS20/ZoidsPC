"""Shared helpers: parse clang record-layout dumps (-fdump-record-layouts-complete)."""
import re
from pathlib import Path

ROW = re.compile(r"^\s*(\d+)(?::(\d+)-(\d+))? \|( +)(.*)$")
PAD = re.compile(r"^(pad|reserved|gap|us_pad|unk)[_\w]*$")


def parse_blocks(text):
    """Yield (struct_name, size, align, fields) for every dumped top-level record.
    fields: list of (offset, type, name) at depth 1."""
    for block in text.split("*** Dumping AST Record Layout")[1:]:
        lines = block.strip("\r\n").splitlines()
        m = ROW.match(lines[0])
        if not m:
            continue
        name = m.group(5).strip().split()[-1]
        size = re.search(r"\[sizeof=(\d+), (?:dsize=\d+, )?align=(\d+)", block)
        fields = []
        for line in lines[1:]:
            r = ROW.match(line)
            if not r or r.group(2):
                continue
            if (len(r.group(4)) - 1) // 2 != 1:
                continue
            parts = r.group(5).strip().rsplit(" ", 1)
            if len(parts) == 2:
                fields.append((int(r.group(1)), parts[0], parts[1]))
        yield name, int(size.group(1)) if size else None, int(size.group(2)) if size else None, fields


def load_views(layout_dir, names, size=None):
    """[(source, struct, size, align, fields)] for every distinct dumped view of the given struct names."""
    views = []
    for path in sorted(Path(layout_dir).glob("*.txt")):
        text = path.read_text(encoding="utf-8", errors="replace")
        seen = set()
        for name, sz, al, fields in parse_blocks(text):
            short = name.rsplit("::", 1)[-1]  # C++ nested records print as Outer::Inner
            if short in names and (size is None or sz == size):
                key = (name, sz, tuple(fields))
                if key not in seen:
                    seen.add(key)
                    views.append((path.stem.split("--", 1)[-1], name, sz, al, fields))
    return views


def is_pad(name):
    return bool(PAD.match(name))


def is_pointer_type(t):
    return "*" in t
