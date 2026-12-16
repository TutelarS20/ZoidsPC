"""Build the multiplayer paint cache from the player's local VS III data."""
import argparse
from concurrent.futures import ProcessPoolExecutor, as_completed
from contextlib import redirect_stdout
from multiprocessing import freeze_support
from pathlib import Path
import json
import hashlib
import os
import sys
import tempfile

import paint_bake
from paint_bake_all import discover


if not getattr(sys, "frozen", False):
    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools/port/uvmask"))
import bake_visor_catalog as lenses

CATALOG = json.loads(Path(lenses.__file__).with_name("visor_catalog.json").read_text(encoding="utf8"))

# Pixel hashes of the previous stock A03 pairs (VS III and combined roots).
# Never overwrite an artist's replacement, even if runtime.txt is still stock.
STOCK_A03 = {
    ("89deb1a9d0cef043eeabc25d5f629c11d85bd044ac01420fa37b1b6537ffee64",
     "2f36bfa85f67d499c000e8e032e4fd37273fabf82e911a23ea80dbb7d26be022"),
    ("610d3fd0deb8788b9be836ae7a7304bac380d181fbd5f7700448685affbb6d6a",
     "b7fa97f053d14252c3b18028b885e4455eb99254e27376c2a382c08cc3b80658"),
}


def upgrade_uv(folder, variants, root):
    from PIL import Image
    model = folder.name
    entry = paint_bake.UV_CATALOG.get(model)
    if not entry:
        return
    try:
        rows = (folder / "runtime.txt").read_text(encoding="ascii").splitlines()
        fingerprints = {}
        for row in rows:
            fields = row.split()
            if len(fields) == 3 and fields[0] == "hash":
                fingerprints.setdefault(fields[2], fields[1])
        if fingerprints.get("A") != entry["atlas"]:
            return
        if "variants" in entry and fingerprints != entry["variants"]:
            return
        parts = []
        for name in ("mask0.png", "mask1.png", "fixed.png"):
            with Image.open(folder / name) as image:
                if image.size != (512, 512) or image.mode != "RGBA":
                    return
                parts.append(image.tobytes())
    except (OSError, UnicodeError):
        return
    pair = tuple(hashlib.sha256(p).hexdigest() for p in parts[:2])
    if model == "a03":
        if pair not in STOCK_A03:
            return
    elif pair == tuple(entry["previous"]):
        layers = entry.get("previous_layers", {})
    elif pair == tuple(entry["stock"]):
        layers = entry.get("layers", {})
    else:
        return
    # Only regenerate relief and presets for an intact single-skin cache.
    if entry.get("single"):
        try:
            if any(hashlib.sha256((folder/n).read_bytes()).hexdigest() != h
                   for n, h in layers.items()):
                return
        except OSError:
            return
    with tempfile.TemporaryDirectory(dir=folder) as tmp:
        stage = Path(tmp)
        names = ["mask0.png", "mask1.png"]
        if entry.get("single"):
            if set(variants) != {"A"} or paint_bake.fingerprint(
                    variants["A"].read_bytes()[64:64+131072]) != entry["atlas"]:
                return
            with open(os.devnull, "w") as sink, redirect_stdout(sink):
                paint_bake.bake(model, variants, stage, "A", [root], diagnostics=False)
            names += ["base.png", "fixed.png", "runtime.txt"]
        else:
            stage_masks(stage, model, fingerprints, parts)
        replaced = []
        try:
            for name in names:
                backup = stage / (name+".old")
                backup.write_bytes((folder/name).read_bytes())
                (stage/name).replace(folder/name)
                replaced.append((backup, folder/name))
        except OSError:
            for backup, target in reversed(replaced):
                backup.replace(target)
            raise


def stage_masks(stage, model, fingerprints, parts):
    from PIL import Image
    masks = bytearray(512 * 512 * 8)
    for i in range(8):
        masks[i::8] = parts[i//4][i%4::4]
    paint_bake.apply_uv_channels(model, fingerprints, masks, parts[2])
    for j in range(2):
        buf = bytearray(len(parts[j]))
        for i in range(4):
            buf[i::4] = masks[j*4+i::8]
        Image.frombytes("RGBA", (512, 512), bytes(buf)).save(stage/f"mask{j}.png")


def needs_prepare(folder):
    return (not (folder / "runtime.txt").is_file() or
            (folder.name in CATALOG and not (folder / "visor.png").is_file()))


def prepare(item):
    model, variants, root, cache, stop = item
    if stop and stop.exists():
        return model, "SKIP"
    dest = cache / model
    existing = (dest / "runtime.txt").is_file()
    status = "OK"
    try:
        if existing and not (cache / ".ready-v6").exists():
            upgrade_uv(dest, variants, root)
        with tempfile.TemporaryDirectory(dir=cache) as tmp:
            out = Path(tmp)
            if not existing:
                with open(os.devnull, "w") as sink, redirect_stdout(sink):
                    images = paint_bake.bake(model, variants, out, "B", [root], diagnostics=False)
            if model in CATALOG and not (dest / "visor.png").exists():
                # Older caches omit the source PNGs. Decode only for colour-filtered regions.
                load = (lambda: map(paint_bake.decode_cmpr, variants.values())) if existing else lambda: images
                try:
                    mask, _ = lenses.make_mask(model, CATALOG[model], root / "zoid" / f"{model}.dat",
                                               dest if existing else out, load)
                except (OSError, KeyError, ValueError, IndexError) as exc:
                    # A modified or missing mesh must not block the base paint cache.
                    status = f"OK (sin visor: {exc})"
                else:
                    mask.save(out / "visor.png")
            dest.mkdir(exist_ok=True)
            for path in out.glob("*.png"):
                if not path.name.startswith(("original_", "rebuilt_")):
                    path.replace(dest / path.name)
            if not existing:
                (out / "runtime.txt").replace(dest / "runtime.txt")
        return model, status
    except Exception as exc:
        return model, str(exc)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path)
    parser.add_argument("--data", type=Path)
    parser.add_argument("--stop-file", type=Path)
    parser.add_argument("--quiet", action="store_true")
    args = parser.parse_args()
    folder = args.root or (Path(sys.executable).parent if getattr(sys, "frozen", False) else Path.cwd())
    root = args.data or folder / "data-vs3"
    models = discover(paint_bake, [root])
    if not models:
        print("Instala VS III en esta carpeta con zoids_launcher.exe antes de preparar la pintura.")
        return 1
    cache = (Path(sys.executable).parent if getattr(sys, "frozen", False) else folder) / "paint"
    cache.mkdir(exist_ok=True)
    # Serialize first launches, including a previous game that closed mid-bake.
    with (cache / ".prepare.lock").open("a+b") as lock:
        if os.name == "nt":
            import msvcrt
            import time
            lock.seek(0)
            while True:
                try:
                    msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
                    break
                except PermissionError:
                    if args.stop_file and args.stop_file.exists():
                        return 2
                    time.sleep(.5)
        cpus = os.cpu_count() or 1
        # Keep the old limit on smaller PCs. Each worker holds a full atlas.
        workers = min(cpus, 4) if cpus <= 8 else min(8, cpus // 2)
        result = build(models, root, cache, args.stop_file, workers)
        if not result:
            (cache / ".ready-v6").write_bytes(b"1")
        return result


def build(models, root, cache, stop, workers):
    migrate = not (cache / ".ready-v6").exists()
    jobs = [(key, variants, root, cache, stop) for key, variants in models.items()
            if needs_prepare(cache / key) or (migrate and key in paint_bake.UV_CATALOG)]
    failed = 0
    print(f"PROGRESS 0 {len(jobs)}", flush=True)
    print(f"Preparando {len(jobs)} modelos para Paint Workshop. Espera a que termine.", flush=True)
    with ProcessPoolExecutor(max_workers=workers) as pool:
        for i, future in enumerate(as_completed(pool.submit(prepare, job) for job in jobs), 1):
            key, status = future.result()
            if status == "SKIP":
                print("Preparación interrumpida. Se conservan los modelos terminados.", flush=True)
                return 2
            failed += not status.startswith("OK")
            print(f"PROGRESS {i} {len(jobs)}", flush=True)
            print(f"{i}/{len(jobs)}  {key}  {status}", flush=True)
    # b29 reuses the Death Saurer atlas and has no separate mesh.
    shared, source = cache / "b29", cache / "b17"
    if ("b29" in models and (shared / "runtime.txt").is_file() and
            (source / "visor.png").is_file() and not (shared / "visor.png").exists() and
            (source / "runtime.txt").is_file() and
            lenses.atlas_hashes(shared) <= lenses.atlas_hashes(source)):
        tmp = shared / "visor.png.tmp"
        tmp.write_bytes((source / "visor.png").read_bytes())
        tmp.replace(shared / "visor.png")
    print(f"Modelos disponibles: {len(models)-failed}/{len(models)}. Abre el juego y pulsa F6 en FARM.")
    return int(bool(failed))


if __name__ == "__main__":
    freeze_support()
    if len(sys.argv) == 3 and sys.argv[1] == "--install-runtime":
        import graphics_runtime
        sys.exit(graphics_runtime.main(sys.argv[2], Path(sys.executable).parent))
    result = main()
    if sys.stdin.isatty() and "--quiet" not in sys.argv:
        input("Pulsa Enter para cerrar.")
    sys.exit(result)
