"""Extract the installed VS III atlases and material assignments for an E2 reference."""
import argparse
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from export_uv import decode_tpl, extract_model_parts


def extract(data, stem, out):
    if not re.fullmatch("[a-z0-9_]+", stem):
        raise ValueError("Expected a model stem")
    parts, embedded = extract_model_parts(data / "zoid" / (stem + ".dat"))
    textures = {p["texture"]["cmpr_fnv1a64"] for p in parts if p["texture"]}
    if len(textures) != 1 or None in textures or len(embedded) != 1:
        raise ValueError("Expected one 512x512 CMPR atlas")
    out.mkdir(parents=True, exist_ok=True)
    letters = []
    for tpl in sorted((data / "zoid/all_tex").glob(stem + "_*.tpl")):
        letter = tpl.stem[-1].upper()
        if not re.fullmatch("[A-Z]", letter):
            continue
        decode_tpl(tpl).save(out / f"{stem}_{letter}.png")
        letters.append(letter)
    embedded[0].save(out / (stem + "_embedded.png"))
    groups = {p["name"]: {k: p[k] for k in ("material", "rendermode", "triangle_count", "dobj_index")}
              for p in parts}
    (out / "materials.json").write_text(json.dumps(dict(model=stem, letters=letters, groups=groups),
                                                   indent=2), encoding="utf-8")


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("data", type=Path)
    ap.add_argument("model")
    ap.add_argument("output", type=Path)
    args = ap.parse_args()
    extract(args.data, args.model, args.output)
