"""Report installed VS III collision coverage independently of camera or radar range."""
import argparse
import csv
from pathlib import Path
import struct


def inspect(path):
    b = path.read_bytes()
    p, v, m, n, x, z = struct.unpack_from("<6H", b, 32)
    sx, sz, dx, dz = struct.unpack_from("<4f", b, 48)
    poly, vertices, materials, normals, grid, lists, entries = struct.unpack_from("<7I", b, 64)
    if not (v and x and z and dx > 0 and dz > 0 and vertices+v*12 <= len(b)
            and poly+p*32 <= len(b) and grid+x*z*4 <= len(b)):
        raise ValueError(f"Invalid VS III collision header in {path}")
    points = list(struct.iter_unpack("<fff", b[vertices:vertices+v*12]))
    xs, ys, zs = zip(*points)
    width, depth = x*dx, z*dz
    w, d = max(xs)-min(xs), max(zs)-min(zs)
    return dict(geometry_width=w, geometry_depth=d, geometry_bbox_area=w*d,
                geometry_outside_materials=min(min(xs),min(zs)) < -2048 or max(max(xs),max(zs)) >= 2048,
                stage=path.stem, width=width, depth=depth, area=width*depth,
                x0=sx, x1=sx+width, z0=sz, z1=sz+depth, cells_x=x, cells_z=z,
                cell_width=dx, cell_depth=dz, polygons=p, vertices=v,
                min_x=min(xs), max_x=max(xs), min_z=min(zs), max_z=max(zs),
                min_y=min(ys), max_y=max(ys), bytes=len(b),
                beyond_material_grid=min(sx,sz)<-2048 or max(sx+width,sz+depth)>2048)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("data", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    rows = [inspect(path) for path in sorted((args.data/"stage").glob("st*.xb"))]
    if not rows:
        parser.error("No stage/st*.xb found")
    with args.output.open("w", newline="", encoding="utf-8") as file:
        writer = csv.DictWriter(file, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(sorted(rows, key=lambda r: -r["area"]))
    print(len(rows), "stages,", sum(r["beyond_material_grid"] for r in rows), "exceed material grid")
    for key in ("geometry_bbox_area", "geometry_width", "geometry_depth", "area", "width", "depth", "polygons", "vertices", "cells_x", "cells_z"):
        r = max(rows,key=lambda row:row[key])
        print(key, r["stage"], r[key])
