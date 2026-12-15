#!/usr/bin/env python3
"""Refine an existing 512px paint pack with the model's UVs and a 2x detail reference."""

import argparse
import json
import shutil
import sys
import tempfile
from pathlib import Path

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from bake_visor import validate_paint_dir
from export_uv import _group_uv_islands, rasterize_triangles
from paint_decals import separate

SIZE = 512
ATLAS = (SIZE, SIZE)
DOUBLE_ATLAS = (SIZE * 2, SIZE * 2)
NEIGHBOURS = ((-1, -1), (-1, 0), (-1, 1), (0, -1), (0, 1), (1, -1), (1, 0), (1, 1))


def load_image(path, mode, size=ATLAS):
    with Image.open(path) as image:
        if image.size != size:
            raise ValueError(f"{path}: expected {size}, got {image.size}")
        return np.array(image.convert(mode))


def uv_regions(parts):
    """Label texels with a unique UV island. Zero means unused and -1 is shared."""
    regions = np.zeros(ATLAS, dtype=np.int32)
    index = 0
    for part in parts:
        triangles = [{"uv": uv, "bones": ()} for uv in part["triangles_uv"]]
        for island in _group_uv_islands(triangles, SIZE, SIZE):
            index += 1
            raster = rasterize_triangles([triangles[i]["uv"] for i in island["triangle_indices"]])
            hit = np.asarray(raster) > 0
            regions[hit] = np.where(regions[hit] == 0, index, -1)
    return regions


def adjacent(array, dy, dx):
    """Read an adjacent texel; the zero border prevents wraparound."""
    pad = ((1, 1), (1, 1)) + ((0, 0),) * (array.ndim - 2)
    return np.pad(array, pad)[1 + dy:SIZE + 1 + dy, 1 + dx:SIZE + 1 + dx]


def local_weights(weights, gray, regions, editable):
    consensus = np.zeros_like(weights)
    count = np.zeros(ATLAS, dtype=np.int32)
    for dy, dx in NEIGHBOURS:
        valid = (regions == adjacent(regions, dy, dx)) & adjacent(editable, dy, dx)
        valid &= np.abs(gray - adjacent(gray, dy, dx)) <= 22
        count += valid
        consensus += adjacent(weights, dy, dx) * valid[..., None]
    consensus /= np.maximum(count[..., None], 1)
    channel = consensus.argmax(axis=2)
    strong = editable & (count >= 5) & (consensus.max(axis=2) >= 0.86)
    toward = np.eye(8, dtype=np.float32)[channel]
    proposal = np.rint((weights * 0.75 + toward * 0.25) * 255)
    # Preserve the pack's exact 255 total through quantization.
    strongest = proposal.argmax(axis=2)
    np.put_along_axis(proposal, strongest[..., None],
                      np.take_along_axis(proposal, strongest[..., None], axis=2) +
                      255 - proposal.sum(axis=2, keepdims=True), axis=2)
    return np.where(strong[..., None], proposal / 255, weights)


def resize_gray(gray, size, sampler):
    return np.array(Image.fromarray(gray.astype(np.float32)).resize(size, sampler))


def box_mean(values, radius):
    padded = np.pad(values, radius, mode="edge")
    integral = np.pad(padded, ((1, 0), (1, 0))).cumsum(0, dtype=np.float64).cumsum(1)
    span = 2 * radius + 1
    return (integral[span:, span:] - integral[:-span, span:] -
            integral[span:, :-span] + integral[:-span, :-span]) / span**2


def aligned_detail(gray, reference, regions, editable):
    """Use reference detail only in textured patches that locally agree."""
    low = resize_gray(reference, ATLAS, Image.Resampling.BOX)
    radius = 4
    g, r = box_mean(gray, radius), box_mean(low, radius)
    gv = np.maximum(box_mean(gray**2, radius) - g**2, 0)
    rv = np.maximum(box_mean(low**2, radius) - r**2, 0)
    corr = (box_mean(gray * low, radius) - g * r) / np.sqrt(np.maximum(gv * rv, 1))
    label_mean = box_mean(regions, radius)
    same_island = np.abs(box_mean(regions**2, radius) - label_mean**2) < 0.001
    inside_paint = box_mean(editable, radius) > 0.999
    trust = np.clip((corr - 0.62) / 0.28, 0, 1) * (gv >= 36) * (rv >= 36)
    trust *= same_island & inside_paint
    return low, trust


def fit_gray(weights, palette, target, fit_weight, base, detail=0):
    colours = np.einsum("hwc,vcr->vhwr", weights, palette)
    energy = np.sum(colours**2 * fit_weight, axis=(0, 3))
    optimum = 128 * np.sum(colours * target * fit_weight, axis=(0, 3)) / np.maximum(energy, 1)
    fitted = np.clip(np.rint(np.clip(optimum + detail, base - 12, base + 12)), 0, 255)
    return colours, fitted


def fit_error(colours, gray, target, fit_weight):
    rgb = np.clip(colours * (gray[None, :, :, None] / 128), 0, 255)
    return np.sum((rgb - target)**2 * fit_weight, axis=(0, 3)) / (3 * fit_weight.sum())


def pad_fixed_boundaries(base, weights, fixed, regions):
    """Keep straight RGB and paint coefficients valid across bilinear alpha edges."""
    painted = weights.sum(axis=2) > 0
    opaque = fixed[..., 3] == 255
    transparent = fixed[..., 3] == 0
    fill_paint = (regions > 0) & opaque & ~painted
    fill_rgb = (regions > 0) & transparent
    base, weights, fixed = base.copy(), weights.copy(), fixed.copy()
    for dy, dx in NEIGHBOURS:
        same = regions == adjacent(regions, dy, dx)
        paint_here = fill_paint & same & adjacent(painted & transparent, dy, dx)
        rgb_here = fill_rgb & same & adjacent(opaque, dy, dx)
        base[paint_here] = adjacent(base, dy, dx)[paint_here]
        weights[paint_here] = adjacent(weights, dy, dx)[paint_here]
        fixed[rgb_here, :3] = adjacent(fixed, dy, dx)[rgb_here, :3]
        fill_paint &= ~paint_here
        fill_rgb &= ~rgb_here
    return base, weights, fixed


def refine(pack, uv_manifest, detail_reference, output):
    manifest = json.loads((pack / "presets.json").read_text(encoding="utf-8"))
    uv = json.loads(uv_manifest.read_text(encoding="utf-8"))
    if (manifest["version"] != 1 or uv["version"] != 1 or uv["model"] != manifest["model"] or
            uv["atlas_size"] != list(ATLAS) or manifest["base_scale"] != 128):
        raise ValueError("expected a matching v1 paint pack and 512px UV export")
    if not uv["parts"] or any(part["texture"]["format"] != 14 or
                              (part["texture"]["width"], part["texture"]["height"]) != ATLAS
                              for part in uv["parts"]):
        raise ValueError("the UV export must refer to the model's 512px CMPR atlas")
    regions = uv_regions(uv["parts"])
    reference = manifest["reference"]
    base = load_image(pack / "base.png", "L").astype(np.float32)
    fixed = load_image(pack / "fixed.png", "RGBA")
    logo = load_image(pack / "logo.png", "RGBA")
    if manifest["model"] == "a03":
        # The old heuristic classified the shaded sphere next to the canopy
        # as a logo. Keep the existing visible pixels on the fixed layer.
        sphere = np.s_[456:487, 150:184]
        solid = logo[sphere][..., 3] == 255
        fixed[sphere][solid] = logo[sphere][solid]
        logo[sphere][solid] = 0
    weights = np.dstack([load_image(pack / f"mask{i}.png", "RGBA") for i in range(2)]) / np.float32(255)
    editable = (regions > 0) & (fixed[..., 3] == 0) & (logo[..., 3] == 0) & (weights.sum(axis=2) > 0)
    letters = sorted(manifest["fingerprints"])
    originals = np.stack([load_image(pack / f"original_{v}.png", "RGBA") for v in letters])
    original_rgb = originals[..., :3].astype(np.float32)
    ref = letters.index(reference)
    target, cleaned, decals, regions_found = separate(
        manifest["model"], original_rgb, letters, regions, ref, box_mean, logo)
    gray = np.asarray(Image.fromarray(target[ref].astype(np.uint8)).convert("L")).astype(np.float32)
    trust, detail = np.zeros(ATLAS), 0
    if detail_reference:
        high = load_image(detail_reference, "L", DOUBLE_ATLAS).astype(np.float32)
        low, trust = aligned_detail(gray, high, regions, editable & ~cleaned)
        detail = np.clip(low - box_mean(low, 1), -8, 8) * 0.55 * trust
    palette = np.asarray([manifest["presets"][v] for v in letters], dtype=np.float32)
    fit_weight = np.asarray([4 if v == reference else 1 for v in letters], dtype=np.float32)[:, None, None, None]
    old_colours, fitted = fit_gray(weights, palette, target, fit_weight, base)
    original_error = fit_error(old_colours, base, target, fit_weight)
    fitted_error = fit_error(old_colours, fitted, target, fit_weight)
    keep = editable & (fitted_error <= original_error)
    refit_base = np.where(keep, fitted, base)

    proposed = local_weights(weights, gray, regions, editable)
    colours, updated = fit_gray(proposed, palette, target, fit_weight, base, detail)
    # Allow small detail adjustments only where the reconstruction still fits
    # the original palettes and the reference has matching local structure.
    error = fit_error(colours, updated, target, fit_weight)
    accept = editable & (error <= np.minimum(original_error, fitted_error) + 1)
    final_base = np.where(accept, updated, refit_base)
    final_weights = np.where(accept[..., None], proposed, weights)
    for item in regions_found:
        y0, x0, y1, x1 = item["bounds"]
        window = np.s_[y0:y1, x0:x1]
        patch = cleaned[window]
        border = np.s_[max(0, y0-4):y1+4, max(0, x0-4):x1+4]
        surrounding = editable[border] & ~cleaned[border]
        surrounding &= np.isin(regions[border], regions[window][patch])
        neighbours = weights[border][surrounding]
        core_ring = weights[window][editable[window] & ~cleaned[window]]
        if len(core_ring):
            neighbours = core_ring
        if len(neighbours):
            blend = np.median(neighbours, axis=0)
            if not blend.sum():
                blend = neighbours.mean(axis=0)
            quantized = np.rint(blend * (255 / blend.sum()))
            quantized[quantized.argmax()] += 255 - quantized.sum()
            final_weights[window][patch & (regions[window] != 0)] = quantized / 255
        color = np.einsum("nc,vcr->vnr", final_weights[window][patch], palette)
        variant_weights = fit_weight[:, 0]
        shade = 128 * np.sum(target[:, window[0], window[1]][:, patch] * color * variant_weights,
                             axis=(0, 2)) / np.maximum(1, np.sum(color**2 * variant_weights, axis=(0, 2)))
        donor_luma = original_rgb[letters.index(item["donor"])][window] @ np.array([.299, .587, .114])
        clean_border = ~patch & editable[window] & (donor_luma > 24)
        ratios = base[window][clean_border] / donor_luma[clean_border]
        if len(ratios) >= 16:
            lo, hi = np.quantile(ratios, (.10, .90))
            if hi - lo < .16:
                # Match the neighbouring detail scale so the silhouette of
                # the erased decal does not show up as a lighter patch.
                shade = donor_luma[patch] * np.median(ratios)
        final_base[window][patch] = np.clip(np.rint(shade), 0, 255)
    fixed[cleaned] = 0
    logo[cleaned] = 0
    for layer in decals:
        keep_logo = (layer[..., 3] == 0) & (logo[..., 3] > 0)
        layer[keep_logo] = logo[keep_logo]
    changed_mask = np.any(final_weights != weights, axis=2)

    shutil.copytree(pack, output)
    base_u8, weights, fixed = pad_fixed_boundaries(final_base.astype(np.uint8), final_weights, fixed, regions)
    Image.fromarray(base_u8).save(output / "base.png")
    for i in range(2):
        group = np.rint(weights[..., 4*i:4*i+4] * 255).astype(np.uint8)
        Image.fromarray(group).save(output / f"mask{i}.png")
    Image.fromarray(fixed).save(output / "fixed.png")
    if regions_found:
        Image.fromarray(decals[ref]).save(output / "logo.png")
        for letter, layer in zip(letters, decals):
            Image.fromarray(layer).save(output / f"logo_{letter}.png")

    display_gray = np.where(fixed[..., 3] == 255, gray, final_base)
    master = resize_gray(display_gray, DOUBLE_ATLAS, Image.Resampling.BICUBIC)
    if detail_reference:
        residual = high - resize_gray(low, DOUBLE_ATLAS, Image.Resampling.BILINEAR)
        trust_hi = resize_gray(trust, DOUBLE_ATLAS, Image.Resampling.NEAREST)
        master += np.clip(residual, -18, 18) * trust_hi
    triangles = [tri for part in uv["parts"] for tri in part["triangles_uv"]]
    coverage = rasterize_triangles(triangles, *DOUBLE_ATLAS)
    detail_image = np.clip(np.rint(master), 0, 255).astype(np.uint8)
    preview = Image.fromarray(detail_image)
    preview.putalpha(coverage)
    preview.save(output / "detail-1024.png")

    # Regenerate inspection renders and metrics using the same pack equations.
    color = np.einsum("hwc,vcr->vhwr", weights, palette) * (base_u8[None, :, :, None] / 128)
    for layer in (fixed, decals):
        alpha = layer[..., 3:4] / 255
        color = color * (1 - alpha) + layer[..., :3] * alpha
    rgb = np.clip(np.rint(color), 0, 255).astype(np.uint8)
    for i, letter in enumerate(letters):
        result = np.dstack((rgb[i], originals[i, ..., 3]))
        Image.fromarray(result).save(output / f"rebuilt_{letter}.png")
        mse = float(np.mean((rgb[i] - original_rgb[i])**2))
        manifest["psnr_db"][letter] = round(10 * np.log10(255**2 / max(mse, 1e-12)), 3)
    manifest["uv_refinement"] = {
        "paint_texels": int(editable.sum()),
        "weights_changed": int(changed_mask.sum()),
        "gray_changed": int((base != final_base).sum()),
        "detail_reference_texels": int((trust > 0).sum()),
        "decals": regions_found,
    }
    (output / "presets.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    return {**manifest["uv_refinement"], "psnr_db": manifest["psnr_db"]}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pack", type=Path, required=True)
    parser.add_argument("--uv", type=Path, required=True, help="parts.json for the same model")
    parser.add_argument("--detail", type=Path, help="aligned 1024x1024 atlas reference")
    parser.add_argument("--out", type=Path, required=True, help="new directory for the refined pack")
    args = parser.parse_args()
    repo = Path(__file__).resolve().parents[3]
    validate_paint_dir(args.out, repo)
    if args.out.exists() or args.out.resolve().is_relative_to(args.pack.resolve()):
        parser.error("--out must be a new directory outside the source pack")
    args.out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".refine-paint-", dir=args.out.parent) as work:
        staged = Path(work) / "pack"
        report = refine(args.pack, args.uv, args.detail, staged)
        staged.rename(args.out)
    print(json.dumps({"output": str(args.out), **report}, indent=2))


if __name__ == "__main__":
    main()
