"""Export a layered UV master and compile local edits to a separate runtime pack."""
import argparse
from contextlib import contextmanager
from io import BytesIO
import json
from pathlib import Path
import shutil
import sys
import tempfile
from xml.etree import ElementTree as ET
from zipfile import ZipFile

import numpy as np
from PIL import Image, ImageDraw

sys.path.insert(0, str(Path(__file__).resolve().parent))
from refine_paint import ATLAS, DOUBLE_ATLAS, load_image, resize_gray, uv_regions, validate_paint_dir
from export_uv import rasterize_triangles

SIZE = (2048, 2048)
IDS = ("fa2440", "19cfff", "fefefe", "182038", "efaa00", "01f862", "aa18ee", "ff7111")
COLORS = np.array([list(bytes.fromhex(c)) for c in IDS], dtype=np.uint8)
NEAREST = Image.Resampling.NEAREST
BOX = Image.Resampling.BOX


def relief(base, detail):
    gray = base.astype(np.float32)
    master = resize_gray(gray, SIZE, Image.Resampling.BICUBIC)
    if detail:
        ref = load_image(detail, "RGBA", DOUBLE_ATLAS)
        high = ref[..., 0].astype(np.float32)
        low = resize_gray(resize_gray(high, ATLAS, BOX), DOUBLE_ATLAS, Image.Resampling.BICUBIC)
        # Bring over fine relief only where the reference agrees with this pack.
        delta = np.abs(low - resize_gray(gray, DOUBLE_ATLAS, Image.Resampling.BICUBIC))
        trust = np.clip(1 - delta / 12, 0, 1) * (ref[..., 3] / 255)
        master += resize_gray(np.clip(high - low, -15, 15) * trust, SIZE, Image.Resampling.BICUBIC)
    return Image.fromarray(np.clip(np.rint(master), 0, 255).astype(np.uint8))


def guides(parts):
    triangles = [tri for part in parts for tri in part["triangles_uv"]]
    wire = Image.new("RGBA", SIZE)
    draw = ImageDraw.Draw(wire)
    for tri in triangles:
        points = [(x * SIZE[0], y * SIZE[1]) for x, y in tri]
        draw.line(points + points[:1], fill=(45, 235, 255, 255))
    shared = Image.new("RGBA", ATLAS, (255, 76, 85))
    shared.putalpha(Image.fromarray((uv_regions(parts) < 0).astype(np.uint8) * 255))
    yield "UV_malla", wire
    yield "UV_compartidas", shared.resize(SIZE, NEAREST)
    yield "UV_cobertura", rasterize_triangles(triangles, *SIZE)


def layers(pack, parts, detail):
    yield from guides(parts)
    fixed = load_image(pack / "fixed.png", "RGBA")
    weights = np.dstack([load_image(pack / f"mask{i}.png", "RGBA") for i in range(2)])
    ids = COLORS[weights.argmax(2)]
    ids[(weights.sum(2) == 0) | (fixed[..., 3] == 255)] = 0
    yield "ID", Image.fromarray(ids).resize(SIZE, NEAREST)
    if (pack / "visor.png").exists():
        yield "Visor", Image.fromarray(load_image(pack / "visor.png", "L")).resize(SIZE, NEAREST)
    for path in sorted(pack.glob("logo*.png")):
        yield path.stem, Image.fromarray(load_image(path, "RGBA")).resize(SIZE, NEAREST)
    yield "Fijos", Image.fromarray(fixed).resize(SIZE, NEAREST)
    yield "Base", relief(load_image(pack / "base.png", "L"), detail)


def png(image):
    data = BytesIO()
    image.save(data, format="PNG")
    return data.getvalue()


def export_master(pack, uv, detail, out):
    manifest = json.loads(uv.read_text(encoding="utf-8"))
    meta = json.loads((pack / "presets.json").read_text(encoding="utf-8"))
    if manifest["model"] != meta["model"] or manifest["atlas_size"] != list(ATLAS):
        raise ValueError("UV and paint model must match")
    (out / "PNG").mkdir()
    root = ET.Element("image", w="2048", h="2048", version="0.0.3", name=meta["model"])
    stack = ET.SubElement(root, "stack")
    with ZipFile(out / "Original.ora", "w") as archive:
        archive.writestr("mimetype", "image/openraster")
        for name, image in layers(pack, manifest["parts"], detail):
            data = png(image)
            (out / "PNG" / (name + ".png")).write_bytes(data)
            path = "data/" + name + ".png"
            archive.writestr(path, png(image.convert("RGBA")) if image.mode != "RGBA" else data)
            ET.SubElement(stack, "layer", name=name, src=path, x="0", y="0",
                          opacity="0.5" if name.startswith("UV_") else "1.0",
                          visibility="visible" if name == "Base" else "hidden")
            if name == "Base":
                archive.writestr("mergedimage.png", png(image.convert("RGBA")))
                archive.writestr("Thumbnails/thumbnail.png", png(image.resize((256, 256)).convert("RGBA")))
        archive.writestr("stack.xml", ET.tostring(root, encoding="utf-8"))
    shutil.copyfile(out / "Original.ora", out / "Editar.ora")
    (out / "Canales.gpl").write_text("GIMP Palette\nName: Zoid " + meta["model"] + "\nColumns: 4\n#\n" +
        "".join(f"{r} {g} {b} Canal {i:02d}\n" for i, (r,g,b) in enumerate(COLORS, 1)), encoding="utf-8")
    shutil.copytree(pack, out / "Fuente")


@contextmanager
def read_layers(path):
    if path.is_dir():
        yield {p.stem: p for p in path.glob("*.png")}
        return
    with ZipFile(path) as archive:
        stack = ET.fromstring(archive.read("stack.xml")).find("stack")
        files = {}
        for layer in stack:
            name = layer.get("name")
            if layer.tag != "layer" or name in files:
                raise ValueError("Keep a single flat layer per name")
            files[name] = (archive, layer)
        yield files


def read_layer(source):
    if isinstance(source, Path):
        return Image.fromarray(load_image(source, "RGBA", SIZE))
    archive, layer = source
    with Image.open(BytesIO(archive.read(layer.get("src")))) as image:
        canvas = Image.new("RGBA", SIZE)
        canvas.paste(image.convert("RGBA"), (int(layer.get("x", 0)), int(layer.get("y", 0))))
        return canvas


def blocks(array):
    return array.reshape(512, 4, 512, 4)


def fill_ids(labels, radius):
    """Vote over nearby atlas texels, ignoring unassigned areas. Keep ties."""
    best = np.zeros(labels.shape, np.int32)
    result = labels.copy()
    width = 2 * radius + 1
    for i in range(8):
        padded = np.pad(labels == i, (radius + 1, radius))
        s = padded.cumsum(0, dtype=np.int32).cumsum(1, dtype=np.int32)
        votes = s[width:, width:] - s[:-width, width:] - s[width:, :-width] + s[:-width, :-width]
        use = (votes > best) | ((votes == best) & (labels == i))
        result[use] = i
        best[use] = votes[use]
    result[labels < 0] = -1
    return result


def assign_ids(out, old, new, solid=False, radius=0):
    changed = np.any(old != new, axis=2)
    indexes = np.full(SIZE, -1, np.int8)
    for i, color in enumerate(COLORS):
        indexes[np.all(new[..., :3] == color, axis=2)] = i
    if np.any(changed & ((indexes < 0) | (new[..., 3] != 255))):
        raise ValueError("Use opaque swatches from Canales.gpl on ID, without antialiasing")
    masks = np.dstack([load_image(out / f"mask{i}.png", "RGBA") for i in range(2)])
    if solid or radius:
        # Resolve the full ID layer, including unchanged swatches.
        votes = np.stack([blocks(indexes == i).sum((1, 3)) for i in range(8)], axis=2)
        labels = votes.argmax(2).astype(np.int8)
        labels[votes.max(2) <= 16 - votes.sum(2)] = -1
        if radius:
            filled = fill_ids(labels, radius)
            manual = blocks(changed).any((1, 3))
            labels[~manual] = filled[~manual]
        active = labels >= 0
        masks[active] = np.eye(8, dtype=np.uint8)[labels[active]] * 255
    else:
        blend_ids(masks, changed, indexes)
    for i, group in enumerate(np.split(masks, 2, axis=2)):
        Image.fromarray(group).save(out / f"mask{i}.png")


def blend_ids(masks, changed, indexes):
    # Preserve the original soft weights at every untouched subpixel.
    count = blocks(changed).sum((1, 3)).astype(np.int32)
    votes = np.stack([blocks(changed & (indexes == i)).sum((1, 3)) for i in range(8)], axis=2)
    mixed = masks * (16 - count[..., None]) + votes * 255
    rows = mixed[count > 0]
    rows = np.rint(rows * (255 / rows.sum(1, keepdims=True))).astype(np.int32)
    rows[np.arange(len(rows)), rows.argmax(1)] += 255 - rows.sum(1)
    masks[count > 0] = rows


def compile_pack(project, edited, out, solid=False, radius=0):
    shutil.copytree(project / "Fuente", out, dirs_exist_ok=True)
    names = {"Base": "base", "Fijos": "fixed", "Visor": "visor"}
    with read_layers(project / "Original.ora") as original, read_layers(edited) as current:
        for name in original:
            if name.startswith("UV_"):
                continue
            if name not in current:
                raise ValueError(f"Missing layer {name}")
            before, after = read_layer(original[name]), read_layer(current[name])
            old, new = np.asarray(before), np.asarray(after)
            visible = (old[..., 3] > 0) | (new[..., 3] > 0)
            changed = visible & np.any(old != new, axis=2)
            if name == "ID" and (solid or radius or changed.any()):
                assign_ids(out, old, new, solid, radius)
                continue
            if not changed.any():
                continue
            path = out / (names.get(name, name) + ".png")
            if name in ("Base", "Visor"):
                if new[..., 3].min() != 255:
                    raise ValueError(f"{name} must be opaque grayscale")
                gray = after.convert("L").resize(ATLAS, BOX)
                if name == "Base":
                    delta = np.asarray(gray, np.int16) - np.asarray(before.convert("L").resize(ATLAS, BOX))
                    gray = Image.fromarray(np.clip(load_image(path, "L") + delta, 0, 255).astype(np.uint8))
                gray.save(path)
            else:
                pixels = load_image(path, "RGBA")
                hit = blocks(changed).any((1, 3))
                pixels[hit] = np.asarray(after.resize(ATLAS, BOX))[hit]
                Image.fromarray(pixels).save(path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    export = sub.add_parser("export")
    export.add_argument("--pack", type=Path, required=True)
    export.add_argument("--uv", type=Path, required=True)
    export.add_argument("--detail", type=Path)
    build = sub.add_parser("build")
    build.add_argument("--project", type=Path, required=True)
    build.add_argument("--png", action="store_true")
    build.add_argument("--solid", action="store_true", help="One channel per assigned atlas texel")
    build.add_argument("--fill-radius", type=int, default=0, metavar="N",
                       help="Also fill unedited IDs by local majority (1-64 atlas texels)")
    for command in (export, build):
        command.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    out = args.out.resolve()
    validate_paint_dir(out, Path(__file__).resolve().parents[3])
    source = args.pack if args.command == "export" else args.project / "Fuente"
    if out.exists() or out.is_relative_to(source.resolve()):
        parser.error("Choose a new output folder outside the source pack")
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out.parent) as temp:
        staged = Path(temp) / "result"
        staged.mkdir()
        if args.command == "export":
            export_master(args.pack, args.uv, args.detail, staged)
        else:
            if not 0 <= args.fill_radius <= 64:
                parser.error("Choose a fill radius between 0 and 64")
            compile_pack(args.project, args.project / ("PNG" if args.png else "Editar.ora"),
                         staged, args.solid, args.fill_radius)
        staged.rename(out)
    print(out)


if __name__ == "__main__":
    main()
