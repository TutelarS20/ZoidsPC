"""Static triage for the native port. Python stdlib + the build's Clang driver.

No objects are built and no game/data files are opened. See TOOLS.md.
"""

import argparse
from bisect import bisect_right
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
from dataclasses import asdict, dataclass
import fnmatch
from functools import lru_cache
import json
import os
from pathlib import Path
import re
import shlex
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[2]
GAMES = ("vs3", "bl")
NUM = r"(?:0[xX][0-9a-fA-F]+|[0-9]+)"
NAME = r"[A-Za-z_]\w*"
COMMENT = re.compile(r'/\*[\s\S]*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'')
WRAPPER = re.compile(r"\b(?:P64SZ|CO_OFF|(?:__builtin_)?offsetof|(?:ZS|CS|EF|L1|LS|MS|WS|GO)_[0-9A-Fa-f]+)\b")
SIZES = {
    **dict.fromkeys(("char", "signed char", "unsigned char", "u8", "s8", "byte", "uchar", "bool"), 1),
    **dict.fromkeys(("short", "unsigned short", "s16", "u16", "ushort"), 2),
    **dict.fromkeys(("int", "uint", "unsigned int", "long", "unsigned long", "s32", "u32", "float", "f32", "ulong"), 4),
    **dict.fromkeys(("double", "f64", "long long", "unsigned long long", "s64", "u64"), 8),
    **{f"{p}{n}": n for p in ("undefined", "int", "uint", "float") for n in (1, 2, 4, 8)},
}
SIZE_ARG = {"memcpy": 2, "memmove": 2, "memset": 2, "malloc": 0, "calloc": 1,
            "realloc": 1, "fread": 1, "sMalloc": 0, "OSAlloc": 0}
SWAP = re.compile(r"(?:__builtin_bswap|bswap|swap|read_be|readBE|be|SDL_Swap|ntoh)_?(16|32|64|s|l)$", re.I)


def read(path):
    return path.read_text(encoding="utf-8", errors="replace")


def uncomment(text):
    return COMMENT.sub(lambda m: re.sub(r"[^\n]", " ", m[0]) if m[0].startswith("/") else m[0], text)


def number(s):
    return int(s, 16 if s.lower().startswith("0x") else 10)


def hx(value):
    return f"{value:#x}"


def clean_type(t):
    return re.sub(r"\b(?:const|volatile|restrict|struct|union|class)\b", "", t).strip()


def width(t, ptr=8):
    t = clean_type(t)
    if t.endswith("*") or t in ("uptr", "sptr", "size_t", "uintptr_t", "intptr_t"):
        return ptr
    arrays = re.findall(r"\[(\d+)\]", t)
    t = re.sub(r"\[\d+\]", "", t).strip()
    w = SIZES.get(" ".join(t.split()))
    for count in arrays:
        if w is not None:
            w *= int(count)
    return w


@dataclass(frozen=True)
class Field:
    offset: int
    type: str


@dataclass
class Layout:
    size: int
    fields: dict


def parse_layouts(text):
    layouts = {}
    for block in text.split("*** Dumping AST Record Layout"):
        head = re.search(r"^\s*0 \| (?:struct|union|class) (.+)$", block, re.M)
        size = re.search(r"\[sizeof=(\d+)", block)
        if not head or not size or not re.fullmatch(r"[\w:]+", head[1]):
            continue
        # Exactly three spaces after the pipe: nested rows are not direct members.
        fields = {name: Field(int(off), t) for off, t, name in
                  re.findall(r"^ *(\d+) \| {3}(\S.*?) (" + NAME + r")$", block, re.M)}
        layouts[head[1]] = Layout(int(size[1]), fields)
    return layouts


def kinds(n):
    return n.get("inner", [])


def loc(point):
    return point.get("expansionLoc", point)


def kind(n):
    return n.get("kind")


CASTS = {"ImplicitCastExpr", "CStyleCastExpr", "CXXReinterpretCastExpr", "CXXStaticCastExpr",
         "CXXConstCastExpr", "ParenExpr", "ConstantExpr", "ExprWithCleanups"}


def peel(n):
    while kind(n) in CASTS and len(kinds(n)) == 1:
        n = kinds(n)[0]
    return n


def chain(n):
    yield n
    while kind(n) in CASTS and len(kinds(n)) == 1:
        n = kinds(n)[0]
        yield n


def qtype(n):
    return n.get("type", {}).get("qualType", "")


def element(n):
    t = clean_type(qtype(n))
    if t.endswith("*"):
        return t[:-1].strip()
    return re.sub(r"\[[^\]]*\]$", "", t).strip() if t.endswith("]") else ""


def ref(n):
    return peel(n).get("referencedDecl", {})


def opname(n):
    return n.get("opcode")


def call(n):
    children = kinds(n)
    if kind(n) == "CallExpr" and children:
        return ref(children[0]).get("name", "").removeprefix("__builtin_"), children[1:]
    return "", []


def constant(n, game=None):
    n = peel(n)
    if kind(n) == "IntegerLiteral":
        return int(n["value"])
    cs = kinds(n)
    if kind(n) == "ConditionalOperator" and len(cs) == 3:
        games = game_condition(cs[0])
        if games and game:
            return constant(cs[1 if game in games else 2], game)
    if kind(n) == "UnaryOperator" and opname(n) in ("+", "-"):
        a = constant(cs[0], game)
        return a if opname(n) == "+" or a is None else -a
    if kind(n) == "BinaryOperator" and opname(n) in ("+", "-", "*", "/"):
        a, b = (constant(c, game) for c in cs)
        if a is not None and b is not None:
            op = opname(n)
            return a + b if op == "+" else a - b if op == "-" else a * b if op == "*" else a // b if b else None
    return None


def game_condition(n):
    n = peel(n)
    target = ref(n).get("name")
    name, _ = call(n)
    # Current PORT_IS_* macros expand to comparisons on runtime getters/variables.
    if target in ("PORT_IS_VS3", "port_is_vs3") or name == "port_is_vs3":
        return {"vs3"}
    if opname(n) == "!" and kinds(n) and (g := game_condition(kinds(n)[0])):
        return set(GAMES) - g
    if opname(n) in ("==", "!=") and len(kinds(n)) == 2:
        a, b = map(peel, kinds(n))
        for var, val in ((a, b), (b, a)):
            if ref(var).get("name") == "port_game" and ref(val).get("name") in ("PORT_GAME_VS3", "PORT_GAME_BL"):
                yes = {ref(val)["name"].rsplit("_", 1)[-1].lower()}
                return yes if opname(n) == "==" else set(GAMES) - yes
    return None


def game_from_text(text):
    compact = re.sub(r"\s+", "", text).strip("()")
    if compact == "PORT_IS_VS3":
        return {"vs3"}
    if compact == "!PORT_IS_VS3":
        return {"bl"}
    return None


@dataclass
class Finding:
    confidence: str
    check: str
    path: str
    line: int
    function: str
    code: str
    why: str
    game: str = ""
    gc_offset: int | None = None
    pc_offset: int | None = None
    actual_offset: int | None = None
    gc_size: int | None = None
    pc_size: int | None = None
    evidence: str = ""


def split_args(text):
    """Split a C argument list without splitting nested calls or quoted strings."""
    parts, start, depth = [], 0, 0
    tokens = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[()[\]{},]')
    for m in tokens.finditer(text):
        c = m[0]
        if c in ("(", "[", "{"):
            depth += 1
        elif c in (")", "]", "}"):
            depth -= 1
        if depth < 0 or (c == "," and depth == 0):
            parts.append(text[start:m.start()].strip())
            start = m.end()
        if depth < 0:
            return parts
    return parts + [text[start:].strip()]


def ghidra_accesses(text, params):
    """Return offsets/widths; assume named-global arithmetic is byte based only for casts."""
    out = defaultdict(set)
    for m in re.finditer(r"\*\s*\(\s*([\w ]+?)\s*(\*+)\s*\)\s*\(\s*(" + NAME +
                         r")\s*([+-][^;()\n]*?)\)", text):
        t, stars, base, expr = m.groups()
        end = re.search(r"([+-])\s*(" + NUM + r")\s*$", expr)
        w = width(t + " *" * (len(stars) - 1), 4)
        if end and w and end[1] == "+":
            scale = params.get(base) or 1  # Ghidra also keeps some pointers in int parameters.
            if scale:
                out[base].add((number(end[2]) * scale, w))
        elif w and re.fullmatch(r"\+\s*\w+\s*\*\s*" + NUM, expr.strip()):
            out[base].add((0, w))
    for base, scale in params.items():
        if not scale:
            continue
        for m in re.finditer(r"\b" + base + r"\s*\[\s*(" + NUM + r")\s*\]", text):
            out[base].add((number(m[1]) * scale, scale))
        if re.search(r"\*\s*" + base + r"\b", text):
            out[base].add((0, scale))
    for base, off, w in re.findall(r"\b(" + NAME + r")\._(\d+)_(\d+)_", text):
        out[base].add((int(off), int(w)))
    return out


@lru_cache(maxsize=4096)
def original(directory, name):
    path = directory / (name + ".c")
    if not path.is_file():
        return None
    text = uncomment(read(path))
    sig = re.search(r"\b" + re.escape(name) + r"\s*\(", text)
    params, floats = {}, set()
    if sig:
        for arg in split_args(text[sig.end():]):
            m = re.fullmatch(r"(.+?)\s*(param_\d+)", arg)
            if m:
                params[m[2]] = width(m[1].rstrip()[:-1], 4) if m[1].rstrip().endswith("*") else None
                if clean_type(m[1]) in ("float", "double", "float4", "float8"):
                    floats.add(m[2])
    body = text.partition("{")[2]
    sizes = defaultdict(list)
    for m in re.finditer(r"\b(" + "|".join(SIZE_ARG) + r")\s*\(", body):
        op = m[1]
        args = split_args(body[m.end():])
        i = SIZE_ARG[op]
        if i >= len(args) or not re.fullmatch(NUM, args[i]):
            continue
        dst = re.match(NAME, args[0]) if i and op not in ("calloc", "fread") else None
        stride = re.search(r"\bparam_\d+\s*\*\s*(" + NUM + r")\b", args[0]) if dst else None
        sizes[op].append((dst[0] if dst else "", number(args[i]), number(stride[1]) if stride else None))
    return params, ghidra_accesses(body, params), sizes, str(path), floats


@dataclass
class Schema:
    path: str
    name: str
    stride: int
    runs: list


class Extractor:
    def __init__(self, root, source=None, converter=None):
        raw = uncomment(converter if converter is not None else read(root / "port/extract/raw_convert.c"))
        self.source = source if source is not None else read(root / "port/extract/raw_tables.inc")
        self.schemas = {}
        self.tables = {}
        self.vs3 = {}
        self.globals = {}
        for m in re.finditer(r"\bRawField\s+(\w+)\[\]\s*=\s*\{(.*?)\};", uncomment(self.source), re.S):
            self.tables[m[1]] = [
                (*map(number, row.groups()), self.source.count("\n", 0, m.start(2) + row.start()) + 1)
                for row in re.finditer(r"\{\s*(" + NUM + r")\s*,\s*([24])\s*,\s*(" + NUM + r")\s*\}", m[2])]
        for m in re.finditer(r'(?:\b(\w+)\s*=\s*)?TABLE\("([^"]+)",\s*(\w+),\s*(' + NUM + r')\)', raw):
            var, path, name, stride = m.groups()
            schema = Schema(path, name, number(stride), self.tables.get(name, []))
            if var:
                self.vs3[var] = schema
            else:
                self.schemas[path] = schema
        # Follow the actual VS III dispatch, not the table variable's spelling.
        self.overrides = {base: self.vs3[var] for base, var in re.findall(
            r"raw_game\s*==\s*RAW_GAME_VS3\s*&&\s*tables\[i\]\.fields\s*==\s*(\w+)\)\s*return\s*&(\w+)", raw)
                          if var in self.vs3}
        paths_by_schema = {s.name: p for p, s in self.schemas.items()}
        for m in re.finditer(r"/\*\s*(\w+)\s*<-\s*(\S+)\s*\*/", self.source):
            self.globals[m[1]] = m[2].lower()
        for m in re.finditer(r"/\*\s*(etc/\S+)\s+\((\w+),.*?\*/\s*(?:/\*.*?\*/\s*)*static const RawField (\w+)", self.source, re.S):
            if m[3] in paths_by_schema:
                self.globals[m[2]] = paths_by_schema[m[3]]
        dispatch = raw.split("RawResult raw_convert(", 1)[-1]
        self.extensions = set(re.findall(r'has_ext\(rel,\s*"([^"]+)"\)', dispatch)) | {".mg"}
        self.exact = set(re.findall(r'path_match\(rel,\s*"([^"]+)"\)', dispatch))
        self.fixed = {}
        for ext, converter_name in re.findall(
                r'has_ext\(rel,\s*"([^"]+)"\)\)\s*fn = (\w+)', dispatch):
            m = re.search(r"\bint " + converter_name + r"\(Ctx \*c\)\s*\{(.*?)^\}", raw, re.S | re.M)
            if not m:
                continue
            body = m[1]
            runs = self.fixed_runs(body, raw, m.start(1))
            if runs:
                self.fixed[ext] = runs

    @staticmethod
    def fixed_runs(body, raw, start):
        """Recognize simple converters consisting solely of constant-offset swaps.

        Mixed loops/aliases/variable counts are deliberately left unknown.
        """
        swaps = list(re.finditer(r"\bswap(16|32)\(\s*c->buf(?:\s*\+\s*(" + NUM +
                                 r"))?\s*,\s*(" + NUM + r")(?:\s*/\s*(2|4))?\s*\);", body))
        if not swaps or len(swaps) != len(re.findall(r"\bswap(?:16|32)\(", body)):
            return None
        conditional = re.search(r"if\s*\(raw_game\s*==\s*RAW_GAME_VS3\)\s*\{([^{}]*)\}", body)
        if re.search(r"\b(?:for|while|memcpy)\b", body):
            return None
        runs = {g: [] for g in GAMES}
        for m in swaps:
            vs3 = conditional and conditional.start(1) <= m.start() < conditional.end(1)
            off = number(m[2]) if m[2] else 0
            n = number(m[3]) // int(m[4] or 1)
            w = int(m[1]) // 8
            for game in ("vs3",) if vs3 else GAMES:
                runs[game].append((off, w, n, raw.count("\n", 0, start + m.start()) + 1))
        return runs

    def lookup(self, path, game):
        path = re.sub(r"%0?\d*d", "*", path.lower().replace("\\", "/"))
        for pattern, table in self.schemas.items():
            if fnmatch.fnmatchcase(path, pattern):
                return self.overrides.get(table.name, table) if game == "vs3" else table
        ext = Path(path).suffix.lower()
        if ext in self.fixed:
            return Schema(path, ext, 1 << 32, self.fixed[ext][game])
        return None

    def unhandled(self, path):
        # .dat/.bin and extensionless reads may be HSD archives or runtime-converted.
        return (Path(path).suffix.lower() not in self.extensions | {".dat", ".bin", ""} and
                path.lower() not in self.exact)

    def audit(self):
        findings = []
        for schema in [*self.schemas.values(), *self.overrides.values()]:
            intervals = {}
            for off, w, count, line in schema.runs:
                issues = set()
                for start in range(off, off + w * count, w):
                    for i in range(start, start + w):
                        if i in intervals:
                            issues.add("overlaps another swap (can reverse bytes twice)")
                        intervals[i] = line
                        if i >= schema.stride:
                            issues.add("extends beyond the record stride")
                for issue in sorted(issues):
                    findings.append(Finding("high", "extract-schema", "port/extract/raw_tables.inc", line,
                                            schema.name, self.source.splitlines()[line - 1].strip(),
                                            f"{schema.path}: swap run at {hx(off)} {issue}.",
                                            "vs3" if schema in self.overrides.values() else "", gc_offset=off))
        return findings


def pointer_permutation(schema, offset, width_):
    """Compare byte order, not just whether any swap happens to cover the field."""
    offset %= schema.stride
    touched = {}
    for start, w, count, _ in schema.runs:
        # Preserve converter order, including accidentally overlapping swap runs.
        lo = max(0, (offset - start) // w)
        hi = min(count, (offset + width_ - start + w - 1) // w)
        for s in range(start + w * lo, start + w * hi, w):
            if s < offset + width_ and s + w > offset:
                before = [touched.get(i, i) for i in range(s, s + w)]
                touched.update(zip(range(s, s + w), reversed(before)))
    actual = [touched.get(i, i) for i in range(offset, offset + width_)]
    return actual == list(reversed(range(offset, offset + width_))), actual == list(range(offset, offset + width_))


class Unit:
    def __init__(self, path, source, pc, gc, common, extractor, originals, vs3_only):
        self.path, self.source = path, source
        self.newlines = [-1] + [m.start() for m in re.finditer(b"\n", source)]
        self.pc, self.gc, self.common = pc, gc, common
        self.extractor, self.originals, self.vs3_only = extractor, originals, vs3_only
        self.findings = []
        self.stats = Counter()
        self.aliases = {}
        self.callsites = defaultdict(list)
        self.formats = {}
        self.loaded = {}
        self.into_reads = defaultdict(list)
        self.known_pairs = {}

    def text(self, node):
        r = node.get("range", {})
        a, b = loc(r.get("begin", {})), loc(r.get("end", {}))
        if "offset" in a and "offset" in b and "includedFrom" not in a:
            return self.source[a["offset"]:b["offset"] + b.get("tokLen", 1)].decode("utf-8", "replace")
        return ""

    def emit(self, confidence, check, node, why, **kwargs):
        start = loc(node.get("range", {}).get("begin", {})).get("offset")
        if start is None:
            return
        text = " ".join(self.text(node).split())
        if not text:
            return
        self.findings.append(Finding(confidence, check, self.path, bisect_right(self.newlines, start - 1),
                                     self.function, text, why, **kwargs))

    def record(self, name, gc=False):
        layouts = self.gc if gc else self.pc
        fallback = self.common[0 if gc else 1]
        return layouts.get(name) or fallback.get(name)

    def fields(self, t):
        p, g = self.record(t), self.record(t, True)
        if not p or not g:
            return {}
        return {n: (g.fields[n], f) for n, f in p.fields.items() if n in g.fields}

    def storage(self, node, seen=()):
        """Return (record name, evidence) for an erased or typed pointer."""
        for n in chain(node):
            tag = element(n)
            if tag and self.record(tag):
                return tag, "typed pointer/array"
            if kind(n) == "MemberExpr" and re.search(r"_coobjs?$", n.get("name", "")):
                return "CoObj", "embedded Zoid collision object"
            if kind(n) == "ArraySubscriptExpr":
                child = peel(kinds(n)[0])
                if kind(child) == "MemberExpr" and child.get("name", "").endswith("_coobjs"):
                    return "CoObj", "embedded Zoid collision object array"
        n = peel(node)
        r = ref(n).get("id")
        if r and r not in seen and r in self.aliases:
            return self.storage(self.aliases[r], (*seen, r))
        if r in self.params and not seen:
            args = self.callsites[self.function, self.params[r]]
            if args and all(a is not None for a in args) and len({a[0] for a in args}) == 1:
                return args[0][0], f"{len(args)} direct call argument(s) in this file"
        if kind(n) == "UnaryOperator" and opname(n) == "&":
            child = kinds(n)[0]
            tag = clean_type(qtype(child))
            if self.record(tag):
                return tag, "address of typed record"
        return None

    def stride_width(self, node):
        t = element(node)
        record = self.record(t)
        return record.size if record else width(t)

    def address(self, node):
        """(root expression, constant byte displacement), preserving pointer scaling."""
        n = peel(node)
        if kind(n) == "BinaryOperator" and opname(n) in ("+", "-"):
            a, b = kinds(n)
            if opname(n) == "+" and element(b):
                a, b = b, a
            count = constant(b)
            w = self.stride_width(a) if element(a) else 1
            if count is None or w is None:
                return None
            prior = self.address(a)
            if prior:
                return prior[0], prior[1] + count * w * (-1 if opname(n) == "-" else 1)
            return None
        return node, 0

    def dereference(self, n):
        if kind(n) == "UnaryOperator" and opname(n) == "*":
            return self.address(kinds(n)[0])
        if kind(n) == "ArraySubscriptExpr":
            a, b = kinds(n)
            index = constant(b)
            w = self.stride_width(a)
            addr = self.address(a)
            if index is not None and w is not None and addr:
                return addr[0], addr[1] + index * w
        return None

    def raw(self, n, base, offset, games):
        code = self.text(n)
        begin = n.get("range", {}).get("begin", {})
        if not offset or offset < 0 or WRAPPER.search(code) or "expansionLoc" in begin:
            return
        if self.record(clean_type(qtype(n))):
            return  # typed struct indexing; this stride is already compiler-derived
        # Ordinary scalar array indexing is not a struct access.
        nbase = peel(base)
        info = self.storage(base)
        if not info and kind(n) == "ArraySubscriptExpr" and not any(
                kind(c) in CASTS - {"ImplicitCastExpr", "ParenExpr", "ConstantExpr"} for c in chain(base)):
            return
        if info:
            t, via = info
            fields = self.fields(t)
            # CoObj has divergent historical views; these two pointers and the next
            # three scalar slots are shared by the canonical collision representation.
            pairs = [(g.offset, p.offset, field, g.type) for field, (g, p) in fields.items()]
            if t == "CoObj":
                pc = self.record("CoObj")
                if pc:
                    pairs = [(0, 0, "joint", "void *"), (4, 8, "base_joint", "void *")] + [
                        (i, pc.fields[f].offset, f, pc.fields[f].type)
                        for i, f in ((8, "minimum_scale"), (12, "maximum_scale"))
                        if f in pc.fields]
            if t in self.known_pairs:
                pairs.extend(self.known_pairs[t])
            pairs.sort(key=lambda pair: not pair[2].startswith("ZS_"))
            shifted = [(g, p, f) for g, p, f, _ in pairs if g == offset and p != g]
            confirmed = []
            for game in sorted(games):
                orig, slots = self.original_for(game)
                key = self.original_key(nbase, slots)
                if orig and key and any(o == offset for o, _ in orig[1].get(key, ())):
                    confirmed.append(game)
                # Map the actual PC address back through both layouts for set comparison.
                if orig and key and orig[1].get(key):
                    matches = {g for g, p, _, _ in pairs if p == offset}
                    if len(matches) == 1 and (game == "bl" or t not in self.known_pairs):
                        self.port_accesses[game, key][matches.pop()] = (n, offset)
            if shifted:
                g, p, field = shifted[0]
                valid_pc = any(pc == offset for _, pc, _, _ in pairs)
                # A known, live PC field at the same offset can be deliberate.
                strong = bool(confirmed) or (not valid_pc and via == "typed pointer/array")
                if t == "CoObj" and offset == 8 and width(qtype(n)) == 4 and not element(n):
                    # This is the low half of a live pointer, not a native scalar slot.
                    strong = True
                if valid_pc and not confirmed:
                    strong = strong and t == "CoObj" and offset == 8
                self.emit("high" if strong else "medium", "raw-offset", n,
                          f"{t}.{field} moved; literal still selects {hx(g)} ({via})." +
                          (" Also the original's offset on this base." if confirmed else
                           " That address is inside/on a widened pointer slot." if strong and valid_pc else
                           " Verify intent: this number also names a PC field." if valid_pc else ""),
                          gc_offset=g, pc_offset=p, actual_offset=offset,
                          game=game_label(confirmed or games))
                return
            if t == "CoObj" and offset >= 8:
                self.emit("medium", "raw-offset", n,
                          f"Literal into a CoObj ({via}); CO_OFF documents +8 for its collision views. "
                          "Check the intended slot against the specific view.",
                          gc_offset=offset, pc_offset=offset + 8, actual_offset=offset, game=game_label(games))
                return
        self.emit("low", "raw-offset", n, "Constant offset through a cast/erased view; no shifted field established.",
                  actual_offset=offset, game=game_label(games))

    def original_for(self, game):
        if game not in self.fn_originals:
            clean = self.function.removesuffix("_vs3")
            orig = original(self.originals[game], clean)
            slots = {}
            if orig:
                # PPC assigns float and integer/pointer registers separately. Use GP
                # slot order if both signatures have the same count in each class.
                is_float = lambda p: clean_type(qtype(p)) in ("float", "double", "f32", "f64")
                params = [k for k in orig[0] if k not in orig[4]]
                local = [p for p in self.param_nodes if not is_float(p)]
                if len(params) == len(local) and len(orig[0]) == len(self.param_nodes):
                    slots = {p["id"]: k for p, k in zip(local, params) if element(p) and k in orig[1]}
            self.fn_originals[game] = (orig, slots)
        return self.fn_originals[game]

    @staticmethod
    def original_key(node, slots):
        n = peel(node)
        while True:
            if kind(n) == "ArraySubscriptExpr" or (kind(n) == "UnaryOperator" and opname(n) == "&"):
                n = peel(kinds(n)[0])
            elif kind(n) == "BinaryOperator" and opname(n) in ("+", "-") and element(kinds(n)[0]):
                n = peel(kinds(n)[0])
            else:
                break
        r = ref(n)
        return slots.get(r.get("id")) or (r.get("name") if kind(r) == "VarDecl" else None)

    def indexed_stride(self, node):
        node = peel(node)
        if kind(node) == "UnaryOperator" and opname(node) == "&":
            node = peel(kinds(node)[0])
        if kind(node) == "ArraySubscriptExpr":
            return self.stride_width(kinds(node)[0])
        if kind(node) == "BinaryOperator" and opname(node) == "+":
            base, displacement = kinds(node)
            d = peel(displacement)
            if opname(d) == "*" and (scale := self.stride_width(base)):
                a, b = (constant(c) for c in kinds(d))
                if (a is None) != (b is None):
                    return scale * (b if a is None else a)
        return None

    def member(self, n, games):
        field, base = n.get("name", ""), kinds(n)[0]
        t = element(base) if n.get("isArrow") else clean_type(qtype(base))
        pc = self.record(t)
        if pc and field in pc.fields and t.startswith("CoObj") and t != "CoObj":
            co = self.fields("CoObj").get(field) if "CoObj" in self.pc else None
            backing = self.storage(peel(base))
            old = self.fields(t).get(field)
            if (co and old and backing and backing[0] == "CoObj"
                    and old[0].offset == co[0].offset and old[1].offset != co[1].offset):
                self.emit("high", "field-layout", n,
                          f"{t}.{field} and the backing CoObj agree at {hx(old[0].offset)} on GameCube "
                          f"but select {hx(old[1].offset)} and {hx(co[1].offset)} respectively on PC.",
                          game=game_label(games), gc_offset=old[0].offset,
                          pc_offset=co[1].offset, actual_offset=old[1].offset)
        pair = self.fields(t).get(field)
        if not pair or not pc or field.startswith(("pad_", "reserved_", "zp_gap_")):
            return
        g, p = pair
        gw, pw = width(g.type, 4), width(p.type)
        if not gw or not pw or "[" in g.type or "[" in p.type:
            return
        for game in sorted(games):
            orig, slots = self.original_for(game)
            key = self.original_key(base, slots)
            if not orig or not key:
                continue
            accesses = orig[1].get(key, set())
            if game == "vs3" and t.startswith("ZoidState"):
                if field not in self.vs3_zoid:
                    continue  # BL baseline is not an offset map for the VS III original.
                g = Field(self.vs3_zoid[field], g.type)
            if accesses:
                self.port_accesses[game, key][g.offset] = (n, p.offset)
            at = {w for off, w in accesses if off == g.offset}
            if at and pw not in at and not p.type.endswith("*") and not g.type.endswith("*"):
                self.emit("medium", "field-width", n,
                          f"{t}.{field} uses {pw} bytes; original {key} access at {hx(g.offset)} uses "
                          f"{'/'.join(map(str, sorted(at)))}. Check for deliberate byte/halfword views.",
                          game=game, gc_offset=g.offset, pc_offset=p.offset,
                          gc_size=min(at), pc_size=pw, evidence=orig[3])

    def size(self, n, name, args, games):
        i = SIZE_ARG[name]
        if i >= len(args):
            return
        size_node = args[i]
        size_text = self.text(size_node)
        dst = self.original_key(args[0], {}) if name in ("memcpy", "memmove", "memset") else None
        values = {}
        for game in games:
            size = constant(size_node, game)
            inner = peel(size_node)
            if size is None and kind(inner) == "ConditionalOperator":
                c, a, b = kinds(inner)
                cond = game_from_text(self.text(c))
                if cond:
                    size = constant(a if game in cond else b, game)
            values[game] = size
        if name in ("memcpy", "memmove", "memset") and not WRAPPER.search(size_text):
            storage = self.storage(args[0])
            if storage:
                t = storage[0]
                g, p = self.record(t, True), self.record(t)
                if g and p and g.size != p.size and g.size in values.values():
                    for game in sorted(games):
                        if values[game] != g.size or self.extractor.lookup(self.extractor.globals.get(dst, ""), game):
                            continue
                        self.emit("medium", "layout-size", n,
                                  f"Literal length equals the original {t} size but not the host size. "
                                  "Check whether this intentionally processes only a prefix.",
                                  game=game, gc_size=g.size, pc_size=p.size)
        for game in sorted(games):
            orig, slots = self.original_for(game)
            if not orig:
                continue
            key = (self.original_key(args[0], slots) if dst or name in ("memcpy", "memmove", "memset") else None)
            ops = orig[2].get(name, [])
            matches = [(size, stride) for d, size, stride in ops if d == key] if key else []
            same_dst = len(matches) == 1
            if not matches and len(ops) == 1 and self.call_counts[name] == 1:
                matches = [(ops[0][1], ops[0][2])]
            if len(matches) != 1:
                continue
            expected, stride = matches[0]
            actual = values[game]
            # Known file copies retain the original byte count despite the host ABI.
            schema = self.extractor.lookup(self.extractor.globals.get(dst, ""), game)
            disk_copy = name == "memcpy" and schema and schema.stride == expected
            if actual is not None and actual != expected:
                rec = self.storage(args[0]) if name in ("memcpy", "memmove", "memset") else None
                old, new = (self.record(rec[0], True), self.record(rec[0])) if rec else (None, None)
                if old and new and expected == old.size and actual == new.size and not disk_copy:
                    continue
                strong = bool(same_dst and disk_copy and stride == expected)
                self.emit("high" if strong else "low", "size", n,
                          f"{game.upper()} original {name} uses {hx(expected)} bytes"
                          f"{' on ' + key if key else ''}; port uses {hx(actual)}."
                          + (" Extractor record stride independently agrees with the original." if strong else
                             " Check ABI growth, units and call correspondence."),
                          game=game, gc_size=expected, pc_size=actual, evidence=orig[3])
            if disk_copy and stride and dst:
                actual_stride = self.indexed_stride(args[0])
                # A larger slot can be intentional, e.g. shared BL readers using extended VS III storage.
                if actual_stride and actual_stride < stride and actual == expected:
                    self.emit("high", "stride", n,
                              f"{dst} advances {hx(actual_stride)} bytes per slot but copies a "
                              f"{hx(stride)}-byte record.",
                              game=game, gc_size=stride, pc_size=actual_stride, evidence=orig[3])

    def asset(self, n, seen=()):
        n = peel(n)
        r = ref(n)
        var = r.get("id")
        name = r.get("name")
        if var in self.loaded:
            return self.loaded[var]
        if name in self.extractor.globals:
            return self.extractor.globals[name], 0
        if var in self.formats:
            return (self.formats[var], 0) if self.formats[var] else None
        if var in self.aliases and var not in seen:
            return self.asset(self.aliases[var], (*seen, var))
        fname, args = call(n)
        if fname.startswith("sReadFile"):
            for a in args:
                if path := self.path_arg(a):
                    return path, 0
        if fname == "HSD_ArchiveGetPublicAddress" and len(args) == 2:
            # The archive is relocated, but that alone doesn't establish the
            # order of opaque payload bytes such as streams and GX data.
            return "<HSD archive payload>", 0
        if kind(n) == "BinaryOperator":
            addr = self.address(n)
            if addr and addr[0] is not n and (root := self.asset(addr[0], seen)):
                return root[0], root[1] + addr[1]
        if kind(n) == "ArraySubscriptExpr":
            return self.asset(kinds(n)[0], seen)
        if kind(n) == "MemberExpr" and qtype(n).endswith("]"):
            b = kinds(n)[0]
            lay = self.record(element(b) if n.get("isArrow") else clean_type(qtype(b)))
            f = lay.fields.get(n.get("name")) if lay else None
            if f and (root := self.asset(b, seen)):
                return root[0], root[1] + f.offset
        if kind(n) == "UnaryOperator" and opname(n) == "&":
            child = peel(kinds(n)[0])
            if kind(child) == "ArraySubscriptExpr" and not self.record(clean_type(qtype(child))):
                addr = self.dereference(child)
                if addr and (root := self.asset(addr[0], seen)):
                    return root[0], root[1] + addr[1]
                return None
            return self.asset(child, seen)
        return None

    def path_arg(self, n):
        n = peel(n)
        if kind(n) == "StringLiteral":
            return n["value"].strip('"')
        return self.formats.get(ref(n).get("id"))

    def endian(self, n, base, offset, games, swapped, width_, raw=False):
        if width_ not in (1, 2, 4, 8) or offset < 0:
            return
        asset = self.asset(base)
        if not asset:
            return
        path, bias = asset
        offset += bias
        if path == "<HSD archive payload>":
            if raw and width_ > 1 and offset > 0 and not swapped:
                self.emit("low", "endian-archive", n,
                          f"Native {width_}-byte access at {hx(offset)} into an archive export; "
                          "check whether this payload is converted or kept in disc byte order.",
                          actual_offset=offset, game=game_label(games), evidence="port/extract/hsd_convert.c")
            return
        groups = defaultdict(set)
        for game in games:
            schema = self.extractor.lookup(path, game)
            if schema:
                converted, unchanged = pointer_permutation(schema, offset, width_)
                if width_ == 1 and not unchanged:
                    groups["extractor moves this single-byte field", schema.name, ""].add(game)
                elif width_ == 1:
                    continue
                elif converted and swapped:
                    groups["CPU swap repeats a matching extractor swap", schema.name, ""].add(game)
                elif not converted and not swapped:
                    issue = "extractor leaves these bytes in disc order" if unchanged else "extractor permutes these bytes at a different width/boundary"
                    original_evidence = ""
                    if unchanged and width_ in (2, 4):
                        orig, slots = self.original_for(game)
                        key = self.original_key(base, slots)
                        if (orig and key in self.extractor.globals and
                                (offset, width_) in orig[1].get(key, ())):
                            original_evidence = orig[3]
                    groups[issue, schema.name, original_evidence].add(game)
                elif not converted and swapped and not unchanged:
                    groups["CPU swap operates on bytes already rearranged by the extractor", schema.name, ""].add(game)
            elif width_ > 1 and self.extractor.unhandled(path) and not swapped:
                groups["no matching raw extractor handler (verify archive/runtime path)", "", ""].add(game)
        for (issue, schema, original_evidence), gs in sorted(groups.items()):
            source = f"port/extract/raw_tables.inc: {schema}" if schema.endswith("_fields") else "port/extract/raw_convert.c"
            self.emit("high" if original_evidence else "medium" if schema else "low", "endian", n,
                      f"{path}: {width_}-byte access at {hx(offset)}; {issue}."
                      + (" The original reads the same field at the same width; check for loader normalization."
                         if original_evidence else ""),
                      game=game_label(gs), gc_offset=offset, pc_offset=offset,
                      evidence=f"{source}; {original_evidence}" if original_evidence else source)

    def byte_pair(self, n, games):
        if kind(n) != "BinaryOperator" or opname(n) not in ("|", "+"):
            return
        a, b = map(peel, kinds(n))
        if opname(b) == "<<":
            a, b = b, a
        if opname(a) != "<<" or constant(kinds(a)[1]) != 8:
            return
        hi, lo = peel(kinds(a)[0]), b
        if width(qtype(hi)) != 1 or width(qtype(lo)) != 1:
            return
        x, y = self.dereference(hi), self.dereference(lo)
        if x and y and self.text(x[0]) == self.text(y[0]) and y[1] == x[1] + 1:
            self.endian(n, *x, games, True, 2)
            return True
        return False

    def collect(self, n, games, swapped=False, in_pair=False, address_only=False):
        k = kind(n)
        children = kinds(n)
        name, args = call(n)
        swap = SWAP.fullmatch(name)
        # Analyze each active branch with its runtime variant when the condition is simple.
        if k == "IfStmt" and len(children) in (2, 3):
            cond = game_from_text(self.text(children[0])) or game_condition(children[0])
            if cond:
                self.collect(children[0], games, swapped)
                self.collect(children[1], games & cond, swapped)
                if len(children) == 3:
                    self.collect(children[2], games - cond, swapped)
                return
        if not games:
            return
        if k == "CompoundStmt":
            for child in children:
                self.collect(child, games, swapped)
                if kind(child) == "IfStmt":
                    cs = kinds(child)
                    cond = (game_from_text(self.text(cs[0])) or game_condition(cs[0])) if len(cs) in (2, 3) else None
                    if cond and ends_in_return(cs[1]):
                        games = games - cond
                    if cond and len(cs) == 3 and ends_in_return(cs[2]):
                        games = games & cond
                if not games:
                    break
            return
        enabled = not self.vs3_only or games == {"vs3"}
        if enabled:
            in_pair = self.byte_pair(n, games) or in_pair
            addr = self.dereference(n) if not address_only else None
            if addr:
                base, offset = addr
                self.raw(n, base, offset, games)
                w = width(qtype(n))
                check_byte = not in_pair and kind(peel(base)) == "MemberExpr"
                if w and (w > 1 or check_byte) and not element(n):
                    self.endian(n, base, offset, games, swapped, w, raw=True)
            if k == "ImplicitCastExpr" and n.get("castKind") == "LValueToRValue" and children:
                child = children[0]
                if kind(child) == "DeclRefExpr" and not element(child) and ref(child).get("id") in self.loaded:
                    self.endian(child, child, 0, games, swapped, width(qtype(child)))
            if k == "MemberExpr" and children and not address_only:
                self.member(n, games)
                b = children[0]
                tag = element(b) if n.get("isArrow") else clean_type(qtype(b))
                lay = self.record(tag)
                f = lay.fields.get(n.get("name")) if lay else None
                if f and "[" not in f.type and not f.type.endswith("*") and self.asset(b):
                    self.endian(n, b, f.offset, games, swapped, width(f.type))
            if k == "ArraySubscriptExpr" and (layout := self.record(clean_type(qtype(n)))):
                asset = self.asset(children[0])
                if asset and not asset[1]:
                    staged = self.original_key(children[0], {}) in self.extractor.globals
                    for game in sorted(games):
                        schema = self.extractor.lookup(asset[0], game)
                        if schema and schema.name.endswith("_fields") and layout.size != schema.stride:
                            other = self.extractor.lookup(asset[0], "bl" if game == "vs3" else "vs3")
                            if staged and other and layout.size == other.stride and layout.size > schema.stride:
                                continue  # staged buffers can have a shared, larger host slot
                            self.emit("medium", "extract-stride", n,
                                      f"{asset[0]} extractor uses {hx(schema.stride)}-byte records but this "
                                      f"view indexes {hx(layout.size)} bytes per record. Check for repacking.",
                                      game=game, gc_size=schema.stride, pc_size=layout.size,
                                      evidence=f"port/extract/raw_tables.inc: {schema.name}")
            if name in SIZE_ARG:
                self.size(n, name, args, games)
            if swap and args and element(args[0]):
                target = self.address(args[0])
                w = {"s": 2, "l": 4}.get(swap[1], int(swap[1]) // 8 if swap[1].isdigit() else None)
                if target:
                    self.endian(n, *target, games, True, w)
        for child in children:
            self.collect(child, games, not swapped if swap else swapped, in_pair,
                         (k == "UnaryOperator" and opname(n) == "&") or (address_only and k in CASTS))

    def analyze(self, functions):
        self.params = {}
        assignments = defaultdict(list)
        for fn, body, params in functions:
            self.function = fn["name"]
            self.seed(body, assignments)
        self.aliases.update({k: v[0] for k, v in assignments.items() if len(v) == 1})
        for var, reads in self.into_reads.items():
            assets = [(self.path_arg(p), constant(o)) for p, o in reads]
            if len(set(assets)) == 1 and assets[0][0] and assets[0][1] is not None and var not in assignments:
                self.loaded[var] = assets[0]
        for var, values in assignments.items():
            if len(values) < 2:
                continue
            nonnull = [v for v in values if constant(v) != 0 and kind(peel(v)) not in
                       ("CXXNullPtrLiteralExpr", "GNUNullExpr")]
            paths = [self.asset(v, (var,)) for v in nonnull]
            if paths and paths[0] and len(set(paths)) == 1:
                self.loaded[var] = paths[0]
        for fn, body, params in functions:
            self.function = fn["name"]
            # First pass resolves direct call-site argument types, independent of order.
            for n in walk(body):
                name, args = call(n)
                if name:
                    for i, arg in enumerate(args):
                        self.callsites[name, i].append(self.storage(arg))
        for fn, body, self.param_nodes in functions:
            self.function = fn["name"]
            self.params = {p["id"]: i for i, p in enumerate(self.param_nodes)}
            self.fn_originals = {}
            self.port_accesses = defaultdict(dict)
            self.call_counts = Counter(name for n in walk(body) if (name := call(n)[0]) in SIZE_ARG)
            games = {"vs3"} if self.function.lower().endswith("_vs3") else set(GAMES)
            self.stats["functions"] += 1
            for game in games:
                if self.original_for(game)[0]:
                    self.stats[f"{game}_function_matches"] += 1
            self.collect(body, games)
            for (game, key), used in sorted(self.port_accesses.items()):
                orig, _ = self.original_for(game)
                expected = {off for off, _ in orig[1][key]}
                extra, missing = set(used) - expected, expected - set(used)
                if not extra or not missing:
                    continue
                first = min(extra)
                node, pc = used[first]
                self.emit("low", "offset-set", node,
                          f"{key}: mapped port members add {format_offsets(extra)}; original-only "
                          f"{format_offsets(missing)}. Partial sets: casts, aliases, unions and variant "
                          "branches may account for differences.",
                          game=game, gc_offset=first, pc_offset=pc, evidence=orig[3])

    def seed(self, body, assignments):
        for n in walk(body):
            cs = kinds(n)
            if kind(n) == "VarDecl" and n.get("init") and cs:
                assignments[n["id"]].append(cs[-1])
            if kind(n) == "BinaryOperator" and opname(n) == "=":
                var = ref(cs[0]).get("id")
                if var:
                    assignments[var].append(cs[1])
            name, args = call(n)
            if name == "sReadLenPtr" and len(args) >= 4:
                dest = peel(args[1])
                if kind(dest) == "UnaryOperator" and opname(dest) == "&":
                    dest = peel(kinds(dest)[0])
                if var := ref(dest).get("id"):
                    self.into_reads[var].append((args[0], args[2]))
            if name in ("sprintf", "snprintf") and len(args) > 1:
                var = ref(args[0]).get("id")
                index = 1 if name == "sprintf" else 2
                fmt = peel(args[index]) if len(args) > index else {}
                if var and kind(fmt) == "StringLiteral" and "/" in fmt["value"]:
                    path = fmt["value"].strip('"')
                    self.formats[var] = path if self.formats.get(var, path) == path else None


def game_label(games):
    return "/".join(g for g in GAMES if g in games)


def format_offsets(offsets):
    return ", ".join(map(hx, sorted(offsets)))


def walk(n):
    yield n
    for c in kinds(n):
        yield from walk(c)


def ends_in_return(n):
    return kind(n) == "ReturnStmt" or (
        kind(n) == "CompoundStmt" and bool(kinds(n)) and kind(kinds(n)[-1]) == "ReturnStmt")


def definitions(ast):
    for n in kinds(ast):
        if kind(n) in ("LinkageSpecDecl", "NamespaceDecl", "ExternCContextDecl", "CXXRecordDecl",
                       "FunctionTemplateDecl", "ClassTemplateDecl"):
            yield from definitions(n)
        if kind(n) not in ("FunctionDecl", "CXXMethodDecl", "CXXConstructorDecl", "CXXDestructorDecl") or n.get("isImplicit"):
            continue
        point = loc(n.get("loc", {}))
        if "includedFrom" in point or "offset" not in point:
            continue
        body = next((c for c in kinds(n) if kind(c) == "CompoundStmt"), None)
        if body:
            yield n, body, [c for c in kinds(n) if kind(c) == "ParmVarDecl"]


AST_FLAGS = ["-fsyntax-only", "-Xclang", "-fdump-record-layouts-complete", "-Xclang", "-ast-dump=json"]


def run_clang(cmd, cwd=None, source=None):
    return subprocess.run(cmd, cwd=cwd, input=source, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                          timeout=120, check=False)


def host_ast(entry, overlay):
    tail = AST_FLAGS + (["-ivfsoverlay", str(overlay)] if overlay else [])
    if "arguments" in entry:
        cmd = iter(entry["arguments"])
        args = []
        for arg in cmd:
            if arg == "-o":
                next(cmd)
            elif arg != "-c":
                args.append(arg)
        cmd = args + tail
    else:
        # Preserve native Windows quoting (the CMake entries contain paths with spaces).
        cmd = re.sub(r'(?<=\s)-o\s+(?:"[^"]+"|\S+)|(?<=\s)-c(?=\s|$)', "", entry["command"])
        cmd = cmd + " " + subprocess.list2cmdline(tail) if os.name == "nt" else shlex.split(cmd) + tail
    p = run_clang(cmd, entry["directory"])
    split = p.stdout.find(b'{\n  "id":')
    if split < 0 and "-fdump-record-layouts-complete" in tail:
        # Clang builds can fail on some dependent C++ template layouts. An AST
        # without layouts still supports the local flow and size/decompile checks.
        remove = " -Xclang -fdump-record-layouts-complete"
        if isinstance(cmd, str):
            cmd = cmd.replace(remove, "")
        else:
            index = cmd.index("-fdump-record-layouts-complete")
            del cmd[index - 1:index + 1]
        p = run_clang(cmd, entry["directory"])
        split = p.stdout.find(b'{\n  "id":')
    diagnostic = p.stderr.decode("utf-8", "replace")
    if split < 0 or p.returncode:
        raise ValueError(next((s.strip() for s in diagnostic.splitlines() if "error:" in s),
                              diagnostic.splitlines()[0] if diagnostic else "no valid Clang AST"))
    return parse_layouts(p.stdout[:split].decode("utf-8", "replace")), json.loads(p.stdout[split:])


def gc_layouts(compiler, root, path):
    if not root or not (root / path).is_file():
        return {}, None
    cpp = path.endswith((".cpp", ".cc"))
    p = run_clang([compiler, "--target=powerpc-unknown-eabi", "-nostdinc", "-ffreestanding", "-fsigned-char",
                   "-I", str(root / "include"), "-include", str(root / "include/clang_compat.h"),
                   "-Wno-error=implicit-function-declaration", "-Wno-error=return-mismatch",
                   "-Wno-error=int-conversion", "-Wno-c++11-narrowing",
                   "-w", "-x", "c++" if cpp else "c", "-std=gnu++14" if cpp else "-std=gnu11",
                   "-fsyntax-only", "-Xclang", "-fdump-record-layouts-complete", str(root / path)])
    if p.returncode:
        diag = p.stderr.decode("utf-8", "replace").splitlines()
        return {}, next((s for s in diag if "error:" in s), "GC layout probe failed")
    return parse_layouts(p.stdout.decode("utf-8", "replace")), None


def canonical_pc(compiler, root):
    cmd = [compiler, "-I", str(root / "include"), "-include", str(root / "include/pc_compat.h"),
           "-nostdinc", "-ffreestanding", "-w", "-x", "c", "-fsyntax-only",
           "-Xclang", "-fdump-record-layouts-complete", "-"]
    p = run_clang(cmd, source=b'#include "zoid_collision.h"\n')
    if p.returncode:
        raise ValueError(p.stderr.decode("utf-8", "replace"))
    return parse_layouts(p.stdout.decode("utf-8", "replace"))


def zoid_maps(root):
    # Read, rather than duplicate, the project’s generated BL-to-port offset map.
    text = read(root / "include/port64/zoidstate_offsets.h")
    pairs = [(int(g, 16), int(p, 16), f"ZS_{g}", "") for g, p in
             re.findall(r"^#define ZS_([A-Fa-f0-9]+)\s+0x([A-Fa-f0-9]+)", text, re.M)]
    names = re.search(r"from the ([\w/]+):", text)
    return {name: pairs for name in names[1].split("/")} if names else {}


def vs3_zoid_map(root):
    notes = read(root / "port/VS3-DECOMP-NOTES.md")
    section = notes.partition("### Verified GC `ZoidState` Offset Map")[2].partition("\n### ")[0]
    return {name: int(off, 16) for off, name in re.findall(r"\| `0x([\dA-Fa-f]+)` \| `(\w+)", section)}


def filter_path(path, filters):
    return not filters or any(path == f or path.startswith(f + "/") for f in filters)


def load_entries(db, root):
    entries = {}
    for entry in json.loads(read(db)):
        try:
            file = Path(entry["file"])
            name = (Path(entry["directory"]) / file).resolve().relative_to(root).as_posix()
        except ValueError:
            continue
        if name.startswith(("src/", "port/")) and not name.startswith("port/deps/"):
            entries.setdefault(name, entry)
    return entries


def git_source(root, revision, path):
    return subprocess.check_output(["git", "show", f"{revision}:{path}"], cwd=root)


def scan_unit(entry, path, source, overlay, args, common, extractor, maps):
    pc, ast = host_ast(entry, overlay)
    gc, diagnostic = gc_layouts(args.clang, args.gc_root, path)
    unit = Unit(path, source, pc, gc, common, extractor, {"vs3": args.vs3_decomp, "bl": args.bl_decomp}, args.vs3_only)
    unit.known_pairs = maps
    unit.vs3_zoid = args.vs3_zoid
    unit.analyze(list(definitions(ast)))
    unit.stats["pc_layout_units"] = bool(pc)
    unit.stats["gc_layout_units"] = bool(gc)
    return unit.findings, unit.stats, diagnostic


def validate(entries, args, common, extractor, maps):
    cases = [
        ("fa95ed1", "src/weapon/s_missile.cpp", {"chk12"}, {"raw-offset"}),
        ("b39951f", "src/ai/ai_unit.cpp", {"TEA_aitypeload"}, {"size"}),
        ("ba7a147", "src/zoid/zoid.cpp", {"zdClip", "zdCoObjMtxI"}, {"raw-offset", "field-layout"}),
        ("4d5fd02", "src/zoid/zoid.cpp", {"ZoidInitParam"}, {"raw-offset"}),
    ]
    results = []
    flags = argparse.Namespace(**vars(args))
    flags.vs3_only = False
    for commit, path, funcs, checks in cases:
        mode = "full historical file"
        try:
            source = git_source(args.root, commit + "^", path)
            if commit in ("ba7a147", "4d5fd02"):
                # Those TUs predate later shared headers and no longer parse as-is.
                # Replay the exact removed expression in its still-existing function.
                old, new = {
                    "ba7a147": (b"*(f32 *)((u8 *)zoid->body_coobj + 0x10)",
                                b"*(f32 *)((u8 *)zoid->body_coobj + CO_OFF(0x10))"),
                    "4d5fd02": (b"*(s32 *)((u8 *)zoid + 0x148) = zoid->health;",
                                b"*(s32 *)((u8 *)zoid + ZS_0148) = zoid->health;"),
                }[commit]
                current = (args.root / path).read_bytes()
                if old not in source or new not in current:
                    raise ValueError("historical expression/context not found")
                source = current.replace(new, old)
                if commit == "ba7a147":
                    old_view = b"u8 reserved_04[0x30];"
                    new_view = b"u8 reserved_04[CO_OFF(0x34) - sizeof(HSD_JObj *)];"
                    if new_view not in source or old_view not in git_source(args.root, commit + "^", path):
                        raise ValueError("historical CoObjMtxV2 view not found")
                    source = source.replace(new_view, old_view, 1)
                mode = "exact old expression replayed in the current compiling context"
            scratch = Path(tempfile.gettempdir()) / "opencode"
            with tempfile.TemporaryDirectory(prefix="portlint-", dir=scratch if scratch.is_dir() else None) as tmp:
                file = Path(tmp) / Path(path).name
                file.write_bytes(source)
                overlay = Path(tmp) / "overlay.json"
                overlay.write_text(json.dumps({"version": 0, "use-external-names": False, "roots": [
                    {"type": "file", "name": (args.root / path).as_posix(), "external-contents": file.as_posix()}
                ]}), encoding="utf-8")
                before, _, _ = scan_unit(entries[path], path, source, overlay, flags, common, extractor, maps)
        except (KeyError, OSError, ValueError, subprocess.SubprocessError) as exc:
            results.append({"revision": commit + "^", "path": path, "mode": mode, "passed": False,
                            "error": str(exc), "hits": []})
            continue
        hits = [asdict(f) for f in before if f.check in checks and (not funcs or f.function in funcs)
                and f.confidence != "low" and (commit != "4d5fd02" or "ZS_" in f.why)]
        passed = bool(hits) and (commit not in ("fa95ed1", "b39951f") or any(h["confidence"] == "high" for h in hits))
        results.append({"revision": commit + "^", "path": path, "mode": mode, "passed": passed, "hits": hits})
    revision = "77571ba^"
    mode = "historical extractor tables and dispatch; current MapObjDef consumers"
    schema_path = "port/extract/raw_tables.inc"
    try:
        old = Extractor(args.root, git_source(args.root, revision, schema_path).decode("utf-8-sig"),
                        git_source(args.root, revision, "port/extract/raw_convert.c").decode("utf-8-sig"))
        path = "src/stage/s_grd.cpp"
        before, _, _ = scan_unit(entries[path], path, (args.root / path).read_bytes(),
                                 None, flags, common, old, maps)
        hits = [asdict(f) for f in old.audit() if f.function == "effect_fields"]
        hits += [asdict(f) for f in before if f.check in ("endian", "extract-stride")
                 and f.game == "vs3" and f.why.startswith("stage/map_obj/def.bin")][:12]
        results.append({"revision": revision, "path": schema_path, "mode": mode,
                        "passed": {"extract-schema", "endian"} <= {h["check"] for h in hits}, "hits": hits})
    except (KeyError, OSError, ValueError, subprocess.SubprocessError) as exc:
        results.append({"revision": revision, "path": schema_path, "mode": mode, "passed": False,
                        "error": str(exc), "hits": []})
    return results


def sort_findings(findings):
    rank = {"high": 0, "medium": 1, "low": 2}
    return sorted({tuple(asdict(f).values()): f for f in findings}.values(),
                  key=lambda f: (rank[f.confidence], f.path, f.line, f.check, f.game, f.code))


def format_finding(f):
    details = []
    for key, label in (("gc_offset", "GC offset"), ("pc_offset", "PC offset"), ("actual_offset", "used"),
                       ("gc_size", "GC width/size"), ("pc_size", "PC width/size")):
        if f[key] is not None:
            details.append(f"{label} {hx(f[key])}")
    return (f"{f['path']}:{f['line']} [{f['check']}{' ' + f['game'] if f['game'] else ''}] "
            f"{f['function']}: {f['why']}" + (" (" + "; ".join(details) + ")" if details else ""))


def markdown(report, validations_only=False):
    counts = report["counts"]
    lines = ["# PortLint findings", "", "Static candidates only; no game or assets were modified or run.", "",
             f"**{counts['high']} high / {counts['medium']} medium / {counts['low']} low** across "
             f"{report['coverage']['scanned']} successfully parsed translation units.", "",
             "High = relatively strong static evidence, not proof of a gameplay defect. Review medium for "
             "alias/layout/schema assumptions; low is an inventory or partial original match.", "",
             "## Coverage", ""]
    for k, v in report["coverage"].items():
        if not isinstance(v, (dict, list)):
            lines.append(f"- {k}: {v}")
    lines += ["", "Scope: first-party sources in the compile database, including their headers in record "
              "layouts, plus extractor raw-table schemas. Unbuilt source files and alternate compile "
              "profiles are not analyzed. The PowerPC layout baseline is BL, not a VS III ABI database. "
              "No whole-program aliasing or archive relocation analysis.", ""]
    if report["validation"]:
        lines += ["## Historical regressions", "",
                  "Historical files and expressions come from `git show <commit>^:<path>`. "
                  "Where full old TUs no longer match current headers, the report identifies exact-expression "
                  "replays. No checkout is changed.", ""]
        for case in report["validation"]:
            lines += [f"### {'PASS' if case['passed'] else 'NOT VERIFIED'} — `{case['revision']}:{case['path']}`", ""]
            lines += [f"Method: {case['mode']}.", ""]
            if case.get("error"):
                lines += [case["error"], ""]
            for f in case["hits"]:
                lines += [f"- **{f['confidence']}** {format_finding(f)}", f"  - `{f['code']}`"]
            lines.append("")
    if not validations_only:
        for level in ("high", "medium", "low"):
            lines += [f"## {level.title()} confidence ({counts[level]})", ""]
            for f in report["findings"]:
                if f["confidence"] == level:
                    lines += [f"- {format_finding(f)}", f"  - `{f['code']}`"]
                    if f["evidence"]:
                        lines.append(f"  - Evidence: `{f['evidence']}`")
            lines.append("")
        for heading, key in (("Host parse failures", "failed"), ("Unavailable PowerPC layouts", "gc_failures")):
            errors = report["coverage"][key]
            if errors:
                lines += [f"## {heading}", ""]
                lines += [f"- `{p}`: {e}" for p, e in errors.items()]
                lines.append("")
    return "\n".join(lines) + "\n"


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths", nargs="*", help="repo-relative path prefixes")
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--compile-db", type=Path, help="path to the host CMake compile_commands.json")
    parser.add_argument("--gc-root", type=Path, help="pristine pre-port source tree (e.g. e4801a6)")
    parser.add_argument("--clang", default="x86_64-w64-mingw32-clang", help="driver for layout probes")
    parser.add_argument("--vs3-decomp", type=Path, default=Path.home() / "ghidra_work/all-vs3")
    parser.add_argument("--bl-decomp", type=Path, default=Path.home() / "ghidra_work/all-bl")
    parser.add_argument("--vs3-only", action="store_true", help="only *_vs3 bodies and explicit VS III branch bodies")
    parser.add_argument("--json", action="store_true", help="emit JSON instead of text on stdout")
    parser.add_argument("--json-out", type=Path)
    parser.add_argument("--markdown", type=Path)
    parser.add_argument("--jobs", type=int, default=3)
    parser.add_argument("--validate", action="store_true", help="also test historical bug snapshots")
    parser.add_argument("--validate-only", action="store_true", help="skip the current-tree scan")
    parser.add_argument("--min-confidence", choices=("high", "medium", "low"), default="low")
    args = parser.parse_args(argv)
    args.root = args.root.resolve()
    if not args.compile_db:
        args.compile_db = next((p for p in (args.root / "build-rel/compile_commands.json",
                                            args.root.parent / "perf-scratch/build-lint/compile_commands.json")
                                if p.is_file()), None)
    if not args.compile_db or not args.compile_db.is_file():
        parser.error("compile database not found; pass --compile-db (configure instructions in TOOLS.md)")
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    if not args.gc_root:
        args.gc_root = next((p for p in (args.root.parent / "perf-scratch/portlint-gc",
                                         args.root.parent / "port-work/orig")
                             if (p / "include/clang_compat.h").is_file()), None)
    if args.gc_root:
        args.gc_root = args.gc_root.resolve()
        if not (args.gc_root / "include/clang_compat.h").is_file():
            parser.error("--gc-root must point at a pristine tree with include/clang_compat.h")
    filters = [os.path.normpath(p).replace("\\", "/").rstrip("/") for p in args.paths]
    filters = [p for p in filters if p != "."]
    entries = load_entries(args.compile_db, args.root)
    maps = zoid_maps(args.root)
    args.vs3_zoid = vs3_zoid_map(args.root)
    extractor = Extractor(args.root)
    common_gc, common_error = gc_layouts(args.clang, args.gc_root, "src/zoid/zoid.cpp")
    common = ({"CoObj": common_gc["CoObj"]} if "CoObj" in common_gc else {}, canonical_pc(args.clang, args.root))
    coverage = {"compile_db": str(args.compile_db.resolve()), "gc_root": str(args.gc_root or "not provided"),
                "vs3_decomp": str(args.vs3_decomp), "bl_decomp": str(args.bl_decomp),
                "vs3_decomp_available": args.vs3_decomp.is_dir(), "bl_decomp_available": args.bl_decomp.is_dir(),
                "vs3_only": args.vs3_only, "selected": 0, "scanned": 0, "failed": {}, "gc_failures": {}}
    if common_error:
        coverage["gc_failures"]["canonical CoObj"] = common_error
    findings = []
    stats = Counter()
    validations = validate(entries, args, common, extractor, maps) if args.validate or args.validate_only else []
    if not args.validate_only:
        selected = [(p, e) for p, e in sorted(entries.items()) if filter_path(p, filters)]
        coverage["selected"] = len(selected)
        unbuilt = []
        for subtree in ("src", "port"):
            for path in (args.root / subtree).rglob("*"):
                if path.suffix.lower() not in (".c", ".cc", ".cpp", ".cxx"):
                    continue
                name = path.relative_to(args.root).as_posix()
                if name not in entries and not name.startswith("port/deps/") and filter_path(name, filters):
                    unbuilt.append(name)
        coverage["unbuilt_source_count"] = len(unbuilt)
        coverage["unbuilt_sources"] = sorted(unbuilt)
        if filter_path("port/extract/raw_tables.inc", filters):
            findings += [f for f in extractor.audit() if not args.vs3_only or f.game == "vs3"]
        if not selected and not filter_path("port/extract/raw_tables.inc", filters):
            parser.error("no compile database entries match the requested paths")

        def run(item):
            path, entry = item
            try:
                result = scan_unit(entry, path, (args.root / path).read_bytes(), None,
                                   args, common, extractor, maps)
                return path, result, None
            except (OSError, ValueError, subprocess.SubprocessError, RecursionError) as exc:
                return path, None, str(exc)

        with ThreadPoolExecutor(max_workers=args.jobs) as pool:
            for path, result, error in pool.map(run, selected):
                if error is not None:
                    coverage["failed"][path] = error
                    continue
                rows, metrics, gc_error = result
                if gc_error:
                    coverage["gc_failures"][path] = gc_error
                coverage["scanned"] += 1
                findings.extend(rows)
                stats.update(metrics)
    coverage.update(stats)
    order = ("high", "medium", "low")
    findings = [f for f in sort_findings(findings) if order.index(f.confidence) <= order.index(args.min_confidence)]
    report = {"schema_version": 1, "counts": {k: sum(f.confidence == k for f in findings) for k in order},
              "coverage": coverage, "validation": validations, "findings": [asdict(f) for f in findings]}
    blob = json.dumps(report, ensure_ascii=True, indent=2) + "\n"
    for path, text in ((args.json_out, blob), (args.markdown, markdown(report))):
        if path:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text, encoding="utf-8")
    if args.json:
        print(blob, end="")
    else:
        for f in report["findings"]:
            print(f"{f['confidence'].upper()} {format_finding(f)}\n  {f['code']}")
        for v in validations:
            print(f"{'PASS' if v['passed'] else 'NOT VERIFIED'} {v['revision']}:{v['path']} "
                  f"({len(v['hits'])} findings){': ' + v['error'] if 'error' in v else ''}")
            for f in v["hits"]:
                print(f"  {format_finding(f)}\n    {f['code']}")
        print(f"Scanned {coverage['scanned']}/{coverage['selected']} translation units; {report['counts']}.")
        if coverage["failed"]:
            print(f"Host parse failures: {len(coverage['failed'])}; see --json or --markdown.")
        if coverage["gc_failures"]:
            print(f"PowerPC layout probe failures: {len(coverage['gc_failures'])}; see --json or --markdown.")
    return int(any(not v["passed"] for v in validations) or
               (coverage["selected"] > 0 and not coverage["scanned"]))


if __name__ == "__main__":
    raise SystemExit(main())
