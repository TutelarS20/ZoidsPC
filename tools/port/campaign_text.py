"""Export VS III and Battle Legends script and briefing text for translation."""
import argparse
from collections import defaultdict
import json
from pathlib import Path
import re
import struct

CAMPAIGNS = (("vs3", "", 4000), ("bl", "_US", 2000))


def clean(blob):
    raw = blob.partition(b"\0")[0].decode("cp932")
    return "\n".join(line.rstrip() for line in raw.splitlines()).strip()


def dialogue(folder, count, game):
    data = (folder / "text.bin").read_bytes()
    start = count * 4
    order = "<" if start <= struct.unpack_from("<I", data)[0] <= len(data) else ">"
    ends = (start,) + struct.unpack_from(f"{order}{count}I", data)
    refs = defaultdict(list)
    choices = set()
    for script in sorted(folder.glob("*.[Bb][Ii][Nn]")):
        match = re.fullmatch(r"demo_(\d{3})", script.stem, re.I)
        if not match:
            continue
        for row, op in enumerate(struct.iter_unpack(order + "11h", script.read_bytes())):
            if op[0] == -2:
                key = op[1]
                choices.add(key)
            elif op[0] >= 0 and op[6] >= 0:
                key = op[6]
            else:
                continue
            refs[key].append(f"{match[1]}:{row}")
    lines = {}
    for key, (a, b) in enumerate(zip(ends, ends[1:])):
        if not b:
            continue
        if not start <= a <= b <= len(data):
            raise ValueError(f"Bad offset in {game} {key}")
        if key not in refs and key < 2:
            continue  # unrelated test/development strings
        text = clean(data[a:b])
        if key not in refs and (text in ("", "N/A") or text.startswith("欠番")):
            continue
        lines[key] = text
    if refs.keys() - lines.keys():
        raise ValueError(f"Missing messages {refs.keys() - lines.keys()}")
    if not lines[101].isascii():
        raise ValueError(f"Expected English text in {folder}")
    for key in [*refs, *sorted(lines.keys() - refs.keys())]:
        text = lines[key]
        first, _, rest = text.partition("\n")
        kind = "choice" if key in choices else "story"
        item = {"id": f"{game}.demo.{key}", "refs": refs.get(key, []), "kind": kind}
        if rest and kind != "choice" and (first.endswith(":") or
                (game == "vs3" and re.fullmatch(r"[A-Za-z?][a-zA-Z0-9 ?&'’.-]{0,28}", first)
                 and not first.endswith("."))):
            item["speaker_hint"] = first.rstrip(":")
        yield item | {"en": text, "es": ""}


def briefings(folder, game):
    for file in sorted(folder.glob("*.[Mm][Gg]")):
        if not re.fullmatch(r"M\d{3}", file.stem, re.I):
            continue
        data = file.read_bytes()
        fields = [("title", 0x28, 100), ("win", 0x8c, 80), ("loss", 0xdc, 80)]
        for i in range(18):
            off = 0x240 + 0x24c * i
            fields.extend([(f"name{i}", off, 50), (f"info{i}", off+50, 290)])
        for field, off, size in fields:
            raw = data[off:off+size].partition(b"\0")[0]
            # English M043 has one incomplete CP932 lead byte after the cannon label.
            if raw.endswith(b"Cannon\x93"):
                raw = raw[:-1]
            text = clean(raw)
            if not text or not re.search("[a-zA-Z\u3040-\u9fff]", text):
                continue
            item = {"id": f"{game}.{file.stem.upper()}.{field}", "en": text, "es": ""}
            if re.search("[\u3040-\u9fff]", text):
                item["review"] = "Japanese in source"
            yield item


def export(root, out):
    out.mkdir(parents=True, exist_ok=False)
    for game, suffix, count in CAMPAIGNS:
        script = list(dialogue(root/"etc"/("demo"+suffix), count, game))
        maps = list(briefings(root/"menu"/("map_info_dat"+suffix), game))
        groups = {"guion": [r for r in script if r["refs"]],
                  "fichas": maps, "extras": [r for r in script if not r["refs"]]}
        for name, rows in groups.items():
            directory = out/game/name
            directory.mkdir(parents=True)
            for i in range(0, len(rows), 40):
                path = directory/f"{i//40+1:03}.json"
                path.write_text(json.dumps(rows[i:i+40], ensure_ascii=False, indent=2)+"\n",
                                encoding="utf-8")
            print(game, name, len(rows))


def read(folder):
    result = {}
    for file in sorted(folder.glob("*/*/*.json")):
        for row in json.loads(file.read_text(encoding="utf-8-sig")):
            key = row["id"]
            if key in result or not isinstance(row["es"], str):
                raise ValueError(f"{file}: {key}")
            result[key] = row
    if not result:
        raise ValueError(f"No batches under {folder}")
    return result


def validate(original, translated, output=None):
    base, work = read(original), read(translated)
    entries = []
    if base.keys() != work.keys():
        raise ValueError(f"Changed IDs {base.keys() ^ work.keys()}")
    for key, row in base.items():
        other = work[key]
        if row | {"es": other["es"]} != other:
            raise ValueError(f"{key}: original fields changed")
        if other["es"] and (row["en"].count("\n") != other["es"].count("\n")
                           or "\r" in other["es"] or "\0" in other["es"]):
            raise ValueError(f"{key}: check line breaks")
        value = other["es"]
        if not value:
            continue
        if not value.strip() or "\\n" in value or any(ord(c)<32 and c!="\n" for c in value):
            raise ValueError(f"{key}: blank or invalid control characters")
        if not re.fullmatch(r"(vs3|bl)\.(demo\.\d+|M\d{3}\.(title|win|loss|(?:info|name)\d+))", key):
            raise ValueError(f"Invalid key {key}")
        if row.get("kind") == "choice":
            options = value.split("\n")
            if len(options)!=2 or not all(line.strip() for line in options):
                raise ValueError(f"{key}: expected two options")
            entries.extend((f"{key}.{i}", line) for i, line in enumerate(options))
        else:
            entries.append((key, value))
    print(f"{sum(bool(r['es']) for r in work.values())}/{len(base)} translated")
    if output:
        lines = []
        for key, value in entries:
            if len(value.encode("utf-8")) >= 320:
                raise ValueError(f"{key}: shorten to 319 UTF-8 bytes")
            lines.append(key+"="+value.replace("\n", "\\n"))
        if not lines:
            raise ValueError("No translations yet")
        output.write_text("\n".join(lines)+"\n", encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("dest", type=Path)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--compile", type=Path, metavar="ES_INI")
    args = parser.parse_args()
    if args.check or args.compile:
        validate(args.source, args.dest, args.compile)
    else:
        export(args.source, args.dest)
