"""Check an installed paint cache against a clean build and test custom mask protection."""
import argparse
from pathlib import Path
import shutil
import sys
import tempfile

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "port/tools"))
import prepare_paint
from paint_bake import UV_CATALOG


def verify(stock, installed, clean, audit=None):
    assert set(UV_CATALOG) == {p.parent.name for p in clean.glob("*/runtime.txt")}
    total = 0
    for model, entry in UV_CATALOG.items():
        pack = installed/model
        original = stock/model
        for f in (clean/model).iterdir():
            assert f.read_bytes() == (pack/f.name).read_bytes(), (model, f.name)
        for name in ("logo.png", "visor.png", "base.png", "fixed.png"):
            if entry.get("single") and name in ("base.png", "fixed.png"):
                continue
            if (original/name).exists():
                assert (original/name).read_bytes() == (pack/name).read_bytes(), (model, name)
        weights = np.dstack([np.asarray(Image.open(pack/f"mask{i}.png")) for i in range(2)])
        active = np.asarray(Image.open(pack/"fixed.png"))[..., 3] < 255
        rows = weights[active]
        assert (rows.sum(1) == 255).all() and (rows.max(1) == 255).all(), model
        assert np.unique(rows.argmax(1)).size == 8, model
        if audit and model != "a03":
            # A hard mask per pixel is insufficient: the entire region must
            # retain one channel across shadows, vents and panel lines.
            with np.load(audit/(model+".npz")) as regions:
                expected = regions["channels"][regions["pieces"]]
            assert np.array_equal(expected > 0, active), model
            assert np.array_equal(expected[active], rows.argmax(1)+1), model
        total += len(rows)
    with tempfile.TemporaryDirectory() as tmp:
        for model in ("b02", "a17", "a03"):
            folder = Path(tmp)/model
            shutil.copytree(stock/model, folder)
            mask = folder/"mask0.png"
            image = Image.open(mask)
            image.putpixel((1, 1), (10, 20, 30, 40))
            image.save(mask)
            before = {f: f.read_bytes() for f in folder.iterdir()}
            prepare_paint.upgrade_uv(folder, {}, None)
            assert all(f.read_bytes() == data for f, data in before.items()), model
    print(f"{len(UV_CATALOG)} packs, {total} assigned texels, all 8 channels, custom masks preserved.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("stock", "installed", "clean"):
        parser.add_argument(key, type=Path)
    parser.add_argument("--audit", type=Path)
    args = parser.parse_args()
    verify(args.stock, args.installed, args.clean, args.audit)
