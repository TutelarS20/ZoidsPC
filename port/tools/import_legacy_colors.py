#!/usr/bin/env python3
"""Import distinct, format-compatible BL/Vs. I Zoid body textures as VS III extras."""
import csv
import hashlib
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ZOIDS = (Path(__file__).resolve().parents[3] / "")
PALETTES = (Path(__file__).resolve().parents[3] / "perf-scratch/campaign/map-palettes.tsv")
ZOID_MAP = (Path(__file__).resolve().parents[3] / "perf-scratch/campaign/map-zoids.tsv")
VS3 = ZOIDS / "data-vs3"
BL = ZOIDS / "disc/battle-legends/files"
VS1 = ZOIDS / "perf-scratch/campaign/vs1/_disc/files"
OUT = ZOIDS / "data-vs1"
LETTERS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"


def tpl_info(path):
    b = path.read_bytes()
    if len(b) < 64 or b[:4] != b"\x00\x20\xaf\x30":
        raise ValueError("invalid TPL")
    # The first TPL image header follows the 12-byte file header and 8-byte table.
    height, width = int.from_bytes(b[20:22], "big"), int.from_bytes(b[22:24], "big")
    fmt = int.from_bytes(b[24:28], "big")
    return width, height, fmt, b[64:]


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    with ZOID_MAP.open(encoding="utf-8-sig", newline="") as f:
        rows = list(csv.DictReader(f, delimiter="\t"))
    ids = {}
    for row in rows:
        if row["model_key"]:
            values = row["vs3_id"] or row["vs3_candidates"]
            ids.setdefault(row["model_key"], set()).update(
                value.strip() for value in values.split(",") if value.strip().isdigit()
            )

    with PALETTES.open(encoding="utf-8-sig", newline="") as f:
        candidates = [r for r in csv.DictReader(f, delimiter="\t")
                      if r["type"] == "zoid" and r["game"] in ("bl", "vs1")
                      and r["model_key"] and r["letter"]
                      and not r["vs3_same_model_payload_files"]]

    picked, payloads = {}, set()
    for row in candidates:
        model = row["model_key"]
        srcroot = BL if row["game"] == "bl" else VS1
        src = srcroot / row["source_file"]
        if not src.is_file():
            continue
        try:
            width, height, fmt, payload = tpl_info(src)
        except (ValueError, OSError):
            continue
        stock = list((VS3 / "zoid/all_tex").glob(model + "_?.tpl"))
        compatible = False
        for stock_tpl in stock:
            try:
                sw, sh, sf, _ = tpl_info(stock_tpl)
                if (width, height, fmt) == (sw, sh, sf):
                    compatible = True
                    break
            except (ValueError, OSError):
                pass
        if not compatible:
            continue
        key = (model, sha(payload))
        if key in payloads:
            continue
        picked[key] = (row, src, payload, (width, height, fmt))
        payloads.add(key)

    by_model = {}
    for (model, _), item in picked.items():
        by_model.setdefault(model, []).append(item)
    out_rows = []
    for model in sorted(by_model):
        stock_letters = [p.stem[-1].upper() for p in (VS3 / "zoid/all_tex").glob(model + "_?.tpl")]
        next_index = max((LETTERS.find(c) for c in stock_letters if c in LETTERS), default=0) + 1
        extras = sorted(by_model[model], key=lambda x: (x[0]["game"] != "bl", x[0]["letter"], x[0]["source_file"]))
        for offset, (row, src, _payload, dims) in enumerate(extras):
            index = next_index + offset
            if index >= len(LETTERS):
                continue
            letter = LETTERS[index]
            target = OUT / "zoid/all_tex" / f"{model}_{letter}.tpl"
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(src, target)
            preview = src.parent.parent / "pic_all_tex" / (src.stem + ".pic")
            pic_target = OUT / "zoid/pic_all_tex" / f"{model}_{letter}.pic"
            if preview.is_file():
                pic_target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(preview, pic_target)
            out_rows.append({
                "model": model, "vs3_zoid_ids": ",".join(sorted(ids.get(model, set()), key=int)),
                "source_game": row["game"], "source_file": row["source_file"],
                "assigned_letter": letter, "payload_sha256": sha(_payload),
                "width": dims[0], "height": dims[1], "gx_format": dims[2],
                "target_file": f"zoid/all_tex/{model}_{letter}.tpl",
                "preview_file": f"zoid/pic_all_tex/{model}_{letter}.pic" if preview.is_file() else "",
            })
    outpath = OUT / "colors.tsv"
    outpath.parent.mkdir(parents=True, exist_ok=True)
    fields = ["model", "vs3_zoid_ids", "source_game", "source_file", "assigned_letter",
              "payload_sha256", "width", "height", "gx_format", "target_file", "preview_file"]
    with outpath.open("w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=fields, delimiter="\t", lineterminator="\n")
        w.writeheader()
        w.writerows(out_rows)
    print(f"Imported {len(out_rows)} colors to {OUT}; manifest: {outpath}")


if __name__ == "__main__":
    main()
