"""Bake VS III contact materials from extracted Z64H stage meshes.

Run python -I tools/port/bake_stage_surfaces.py --vs3 ../data-vs3 --vs1 ../data-vs1
from the repo root. Only contact labels go into the game. Requires NumPy and Pillow.
"""
import argparse
import functools
import math
from pathlib import Path
import struct
import sys
import zlib

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent / "uvmask"))
import export_uv as uv

ROAD, SAND, SOIL, SNOW, ROCK, GRASS, METAL = range(7)
# Background when the visible floor is one material or outside the playfield.
# The optional VS I scenes keep their original IDs offset by 110.
BACKGROUNDS = {
    SOIL: [1, 2, 4, 6, 7, 10, 11, 12, 13, 16, 19, 27, 28, 29, 36, 39, 53, 55, 75, 76, 78,
           111, 112, 114, 116, 117, 120, 121, 122, 123],
    SAND: [5, 20, 21, 26, 56, 59, 61, 64, 68, 69, 79, 115, 126],
    ROCK: [3, 8, 9, 17, 18, 22, 23, 24, 25, 50, 51, 94, 113, 118, 119, 127, 128],
    GRASS: [14, 15, 124, 125, 130],
    SNOW: [71, 72],
    METAL: [30, 31, 32, 33, 34, 35, 37, 38, *range(40, 50), 54, 57, 58, 60, 65,
            66, 67, 70, 73, 74, 77, 80, 81, 82, 83, 84, 92, 93, 97, 99],
    ROAD: [0, 52, 62, 63, 90, 91, 95, 96, 98, 110, 129],
}
BASE = {n: kind for kind, stages in BACKGROUNDS.items() for n in stages}
# Identical floor textures recur across stages and lighting variants.
EARTH = {0x27239de1, 0xe898fdb0, 0x60e41a34, 0xdd0ca4cd, 0xbd773334, 0x2763d1ad, 0x56e928f9}
ROCK_FACE = {0x4a213de0, 0x55c0ff7f, 0x770dd414, 0x6bde6401}
CITY = {0xe59cb145, 0x65708958, 0xa0e35dfd, 0xdb887cd7, 0x2bca2eab}
DECAL = {0x63bea0fc, 0x7f6f7a08, 0x2ae853f8, 0xe81a75cd}
# A cell is four world units. Consecutive equal cells and entire equal
# scanlines are shared, including across imported or alternate sky variants.
CELL = 4
SIZE = 1024


def parts(arc, joint):
    """Static stage chunks use local SRT. Skip shadows and untextured props."""
    while joint is not None:
        draw = arc.ptr(joint + 32)
        while draw is not None:
            material = arc.ptr(draw + 16)
            texture = arc.ptr(material + 16) if material else None
            layers = []
            while texture is not None:
                image = arc.ptr(texture + 88)
                if image and arc.u32(image + 12) == 14:
                    w, h = arc.u16(image + 8), arc.u16(image + 10)
                    data = arc.ptr(image)
                    if data is not None:
                        blob = arc.data[data:data + w*h//2]
                        layers.append((zlib.crc32(blob), w, h, blob, arc.u32(texture+20)-4))
                texture = arc.ptr(texture + 8)
            poly = arc.ptr(draw + 24)
            while layers and poly is not None:
                yield joint, layers, poly
                poly = arc.ptr(poly + 8)
            draw = arc.ptr(draw + 8)
        yield from parts(arc, arc.ptr(joint + 16))
        joint = arc.ptr(joint + 24)


def indices(arc, poly, attrs):
    """Stage display lists have indexed attributes and no skinning."""
    assert all(t in (2, 3) for _, t, *_ in attrs)
    dtype = np.dtype([(str(x), '>u2' if t == 3 else 'u1') for x, t, *_ in attrs])
    pos = arc.ptr(poly + 32)
    end = pos + arc.u16(poly + 26)*32
    while pos < end:
        cmd = arc.data[pos]
        pos += 1
        if cmd in (0, 72):
            continue
        count = int.from_bytes(arc.data[pos:pos+2], 'big')
        pos += 2
        buf = np.frombuffer(arc.data, dtype, count, pos)
        pos += count*dtype.itemsize
        prim = cmd & 248
        if prim == 0x98:
            ix = np.arange(count-2)[:, None] + np.arange(3)
        elif prim == 0x90:
            ix = np.arange(count).reshape(-1, 3)
        elif prim == 0xa0:
            ix = np.stack([np.zeros(count-2, int), np.arange(1, count-1), np.arange(2, count)], 1)
        elif prim == 0x80:
            ix = (np.arange(0, count, 4)[:, None] + [0, 1, 2, 0, 2, 3]).reshape(-1, 3)
        else:
            raise ValueError(f"unsupported GX command {cmd:#x}")
        yield buf[ix]


def triangles(arc, joint, poly, layer):
    attrs = uv._parse_vtx_desc(arc, arc.ptr(poly + 16))
    ids = np.concatenate(list(indices(arc, poly, attrs)))

    def read(attr, dims):
        _, _, _, fmt, _, stride, offset = next(a for a in attrs if a[0] == attr)
        assert fmt == 4
        index = ids[str(attr)]
        values = np.ndarray((int(index.max())+1, dims), '>f4', arc.data, offset, (stride, 4))
        return values[index].astype(float)

    xyz = read(9, 3)
    rx, ry, rz, sx, sy, sz, x, y, z = struct.unpack_from('<9f', arc.data, joint+40)
    xyz *= [sx, sy, sz]
    for u, v, angle in [(1, 2, rx), (2, 0, ry), (0, 1, rz)]:
        if angle:
            c, s = math.cos(angle), math.sin(angle)
            xyz[:, :, [u, v]] = xyz[:, :, [u, v]] @ np.array([[c, s], [-s, c]])
    xyz += [x, y, z]
    norm = np.cross(xyz[:, 1]-xyz[:, 0], xyz[:, 2]-xyz[:, 0])
    valid = np.abs(norm[:, 1]) > np.maximum(0.02, 0.38*np.linalg.norm(norm, axis=1))
    coords = read(13+layer, 2)[valid] if layer is not None else [None]*int(valid.sum())
    return zip(xyz[valid], coords)


@functools.cache
def pixels(w, h, data):
    return np.asarray(uv.decode_cmpr_bytes(data, w, h), dtype=np.int16)


def paint(grid, tri, coords, texture, kind):
    # Sample the actual UV at the contact, not the average colour of an atlas.
    points = tri[:, [0, 2]]/CELL + (SIZE/2 - 0.5)
    left, top = np.maximum(np.ceil(points.min(0)).astype(int), 0)
    right, bottom = np.minimum(np.floor(points.max(0)).astype(int), SIZE-1)
    if right < left or bottom < top:
        return
    z, x = np.ogrid[top:bottom+1, left:right+1]
    x = x - points[0, 0]
    z = z - points[0, 1]
    (ax, az), (bx, bz) = points[1:] - points[0]
    det = ax*bz - az*bx
    a, b = (x*bz-z*bx)/det, (z*ax-x*az)/det
    inside = (a >= -1e-6) & (b >= -1e-6) & (a+b <= 1.000001)
    dest = grid[top:bottom+1, left:right+1]
    if coords is None:
        dest[inside] = kind
        return
    crc, w, h, data, _ = texture
    st = coords[0] + a[inside, None]*(coords[1]-coords[0]) + b[inside, None]*(coords[2]-coords[0])
    u, v = np.floor(st * [w, h]).astype(int).T
    r, g, blue, alpha = pixels(w, h, data)[v % h, u % w].T
    if crc in CITY:
        kind = np.where((g > r+8) & (g > blue+9), GRASS, ROAD)
    dest[inside] = np.where(alpha > 0, kind, dest[inside])


def bake(path, base):
    arc = uv.HsdArchive(path.read_bytes())
    root = arc.ptr(arc.ptr(arc.ptr(arc.publics['scene_data'])))
    grid = np.full((SIZE, SIZE), base, np.uint8)
    if base in (METAL, ROAD, ROCK):
        return grid
    chunks = []
    for joint, layers, poly in parts(arc, root):
        first = layers[0][0]
        sample = None
        if first in ROCK_FACE:
            kind, priority = ROCK, 1
        elif layers[-1][0] in DECAL:
            sample, kind, priority = layers[-1], ROAD, 2
        elif first in EARTH or first == 0x562c9934:
            continue
        elif first == 0xed85f525:
            kind, priority = METAL, 3
        elif first in CITY:
            sample, kind, priority = layers[0], ROAD, 4
        else:
            kind, priority = ROAD, 3
        chunks.append((priority, joint, poly, sample, kind))
    for _, joint, poly, sample, kind in sorted(chunks, key=lambda c: c[0]):
        for tri, coords in triangles(arc, joint, poly, sample[-1] if sample else None):
            paint(grid, tri, coords, sample, kind)
    return grid


def encode(grid, spans, cache):
    rows = []
    for end, row in enumerate(grid, 1):
        key = row.tobytes()
        if key not in cache:
            edges = np.r_[np.flatnonzero(row[1:] != row[:-1])+1, SIZE]
            cache[key] = len(spans)
            spans.extend((int(x) << 3) | int(row[x-1]) for x in edges)
        offset = cache[key]
        if rows and rows[-1][1] == offset:
            rows.pop()
        rows.append((end, offset))
    return tuple(rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--vs3', type=Path, required=True)
    parser.add_argument('--vs1', type=Path, required=True)
    parser.add_argument('--preview', type=Path)
    parser.add_argument('--output', type=Path, default=Path('port/game/stage_surfaces.inc'))
    args = parser.parse_args()
    paths = {int(p.stem[2:])+offset: p for root, offset in [(args.vs3, 0), (args.vs1, 110)]
             for p in (root/'stage').glob('st[0-9][0-9].dat') if p.with_suffix('.xb').exists()}
    if paths.keys() != BASE.keys():
        raise ValueError(f'Unexpected stage set: {sorted(paths.keys() ^ BASE.keys())}')
    spans, cache, groups, lines = [], {}, {}, []
    entries, mixed = [], []
    for stage, path in sorted(paths.items()):
        grid = bake(path, BASE[stage])
        rows = encode(grid, spans, cache)
        if rows not in groups:
            groups[rows] = len(lines)
            lines.extend(rows)
        if len(rows) > 1:
            mixed.append(stage)
        entries.append(f'    [{stage}] = {{{groups[rows]}, {len(rows)}, {BASE[stage]}}},')
        if args.preview:
            palette = np.array([[100,110,125],[251,194,96],[137,88,42],[235,251,255],
                                [75,48,48],[74,160,63],[50,76,103]], np.uint8)
            Image.fromarray(palette[grid]).resize((320,320)).save(args.preview/f'{stage}.png')
    assert len(spans) < 65536 and len(lines) < 65536
    out = ['/* Generated by tools/port/bake_stage_surfaces.py. Contact labels only. */',
           f'enum {{ SURFACE_CELL = {CELL}, SURFACE_SIZE = {SIZE} }};',
           'static const unsigned short surface_spans[] = {']
    for i in range(0, len(spans), 16):
        out.append('    ' + ','.join(map(str, spans[i:i+16])) + ',')
    out.extend(['};', 'static const SurfaceRow surface_rows[] = {'])
    for i in range(0, len(lines), 8):
        out.append('    ' + ','.join('{%d,%d}' % row for row in lines[i:i+8]) + ',')
    out.extend(['};', 'static const SurfaceMap surface_maps[] = {', *entries, '};'])
    args.output.write_text('\n'.join(out)+'\n', encoding='ascii')
    print(len(entries), 'stages,', len(lines), 'rows,', len(spans), 'spans, mixed:', mixed)


if __name__ == '__main__':
    main()
