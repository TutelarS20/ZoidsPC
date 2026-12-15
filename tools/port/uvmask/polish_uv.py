"""Clean workshop colour noise inside UV islands of an already refined paint pack."""
import argparse
import json
import shutil
import sys
from pathlib import Path

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from refine_paint import ATLAS, NEIGHBOURS, adjacent, load_image, uv_regions, validate_paint_dir


def consensus(weights, regions, editable):
    """Keep boundaries soft. Only replace outliers with a strong local majority."""
    labels = weights.argmax(2)
    votes = np.zeros_like(weights, dtype=np.int16)
    for dy, dx in NEIGHBOURS:
        valid = editable & adjacent(editable, dy, dx) & (regions == adjacent(regions, dy, dx))
        y, x = np.nonzero(valid)
        votes[y, x, labels[y + dy, x + dx]] += 1
    count = votes.sum(2)
    winner = votes.argmax(2)
    support = votes.max(2)
    # Two opposing votes can be a one-texel seam, not a speckle.
    interior = (count >= 4) & (support == count)
    majority = (count >= 6) & (support == count - 1) & (winner == labels)
    return winner, interior | majority


def clean(weights, base, regions, editable, palette, source):
    labels, accepted = consensus(weights, regions, editable & (regions > 0))
    y, x = np.nonzero(accepted & (weights.max(2) < 255))
    if not len(y):
        return
    old = weights[y, x].astype(np.float32) / 255
    original = source[:, y, x].astype(np.float32)
    old_rgb = (old @ palette) * (base[y, x, None] / np.float32(128))
    old_error = np.sqrt(np.mean((np.clip(old_rgb, 0, 255) - original)**2, axis=2))
    pure = np.eye(8, dtype=np.float32)[labels[y, x]]
    # Fit one scalar shade against all original skins. Do not flatten panel lines
    # or let a good fit on one variant hide a damaged marking on another.
    for amount in (1., .5, .25):
        candidate = np.rint((old + amount * (pure - old)) * 255).astype(np.int16)
        candidate[np.arange(len(y)), candidate.argmax(1)] += 255 - candidate.sum(1)
        rgb = (candidate / np.float32(255)) @ palette
        energy = np.sum(rgb**2, axis=(0, 2))
        # Project the existing shading, including any high-resolution detail pass.
        shade = np.rint(128 * np.sum(rgb * old_rgb, axis=(0, 2)) / np.maximum(energy, 1))
        shade = np.clip(shade, 0, 255)
        predicted = np.clip(rgb * (shade[:, None] / 128), 0, 255)
        error = np.sqrt(np.mean((predicted - original)**2, axis=2))
        keep = accepted[y, x] & (np.abs(shade - base[y, x]) <= 12) & (energy > 1)
        keep &= (error <= old_error + 4).all(0) & (error.mean(0) <= old_error.mean(0) + 1.5)
        iy, ix = y[keep], x[keep]
        weights[iy, ix] = candidate[keep]
        base[iy, ix] = shade[keep]
        accepted[iy, ix] = False


def polish(pack, uv_path, out):
    meta = json.loads((pack / "presets.json").read_text(encoding="utf-8"))
    uv = json.loads(uv_path.read_text(encoding="utf-8"))
    if (uv["model"] != meta["model"] or uv["atlas_size"] != list(ATLAS)
            or uv["version"] != 1 or meta["version"] != 1
            or meta["base_scale"] != 128 or not uv["parts"]):
        raise ValueError("Expected matching 512px UV and paint data")
    if "uv_polish" in meta:
        raise ValueError("Use the source pack, not a previously polished pack")
    regions = uv_regions(uv["parts"])
    base = load_image(pack / "base.png", "L")
    weights = np.dstack([load_image(pack / f"mask{i}.png", "RGBA") for i in range(2)])
    editable = (regions > 0) & (weights.sum(2) == 255)
    for path in [pack / "fixed.png", *pack.glob("logo*.png")]:
        editable &= load_image(path, "RGBA")[..., 3] == 0
    if (pack / "visor.png").exists():
        editable &= load_image(pack / "visor.png", "L") == 0
    letters = sorted(meta["fingerprints"])
    source = np.stack([load_image(pack / f"original_{v}.png", "RGB") for v in letters])
    palette = np.asarray([meta["presets"][v] for v in letters], dtype=np.float32)
    before = weights.copy()
    clean(weights, base, regions, editable, palette, source)
    changed = (before != weights).any(2)
    if (changed & ~editable).any() or not np.array_equal(weights.sum(2), before.sum(2)):
        raise ValueError("UV or weight invariant violated")
    report = dict(model=meta["model"], changed=int(changed.sum()),
                  purified=int((changed & (weights.max(2) == 255)).sum()))
    shutil.copytree(pack, out)
    if changed.any():
        Image.fromarray(base).save(out / "base.png")
        for i, group in enumerate(np.split(weights, 2, axis=2)):
            Image.fromarray(group).save(out / f"mask{i}.png")
        for i, letter in enumerate(letters):
            path = out / f"rebuilt_{letter}.png"
            rebuilt = load_image(path, "RGBA")
            rgb = (weights[changed] / np.float32(255)) @ palette[i]
            rebuilt[changed, :3] = np.clip(np.rint(rgb * (base[changed, None] / 128)), 0, 255)
            Image.fromarray(rebuilt).save(path)
            mse = np.mean((rebuilt[..., :3].astype(np.float32) - source[i])**2)
            meta["psnr_db"][letter] = round(float(10 * np.log10(255**2 / max(mse, 1e-12))), 3)
        meta["uv_polish"] = report
        (out / "presets.json").write_text(json.dumps(meta, indent=2) + "\n", encoding="utf-8")
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("pack", "uv", "out"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    validate_paint_dir(args.out, Path(__file__).resolve().parents[3])
    if args.out.exists() or args.out.resolve().is_relative_to(args.pack.resolve()):
        parser.error("--out must be a new directory outside the source pack")
    print(json.dumps(polish(args.pack, args.uv, args.out)))
