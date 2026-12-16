#!/usr/bin/env python3
"""Bake read-only, multi-root CMPR atlases into a derived CPU paint cache."""
import argparse
import json
import math
import random
import re
import struct
from pathlib import Path

from PIL import Image

try:
    import numpy as np
except ImportError:
    np = None


def variants(model, roots):
    """Find variants in precedence order, without writing to the data roots."""
    result = {}
    for root in roots:
        directory = Path(root) / "zoid" / "all_tex"
        if not directory.is_dir():
            continue
        for path in sorted(directory.iterdir()):
            match = re.fullmatch(re.escape(model) + r"_([a-z])\.tpl",
                                 path.name, re.IGNORECASE)
            if match:
                result.setdefault(match.group(1).upper(), path)
    return dict(sorted(result.items()))


def decode_cmpr_bytes(data, side=512):
    """Decode raw square, big-endian CMPR data, including alpha."""
    width = height = side
    if len(data) < width * height // 2:
        raise ValueError("truncated CMPR atlas")
    if np is not None and side == 512:
        return _decode_tiles(data)
    output = bytearray(width * height * 4)

    def rgb565(value):
        r, g, b = value >> 11, (value >> 5) & 63, value & 31
        return ((r << 3) | (r >> 2), (g << 2) | (g >> 4),
                (b << 3) | (b >> 2))

    pos = 0
    for ty in range(0, height, 8):
        for tx in range(0, width, 8):
            for sub in range(4):
                a, b, indices = struct.unpack_from(">HHI", data, pos)
                pos += 8
                c0, c1 = rgb565(a), rgb565(b)
                if a > b:
                    c2 = tuple((5 * x + 3 * y) >> 3 for x, y in zip(c0, c1))
                    c3 = tuple((3 * x + 5 * y) >> 3 for x, y in zip(c0, c1))
                    palette = [(*c0, 255), (*c1, 255), (*c2, 255), (*c3, 255)]
                else:
                    c2 = tuple((x + y) // 2 for x, y in zip(c0, c1))
                    palette = [(*c0, 255), (*c1, 255), (*c2, 255), (*c1, 0)]
                bx, by = tx + (sub & 1) * 4, ty + (sub >> 1) * 4
                for i in range(16):
                    pixel = palette[(indices >> (30 - 2 * i)) & 3]
                    offset = ((by + i // 4) * width + bx + i % 4) * 4
                    output[offset:offset + 4] = bytes(pixel)
    return Image.frombytes("RGBA", (width, height), bytes(output))


def decode_cmpr(path):
    """Normalize native atlas sizes to the workshop's 512-square layers."""
    data = Path(path).read_bytes()
    if len(data) < 0x40:
        raise ValueError(f"{path}: truncated CMPR atlas")
    side = struct.unpack_from(">H", data, 0x14)[0]
    if (struct.unpack_from(">I", data, 0)[0] != 0x0020af30 or
            side not in (128, 512) or
            struct.unpack_from(">HHII", data, 0x14) != (side, side, 14, 0x40)):
        raise ValueError(f"{path}: expected a square CMPR TPL with image data at +0x40")
    image = decode_cmpr_bytes(data[0x40:0x40 + side * side // 2], side)
    return image if side == 512 else image.resize((512, 512), Image.Resampling.NEAREST)


def fingerprint(data):
    value = 14695981039346656037
    for byte in data:
        value = ((value ^ byte) * 1099511628211) & 0xffffffffffffffff
    return f"{value:016x}"


def embedded_atlases(model, roots, side=512):
    """Find deduplicated embedded CMPR blocks using root precedence."""
    for root in roots:
        path = Path(root) / "zoid" / f"{model}.dat"
        if not path.is_file():
            continue
        data = path.read_bytes()
        blocks, pointers, hashes = [], set(), set()
        for endian, descriptor in (
                ("<", struct.pack("<HHI", side, side, 14)),
                (">", struct.pack(">HHI", side, side, 14))):
            start = 0
            while True:
                i = data.find(descriptor, start)
                if i < 0:
                    break
                start = i + 1
                pointer_size = 8 if endian == "<" else 4
                if i < pointer_size:
                    continue
                pointer_format = "Q" if endian == "<" else "I"
                pointer = struct.unpack(f"{endian}{pointer_format}",
                                        data[i-pointer_size:i])[0] + 0x20
                end = pointer + side*side//2
                if pointer in pointers or end > len(data):
                    continue
                block = data[pointer:end]
                digest = fingerprint(block)
                pointers.add(pointer)
                if digest not in hashes:
                    hashes.add(digest)
                    blocks.append(block)
        return blocks
    return []


def nearest(features, centers):
    if np is not None:
        a = np.asarray(features, dtype=np.float32)
        b = np.asarray(centers, dtype=np.float32)
        # Bound temporary memory even with many source variants.
        result = np.empty(len(a), dtype=np.intp)
        for start in range(0, len(a), 8192):
            d = ((a[start:start+8192, None] - b[None]) ** 2).sum(axis=2)
            result[start:start+8192] = d.argmin(axis=1)
        return result
    return [min(range(len(centers)),
                key=lambda c: sum((x-y)**2 for x, y in zip(f, centers[c])))
            for f in features]


def _decode_tiles(data):
    # Each 8x8 tile consists of four 4x4 blocks in row-major order.
    blocks = np.frombuffer(data, dtype=">u2", count=65536).reshape(-1, 4)
    endpoints = blocks[:, :2].astype(np.uint16)
    r, g, b = endpoints >> 11, (endpoints >> 5) & 63, endpoints & 31
    rgb = np.stack(((r << 3) | (r >> 2), (g << 2) | (g >> 4),
                    (b << 3) | (b >> 2)), axis=-1)
    first, second = rgb[:, 0], rgb[:, 1]
    opaque = endpoints[:, 0] > endpoints[:, 1]
    palette = np.full((len(blocks), 4, 4), 255, dtype=np.uint8)
    palette[:, :2, :3] = rgb
    palette[:, 2, :3] = np.where(opaque[:, None], (5*first + 3*second) >> 3,
                                 (first + second) >> 1)
    palette[:, 3, :3] = np.where(opaque[:, None], (3*first + 5*second) >> 3, second)
    palette[~opaque, 3, 3] = 0
    shifts = np.arange(14, -1, -2, dtype=np.uint16)
    indices = ((blocks[:, 2:, None] >> shifts) & 3).reshape(-1, 16)
    pixels = palette[np.arange(len(blocks))[:, None], indices]
    tiles = pixels.reshape(64, 64, 2, 2, 4, 4, 4)
    return Image.fromarray(tiles.transpose(0, 2, 4, 1, 3, 5, 6).reshape(512, 512, 4))


def _cluster_pixels(data, ref, k):
    nv, n, _ = data.shape
    delta = np.delete(data, ref, axis=0).astype(np.int16)
    if nv > 1:
        delta -= data[ref]
        features = np.ascontiguousarray(delta.transpose(1, 0, 2)).reshape(n, -1)
    else:
        features = np.zeros((n, 1), dtype=np.int16)
    # Group equal deltas before measuring distances. Expand the sample in
    # original pixel order so the fit keeps its weights and rounding.
    keys = features.view(np.dtype((np.void, features.strides[0]))).ravel()
    _, first, inverse = np.unique(keys, return_index=True, return_inverse=True)
    unique = features[first] / 255.
    sample_ids = inverse[::13]
    sample = unique[sample_ids]
    centers = sample[random.Random(53).sample(range(len(sample)), k)]
    for _ in range(18):
        labels = nearest(unique, centers)[sample_ids]
        counts = np.bincount(labels, minlength=k)
        for j in range(sample.shape[1]):
            sums = np.bincount(labels, weights=sample[:, j], minlength=k)
            np.divide(sums, counts, out=centers[:, j], where=counts > 0)
    print("Assigning delta channels", flush=True)
    labels = nearest(unique, centers)[inverse]
    members = [np.flatnonzero(labels == i) for i in range(k)]
    cols = [(data[:, ids].sum(axis=1) / max(1, len(ids))).tolist() for ids in members]
    return labels, members, cols


def _solve_masks(data, ref, labels, variation, cols, order, signatures, norms, cross,
                 base_bytes, masks, fixed, candidate):
    # A colour tuple shared by multiple pixels has exactly the same solution.
    # Solve it once, then scatter before the spatial component filter.
    nv, n, _ = data.shape
    colors = np.ascontiguousarray(data.transpose(1, 0, 2))
    keys = colors.reshape(n, -1).view(np.dtype((np.void, 3 * nv))).ravel()
    _, first, inverse = np.unique(keys, return_index=True, return_inverse=True)
    pixels = colors[first].astype(np.float64)
    varying = ((np.asarray(variation)[labels[first]] > 25) &
               (np.abs(pixels - pixels[:, ref:ref+1]).max(axis=(1, 2)) > 8))
    fixed_pixels = np.frombuffer(fixed, np.uint8).reshape(n, 4)
    constant = ~varying[inverse]
    fixed_pixels[constant, :3] = data[ref, constant]
    fixed_pixels[constant, 3] = 255
    if not varying.any():
        return

    # Bound temporary arrays for custom textures with many unique colours.
    colors_by_channel = np.asarray(cols)[order]
    norms, cross = np.asarray(norms), np.asarray(cross)
    base = np.zeros(len(first), dtype=np.uint8)
    weights = np.zeros((len(first), len(order)), dtype=np.uint8)
    residual = np.zeros(len(first), dtype=np.uint8)
    active = np.flatnonzero(varying)
    for start in range(0, len(active), 8192):
        ids = active[start:start+8192]
        rgb = pixels[ids]
        values = rgb.copy()
        values[:, ref] *= 2
        values = values.reshape(len(ids), -1)
        dots = np.einsum('ij,kj->ik', values, signatures)
        energy = np.einsum('ij,ij->i', values, values)
        errors = energy[:, None] - dots**2 / np.maximum(norms, 1e-9)
        a = errors.argmin(axis=1)
        row = np.arange(len(a))
        da = dots[row, a]
        best = errors[row, a]
        b = a.copy()
        u = np.maximum(0., da / np.maximum(1e-9, norms[a]))
        v = np.zeros_like(u)
        for j in range(len(order)):
            det = norms[a] * norms[j] - cross[a, j]**2
            valid = det > 1e-6
            det[~valid] = 1.
            x = (da * norms[j] - dots[:, j] * cross[a, j]) / det
            y = (dots[:, j] * norms[a] - da * cross[a, j]) / det
            err = energy - x * da - y * dots[:, j]
            take = valid & (x > 0) & (y > 0) & (err < best)
            best[take], b[take] = err[take], j
            u[take], v[take] = x[take], y[take]
        total = np.maximum(1e-9, u + v)
        base[ids] = np.minimum(255, np.rint(total * 128))
        wb = np.rint(255 * v / total).astype(np.uint8)
        weights[ids, a] = 255 - wb
        weights[ids, b] += wb
        predicted = (u[:, None, None] * colors_by_channel[a] +
                     v[:, None, None] * colors_by_channel[b])
        outliers = np.abs(rgb - predicted).sum(axis=2) > 72
        residual[ids] = outliers.sum(axis=1) >= max(2, math.ceil(nv*.55))
    np.frombuffer(base_bytes, np.uint8)[:] = base[inverse]
    np.frombuffer(masks, np.uint8).reshape(n, -1)[:] = weights[inverse]
    np.frombuffer(candidate, np.uint8)[:] = residual[inverse]


UV_DIR = Path(__file__).with_name("uv_channels")
UV_CATALOG = (json.loads((UV_DIR/"catalog.json").read_text(encoding="utf8"))
              if (UV_DIR/"catalog.json").is_file() else {})


def apply_uv_channels(model, fingerprints, masks, fixed, base=None, image=None):
    """Apply precomputed Separador UV regions to matching stock atlases."""
    entry = UV_CATALOG.get(model)
    if not entry or fingerprints.get("A") != entry["atlas"]:
        return
    if "variants" in entry and fingerprints != entry["variants"]:
        return
    path = UV_DIR / (model + ".png")
    with Image.open(path) as ids:
        if ids.mode != "L" or ids.size != (512, 512) or ids.getextrema()[1] > 8:
            raise ValueError(f"Invalid channel map: {path}")
        channels = ids.tobytes()
    palette = None
    if entry.get("single"):
        # With no variant differences the original solver marks every pixel
        # fixed. Fit a scalar relief and one reference colour per UV channel.
        pixels = image.convert("RGB").tobytes()
        totals = [[0, 0, 0] for _ in range(9)]
        counts = [0]*9
        for i, c in enumerate(channels):
            if c:
                counts[c] += 1
                for j in range(3):
                    totals[c][j] += pixels[i*3+j]
        palette = [[round(v/max(1, counts[c]), 5) for v in totals[c]] for c in range(1, 9)]
        scales = [128/max(1, sum(v*v for v in col)) for col in palette]
        for i, c in enumerate(channels):
            if c:
                fixed[i*4+3] = 0
                dot = sum(pixels[i*3+j]*palette[c-1][j] for j in range(3))
                base[i] = min(255, round(dot*scales[c-1]))
    if np is not None:
        ids = np.frombuffer(channels, np.uint8)
        live = (ids != 0) & (np.frombuffer(fixed, np.uint8)[3::4] != 255)
        np.frombuffer(masks, np.uint8).reshape(-1, 8)[live] = np.eye(8, dtype=np.uint8)[ids[live]-1]*255
    else:
        weights = [bytes(255 if j == i else 0 for j in range(1, 9)) for i in range(9)]
        for i, channel in enumerate(channels):
            if channel and fixed[i*4+3] != 255:
                masks[i*8:i*8+8] = weights[channel]
    return palette


def bake(model, found, out, reference, roots, *, diagnostics=True):
    letters = list(found)
    if reference not in found:
        reference = letters[0]
    ref = letters.index(reference)
    images = [decode_cmpr(p) for p in found.values()]
    def pixels(im):
        rgb = im.convert("RGB")
        return list(rgb.get_flattened_data() if hasattr(rgb, "get_flattened_data") else rgb.getdata())
    data = (np.stack([np.asarray(im.convert("RGB")).reshape(-1, 3) for im in images])
            if np is not None else [pixels(im) for im in images])
    embedded = []
    side = struct.unpack_from(">H", found[reference].read_bytes(), 0x14)[0]
    for block in embedded_atlases(model, roots, side):
        embedded_image = decode_cmpr_bytes(block, side).convert("RGB")
        if side != 512:
            embedded_image = embedded_image.resize((512, 512), Image.Resampling.NEAREST)
        if np is not None:
            embedded_pixels = np.asarray(embedded_image, dtype=np.int16).reshape(-1, 3)
            distances = {letter: np.abs(embedded_pixels - variant).mean()
                         for letter, variant in zip(letters, data)}
        else:
            embedded_pixels = list(embedded_image.get_flattened_data()
                                    if hasattr(embedded_image, "get_flattened_data")
                                    else embedded_image.getdata())
            distances = {
                letter: sum(abs(a[q] - b[q]) for a, b in zip(embedded_pixels, variant_pixels)
                            for q in range(3)) / (512 * 512 * 3)
                for letter, variant_pixels in zip(letters, data)
            }
        letter = min(letters, key=lambda candidate: distances[candidate])
        digest = fingerprint(block)
        print(f"embedded {digest} -> {letter} mad={distances[letter]:.6f}", flush=True)
        embedded.append((digest, letter))
    n, nv, k = 512*512, len(images), 8
    # Same delta-space clustering as the prototype, on a deterministic sample.
    if np is not None:
        labels, members, cols = _cluster_pixels(data, ref, k)
    else:
        sample = list(range(0, n, 13))
        def feature(i):
            return tuple((data[v][i][q]-data[ref][i][q])/255
                         for v in range(nv) if v != ref for q in range(3)) or (0.,)
        features = [feature(i) for i in sample]
        rng = random.Random(53)
        centers = [features[i] for i in rng.sample(range(len(sample)), k)]
        for _ in range(18):
            labels = nearest(features, centers)
            sums = [[0.]*len(features[0]) for _ in range(k)]
            counts = [0]*k
            for f, c in zip(features, labels):
                counts[c] += 1
                for q, x in enumerate(f):
                    sums[c][q] += x
            centers = [[x/counts[c] for x in sums[c]] if counts[c] else centers[c]
                       for c in range(k)]
        print("Assigning delta channels", flush=True)
        labels = []
        for start in range(0, n, 8192):
            labels.extend(nearest([feature(i) for i in range(start, min(n, start+8192))], centers))
        members = [[] for _ in range(k)]
        for i, c in enumerate(labels):
            members[c].append(i)
        cols = []
        for ids in members:
            cols.append([[sum(data[v][i][q] for i in ids)/max(1, len(ids))
                          for q in range(3)] for v in range(nv)])
    variation = [sum((cols[c][v][q]-cols[c][ref][q])**2
                     for v in range(nv) for q in range(3))/max(1, (nv-1)*3)
                 for c in range(k)]
    order = sorted(range(k), key=lambda c: variation[c], reverse=True)
    # A *scalar* base: unlike the prototype's RGB fit, the exported greyscale
    # PNG is exactly the representation that is measured and used at runtime.
    print("Fitting scalar-detail ALS", flush=True)
    for c, ids in enumerate(members):
        if not len(ids):
            continue
        weights = [max(.08, sum(col)/765) for col in cols[c]]
        if np is not None:
            y = np.ascontiguousarray(data[:, ids], dtype=np.float32)
            b = np.ones(len(ids), dtype=np.float32)
            w = np.asarray(weights)[:, None]
            for _ in range(15):
                color = (y*b[None, :, None]).sum(axis=1)/max(1e-9, float((b*b).sum()))
                b = (y*(color*w)[:, None, :]).sum(axis=(0, 2))/max(1e-9, float((color*color*w).sum()))
                scale = max(1e-9, float(b.mean()))
                b /= scale
                color *= scale
            cols[c] = color.tolist()
        else:
            # Portable slower ALS, fitting a representative sample then projecting
            # all texels. No numpy is required to produce the same pack format.
            fit_ids = ids[::max(1, len(ids)//4096)]
            b = [1.]*len(fit_ids)
            for _ in range(15):
                den = max(1e-9, sum(x*x for x in b))
                cols[c] = [[sum(bj*data[v][i][q] for i, bj in zip(fit_ids, b))/den
                            for q in range(3)] for v in range(nv)]
                den = max(1e-9, sum(weights[v]*x*x for v in range(nv) for x in cols[c][v]))
                b = [sum(weights[v]*cols[c][v][q]*data[v][i][q]
                         for v in range(nv) for q in range(3))/den for i in fit_ids]
                scale = max(1e-9, sum(b)/len(b))
                b = [x/scale for x in b]
                cols[c] = [[x*scale for x in col] for col in cols[c]]
    # Soft NNLS mixture of the two best channels. It models CMPR boundary
    # interpolation without blurring masks across unrelated UV islands.
    # Anchor the reference without copying paint into the fixed layer. Minority
    # variant decals otherwise leave ghost strokes on an undecorated reference.
    fit_weights = [4. if v == ref else 1. for v in range(nv) for _ in range(3)]
    signatures = [[x*math.sqrt(fit_weights[j]) for j, x in
                   enumerate(x for color in cols[c] for x in color)] for c in order]
    norms = [sum(x*x for x in sig) for sig in signatures]
    cross = [[sum(x*y for x, y in zip(a, b)) for b in signatures] for a in signatures]
    masks = bytearray(n*8)
    base_bytes = bytearray(n)
    fixed = bytearray(n*4)
    logo = bytearray(n*4)
    candidate = bytearray(n)
    print("Solving soft masks", flush=True)
    if np is not None:
        _solve_masks(data, ref, labels, variation, cols, order, signatures, norms, cross,
                     base_bytes, masks, fixed, candidate)
    else:
        for i in range(n):
            c = labels[i]
            values = [x*math.sqrt(fit_weights[j]) for j, x in
                      enumerate(x for v in range(nv) for x in data[v][i])]
            delta = max(abs(data[v][i][q]-data[ref][i][q]) for v in range(nv) for q in range(3))
            if variation[c] <= 25 or delta <= 8:
                fixed[4*i:4*i+4] = bytes((*data[ref][i], 255))
                continue
            dots = [sum(x*y for x, y in zip(values, sig)) for sig in signatures]
            errors = [sum(x*x for x in values)-d*d/max(1e-9, nn) for d, nn in zip(dots, norms)]
            a = min(range(k), key=lambda j: errors[j])
            best = (errors[a], a, 0., max(0., dots[a]/max(1e-9, norms[a])))
            # Coefficients are base * weight; test a second component analytically.
            for b in range(k):
                det = norms[a]*norms[b]-cross[a][b]**2
                if det <= 1e-6:
                    continue
                u = (dots[a]*norms[b]-dots[b]*cross[a][b])/det
                v = (dots[b]*norms[a]-dots[a]*cross[a][b])/det
                if u <= 0 or v <= 0:
                    continue
                err = sum(x*x for x in values)-u*dots[a]-v*dots[b]
                if err < best[0]:
                    best = (err, b, v, u)
            _, b, v, u = best
            total = max(1e-9, u+v)
            base_bytes[i] = min(255, round(total*128))
            wb = round(255*v/total)
            masks[i*8+a] = 255-wb
            masks[i*8+b] += wb
            # Multi-variant residuals, followed by connected-component filtering.
            residuals = [sum(abs(data[vv][i][q] -
                             (u*cols[order[a]][vv][q]+v*cols[order[b]][vv][q]))
                             for q in range(3))/3 for vv in range(nv)]
            candidate[i] = sum(x > 24 for x in residuals) >= max(2, math.ceil(nv*.55))
    components = []
    seen = bytearray(n)
    for i, on in enumerate(candidate):
        if not on or seen[i]:
            continue
        todo, comp = [i], []
        seen[i] = 1
        while todo:
            j = todo.pop()
            comp.append(j)
            x, y = j % 512, j//512
            for yy in range(max(0, y-1), min(512, y+2)):
                for xx in range(max(0, x-1), min(512, x+2)):
                    z = yy*512+xx
                    if candidate[z] and not seen[z]:
                        seen[z] = 1
                        todo.append(z)
        xs, ys = [j % 512 for j in comp], [j//512 for j in comp]
        bw, bh = max(xs)-min(xs)+1, max(ys)-min(ys)+1
        edge = sum(any(labels[j] != labels[z] for z in
                       (max(0, j-1), min(n-1, j+1), max(0, j-512), min(n-1, j+512)))
                   for j in comp)/len(comp)
        fill = len(comp)/(bw*bh)
        # Solid compact residuals are lights/colour exceptions, not printed
        # insignia. Preserve them as fixed so "logo off" cannot erase a cockpit.
        if len(comp) > 20 and bw >= 4 and bh >= 4 and fill > .65:
            for j in comp:
                fixed[4*j:4*j+4] = bytes((*data[ref][j], 255))
        elif (20 < len(comp) <= 2048 and 4 <= bw <= 64 and 4 <= bh <= 64
              and .25 <= fill <= .65 and edge <= .5):
            components.append([min(xs), min(ys), max(xs)+1, max(ys)+1, len(comp)])
            for j in comp:
                logo[4*j:4*j+4] = bytes((*data[ref][j], 255))
    fingerprints = {letter: fingerprint(path.read_bytes()[0x40:0x40+side*side//2])
                    for letter, path in found.items()}
    uv_palette = apply_uv_channels(model, fingerprints, masks, fixed, base_bytes, images[ref])
    out.mkdir(parents=True, exist_ok=True)
    base_image = Image.frombytes("L", (512, 512), bytes(base_bytes))
    base_image.save(out/"base.png")
    for group in range(2):
        buf = bytearray(n*4)
        for channel in range(4):
            buf[channel::4] = masks[group*4+channel::8]
        Image.frombytes("RGBA", (512, 512), bytes(buf)).save(out/f"mask{group}.png")
    Image.frombytes("RGBA", (512, 512), bytes(fixed)).save(out/"fixed.png")
    Image.frombytes("RGBA", (512, 512), bytes(logo)).save(out/"logo.png")
    presets = {letter: [[round(x, 5) for x in cols[c][v]] for c in order]
               for v, letter in enumerate(letters)}
    if uv_palette:
        presets[reference] = uv_palette
    presets["desert"] = [[200,164,110], [90,90,82], [155,130,90], [65,65,60],
                         [180,150,105], [90,85,75], [130,120,95], [100,100,90]]
    presets["gunmetal"] = [[65,78,88], [95,105,112], [42,48,55], [120,125,130],
                           [55,60,65], [85,92,100], [60,65,70], [100,105,110]]
    metrics = {}
    # Runtime preparation needs the masks and index only.
    for vv, letter in enumerate(letters if diagnostics else ()):
        rebuilt = bytearray(n*4)
        err = 0
        for i in range(n):
            for q in range(3):
                x = base_bytes[i]/128*sum(masks[i*8+c]/255*presets[letter][c][q] for c in range(k))
                x = x*(1-fixed[i*4+3]/255)+fixed[i*4+q]*fixed[i*4+3]/255
                x = x*(1-logo[i*4+3]/255)+logo[i*4+q]*logo[i*4+3]/255
                value = max(0, min(255, round(x)))
                rebuilt[i*4+q] = value
                err += (value-int(data[vv][i][q]))**2
            rebuilt[i*4+3] = images[vv].getpixel((i % 512, i//512))[3]
        metrics[letter] = round(10*math.log10(255**2/max(1e-12, err/(n*3))), 3)
        Image.frombytes("RGBA", (512, 512), bytes(rebuilt)).save(out/f"rebuilt_{letter}.png")
        images[vv].save(out/f"original_{letter}.png")
    manifest = dict(version=1, model=model, width=512, height=512, base_scale=128,
                    reference=reference, reference_fit_weight=4, presets=presets, psnr_db=metrics,
                    logos=components, fingerprints=fingerprints)
    (out/"presets.json").write_text(json.dumps(manifest, indent=2)+"\n", encoding="utf-8")
    # A small, strictly parsed runtime index avoids adding a JSON dependency.
    with (out/"runtime.txt").open("w", encoding="ascii") as f:
        f.write("ZOIDS_PAINT_V1 512 512 128\n")
        f.write(f"reference {reference}\n")
        for letter, value in manifest["fingerprints"].items():
            f.write(f"hash {value} {letter}\n")
        listed = set(manifest["fingerprints"].values())
        hash_count = len(manifest["fingerprints"])
        for value, letter in embedded:
            if value not in listed and hash_count < 26:
                f.write(f"hash {value} {letter}\n")
                listed.add(value)
                hash_count += 1
        for name, colors in presets.items():
            f.write("preset "+name+" "+" ".join(str(x) for col in colors for x in col)+"\n")
    if not diagnostics:
        return images
    print(json.dumps(dict(output=str(out), reference=reference, psnr_db=metrics, logos=components), indent=2))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("model", help="model archive ID, e.g. b02")
    parser.add_argument("data", nargs="+", help="data roots, highest precedence first")
    parser.add_argument("--build-dir", type=Path, default=Path("build-rel"))
    parser.add_argument("--output", type=Path, help="derived cache directory, never a source/data directory")
    parser.add_argument("--reference", default="B", help="variant supplying fixed/logo texels (default B)")
    parser.add_argument("--no-numpy", action="store_true", help="exercise the portable, slower fitting path")
    args = parser.parse_args()
    if args.no_numpy:
        global np
        np = None
    if not re.fullmatch(r"[A-Za-z0-9]+", args.model):
        parser.error("model must contain only ASCII letters and digits")
    found = variants(args.model, args.data)
    if not found:
        parser.error("no variants found")
    out = (args.output or args.build_dir/"paint"/args.model.lower()).resolve()
    repo = Path(__file__).resolve().parents[2]
    allowed_build = any(out.is_relative_to((repo/x).resolve()) for x in ("build-rel", "build-pc", "build-asan"))
    protected = [Path(p).resolve() for p in args.data]
    protected += [(repo.parent/p).resolve() for p in ("data-vs3", "data-vs1", "data-pc", "save-vs3", "save", "disc")]
    if (out.is_relative_to(repo) and not allowed_build) or any(out.is_relative_to(p) for p in protected):
        parser.error("output must be outside sources and game data (build caches are allowed)")
    bake(args.model.lower(), found, out, args.reference.upper(), args.data)


if __name__ == "__main__":
    main()
