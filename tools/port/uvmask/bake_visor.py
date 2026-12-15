#!/usr/bin/env python3
"""Package an exported 512x512 8-bit visor.png UV mask into a baked paint pack."""

import argparse
import importlib.util
import json
import os
import re
import shutil
from pathlib import Path

from PIL import Image

PAINT_HEADER = "ZOIDS_PAINT_V1 512 512 128"
ATLAS_SIZE = (512, 512)
PROTECTED_DIR_NAMES = ("data-vs3", "data-pc", "data-vs1", "disc", "save", "save-vs3")


def _load_export_uv():
    path = Path(__file__).with_name("export_uv.py")
    spec = importlib.util.spec_from_file_location("export_uv", path)
    mod = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(mod)
    return mod


def validate_paint_dir(paint_dir: Path, repo_root: Path) -> None:
    """Reject writing into game data, save folders, or repository source trees."""
    paint_res = paint_dir.resolve()
    for name in PROTECTED_DIR_NAMES:
        prot = (repo_root.parent / name).resolve()
        if paint_res == prot or paint_res.is_relative_to(prot):
            raise ValueError(f"--paint-dir cannot point into protected folder: {paint_res}")
    for src_sub in ("src", "include", "tools", "port/src", "port/shaders", "port/ui", "port/launcher"):
        p = (repo_root / src_sub).resolve()
        if paint_res == p or paint_res.is_relative_to(p):
            raise ValueError(f"--paint-dir cannot write inside repository source tree: {paint_res}")


def _validate_pack(pack_dir: Path) -> None:
    rt = pack_dir / "runtime.txt"
    if not rt.is_file():
        raise FileNotFoundError(f"missing paint pack manifest: {rt}")
    first = rt.read_text(encoding="ascii", errors="replace").splitlines()[0:1]
    if not first or first[0].strip() != PAINT_HEADER:
        raise ValueError(f"{rt}: expected '{PAINT_HEADER}', got {first[0] if first else '<empty>'!r}")


def _load_and_validate_visor(src: Path) -> tuple[Image.Image, int, list[float] | None]:
    if not src.is_file():
        raise FileNotFoundError(f"missing visor mask: {src}")
    with Image.open(src) as im:
        if im.size != ATLAS_SIZE:
            raise ValueError(f"{src}: expected {ATLAS_SIZE}, got {im.size}")
        gray = im.convert("L")
    raw = gray.tobytes()
    nonzero = sum(1 for v in raw if v)
    if nonzero == 0:
        raise ValueError(f"{src}: visor mask is empty (0 nonzero texels)")
    bbox = gray.getbbox()
    bbox_list = [float(bbox[0]), float(bbox[1]), float(bbox[2]), float(bbox[3])] if bbox else None
    return gray, nonzero, bbox_list


def bake_visor(
    model: str,
    out_dir: Path,
    paint_dir: Path,
    data_root: Path | None = None,
    backup: bool = False,
    remove: bool = False,
    force: bool = False,
    repo_root: Path | None = None,
) -> dict:
    """Install or remove `<paint_dir>/<model>/visor.png` atomically without touching other layers."""
    model_norm = model.lower()
    if not re.fullmatch(r"[a-z0-9_]+", model_norm):
        raise ValueError(f"invalid model stem: {model!r}")
    if repo_root is None:
        repo_root = Path(__file__).resolve().parents[3]
    validate_paint_dir(paint_dir, repo_root)

    pack_dir = paint_dir / model_norm
    _validate_pack(pack_dir)
    dest = pack_dir / "visor.png"

    if remove:
        removed = False
        if dest.exists():
            dest.unlink()
            removed = True
        return {"model": model_norm, "dest": str(dest), "removed": removed}

    src = out_dir / "visor.png"
    if not src.is_file() and data_root is not None:
        export_uv = _load_export_uv()
        export_uv.export_model(
            model=model_norm,
            data_root=data_root,
            out_dir=out_dir,
            paint_dir=paint_dir,
            auto_visor=True,
            repo_root=repo_root,
        )

    parts_json = out_dir / "parts.json"
    if not force and parts_json.is_file():
        manifest = json.loads(parts_json.read_text(encoding="utf-8"))
        vinfo = manifest.get("visor")
        if isinstance(vinfo, dict):
            method = str(vinfo.get("method", ""))
            if vinfo.get("mask_file") is None or method.startswith(("rejected", "none")):
                reason = vinfo.get("reason") or method or "rejected"
                raise ValueError(
                    f"{parts_json}: auto-visor rejected '{model_norm}' ({reason}); pass --force to override"
                )

    gray, nonzero, bbox = _load_and_validate_visor(src)
    if backup and dest.is_file():
        shutil.copy2(dest, pack_dir / "visor.png.bak")

    tmp = pack_dir / f".visor.png.tmp.{os.getpid()}"
    try:
        gray.save(tmp, format="PNG")
        os.replace(tmp, dest)
    finally:
        if tmp.exists():
            tmp.unlink()

    return {
        "model": model_norm,
        "source": str(src),
        "dest": str(dest),
        "size": list(ATLAS_SIZE),
        "nonzero_texels": nonzero,
        "bbox_texels": bbox,
    }


def main() -> None:
    repo_root = Path(__file__).resolve().parents[3]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("model", help="model stem, e.g. b02, a08")
    parser.add_argument(
        "--out",
        type=Path,
        help="directory containing exported visor.png (default: port-work/uvmask/<model>/)",
    )
    parser.add_argument(
        "--paint-dir",
        type=Path,
        default=repo_root / "build-rel" / "paint",
        help="paint cache root (default: build-rel/paint)",
    )
    parser.add_argument(
        "--data",
        type=Path,
        help="optional copied data directory to run export_uv.py if visor.png is not yet generated",
    )
    parser.add_argument("--backup", action="store_true", help="keep visor.png.bak before replacing")
    parser.add_argument("--remove", action="store_true", help="remove packaged visor.png from the paint pack")
    parser.add_argument("--force", action="store_true", help="bake even if parts.json recorded a rejected auto-visor")
    args = parser.parse_args()

    out_dir = args.out or (repo_root / "port-work" / "uvmask" / args.model.lower())
    result = bake_visor(
        model=args.model,
        out_dir=out_dir,
        paint_dir=args.paint_dir,
        data_root=args.data,
        backup=args.backup,
        remove=args.remove,
        force=args.force,
        repo_root=repo_root,
    )
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
