#!/usr/bin/env python3
"""Export per-part UV masks, wireframe overlay, and visor masks from Zoid HSD archives."""

import argparse
import colorsys
import json
import math
import re
import struct
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

HSD_PORT_MAGIC = 0x4834365A  # "Z64H"
HSD_PORT_VERSION = 1

JOBJ_HIDDEN = 0x10
JOBJ_PTCL = 0x20
JOBJ_SPLINE = 0x4000

POBJ_TYPE_MASK = 0x3000
POBJ_SKIN = 0x0000
POBJ_SHAPEANIM = 0x1000
POBJ_ENVELOPE = 0x2000

RENDER_XLU = 0x40000000

GX_NONE = 0
GX_DIRECT = 1
GX_INDEX8 = 2
GX_INDEX16 = 3

GX_VA_PNMTXIDX = 0
GX_VA_TEX7MTXIDX = 8
GX_VA_POS = 9
GX_VA_NRM = 10
GX_VA_CLR0 = 11
GX_VA_CLR1 = 12
GX_VA_TEX0 = 13
GX_VA_TEX7 = 20
GX_VA_NBT = 25
GX_VA_NULL = 255

GX_QUADS = 0x80
GX_TRIANGLES = 0x90
GX_TRIANGLESTRIP = 0x98
GX_TRIANGLEFAN = 0xA0

GX_TF_CMPR = 14
COLOR_SIZES = (2, 3, 4, 2, 3, 4)

PROTECTED_DIR_NAMES = ("data-vs3", "data-pc", "data-vs1", "disc", "save", "save-vs3")

# Verified b02 lens trapezoid from port/src/paint.c (visor_uv_table)
B02_VISOR_UV = (
    (90.51, 107.97, 90.76, 107.72),
    (344.06, 349.69, 375.30, 375.08),
)

PART_PALETTE = (
    (255, 64, 64),
    (64, 224, 64),
    (64, 160, 255),
    (255, 210, 48),
    (224, 64, 255),
    (48, 235, 224),
    (255, 140, 48),
    (180, 255, 64),
    (255, 112, 184),
    (160, 140, 255),
)


def fnv1a64(data: bytes) -> str:
    """Compute the FNV-1a 64-bit hex digest matching port/src/paint.c."""
    h = 14695981039346656037
    for b in data:
        h = ((h ^ b) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return f"{h:016x}"


def decode_cmpr_bytes(data: bytes, width: int = 512, height: int = 512) -> Image.Image:
    """Decode big-endian GameCube CMPR blocks (8x8 tiles of four 4x4 DXT1 sub-blocks)."""
    expected = width * height // 2
    if len(data) < expected:
        raise ValueError(f"truncated CMPR buffer ({len(data)} < {expected})")
    out = bytearray(width * height * 4)

    def rgb565(v: int) -> tuple[int, int, int]:
        r, g, b = v >> 11, (v >> 5) & 63, v & 31
        return ((r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2))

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
                    pal = ((*c0, 255), (*c1, 255), (*c2, 255), (*c3, 255))
                else:
                    c2 = tuple((x + y) // 2 for x, y in zip(c0, c1))
                    pal = ((*c0, 255), (*c1, 255), (*c2, 255), (*c1, 0))
                bx, by = tx + (sub & 1) * 4, ty + (sub >> 1) * 4
                for i in range(16):
                    px = pal[(indices >> (30 - 2 * i)) & 3]
                    off = ((by + i // 4) * width + bx + i % 4) * 4
                    out[off : off + 4] = bytes(px)
    return Image.frombytes("RGBA", (width, height), bytes(out))


def decode_tpl(path: Path) -> Image.Image:
    """Decode a 512x512 CMPR .tpl file with image data at offset 0x40."""
    raw = path.read_bytes()
    if len(raw) < 0x40 + 512 * 512 // 2:
        raise ValueError(f"{path}: truncated TPL")
    magic = struct.unpack_from(">I", raw, 0)[0]
    w, h, fmt, off = struct.unpack_from(">HHII", raw, 0x14)
    if magic != 0x0020AF30 or (w, h, fmt) != (512, 512, GX_TF_CMPR):
        raise ValueError(f"{path}: expected 512x512 CMPR TPL, got {(w, h, fmt)}")
    return decode_cmpr_bytes(raw[off : off + w * h // 2], w, h)


class HsdArchive:
    """Reader for converted 64-bit little-endian (Z64H) and raw 32-bit big-endian HSD archives."""

    def __init__(self, raw: bytes):
        if len(raw) < 0x20:
            raise ValueError("archive smaller than 32-byte HSD header")
        magic_le = struct.unpack_from("<I", raw, 0x18)[0]
        if magic_le == HSD_PORT_MAGIC:
            self.is_64 = True
            self.endian = "<"
            fsize, dsize, nrel, npub, next_, _, _, pver = struct.unpack_from("<5I4s2I", raw, 0)
            if pver != HSD_PORT_VERSION:
                raise ValueError(f"unsupported Z64H version {pver}")
        else:
            fsize, dsize, nrel, npub, next_ = struct.unpack_from(">5I", raw, 0)
            if fsize != len(raw):
                raise ValueError("not a valid Z64H or GameCube HSD archive")
            self.is_64 = False
            self.endian = ">"

        if 0x20 + dsize + 4 * nrel + 8 * (npub + next_) > len(raw):
            raise ValueError("truncated HSD archive sections")

        self.data = raw[0x20 : 0x20 + dsize]
        rel_off = 0x20 + dsize
        self.relocs = set(struct.unpack_from(f"{self.endian}{nrel}I", raw, rel_off))
        pub_off = rel_off + 4 * nrel
        str_off = pub_off + 8 * (npub + next_)
        self.publics: dict[str, int] = {}
        self.off_to_sym: dict[int, str] = {}
        for i in range(npub):
            off, noff = struct.unpack_from(f"{self.endian}2I", raw, pub_off + 8 * i)
            end = raw.index(b"\0", str_off + noff)
            sym = raw[str_off + noff : end].decode("latin-1", errors="replace")
            self.publics[sym] = off
            self.off_to_sym[off] = sym

    def ptr(self, off: int) -> int | None:
        if off not in self.relocs:
            return None
        fmt = "<Q" if self.is_64 else ">I"
        return struct.unpack_from(fmt, self.data, off)[0]

    def u8(self, off: int) -> int:
        return self.data[off]

    def u16(self, off: int) -> int:
        return struct.unpack_from(f"{self.endian}H", self.data, off)[0]

    def u32(self, off: int) -> int:
        return struct.unpack_from(f"{self.endian}I", self.data, off)[0]

    def f32(self, off: int) -> float:
        return struct.unpack_from(f"{self.endian}f", self.data, off)[0]

    def cstr(self, ptr_field_off: int) -> str | None:
        target = self.ptr(ptr_field_off)
        if target is None:
            return None
        end = self.data.index(b"\0", target)
        return self.data[target:end].decode("latin-1", errors="replace")


def _comp_size(ctype: int) -> int:
    return 1 if ctype <= 1 else (2 if ctype <= 3 else 4)


def _comp_val(raw_bytes: bytes, ctype: int, frac: int) -> float:
    scale = 1.0 / (1 << frac)
    if ctype == 0:
        return raw_bytes[0] * scale
    if ctype == 1:
        return struct.unpack(">b", raw_bytes[:1])[0] * scale
    if ctype == 2:
        return struct.unpack(">H", raw_bytes[:2])[0] * scale
    if ctype == 3:
        return struct.unpack(">h", raw_bytes[:2])[0] * scale
    return struct.unpack(">f", raw_bytes[:4])[0]


def _apply_tobj_uv(u: float, v: float, tobj_info: dict | None) -> tuple[float, float]:
    """Apply HSD_TObj UV transform when non-identity (matches MakeTextureMtx)."""
    if not tobj_info:
        return (u, v)
    sx, sy = tobj_info["scale"][0], tobj_info["scale"][1]
    tx, ty = tobj_info["translate"][0], tobj_info["translate"][1]
    rz = tobj_info["rotate"][2]
    rs, rt = tobj_info["repeat_s"], tobj_info["repeat_t"]
    if (sx, sy, tx, ty, rz, rs, rt) == (1.0, 1.0, 0.0, 0.0, 0.0, 1, 1):
        return (u, v)
    fx = (rs / sx) if abs(sx) > 1e-10 else 0.0
    fy = (rt / sy) if abs(sy) > 1e-10 else 0.0
    ux, vy = u - tx, v - ty
    if abs(rz) > 1e-7:
        c, s = math.cos(-rz), math.sin(-rz)
        ux, vy = ux * c - vy * s, ux * s + vy * c
    return (ux * fx, vy * fy)


def _parse_vtx_desc(arc: HsdArchive, vdesc_off: int) -> list[tuple]:
    attrs = []
    stride_struct = 0x20 if arc.is_64 else 0x18
    cur = vdesc_off
    while cur is not None and cur < len(arc.data):
        attr = arc.u32(cur + 0x00)
        if attr == GX_VA_NULL:
            break
        atype = arc.u32(cur + 0x04)
        ccnt = arc.u32(cur + 0x08)
        ctype = arc.u32(cur + 0x0C)
        frac = arc.u8(cur + 0x10)
        stride = arc.u16(cur + 0x12)
        vptr = arc.ptr(cur + (0x18 if arc.is_64 else 0x14))
        if attr == GX_VA_NBT:
            attr = GX_VA_NRM
        attrs.append((attr, atype, ccnt, ctype, frac, stride, vptr))
        cur += stride_struct
    attrs.sort(key=lambda item: item[0])
    return attrs


def _read_envelope_slots(
    arc: HsdArchive,
    pobj_off: int,
    pflags: int,
    joint_name: str,
    joints_by_off: dict[int, str],
) -> list[list[str]]:
    u_off = pobj_off + (0x28 if arc.is_64 else 0x14)
    u_ptr = arc.ptr(u_off)
    ptype = pflags & POBJ_TYPE_MASK
    slots: list[list[str]] = []
    if ptype == POBJ_ENVELOPE and u_ptr is not None:
        ptr_step = 8 if arc.is_64 else 4
        env_size = 0x10 if arc.is_64 else 0x08
        w_off = 0x08 if arc.is_64 else 0x04
        ep = u_ptr
        while ep in arc.relocs:
            ed = arc.ptr(ep)
            slot_bones: list[str] = []
            while ed is not None and (ed in arc.relocs):
                j_off = arc.ptr(ed)
                w = arc.f32(ed + w_off)
                slot_bones.append(joints_by_off.get(j_off, f"off_{j_off:x}"))
                if w >= 1.0:
                    break
                ed += env_size
            slots.append(slot_bones or [joint_name])
            ep += ptr_step
    elif ptype == POBJ_SKIN and u_ptr is not None:
        slots.append([joint_name])
        slots.append([joints_by_off.get(u_ptr, f"off_{u_ptr:x}")])
    else:
        slots.append([joint_name])
    return slots


def _decode_display_list(
    arc: HsdArchive,
    dl_bytes: bytes,
    attrs: list[tuple],
    env_slots: list[list[str]],
    tobj_info: dict | None,
) -> list[dict]:
    """Decode big-endian GX display list into a list of triangles with UV0 and bones."""
    data = arc.data
    pos = 0
    end = len(dl_bytes)
    tris: list[dict] = []

    while pos < end:
        cmd = dl_bytes[pos]
        pos += 1
        if cmd in (0x00, 0x48):
            continue
        if 0x80 <= cmd < 0xC0:
            prim = cmd & 0xF8
            count = struct.unpack_from(">H", dl_bytes, pos)[0]
            pos += 2
            verts: list[tuple[tuple[float, float], list[str]]] = []
            for _ in range(count):
                uv0 = (0.0, 0.0)
                mtx_slot = 0
                for attr, atype, ccnt, ctype, frac, stride, vptr in attrs:
                    if atype == GX_NONE:
                        continue
                    if attr <= GX_VA_TEX7MTXIDX:
                        v = dl_bytes[pos]
                        pos += 1
                        if attr == GX_VA_PNMTXIDX:
                            mtx_slot = (v // 3) % 10
                        continue
                    if attr == GX_VA_POS:
                        n = 3 if ccnt else 2
                        cs = _comp_size(ctype)
                        if atype in (GX_INDEX8, GX_INDEX16):
                            pos += 1 if atype == GX_INDEX8 else 2
                        else:
                            pos += n * cs
                    elif attr == GX_VA_NRM:
                        cs = _comp_size(ctype)
                        comps = 3 if ccnt == 0 else 9
                        if ccnt == 2 and atype != GX_DIRECT:
                            pos += 3 * (1 if atype == GX_INDEX8 else 2)
                        elif atype in (GX_INDEX8, GX_INDEX16):
                            pos += 1 if atype == GX_INDEX8 else 2
                        else:
                            pos += comps * cs
                    elif attr in (GX_VA_CLR0, GX_VA_CLR1):
                        sz = COLOR_SIZES[ctype] if ctype < 6 else 4
                        if atype in (GX_INDEX8, GX_INDEX16):
                            pos += 1 if atype == GX_INDEX8 else 2
                        else:
                            pos += sz
                    elif GX_VA_TEX0 <= attr <= GX_VA_TEX7:
                        n = 2 if ccnt else 1
                        cs = _comp_size(ctype)
                        if atype in (GX_INDEX8, GX_INDEX16):
                            ix = (
                                dl_bytes[pos]
                                if atype == GX_INDEX8
                                else struct.unpack_from(">H", dl_bytes, pos)[0]
                            )
                            pos += 1 if atype == GX_INDEX8 else 2
                            if vptr is not None:
                                s = vptr + ix * stride
                                u = _comp_val(data[s : s + cs], ctype, frac)
                                v = _comp_val(data[s + cs : s + 2 * cs], ctype, frac) if n > 1 else 0.0
                            else:
                                u, v = 0.0, 0.0
                        else:
                            u = _comp_val(dl_bytes[pos : pos + cs], ctype, frac)
                            v = _comp_val(dl_bytes[pos + cs : pos + 2 * cs], ctype, frac) if n > 1 else 0.0
                            pos += n * cs
                        if attr == GX_VA_TEX0:
                            uv0 = _apply_tobj_uv(u, v, tobj_info)
                bones = env_slots[mtx_slot] if mtx_slot < len(env_slots) else env_slots[0]
                verts.append((uv0, bones))

            tri_indices: list[tuple[int, int, int]] = []
            if prim == GX_TRIANGLES:
                tri_indices = [(i, i + 1, i + 2) for i in range(0, len(verts) - 2, 3)]
            elif prim == GX_QUADS:
                for i in range(0, len(verts) - 3, 4):
                    tri_indices.append((i, i + 1, i + 2))
                    tri_indices.append((i, i + 2, i + 3))
            elif prim == GX_TRIANGLESTRIP:
                for i in range(2, len(verts)):
                    if (i & 1) == 0:
                        tri_indices.append((i - 2, i - 1, i))
                    else:
                        tri_indices.append((i - 1, i - 2, i))
            elif prim == GX_TRIANGLEFAN:
                for i in range(2, len(verts)):
                    tri_indices.append((0, i - 1, i))

            for a_i, b_i, c_i in tri_indices:
                uvs = [verts[a_i][0], verts[b_i][0], verts[c_i][0]]
                tri_bones = sorted(set(verts[a_i][1]) | set(verts[b_i][1]) | set(verts[c_i][1]))
                tris.append({"uv": uvs, "bones": tri_bones})
        elif cmd == 0x08:
            pos += 5
        elif cmd == 0x61:
            pos += 4
        elif (cmd & 0xE7) == 0x20:
            pos += 4
        elif cmd == 0x10:
            h = struct.unpack_from(">I", dl_bytes, pos)[0]
            pos += 4 + 4 * ((h >> 16) + 1)
        else:
            raise ValueError(f"unsupported GX display list opcode 0x{cmd:02X} at offset {pos - 1}")
    return tris


def _tri_uv_area2(tri_uv: list[tuple[float, float]]) -> float:
    (u0, v0), (u1, v1), (u2, v2) = tri_uv
    return abs((u1 - u0) * (v2 - v0) - (u2 - u0) * (v1 - v0))


def _bbox_from_uvs(tris: list[dict], width: int, height: int) -> dict | None:
    if not tris:
        return None
    us = [uv[0] * width for t in tris for uv in t["uv"]]
    vs = [uv[1] * height for t in tris for uv in t["uv"]]
    x0, y0, x1, y1 = min(us), min(vs), max(us), max(vs)
    return {
        "x_min": round(x0, 4),
        "y_min": round(y0, 4),
        "x_max": round(x1, 4),
        "y_max": round(y1, 4),
        "x0_px": max(0, min(width - 1, int(math.floor(x0)))),
        "y0_px": max(0, min(height - 1, int(math.floor(y0)))),
        "x1_px": max(0, min(width - 1, int(math.floor(x1)))),
        "y1_px": max(0, min(height - 1, int(math.floor(y1)))),
    }


def _group_uv_islands(tris: list[dict], width: int, height: int) -> list[dict]:
    """Group triangles into UV-connected components (tolerance 0.01 texels)."""
    if not tris:
        return []
    parent = list(range(len(tris)))

    def find(x: int) -> int:
        while parent[x] != x:
            parent[x] = parent[parent[x]]
            x = parent[x]
        return x

    uv_owner: dict[tuple[int, int], int] = {}
    for ti, tri in enumerate(tris):
        for u, v in tri["uv"]:
            key = (round(u * width * 100), round(v * height * 100))
            if key in uv_owner:
                ra, rb = find(ti), find(uv_owner[key])
                if ra != rb:
                    parent[ra] = rb
            else:
                uv_owner[key] = ti

    buckets: dict[int, list[int]] = {}
    for ti in range(len(tris)):
        buckets.setdefault(find(ti), []).append(ti)

    islands = []
    for idx, (_, tri_ids) in enumerate(sorted(buckets.items(), key=lambda kv: -len(kv[1]))):
        sub_tris = [tris[i] for i in tri_ids]
        bones = sorted({b for t in sub_tris for b in t["bones"]})
        islands.append(
            {
                "island_index": idx,
                "triangle_indices": tri_ids,
                "triangle_count": len(sub_tris),
                "bones": bones,
                "bbox_texels": _bbox_from_uvs(sub_tris, width, height),
            }
        )
    return islands


def extract_model_parts(
    dat_path: Path,
    include_hidden: bool = False,
) -> tuple[list[dict], list[Image.Image]]:
    """Parse an HSD archive and extract per-PObj parts with UV triangles and textures."""
    arc = HsdArchive(dat_path.read_bytes())
    if "scene_data" not in arc.publics:
        raise ValueError(f"{dat_path}: missing 'scene_data' public symbol")

    scene = arc.publics["scene_data"]
    models_arr = arc.ptr(scene + 0x00)
    if models_arr is None:
        raise ValueError(f"{dat_path}: scene_data.models is null")
    model0 = arc.ptr(models_arr)
    if model0 is None:
        raise ValueError(f"{dat_path}: scene_data.models[0] is null")
    root_jobj = arc.ptr(model0 + 0x00)
    if root_jobj is None:
        raise ValueError(f"{dat_path}: model0.joint is null")

    # Struct offsets for 64-bit Z64H vs 32-bit GameCube HSD
    j_flags_off = 0x08 if arc.is_64 else 0x04
    j_child_off = 0x10 if arc.is_64 else 0x08
    j_next_off = 0x18 if arc.is_64 else 0x0C
    j_u_off = 0x20 if arc.is_64 else 0x10

    d_next_off = 0x08 if arc.is_64 else 0x04
    d_mobj_off = 0x10 if arc.is_64 else 0x08
    d_pobj_off = 0x18 if arc.is_64 else 0x0C

    m_rmode_off = 0x08 if arc.is_64 else 0x04
    m_tobj_off = 0x10 if arc.is_64 else 0x08
    m_mat_off = 0x18 if arc.is_64 else 0x0C

    t_next_off = 0x08 if arc.is_64 else 0x04
    t_id_off = 0x10 if arc.is_64 else 0x08
    t_src_off = 0x14 if arc.is_64 else 0x0C
    t_rot_off = 0x18 if arc.is_64 else 0x10
    t_sca_off = 0x24 if arc.is_64 else 0x1C
    t_tra_off = 0x30 if arc.is_64 else 0x28
    t_rep_off = 0x44 if arc.is_64 else 0x3C
    t_img_off = 0x58 if arc.is_64 else 0x4C

    im_w_off = 0x08 if arc.is_64 else 0x04
    im_h_off = 0x0A if arc.is_64 else 0x06
    im_fmt_off = 0x0C if arc.is_64 else 0x08

    p_next_off = 0x08 if arc.is_64 else 0x04
    p_verts_off = 0x10 if arc.is_64 else 0x08
    p_flags_off = 0x18 if arc.is_64 else 0x0C
    p_ndisp_off = 0x1A if arc.is_64 else 0x0E
    p_disp_off = 0x20 if arc.is_64 else 0x10

    joints: list[tuple[int, int, str, int, bool, int | None]] = []
    joints_by_off: dict[int, str] = {}

    def walk_joints(j: int | None, hidden_anc: bool) -> None:
        while j is not None:
            idx = len(joints)
            name = arc.cstr(j + 0x00) or arc.off_to_sym.get(j) or f"j{idx}"
            flags = arc.u32(j + j_flags_off)
            is_hidden = hidden_anc or bool(flags & JOBJ_HIDDEN)
            dobj = None if (flags & (JOBJ_PTCL | JOBJ_SPLINE)) else arc.ptr(j + j_u_off)
            joints_by_off[j] = name
            joints.append((idx, j, name, flags, is_hidden, dobj))
            walk_joints(arc.ptr(j + j_child_off), is_hidden)
            j = arc.ptr(j + j_next_off)

    walk_joints(root_jobj, False)

    parts: list[dict] = []
    embedded_images: list[Image.Image] = []
    seen_img_ptrs: set[int] = set()

    for j_idx, _, j_name, _, is_hidden, dobj in joints:
        if is_hidden and not include_hidden:
            continue
        di = 0
        cd = dobj
        while cd is not None:
            mobj = arc.ptr(cd + d_mobj_off)
            rmode = arc.u32(mobj + m_rmode_off) if mobj is not None else 0
            mat_off = arc.ptr(mobj + m_mat_off) if mobj is not None else None
            mat_info = None
            if mat_off is not None:
                mat_info = {
                    "ambient": list(arc.data[mat_off : mat_off + 4]),
                    "diffuse": list(arc.data[mat_off + 4 : mat_off + 8]),
                    "specular": list(arc.data[mat_off + 8 : mat_off + 12]),
                    "alpha": round(arc.f32(mat_off + 12), 4),
                    "shininess": round(arc.f32(mat_off + 16), 3),
                }

            tobj_off = arc.ptr(mobj + m_tobj_off) if mobj is not None else None
            tobj_info = None
            tex_info = None
            if tobj_off is not None:
                tobj_info = {
                    "id": arc.u32(tobj_off + t_id_off),
                    "src": arc.u32(tobj_off + t_src_off),
                    "rotate": [arc.f32(tobj_off + t_rot_off + k * 4) for k in range(3)],
                    "scale": [arc.f32(tobj_off + t_sca_off + k * 4) for k in range(3)],
                    "translate": [arc.f32(tobj_off + t_tra_off + k * 4) for k in range(3)],
                    "repeat_s": arc.u8(tobj_off + t_rep_off),
                    "repeat_t": arc.u8(tobj_off + t_rep_off + 1),
                }
                im_off = arc.ptr(tobj_off + t_img_off)
                if im_off is not None:
                    iptr = arc.ptr(im_off + 0x00)
                    iw = arc.u16(im_off + im_w_off)
                    ih = arc.u16(im_off + im_h_off)
                    ifmt = arc.u32(im_off + im_fmt_off)
                    fp = None
                    if iptr is not None and ifmt == GX_TF_CMPR and (iw, ih) == (512, 512):
                        block = arc.data[iptr : iptr + 512 * 512 // 2]
                        if len(block) == 512 * 512 // 2:
                            fp = fnv1a64(block)
                            if iptr not in seen_img_ptrs:
                                seen_img_ptrs.add(iptr)
                                embedded_images.append(decode_cmpr_bytes(block, iw, ih))
                    tex_info = {
                        "image_offset": iptr,
                        "width": iw,
                        "height": ih,
                        "format": ifmt,
                        "cmpr_fnv1a64": fp,
                    }

            atlas_w = tex_info["width"] if tex_info and tex_info["width"] > 0 else 512
            atlas_h = tex_info["height"] if tex_info and tex_info["height"] > 0 else 512

            cp = arc.ptr(cd + d_pobj_off)
            pi = 0
            while cp is not None:
                vdesc = arc.ptr(cp + p_verts_off)
                pflags = arc.u16(cp + p_flags_off)
                ndisp = arc.u16(cp + p_ndisp_off)
                disp_off = arc.ptr(cp + p_disp_off)

                tris: list[dict] = []
                if vdesc is not None and disp_off is not None and ndisp > 0:
                    attrs = _parse_vtx_desc(arc, vdesc)
                    env_slots = _read_envelope_slots(arc, cp, pflags, j_name, joints_by_off)
                    dl_bytes = arc.data[disp_off : disp_off + ndisp * 32]
                    tris = _decode_display_list(arc, dl_bytes, attrs, env_slots, tobj_info)

                nondeg = sum(1 for t in tris if _tri_uv_area2(t["uv"]) > 1e-10)
                part_idx = len(parts)
                part_name = f"j{j_idx}_d{di}_p{pi}"
                bones = sorted({b for t in tris for b in t["bones"]})
                islands = _group_uv_islands(tris, atlas_w, atlas_h)
                parts.append(
                    {
                        "index": part_idx,
                        "name": part_name,
                        "joint_index": j_idx,
                        "joint_name": j_name,
                        "dobj_index": di,
                        "pobj_index": pi,
                        "rendermode": f"0x{rmode:08x}",
                        "xlu": bool(rmode & RENDER_XLU) or (
                            mat_info is not None and mat_info["alpha"] < 0.999
                        ),
                        "material": mat_info,
                        "texture": tex_info,
                        "bones": bones,
                        "triangle_count": len(tris),
                        "nondegenerate_triangle_count": nondeg,
                        "bbox_texels": _bbox_from_uvs(tris, atlas_w, atlas_h),
                        "islands": islands,
                        "triangles": tris,
                        "mask_file": f"part_{part_idx}.png",
                    }
                )
                cp = arc.ptr(cp + p_next_off)
                pi += 1
            cd = arc.ptr(cd + d_next_off)
            di += 1

    return parts, embedded_images


def rasterize_triangles(
    tris_uv: list[list[tuple[float, float]]],
    width: int = 512,
    height: int = 512,
) -> Image.Image:
    """Rasterize normalized [0..1] UV triangles into an 8-bit 'L' mask at texel centers."""
    buf = bytearray(width * height)
    for tri in tris_uv:
        x0, y0 = tri[0][0] * width, tri[0][1] * height
        x1, y1 = tri[1][0] * width, tri[1][1] * height
        x2, y2 = tri[2][0] * width, tri[2][1] * height
        den = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2)
        if abs(den) < 1e-12:
            continue
        min_x = max(0, int(math.floor(min(x0, x1, x2))))
        max_x = min(width - 1, int(math.ceil(max(x0, x1, x2))))
        min_y = max(0, int(math.floor(min(y0, y1, y2))))
        max_y = min(height - 1, int(math.ceil(max(y0, y1, y2))))
        for y in range(min_y, max_y + 1):
            py = y + 0.5
            row_off = y * width
            for x in range(min_x, max_x + 1):
                px = x + 0.5
                w0 = ((y1 - y2) * (px - x2) + (x2 - x1) * (py - y2)) / den
                w1 = ((y2 - y0) * (px - x2) + (x0 - x2) * (py - y2)) / den
                w2 = 1.0 - w0 - w1
                if w0 >= -1e-6 and w1 >= -1e-6 and w2 >= -1e-6:
                    buf[row_off + x] = 255
    return Image.frombytes("L", (width, height), bytes(buf))


def dilate_mask(mask: Image.Image, radius: int = 1) -> Image.Image:
    """Apply 8-connected morphological dilation by `radius` texels."""
    if radius <= 0:
        return mask.copy()
    return mask.filter(ImageFilter.MaxFilter(2 * radius + 1))


def render_wireframe(
    parts: list[dict],
    base_img: Image.Image,
    width: int = 512,
    height: int = 512,
) -> Image.Image:
    """Draw per-part UV triangle edges onto base.png in distinct colors."""
    canvas = base_img.convert("RGB").resize((width, height), Image.Resampling.NEAREST)
    draw = ImageDraw.Draw(canvas)
    for part in parts:
        color = PART_PALETTE[part["index"] % len(PART_PALETTE)]
        for tri in part["triangles"]:
            if _tri_uv_area2(tri["uv"]) <= 1e-10:
                continue
            pts = [(uv[0] * width, uv[1] * height) for uv in tri["uv"]]
            draw.line([pts[0], pts[1], pts[2], pts[0]], fill=color, width=1)
    return canvas


def _b02_reference_mask(width: int = 512, height: int = 512) -> Image.Image:
    """Rasterize the verified b02 visor trapezoid from paint.c / geom.frag."""
    (y_min, y_max, t_min, t_max), (x_l0, x_l1, x_r0, x_r1) = B02_VISOR_UV
    buf = bytearray(width * height)
    for y in range(height):
        py = y + 0.5
        if y_min <= py <= y_max:
            t = max(0.0, min(1.0, (py - t_min) / (t_max - t_min)))
            x_lo = (x_l0 + (x_l1 - x_l0) * t) - 0.25
            x_hi = (x_r0 + (x_r1 - x_r0) * t) + 0.25
            row_off = y * width
            for x in range(width):
                px = x + 0.5
                if x_lo <= px <= x_hi:
                    buf[row_off + x] = 255
    return Image.frombytes("L", (width, height), bytes(buf))


def mask_iou(mask_a: Image.Image, mask_b: Image.Image) -> tuple[int, int, float]:
    """Compute (intersection, union, IoU) between two 8-bit masks."""
    ba = mask_a.tobytes()
    bb = mask_b.tobytes()
    inter = sum(1 for a, b in zip(ba, bb) if a and b)
    union = sum(1 for a, b in zip(ba, bb) if a or b)
    return inter, union, (inter / union if union else 0.0)


def validate_b02_visor(raw_mask: Image.Image, dilated_mask: Image.Image) -> dict:
    """Compare exported b02 visor mask against paint.c visor_uv_table trapezoid."""
    ref = _b02_reference_mask(*raw_mask.size)
    raw_inter, raw_union, raw_iou = mask_iou(raw_mask, ref)
    dil_inter, dil_union, dil_iou = mask_iou(dilated_mask, ref)
    ref_count = sum(1 for v in ref.tobytes() if v)
    return {
        "ref_texels": ref_count,
        "raw_texels": sum(1 for v in raw_mask.tobytes() if v),
        "dilated_texels": sum(1 for v in dilated_mask.tobytes() if v),
        "raw_intersection": raw_inter,
        "raw_union": raw_union,
        "raw_iou": round(raw_iou, 6),
        "dilated_intersection": dil_inter,
        "dilated_union": dil_union,
        "dilated_iou": round(dil_iou, 6),
        "dilated_recall": round(dil_inter / ref_count, 6) if ref_count else 0.0,
    }


def _is_head_bone(bone: str) -> bool:
    low = bone.lower()
    return "head" in low or "cap" in low or "scope" in low


def select_visor_triangles(
    model: str,
    parts: list[dict],
    atlases: list[Image.Image],
    width: int = 512,
    height: int = 512,
) -> tuple[list[list[tuple[float, float]]], dict]:
    """Heuristic visor/lens selector:
    1) Separate translucent (RENDER_XLU / alpha < 1) parts if present.
    2) Otherwise, score head-bone UV islands on CMPR atlases by HSV S*V * max(V).
    3) Fallback for synthetic/untextured fixtures: overlap with known visor_uv_table.
    """
    xlu_parts = [p for p in parts if p["xlu"] and p["nondegenerate_triangle_count"] > 0]
    if xlu_parts:
        head_xlu = [p for p in xlu_parts if any(_is_head_bone(b) for b in p["bones"])]
        chosen = head_xlu or xlu_parts
        tris = [t["uv"] for p in chosen for t in p["triangles"]]
        return tris, {
            "method": "translucent_part",
            "parts_used": [p["name"] for p in chosen],
            "islands": [],
        }

    if atlases:
        scored: list[tuple[float, dict, dict, Image.Image, int, float]] = []
        for part in parts:
            for isl in part["islands"]:
                bones = isl["bones"]
                if not bones or not all(_is_head_bone(b) for b in bones):
                    continue
                isl_tris = [part["triangles"][i]["uv"] for i in isl["triangle_indices"]]
                mask = rasterize_triangles(isl_tris, width, height)
                coords = [
                    (idx % width, idx // width)
                    for idx, val in enumerate(mask.tobytes())
                    if val
                ]
                if len(coords) < 15:
                    continue
                atlas_scores = []
                max_outliers = 0.0
                for aim in atlases:
                    rgb = aim.convert("RGB")
                    svs = []
                    sat_hues = []
                    for x, y in coords:
                        r, g, b = rgb.getpixel((x, y))
                        h, s, v = colorsys.rgb_to_hsv(r / 255.0, g / 255.0, b / 255.0)
                        svs.append((s, v))
                        if s > 0.35 and v > 0.20:
                            sat_hues.append(h)
                    bright_s = sum(s * v for s, v in svs) / len(svs)
                    max_v = max(v for _, v in svs)
                    atlas_scores.append(bright_s * max_v)
                    if sat_hues:
                        cx = sum(math.cos(2.0 * math.pi * h) for h in sat_hues) / len(sat_hues)
                        cy = sum(math.sin(2.0 * math.pi * h) for h in sat_hues) / len(sat_hues)
                        dom_h = (math.atan2(cy, cx) / (2.0 * math.pi)) % 1.0
                        out_frac = sum(
                            1
                            for h in sat_hues
                            if min(abs(h - dom_h), 1.0 - abs(h - dom_h)) > 0.15
                        ) / len(sat_hues)
                        max_outliers = max(max_outliers, out_frac)
                score = sum(atlas_scores) / len(atlas_scores)
                scored.append((score, part, isl, mask, len(coords), max_outliers))

        if scored:
            scored.sort(key=lambda item: item[0], reverse=True)
            best_score, best_part, best_isl, _, _, _ = scored[0]
            if best_score >= 0.20:
                selected = [
                    item
                    for item in scored
                    if item[1]["joint_index"] == best_part["joint_index"]
                    and item[1]["dobj_index"] == best_part["dobj_index"]
                    and item[0] >= best_score * 0.85
                ]
                group_raw_px = sum(item[4] for item in selected)
                group_max_outliers = max(item[5] for item in selected)
                islands_meta = [
                    {
                        "part": p["name"],
                        "island_index": isl["island_index"],
                        "score": round(sc, 4),
                        "raw_px": raw_px,
                        "max_hue_outliers": round(out_f, 4),
                        "triangle_count": isl["triangle_count"],
                        "bones": isl["bones"],
                        "bbox_texels": isl["bbox_texels"],
                    }
                    for sc, p, isl, _, raw_px, out_f in selected
                ]
                if group_max_outliers > 0.05 or group_raw_px > 2048:
                    reasons = []
                    if group_max_outliers > 0.05:
                        reasons.append(f"mixed_hue_outliers={group_max_outliers:.4f}>0.05")
                    if group_raw_px > 2048:
                        reasons.append(f"oversized_raw_px={group_raw_px}>2048")
                    return [], {
                        "method": "rejected_mixed_or_oversized",
                        "parts_used": sorted({p["name"] for _, p, _, _, _, _ in selected}),
                        "reason": ", ".join(reasons),
                        "max_hue_outliers": round(group_max_outliers, 4),
                        "candidate_raw_px": group_raw_px,
                        "islands": islands_meta,
                    }
                tris = [
                    part["triangles"][i]["uv"]
                    for _, part, isl, _, _, _ in selected
                    for i in isl["triangle_indices"]
                ]
                return tris, {
                    "method": "head_island_hsv",
                    "parts_used": sorted({p["name"] for _, p, _, _, _, _ in selected}),
                    "islands": islands_meta,
                }

    if model == "b02":
        (y_min, y_max, _, _), (x_l0, x_l1, x_r0, x_r1) = B02_VISOR_UV
        x_lo, x_hi = min(x_l0, x_l1) - 1.0, max(x_r0, x_r1) + 1.0
        matched = []
        for p in parts:
            for t in p["triangles"]:
                if _tri_uv_area2(t["uv"]) <= 1e-10:
                    continue
                if all(
                    x_lo <= uv[0] * width <= x_hi and y_min - 1.0 <= uv[1] * height <= y_max + 1.0
                    for uv in t["uv"]
                ):
                    matched.append(t["uv"])
        if matched:
            return matched, {
                "method": "visor_uv_table_fallback",
                "parts_used": [],
                "islands": [],
            }

    return [], {"method": "none", "parts_used": [], "islands": []}


def resolve_dat_path(data_root: Path, model: str) -> Path:
    for rel in (
        Path("zoid") / f"{model}.dat",
        Path("zoid") / "HG" / f"{model}.dat",
        Path("zoid") / "low" / f"{model}.dat",
    ):
        cand = data_root / rel
        if cand.is_file():
            return cand
    raise FileNotFoundError(f"model '{model}' .dat not found under {data_root / 'zoid'}")


def load_atlases(data_root: Path, model: str, embedded: list[Image.Image]) -> list[Image.Image]:
    atlases: list[Image.Image] = []
    tex_dir = data_root / "zoid" / "all_tex"
    if tex_dir.is_dir():
        pat = re.compile(rf"^{re.escape(model)}_[a-z]\.tpl$", re.IGNORECASE)
        for p in sorted(tex_dir.iterdir()):
            if pat.match(p.name):
                atlases.append(decode_tpl(p))
    if not atlases:
        atlases.extend(embedded)
    return atlases


def load_base_image(
    model: str,
    paint_dir: Path | None,
    atlases: list[Image.Image],
    width: int = 512,
    height: int = 512,
) -> Image.Image:
    if paint_dir is not None:
        cand = paint_dir / model / "base.png"
        if cand.is_file():
            return Image.open(cand).convert("RGB")
    if atlases:
        return atlases[0].convert("L").convert("RGB")
    return Image.new("RGB", (width, height), (32, 32, 32))


def validate_paths(data_root: Path, out_dir: Path, repo_root: Path) -> None:
    data_res = data_root.resolve()
    out_res = out_dir.resolve()
    parent_protected = [(repo_root.parent / name).resolve() for name in PROTECTED_DIR_NAMES]

    for prot in parent_protected:
        if data_res == prot or data_res.is_relative_to(prot):
            raise ValueError(f"--data must point to a copy, never the real folder: {data_res}")
        if out_res == prot or out_res.is_relative_to(prot):
            raise ValueError(f"--out cannot write into protected folder: {out_res}")

    if any(data_res.glob("*.TEA*")):
        raise ValueError(f"--data looks like a save directory: {data_res}")

    if out_res == data_res or out_res.is_relative_to(data_res):
        raise ValueError(f"--out cannot be inside --data: {out_res}")

    for src_sub in ("src", "include", "tools", "port/src", "port/shaders", "port/ui", "port/launcher"):
        p = (repo_root / src_sub).resolve()
        if out_res == p or out_res.is_relative_to(p):
            raise ValueError(f"--out cannot write inside repository source tree: {out_res}")


def export_model(
    model: str,
    data_root: Path,
    out_dir: Path,
    paint_dir: Path | None = None,
    auto_visor: bool = False,
    dilate: int = 1,
    include_hidden: bool = False,
    repo_root: Path | None = None,
) -> dict:
    model_norm = model.lower()
    if not re.fullmatch(r"[a-z0-9_]+", model_norm):
        raise ValueError(f"invalid model stem: {model!r}")
    if repo_root is None:
        repo_root = Path(__file__).resolve().parents[3]
    validate_paths(data_root, out_dir, repo_root)

    dat_path = resolve_dat_path(data_root, model_norm)
    parts, embedded = extract_model_parts(dat_path, include_hidden=include_hidden)
    atlases = load_atlases(data_root, model_norm, embedded)
    base_img = load_base_image(model_norm, paint_dir, atlases)

    out_dir.mkdir(parents=True, exist_ok=True)
    for part in parts:
        raw_mask = rasterize_triangles([t["uv"] for t in part["triangles"]])
        mask = dilate_mask(raw_mask, dilate)
        mask.save(out_dir / part["mask_file"])

    wire_img = render_wireframe(parts, base_img)
    wire_img.save(out_dir / "uv_wire.png")

    visor_info = None
    if auto_visor:
        visor_tris, visor_meta = select_visor_triangles(model_norm, parts, atlases)
        visor_path = out_dir / "visor.png"
        if visor_tris:
            visor_raw = rasterize_triangles(visor_tris)
            visor_dil = dilate_mask(visor_raw, dilate)
            visor_dil.save(visor_path)
            visor_info = {
                **visor_meta,
                "triangle_count": len(visor_tris),
                "texel_count_raw": sum(1 for v in visor_raw.tobytes() if v),
                "texel_count_dilated": sum(1 for v in visor_dil.tobytes() if v),
                "bbox_texels": _bbox_from_uvs([{"uv": uv} for uv in visor_tris], 512, 512),
                "mask_file": "visor.png",
            }
            if model_norm == "b02":
                visor_info["b02_validation"] = validate_b02_visor(visor_raw, visor_dil)
        else:
            if visor_path.exists():
                visor_path.unlink()
            visor_info = {
                **visor_meta,
                "triangle_count": 0,
                "texel_count_raw": 0,
                "texel_count_dilated": 0,
                "bbox_texels": None,
                "mask_file": None,
            }

    manifest_parts = []
    for part in parts:
        manifest_parts.append(
            {
                "index": part["index"],
                "name": part["name"],
                "joint_index": part["joint_index"],
                "joint_name": part["joint_name"],
                "dobj_index": part["dobj_index"],
                "pobj_index": part["pobj_index"],
                "rendermode": part["rendermode"],
                "xlu": part["xlu"],
                "material": part["material"],
                "texture": part["texture"],
                "bones": part["bones"],
                "triangle_count": part["triangle_count"],
                "nondegenerate_triangle_count": part["nondegenerate_triangle_count"],
                "bbox_texels": part["bbox_texels"],
                "mask_file": part["mask_file"],
                "islands": [
                    {
                        "island_index": isl["island_index"],
                        "triangle_count": isl["triangle_count"],
                        "bones": isl["bones"],
                        "bbox_texels": isl["bbox_texels"],
                    }
                    for isl in part["islands"]
                ],
                "triangles_uv": [
                    [[round(u, 6), round(v, 6)] for u, v in t["uv"]]
                    for t in part["triangles"]
                ],
            }
        )

    manifest = {
        "version": 1,
        "model": model_norm,
        "archive": str(dat_path),
        "atlas_size": [512, 512],
        "dilate_texels": dilate,
        "part_count": len(parts),
        "total_triangles": sum(p["triangle_count"] for p in parts),
        "total_nondegenerate_triangles": sum(p["nondegenerate_triangle_count"] for p in parts),
        "parts": manifest_parts,
    }
    if visor_info is not None:
        manifest["visor"] = visor_info

    (out_dir / "parts.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    return manifest


def main() -> None:
    repo_root = Path(__file__).resolve().parents[3]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("model", help="model stem, e.g. b02, a03, a08")
    parser.add_argument("--data", type=Path, required=True, help="copied data directory (never real game/save dir)")
    parser.add_argument("--out", type=Path, help="output directory (default: port-work/uvmask/<model>/)")
    parser.add_argument(
        "--paint-dir",
        type=Path,
        default=repo_root / "build-rel" / "paint",
        help="read-only paint cache root containing <model>/base.png",
    )
    parser.add_argument("--auto-visor", action="store_true", help="detect visor/lens and emit visor.png")
    parser.add_argument("--dilate", type=int, default=1, help="dilation radius in texels (default: 1)")
    parser.add_argument("--include-hidden", action="store_true", help="include JOBJ_HIDDEN joints")
    args = parser.parse_args()

    out_dir = args.out or (Path("port-work") / "uvmask" / args.model.lower())
    manifest = export_model(
        model=args.model,
        data_root=args.data,
        out_dir=out_dir,
        paint_dir=args.paint_dir,
        auto_visor=args.auto_visor,
        dilate=args.dilate,
        include_hidden=args.include_hidden,
        repo_root=repo_root,
    )
    print(
        f"{manifest['model']}: parts={manifest['part_count']} "
        f"tris={manifest['total_triangles']} (nondeg={manifest['total_nondegenerate_triangles']}) "
        f"out={out_dir}"
    )
    if "visor" in manifest:
        v = manifest["visor"]
        if v.get("mask_file") is None:
            print(
                f"  visor: REJECTED/NONE method={v['method']} parts={v['parts_used']} "
                f"reason={v.get('reason', 'no candidate')} (visor.png not written)"
            )
        else:
            print(
                f"  visor: method={v['method']} parts={v['parts_used']} "
                f"tris={v['triangle_count']} raw_px={v['texel_count_raw']} "
                f"dilated_px={v['texel_count_dilated']} bbox={v['bbox_texels']}"
            )
        if "b02_validation" in v:
            bv = v["b02_validation"]
            print(
                f"  b02 IoU vs visor_uv_table: raw_iou={bv['raw_iou']:.4f} "
                f"({bv['raw_intersection']}/{bv['raw_union']}) "
                f"dilated_iou={bv['dilated_iou']:.4f} "
                f"({bv['dilated_intersection']}/{bv['dilated_union']}) "
                f"recall={bv['dilated_recall']:.4f}"
            )


if __name__ == "__main__":
    main()
