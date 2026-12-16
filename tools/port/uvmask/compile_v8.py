"""Compile a Taller v8 ZIP for the GPU. No code from the archive is executed."""
import argparse
from io import BytesIO
import json
from pathlib import Path
from zipfile import ZipFile
from zlib import crc32

import numpy as np
from PIL import Image


def compile_model(archive, model, stock, out):
    def read(name):
        with Image.open(BytesIO(archive.read(f"{model.upper()}/{name}.png"))) as im:
            assert im.size == (512, 512)
            return np.array(im)
    gray, ids, idx = map(read, ("Base_normalizada", "Canales", "Indice"))
    original = read("Original_A")
    assert ids.max() <= 8 and original.shape == (512,512,3)
    maps = np.stack([gray, idx, ids, np.full_like(ids, 255)], axis=2)
    maps[ids==0,:3] = original[ids==0]
    maps[ids==0,3] = 128
    table = np.zeros((512, 512, 3), np.uint8)
    entries = json.loads(archive.read(f"{model.upper()}/Paletas.json"))
    assert 1 <= len(entries) <= 26
    checks = [crc32(Image.open(stock/model/f"{n}.png").convert("RGBA").tobytes())
              for n in ("base", "mask0", "mask1", "fixed")]
    header = ["UV8 " + " ".join(f"{v:08x}" for v in checks)]
    # Expand each set of 33 knots once, including the last seven-step interval.
    knots = np.minimum(np.arange(33)*8, 255)
    x = np.arange(256)
    j = np.minimum(x//8,31)
    f = ((x-knots[j])/(knots[j+1]-knots[j]))[None,:,None]
    for i, pal in enumerate(entries):
        name = pal["nombre"]
        assert name.isascii() and name.isprintable() and len(name) < 32
        header.append(name)
        curves = np.asarray(pal["curva"])
        correction = np.asarray(pal["correccion"])
        assert curves.shape == (9,33,3) and correction.shape == (256,3)
        assert np.abs(correction).max() <= 255
        assert all(list(bytes.fromhex(h[1:])) == list(c[16]) for h,c in zip(pal["hex"],curves))
        row = i*9
        table[row:row+8,:256] = np.floor(curves[1:,j]*(1-f)+curves[1:,j+1]*f+.5)
        table[row+8,:256] = np.maximum(correction,0)
        table[row+8,256:] = np.maximum(-correction,0)
        if i == 0:
            rgb = table[row+ids.astype(int)-1,gray].astype(int) + correction[idx]
            rgb[ids==0] = original[ids==0]
            assert np.array_equal(rgb.clip(0,255),read("Prueba")), model
    out.mkdir(parents=True, exist_ok=True)
    Image.fromarray(maps).save(out/"map.png")
    Image.fromarray(table).save(out/"table.png")
    (out/"palettes.txt").write_text("\n".join(header)+"\n", encoding="ascii")
    return len(entries)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("archive", "stock", "out"):
        parser.add_argument(arg, type=Path)
    args = parser.parse_args()
    with ZipFile(args.archive) as archive:
        models = sorted(p.parent.name for p in args.stock.glob("???/runtime.txt"))
        count = sum(compile_model(archive,m,args.stock,args.out/m) for m in models)
        print(len(models), "models,", count, "palettes")
