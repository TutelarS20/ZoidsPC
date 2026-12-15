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


def decode_cmpr_bytes(data):
    """Decode raw 512-square, big-endian CMPR data, including alpha."""
    width = height = 512
    if len(data) < width * height // 2:
        raise ValueError("truncated CMPR atlas")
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
    """Decode a 512-square GameCube CMPR atlas at offset 0x40, including alpha."""
    data = Path(path).read_bytes()
    if len(data) < 0x40 + 512 * 512 // 2:
        raise ValueError(f"{path}: truncated CMPR atlas")
    if (struct.unpack_from(">I", data, 0)[0] != 0x0020af30 or
            struct.unpack_from(">HHII", data, 0x14) != (512, 512, 14, 0x40)):
        raise ValueError(f"{path}: expected a 512x512 CMPR TPL with image data at +0x40")
    return decode_cmpr_bytes(data[0x40:0x40 + 512 * 512 // 2])


def fingerprint(data):
    value = 14695981039346656037
    for byte in data:
        value = ((value ^ byte) * 1099511628211) & 0xffffffffffffffff
    return f"{value:016x}"


def embedded_atlases(model, roots):
    """Find deduplicated embedded 512-square CMPR blocks using root precedence."""
    for root in roots:
        path = Path(root) / "zoid" / f"{model}.dat"
        if not path.is_file():
            continue
        data = path.read_bytes()
        blocks, pointers, hashes = [], set(), set()
        for endian, descriptor in (
                ("<", struct.pack("<HHI", 512, 512, 14)),
                (">", struct.pack(">HHI", 512, 512, 14))):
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
                end = pointer + 131072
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
        result = []
        for start in range(0, len(a), 8192):
            d = ((a[start:start+8192, None] - b[None]) ** 2).sum(axis=2)
            result.extend(d.argmin(axis=1).tolist())
        return result
    return [min(range(len(centers)),
                key=lambda c: sum((x-y)**2 for x, y in zip(f, centers[c])))
            for f in features]


def make_normal(base_img, strength=2.0, blur=1):
    """Derive an OpenGL-convention tangent-space normal map from base detail."""
    width, height = base_img.size
    red = base_img.convert("RGB").getchannel("R")
    if np is not None:
        h = np.asarray(red, dtype=np.float32) / 255.0
        for _ in range(max(0, blur)):
            h = sum(np.roll(np.roll(h, dy, axis=0), dx, axis=1)
                    for dy in (-1, 0, 1) for dx in (-1, 0, 1)) / 9.0
        dx = (np.roll(h, 1, axis=0) + 2*h + np.roll(h, -1, axis=0))
        dx = (np.roll(dx, -1, axis=1) - np.roll(dx, 1, axis=1))
        dy = (np.roll(np.roll(h, -1, axis=0), -1, axis=1)
              + 2*np.roll(h, -1, axis=0)
              + np.roll(np.roll(h, -1, axis=0), 1, axis=1)
              - np.roll(np.roll(h, 1, axis=0), -1, axis=1)
              - 2*np.roll(h, 1, axis=0)
              - np.roll(np.roll(h, 1, axis=0), 1, axis=1))
        nx, ny = -dx*strength, dy*strength
        length = np.sqrt(nx*nx + ny*ny + 1.0)
        rgb = np.stack((nx/length*0.5+0.5, ny/length*0.5+0.5,
                        1.0/length*0.5+0.5), axis=2)
        return Image.frombytes("RGB", (width, height),
                               np.clip(np.rint(rgb*255), 0, 255).astype(np.uint8).tobytes())

    pixels = [v / 255.0 for v in red.getdata()]
    h = [pixels[y*width:(y+1)*width] for y in range(height)]
    for _ in range(max(0, blur)):
        h = [[sum(h[(y+dy) % height][(x+dx) % width]
                  for dy in (-1, 0, 1) for dx in (-1, 0, 1)) / 9.0
              for x in range(width)] for y in range(height)]
    output = bytearray(width*height*3)
    for y in range(height):
        for x in range(width):
            left, right = (x-1) % width, (x+1) % width
            up, down = (y-1) % height, (y+1) % height
            dx = (h[up][right] + 2*h[y][right] + h[down][right]
                  - h[up][left] - 2*h[y][left] - h[down][left])
            dy = (h[down][left] + 2*h[down][x] + h[down][right]
                  - h[up][left] - 2*h[up][x] - h[up][right])
            nx, ny = -dx*strength, dy*strength
            length = math.sqrt(nx*nx + ny*ny + 1.0)
            offset = (y*width+x)*3
            output[offset:offset+3] = bytes(
                round((v/length*0.5+0.5)*255) for v in (nx, ny, 1.0))
    return Image.frombytes("RGB", (width, height), bytes(output))


def bake(model, found, out, reference, roots, normal_strength=2.0,
         write_normal=True):
    letters = list(found)
    if reference not in found:
        reference = letters[0]
    ref = letters.index(reference)
    images = [decode_cmpr(p) for p in found.values()]
    def pixels(im):
        rgb = im.convert("RGB")
        return list(rgb.get_flattened_data() if hasattr(rgb, "get_flattened_data") else rgb.getdata())
    data = [pixels(im) for im in images]
    embedded = []
    for block in embedded_atlases(model, roots):
        embedded_image = decode_cmpr_bytes(block).convert("RGB")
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
    base = [1.]*n
    print("Fitting scalar-detail ALS", flush=True)
    for c, ids in enumerate(members):
        if not ids:
            continue
        weights = [max(.08, sum(col)/765) for col in cols[c]]
        if np is not None:
            y = np.asarray([[data[v][i] for i in ids] for v in range(nv)], dtype=np.float32)
            b = np.ones(len(ids), dtype=np.float32)
            w = np.asarray(weights)[:, None]
            for _ in range(15):
                color = (y*b[None, :, None]).sum(axis=1)/max(1e-9, float((b*b).sum()))
                b = (y*(color*w)[:, None, :]).sum(axis=(0, 2))/max(1e-9, float((color*color*w).sum()))
                scale = max(1e-9, float(b.mean()))
                b /= scale
                color *= scale
            cols[c] = color.tolist()
            for i, x in zip(ids, b.tolist()):
                base[i] = x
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
            den = max(1e-9, sum(weights[v]*x*x for v in range(nv) for x in cols[c][v]))
            for i in ids:
                base[i] = sum(weights[v]*cols[c][v][q]*data[v][i][q]
                              for v in range(nv) for q in range(3))/den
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
    out.mkdir(parents=True, exist_ok=True)
    base_image = Image.frombytes("L", (512, 512), bytes(base_bytes))
    base_image.save(out/"base.png")
    if write_normal:
        if (out/"normal.png").is_file() and (out/"normal.authored").is_file():
            print("normal: kept authored", flush=True)
        else:
            make_normal(base_image, strength=normal_strength).save(out/"normal.png")
            print("normal: generated", flush=True)
    for group in range(2):
        buf = bytearray(n*4)
        for i in range(n):
            buf[i*4:i*4+4] = masks[i*8+group*4:i*8+group*4+4]
        Image.frombytes("RGBA", (512, 512), bytes(buf)).save(out/f"mask{group}.png")
    Image.frombytes("RGBA", (512, 512), bytes(fixed)).save(out/"fixed.png")
    Image.frombytes("RGBA", (512, 512), bytes(logo)).save(out/"logo.png")
    presets = {letter: [[round(x, 5) for x in cols[c][v]] for c in order]
               for v, letter in enumerate(letters)}
    presets["desert"] = [[200,164,110], [90,90,82], [155,130,90], [65,65,60],
                         [180,150,105], [90,85,75], [130,120,95], [100,100,90]]
    presets["gunmetal"] = [[65,78,88], [95,105,112], [42,48,55], [120,125,130],
                           [55,60,65], [85,92,100], [60,65,70], [100,105,110]]
    metrics = {}
    for vv, letter in enumerate(letters):
        rebuilt = bytearray(n*4)
        err = 0
        for i in range(n):
            for q in range(3):
                x = base_bytes[i]/128*sum(masks[i*8+c]/255*presets[letter][c][q] for c in range(k))
                x = x*(1-fixed[i*4+3]/255)+fixed[i*4+q]*fixed[i*4+3]/255
                x = x*(1-logo[i*4+3]/255)+logo[i*4+q]*logo[i*4+3]/255
                value = max(0, min(255, round(x)))
                rebuilt[i*4+q] = value
                err += (value-data[vv][i][q])**2
            rebuilt[i*4+3] = images[vv].getpixel((i % 512, i//512))[3]
        metrics[letter] = round(10*math.log10(255**2/max(1e-12, err/(n*3))), 3)
        Image.frombytes("RGBA", (512, 512), bytes(rebuilt)).save(out/f"rebuilt_{letter}.png")
        images[vv].save(out/f"original_{letter}.png")
    manifest = dict(version=1, model=model, width=512, height=512, base_scale=128,
                    reference=reference, reference_fit_weight=4, presets=presets, psnr_db=metrics,
                    logos=components, fingerprints={letter: fingerprint(path.read_bytes()[0x40:0x40+n//2])
                                                   for letter, path in found.items()})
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
    print(json.dumps(dict(output=str(out), reference=reference, psnr_db=metrics, logos=components), indent=2))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("model", help="model archive ID, e.g. b02")
    parser.add_argument("data", nargs="+", help="data roots, highest precedence first")
    parser.add_argument("--build-dir", type=Path, default=Path("build-rel"))
    parser.add_argument("--output", type=Path, help="derived cache directory, never a source/data directory")
    parser.add_argument("--reference", default="B", help="variant supplying fixed/logo texels (default B)")
    parser.add_argument("--no-numpy", action="store_true", help="exercise the portable, slower fitting path")
    parser.add_argument("--normal-strength", type=float, default=2.0)
    parser.add_argument("--no-normal", action="store_true", help="skip writing normal.png")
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
    bake(args.model.lower(), found, out, args.reference.upper(), args.data,
         args.normal_strength, not args.no_normal)


if __name__ == "__main__":
    main()
