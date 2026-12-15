#!/usr/bin/env python3
"""Rasterize the catalog's reviewed lens regions into v1 paint-pack masks."""

import argparse
import json
import sys
from pathlib import Path

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from bake_visor import validate_paint_dir
from export_uv import extract_model_parts, rasterize_triangles


def atlas_hashes(pack):
    return {row.split()[1].lower() for row in (pack / "runtime.txt").read_text().splitlines()
            if row.startswith("hash ")}


def make_mask(model, specs, source, pack, load_atlases=None):
    parts, _ = extract_model_parts(source)
    hashes = atlas_hashes(pack)
    matching = {part["name"]: part for part in parts if part["texture"] and
                part["texture"]["cmpr_fnv1a64"] in hashes}
    mask = np.zeros((512, 512), dtype=bool)
    atlases = None
    selected_parts = {entry["part"] for entry in specs}
    for spec in specs:
        part = matching[spec["part"]]
        island = part["islands"][spec["island"]]
        triangles = [part["triangles"][index]["uv"] for index in island["triangle_indices"]]
        hit = np.array(rasterize_triangles(triangles)) > 0
        if "clip" in spec:
            x0, y0, x1, y1 = spec["clip"]
            clipped = np.zeros_like(hit)
            clipped[y0:y1, x0:x1] = hit[y0:y1, x0:x1]
            hit = clipped
        if "colour" in spec:
            if atlases is None:
                images = (load_atlases() if load_atlases else
                          (Image.open(path) for path in sorted(pack.glob("original_?.png"))))
                atlases = [np.array(image.convert("RGB"), dtype=np.int16) for image in images]
            colour, strength = spec["colour"]
            dominant = np.zeros_like(hit)
            for atlas in atlases:
                r, g, b = np.moveaxis(atlas, -1, 0)
                if colour == "warm":
                    signal = r - b
                elif colour == "green":
                    signal = g - np.maximum(r, b)
                elif colour == "cyan":
                    signal = np.minimum(g, b) - r
                else:
                    raise ValueError(f"unknown lens colour filter: {colour}")
                dominant |= signal >= strength
            hit &= dominant
        if not hit.any():
            raise ValueError(f"{model}: no coverage in {spec}")
        mask |= hit

    # An atlas can reuse a lens-shaped patch on a foot, weapon or body panel.
    # Exclude texels shared by islands outside the head assembly.
    y, x = np.nonzero(mask)
    for name, part in matching.items():
        if name in selected_parts:
            continue
        for island in part["islands"]:
            box = island["bbox_texels"]
            if not box or (box["x_min"] > x.max() or box["x_max"] <= x.min() or
                           box["y_min"] > y.max() or box["y_max"] <= y.min()):
                continue
            if any(tag in bone.lower() for bone in island["bones"]
                   for tag in ("head", "eye", "visor", "cock", "cap", "neck")):
                continue
            triangles = [part["triangles"][index]["uv"] for index in island["triangle_indices"]]
            mask &= np.asarray(rasterize_triangles(triangles)) == 0
    count = int(mask.sum())
    if not 8 <= count <= 5500:
        raise ValueError(f"{model}: unexpected lens area {count}")
    strength = round(255 * min(1, (1100 / count)**0.5))
    return Image.fromarray(mask.astype(np.uint8) * strength), count


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--models", type=Path, required=True, help="directory of copied model .dat files")
    parser.add_argument("--paint", type=Path, required=True, help="root of v1 paint packs")
    parser.add_argument("--out", type=Path, required=True, help="new output root")
    args = parser.parse_args()
    repo = Path(__file__).resolve().parents[3]
    validate_paint_dir(args.out, repo)
    if args.out.resolve().is_relative_to(args.paint.resolve()):
        parser.error("--out must be outside the input paint cache")
    catalog = json.loads(Path(__file__).with_name("visor_catalog.json").read_text(encoding="utf-8"))
    args.out.mkdir(parents=True, exist_ok=False)
    report = {}
    for model, specs in sorted(catalog.items()):
        try:
            image, count = make_mask(model, specs, args.models / f"{model}.dat", args.paint / model)
        except (OSError, KeyError, ValueError, IndexError) as exc:
            report[model] = {"error": str(exc)}
            continue
        dest = args.out / model
        dest.mkdir()
        image.save(dest / "visor.png")
        report[model] = {"texels": count, "bounds": image.getbbox()}
    # This paint key has no standalone mesh. Its only atlas is also stored
    # in the Death Saurer pack, so either lookup must bind the same mask.
    if (args.paint / "b29" / "runtime.txt").is_file() and "texels" in report.get("b17", {}):
        hashes = atlas_hashes(args.paint / "b29")
        if hashes and hashes <= atlas_hashes(args.paint / "b17"):
            dest = args.out / "b29"
            dest.mkdir()
            (dest / "visor.png").write_bytes((args.out / "b17" / "visor.png").read_bytes())
            report["b29"] = {**report["b17"], "shared_atlas": "b17"}
    (args.out / "report.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    errors = sum("error" in row for row in report.values())
    print(f"Catalog: {len(report) - errors}/{len(report)} masks, {errors} errors")
    return bool(errors)


if __name__ == "__main__":
    raise SystemExit(main())
