"""Build the multiplayer paint cache from the player's local VS III data."""
import argparse
from concurrent.futures import ProcessPoolExecutor, as_completed
from contextlib import redirect_stdout
from multiprocessing import freeze_support
from pathlib import Path
import json
import os
import struct
import sys
import tempfile

import paint_bake
from paint_bake_all import discover


if not getattr(sys, "frozen", False):
    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools/port/uvmask"))
import bake_visor_catalog as lenses

CATALOG = json.loads(Path(lenses.__file__).with_name("visor_catalog.json").read_text(encoding="utf8"))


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


def small_atlas(path):
    # The runtime only matches 512-square CMPR. VS III also ships 128-square TPLs.
    with path.open("rb") as stream:
        header = stream.read(0x20)
    return (header[:4] == b"\x00\x20\xaf\x30" and
            header[0x14:] == struct.pack(">HHII", 128, 128, 14, 0x40))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path)
    parser.add_argument("--data", type=Path)
    parser.add_argument("--stop-file", type=Path)
    parser.add_argument("--quiet", action="store_true")
    args = parser.parse_args()
    folder = args.root or (Path(sys.executable).parent if getattr(sys, "frozen", False) else Path.cwd())
    root = args.data or folder / "data-vs3"
    models = {}
    for key, variants in discover(paint_bake, [root]).items():
        if variants and all(small_atlas(path) for path in variants.values()):
            print(f"{key}: omitido (128x128, sin soporte de pintura).", flush=True)
            continue
        models[key] = variants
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
            (cache / ".ready-v3").write_bytes(b"1")
        return result


def build(models, root, cache, stop, workers):
    jobs = [(key, variants, root, cache, stop) for key, variants in models.items()
            if needs_prepare(cache / key)]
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
