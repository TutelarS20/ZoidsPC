#!/usr/bin/env python3
"""Unit tests for tools/port/uvmask/export_uv.py (runnable with `python -I`)."""

import importlib.util
import json
import struct
import tempfile
import unittest
from pathlib import Path

from PIL import Image

_EXPORT_UV_PATH = Path(__file__).with_name("export_uv.py")
_SPEC = importlib.util.spec_from_file_location("export_uv", _EXPORT_UV_PATH)
export_uv = importlib.util.module_from_spec(_SPEC)
assert _SPEC.loader is not None
_SPEC.loader.exec_module(export_uv)

_BAKE_VISOR_PATH = Path(__file__).with_name("bake_visor.py")
_BAKE_SPEC = importlib.util.spec_from_file_location("bake_visor", _BAKE_VISOR_PATH)
bake_visor = importlib.util.module_from_spec(_BAKE_SPEC)
assert _BAKE_SPEC.loader is not None
_BAKE_SPEC.loader.exec_module(bake_visor)


def _build_synthetic_z64h_b02(cmpr_color_565: int = 0xFA00) -> bytes:
    """Build a minimal 64-bit Z64H HSD archive with one b02_HEAD1_joint PObj over the b02 visor."""
    data = bytearray()
    relocs: list[int] = []

    def align(n: int = 8) -> int:
        rem = len(data) % n
        if rem:
            data.extend(b"\x00" * (n - rem))
        return len(data)

    def add_bytes(blob: bytes, align_to: int = 4) -> int:
        off = align(align_to)
        data.extend(blob)
        return off

    def set_ptr(slot_off: int, target_off: int) -> None:
        struct.pack_into("<Q", data, slot_off, target_off)
        relocs.append(slot_off)

    # Strings
    str_jname = add_bytes(b"b02_HEAD1_joint\x00", 4)

    # UV array (big-endian float32 pairs covering the b02 visor trapezoid)
    uv_pts = [
        (344.06 / 512.0, 90.76 / 512.0),
        (375.30 / 512.0, 90.76 / 512.0),
        (375.08 / 512.0, 107.72 / 512.0),
        (349.69 / 512.0, 107.72 / 512.0),
    ]
    uv_blob = b"".join(struct.pack(">2f", u, v) for u, v in uv_pts)
    uv_off = add_bytes(uv_blob, 4)

    # POS array (3D dummy triangle positions)
    pos_blob = b"".join(struct.pack(">3f", float(i), 0.0, 0.0) for i in range(4))
    pos_off = add_bytes(pos_blob, 4)

    # Display list: GX_TRIANGLES (0x90) with 6 vertices (2 triangles), 32-byte padded
    dl = bytearray([0x90])
    dl.extend(struct.pack(">H", 6))
    for idx in (0, 1, 2, 0, 2, 3):
        dl.extend(bytes((idx, idx)))
    while len(dl) % 32:
        dl.append(0x00)
    dl_off = add_bytes(bytes(dl), 32)
    n_display = len(dl) // 32

    # 512x512 CMPR image (8192 sub-blocks of 8 bytes = 131072 bytes)
    cmpr_block = struct.pack(">HHI", cmpr_color_565, cmpr_color_565, 0) * (64 * 64 * 4)
    img_data_off = add_bytes(cmpr_block, 32)

    # HSD_ImageDesc (0x20)
    img_desc_off = add_bytes(b"\x00" * 0x20, 8)
    set_ptr(img_desc_off + 0x00, img_data_off)
    struct.pack_into("<HHI", data, img_desc_off + 0x08, 512, 512, export_uv.GX_TF_CMPR)

    # HSD_TObjDesc (0x78)
    tobj_off = add_bytes(b"\x00" * 0x78, 8)
    struct.pack_into("<II", data, tobj_off + 0x10, 0, 4)
    struct.pack_into("<3f", data, tobj_off + 0x24, 1.0, 1.0, 1.0)
    struct.pack_into("<BB", data, tobj_off + 0x44, 1, 1)
    set_ptr(tobj_off + 0x58, img_desc_off)

    # HSD_Material (0x14)
    mat_off = add_bytes(b"\x00" * 0x14, 4)
    struct.pack_into("<4B4B4Bff", data, mat_off, 128, 128, 128, 255, 200, 200, 200, 255, 255, 255, 255, 255, 1.0, 50.0)

    # HSD_MObjDesc (0x30)
    mobj_off = add_bytes(b"\x00" * 0x30, 8)
    struct.pack_into("<I", data, mobj_off + 0x08, 0x0000201D)
    set_ptr(mobj_off + 0x10, tobj_off)
    set_ptr(mobj_off + 0x18, mat_off)

    # HSD_VtxDescList[3] (POS, TEX0, GX_VA_NULL)
    vdesc_off = add_bytes(b"\x00" * (0x20 * 3), 8)
    # POS: attr=9, GX_INDEX8=2, GX_POS_XYZ=1, GX_F32=4, frac=0, stride=12
    struct.pack_into("<4IBBH", data, vdesc_off + 0x00, 9, 2, 1, 4, 0, 0, 12)
    set_ptr(vdesc_off + 0x18, pos_off)
    # TEX0: attr=13, GX_INDEX8=2, GX_TEX_ST=1, GX_F32=4, frac=0, stride=8
    struct.pack_into("<4IBBH", data, vdesc_off + 0x20, 13, 2, 1, 4, 0, 0, 8)
    set_ptr(vdesc_off + 0x38, uv_off)
    # Terminator
    struct.pack_into("<I", data, vdesc_off + 0x40, 255)

    # HSD_PObjDesc (0x30)
    pobj_off = add_bytes(b"\x00" * 0x30, 8)
    set_ptr(pobj_off + 0x10, vdesc_off)
    struct.pack_into("<HH", data, pobj_off + 0x18, 0x0000, n_display)
    set_ptr(pobj_off + 0x20, dl_off)

    # HSD_DObjDesc (0x20)
    dobj_off = add_bytes(b"\x00" * 0x20, 8)
    set_ptr(dobj_off + 0x10, mobj_off)
    set_ptr(dobj_off + 0x18, pobj_off)

    # HSD_JObjDesc (0x60)
    jobj_off = add_bytes(b"\x00" * 0x60, 8)
    set_ptr(jobj_off + 0x00, str_jname)
    struct.pack_into("<I", data, jobj_off + 0x08, 0)
    set_ptr(jobj_off + 0x20, dobj_off)

    # ModelAnimation (0x20)
    model_anim_off = add_bytes(b"\x00" * 0x20, 8)
    set_ptr(model_anim_off + 0x00, jobj_off)

    # models_arr (1 ptr + null)
    models_arr_off = add_bytes(b"\x00" * 16, 8)
    set_ptr(models_arr_off, model_anim_off)

    # ModelAnimationTable (0x20)
    scene_off = add_bytes(b"\x00" * 0x20, 8)
    set_ptr(scene_off + 0x00, models_arr_off)

    data_size = align(32)
    rel_bytes = struct.pack(f"<{len(relocs)}I", *relocs)
    sym_bytes = struct.pack("<2I", scene_off, 0)
    str_tbl = b"scene_data\x00"
    total = 0x20 + data_size + len(rel_bytes) + len(sym_bytes) + len(str_tbl)
    hdr = struct.pack(
        "<5I4s2I",
        total,
        data_size,
        len(relocs),
        1,
        0,
        b"001B",
        export_uv.HSD_PORT_MAGIC,
        export_uv.HSD_PORT_VERSION,
    )
    return hdr + bytes(data) + rel_bytes + sym_bytes + str_tbl


class ExportUvTests(unittest.TestCase):
    def test_synthetic_triangle_raster_and_dilation(self):
        # Triangle spanning texels (2..5, 3..6) on a 16x16 grid
        tri = [(2.0 / 16.0, 3.0 / 16.0), (6.0 / 16.0, 3.0 / 16.0), (2.0 / 16.0, 7.0 / 16.0)]
        raw = export_uv.rasterize_triangles([tri], width=16, height=16)
        self.assertEqual(raw.mode, "L")
        self.assertEqual(raw.size, (16, 16))

        # Expected texel centers inside right triangle x>=2, y>=3, (x+0.5)+(y+0.5) <= 9.0
        expected_raw = {
            (2, 3), (3, 3), (4, 3), (5, 3),
            (2, 4), (3, 4), (4, 4),
            (2, 5), (3, 5),
            (2, 6),
        }
        actual_raw = {(x, y) for y in range(16) for x in range(16) if raw.getpixel((x, y)) == 255}
        self.assertEqual(actual_raw, expected_raw)

        dil = export_uv.dilate_mask(raw, radius=1)
        self.assertEqual(dil.getpixel((1, 2)), 255)
        self.assertEqual(dil.getpixel((6, 4)), 255)
        self.assertEqual(dil.getpixel((0, 0)), 0)
        self.assertEqual(dil.getpixel((7, 7)), 0)

    def test_synthetic_z64h_export_and_b02_iou(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            data_dir = root / "data"
            out_dir = root / "out"
            (data_dir / "zoid").mkdir(parents=True)
            (data_dir / "zoid" / "b02.dat").write_bytes(_build_synthetic_z64h_b02())

            manifest = export_uv.export_model(
                model="b02",
                data_root=data_dir,
                out_dir=out_dir,
                paint_dir=None,
                auto_visor=True,
                dilate=1,
            )

            self.assertEqual(manifest["part_count"], 1)
            self.assertEqual(manifest["total_triangles"], 2)
            self.assertTrue((out_dir / "parts.json").is_file())
            self.assertTrue((out_dir / "part_0.png").is_file())
            self.assertTrue((out_dir / "uv_wire.png").is_file())
            self.assertTrue((out_dir / "visor.png").is_file())

            loaded = json.loads((out_dir / "parts.json").read_text(encoding="utf-8"))
            self.assertGreater(loaded["visor"]["b02_validation"]["raw_iou"], 0.95)
            self.assertGreater(loaded["visor"]["b02_validation"]["dilated_recall"], 0.99)
            with Image.open(out_dir / "uv_wire.png") as wire:
                self.assertEqual(wire.size, (512, 512))
            with Image.open(out_dir / "visor.png") as visor:
                self.assertEqual((visor.mode, visor.size), ("L", (512, 512)))

    def test_rejects_protected_or_nested_paths(self):
        repo_root = Path(__file__).resolve().parents[3]
        with tempfile.TemporaryDirectory() as tmp:
            data_dir = Path(tmp) / "data"
            data_dir.mkdir()
            with self.assertRaises(ValueError):
                export_uv.validate_paths(repo_root.parent / "data-vs3", Path(tmp) / "out", repo_root)
            with self.assertRaises(ValueError):
                export_uv.validate_paths(data_dir, data_dir / "nested_out", repo_root)
            with self.assertRaises(ValueError):
                export_uv.validate_paths(data_dir, repo_root / "port" / "src", repo_root)

    def test_bake_visor_atomic_and_preserves_pack_layers(self):
        repo_root = Path(__file__).resolve().parents[3]
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            uvmask_dir = root / "uvmask" / "a08"
            paint_dir = root / "paint"
            pack_dir = paint_dir / "a08"
            uvmask_dir.mkdir(parents=True)
            pack_dir.mkdir(parents=True)

            # Create synthetic paint pack layers + manifest
            runtime = pack_dir / "runtime.txt"
            runtime.write_text("ZOIDS_PAINT_V1 512 512 128\n", encoding="ascii")
            preserved = {}
            for name in ("base.png", "mask0.png", "mask1.png", "fixed.png", "logo.png"):
                p = pack_dir / name
                Image.new("L" if name == "base.png" else "RGBA", (512, 512), 128).save(p)
                preserved[name] = p.read_bytes()
            preserved["runtime.txt"] = runtime.read_bytes()

            # Valid non-empty 512x512 mask
            visor_src = Image.new("L", (512, 512), 0)
            for y in range(412, 424):
                for x in range(159, 178):
                    visor_src.putpixel((x, y), 255)
            visor_src.save(uvmask_dir / "visor.png")

            res = bake_visor.bake_visor("a08", uvmask_dir, paint_dir, repo_root=repo_root)
            self.assertEqual(res["nonzero_texels"], 12 * 19)
            dest = pack_dir / "visor.png"
            self.assertTrue(dest.is_file())
            with Image.open(dest) as baked:
                self.assertEqual((baked.mode, baked.size), ("L", (512, 512)))
                self.assertEqual(baked.getpixel((165, 418)), 255)
                self.assertEqual(baked.getpixel((0, 0)), 0)

            for name, content in preserved.items():
                self.assertEqual((pack_dir / name).read_bytes(), content)

            # Empty mask must be rejected
            Image.new("L", (512, 512), 0).save(uvmask_dir / "visor.png")
            with self.assertRaises(ValueError):
                bake_visor.bake_visor("a08", uvmask_dir, paint_dir, repo_root=repo_root)

            # Remove cleanly
            rem = bake_visor.bake_visor("a08", uvmask_dir, paint_dir, remove=True, repo_root=repo_root)
            self.assertTrue(rem["removed"])
            self.assertFalse(dest.exists())

            # Protected paint_dir rejected
            with self.assertRaises(ValueError):
                bake_visor.validate_paint_dir(repo_root.parent / "data-vs3", repo_root)

    def test_auto_visor_rejects_mixed_hue_island_and_bake_refuses(self):
        repo_root = Path(__file__).resolve().parents[3]
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            data_dir = root / "data"
            out_dir = root / "out"
            paint_dir = root / "paint"
            (data_dir / "zoid" / "all_tex").mkdir(parents=True)
            (paint_dir / "b02").mkdir(parents=True)
            (paint_dir / "b02" / "runtime.txt").write_text("ZOIDS_PAINT_V1 512 512 128\n", encoding="ascii")

            # Build synthetic b02 Z64H archive and a mixed-hue TPL (half orange, half blue)
            (data_dir / "zoid" / "b02.dat").write_bytes(_build_synthetic_z64h_b02())
            # 512x512 CMPR: top 256 rows bright orange (0xFA00), bottom 256 rows bright blue (0x001F);
            # move visor quad? Wait: b02 quad is at y=90..108, so use 0xFA00 on left half (x<360) and 0x001F on right half (x>=360)
            blocks = bytearray()
            for ty in range(0, 512, 8):
                for tx in range(0, 512, 8):
                    color = 0xFA00 if tx < 360 else 0x001F
                    blocks.extend(struct.pack(">HHI", color, color, 0) * 4)
            tpl_header = bytearray(0x40)
            struct.pack_into(">III", tpl_header, 0x00, 0x0020AF30, 1, 0x0C)
            struct.pack_into(">HHII", tpl_header, 0x14, 512, 512, export_uv.GX_TF_CMPR, 0x40)
            (data_dir / "zoid" / "all_tex" / "b02_A.tpl").write_bytes(bytes(tpl_header) + bytes(blocks))

            manifest = export_uv.export_model(
                model="b02",
                data_root=data_dir,
                out_dir=out_dir,
                paint_dir=None,
                auto_visor=True,
                dilate=1,
            )
            self.assertEqual(manifest["visor"]["method"], "rejected_mixed_or_oversized")
            self.assertIsNone(manifest["visor"]["mask_file"])
            self.assertFalse((out_dir / "visor.png").exists())
            with self.assertRaises(ValueError):
                bake_visor.bake_visor("b02", out_dir, paint_dir, repo_root=repo_root)


if __name__ == "__main__":
    unittest.main(verbosity=2)
