"""Offline Separador UV v4 pass. Use the unmodified VS III paint cache as reference."""
import argparse
from concurrent.futures import ProcessPoolExecutor
import hashlib
import json
from pathlib import Path
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parents[2] / "port/tools")]
from export_uv import extract_model_parts
from paint_bake import decode_cmpr


def regions(parts):
    # Separate overlapping islands by giving the smallest surfaces priority.
    canvas = Image.new("I", (2048, 2048))
    draw = ImageDraw.Draw(canvas)
    islands = []
    for part in parts:
        for group in part["islands"]:
            triangles = [part["triangles"][i]["uv"] for i in group["triangle_indices"]]
            points = np.array(triangles).reshape(-1, 2)
            if len(points):
                islands.append((np.prod(np.ptp(points, axis=0)), triangles))
    for i, (_, triangles) in enumerate(sorted(islands, key=lambda x: -x[0]), 1):
        for tri in triangles:
            draw.polygon([(round(x*2048), round(y*2048)) for x, y in tri], fill=i)
    return np.array(canvas)[2::4, 2::4].copy()


def build(item):
    model, args = item
    sys.path.insert(0, str(args.separator))
    import separar
    pack = args.stock / model
    rows = (pack / "runtime.txt").read_text().splitlines()
    hashes = [r.split()[1] for r in rows if r.startswith("hash ")]
    entry = dict(atlas=hashes[0])
    if model == "a03":
        return model, entry
    entry["variants"] = {}
    for row in rows:
        if row.startswith("hash "):
            _, digest, letter = row.split()
            entry["variants"].setdefault(letter, digest)
    masks = [np.array(Image.open(pack / f"mask{i}.png")) for i in range(2)]
    entry["stock"] = [hashlib.sha256(m.tobytes()).hexdigest() for m in masks]
    previous = args.previous / model
    entry["previous"] = [hashlib.sha256(Image.open(previous/f"mask{i}.png").tobytes()).hexdigest()
                         for i in range(2)]
    weights = np.dstack(masks)
    fixed = np.array(Image.open(pack / "fixed.png"))[..., 3] == 255
    single = bool(fixed.all())
    mesh = "b17" if model == "b29" else model
    if mesh != model:
        hashes = [r.split()[1] for r in (args.stock/mesh/"runtime.txt").read_text().splitlines()
                  if r.startswith("hash ")]
        assert entry["atlas"] in hashes
    parts, _ = extract_model_parts(args.data / "zoid" / (mesh + ".dat"))
    ids = regions([p for p in parts if p["texture"] and
                   (p["texture"]["cmpr_fnv1a64"] in hashes or
                    (mesh == "a50" and p["texture"]["width"] == 128))])
    rgba = np.array(decode_cmpr(args.data / "zoid/all_tex" / (model + "_A.tpl")))
    rgb = rgba[:, :, :3]
    active = ~fixed
    if single:
        active = rgba[..., 3] > 0
        if (pack/"visor.png").exists():
            active &= np.array(Image.open(pack/"visor.png").convert("L")) == 0
        entry["single"] = True
        entry["layers"] = {n: hashlib.sha256((pack/n).read_bytes()).hexdigest()
                           for n in ("base.png", "fixed.png", "runtime.txt")}
        entry["previous_layers"] = {n: hashlib.sha256((previous/n).read_bytes()).hexdigest()
                                    for n in entry["layers"]}
    ids[~active] = 0
    pieces, data = separar.detectar(rgb, ids)
    if len(data) < 2:
        raise ValueError(f"{model}: no matching UV regions")
    extended = separar.completar(rgb, pieces, data, active)
    if not np.array_equal(extended > 0, active):
        raise ValueError(f"{model}: incomplete UV coverage")
    separar.agrupar(data)
    separar.armonizar(extended, data)
    # V4 owns the boundaries. Existing paint weights only inform the choice
    # of workshop slot for a whole group, never individual pixels.
    channels = np.array([0] + [r["canal"] for r in data[1:]], np.uint8)
    sizes = np.bincount(extended.ravel(), minlength=len(data))
    if not single:
        votes = np.stack([np.bincount(extended.ravel(), weights=w.ravel(), minlength=len(data))
                          for w in np.moveaxis(weights, 2, 0)], axis=1) / 255
        votes[0] = 0
        groups = np.array([0] + [r["grupo"] for r in data[1:]])
        group_votes = np.zeros((groups.max()+1, 8))
        np.add.at(group_votes, groups, votes)
        channels = (group_votes.argmax(1)+1).astype(np.uint8)[groups]
        channels[0] = 0
    else:
        votes = np.eye(9)[channels, 1:] * sizes[:, None]
    # Give each slot one whole representative UV region. Prefer pieces with
    # strong support for that slot, without moving a large unrelated panel.
    from scipy.optimize import linear_sum_assignment
    counts = votes.max(1)
    score = votes - (counts[:, None] - votes) * 2
    score[sizes < 32] -= 100000
    score[0] = -1e12
    selected, slots = linear_sum_assignment(score[1:], maximize=True)
    channels[selected+1] = slots+1
    labels = channels[extended]
    if len(np.unique(labels[active])) != 8:
        raise ValueError(f"{model}: missing channel")
    if args.audit:
        from paint_master import COLORS
        palette = np.vstack([np.zeros((1,3),np.uint8), COLORS])
        Image.fromarray(palette[labels]).save(args.audit/(model+".png"))
        np.savez_compressed(args.audit/(model+".npz"), pieces=extended, channels=channels)
    Image.fromarray(labels).save(args.out / (model + ".png"))
    print(model, len(data)-1, int((labels>0).sum()), sorted(set(labels.ravel().tolist())), flush=True)
    return model, entry


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("separator", "data", "stock", "out"):
        parser.add_argument(key, type=Path)
    parser.add_argument("--workers", type=int, default=6)
    parser.add_argument("--previous", type=Path, required=True, help="Original public v3 cache")
    parser.add_argument("--audit", type=Path)
    args = parser.parse_args()
    if args.audit:
        args.audit.mkdir(parents=True, exist_ok=True)
    args.out.mkdir(parents=True, exist_ok=True)
    models = sorted(p.name for p in args.stock.iterdir() if (p/"runtime.txt").exists())
    with ProcessPoolExecutor(args.workers) as pool:
        catalog = dict(pool.map(build, [(m, args) for m in models]))
    (args.out / "catalog.json").write_text(json.dumps(catalog, indent=2)+"\n", encoding="utf8")
