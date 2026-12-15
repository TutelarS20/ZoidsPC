"""Validate an E2 output set without starting the game; --fixture checks offline test values."""
import argparse
import json
import math
import os
import re
import subprocess
import tempfile
from pathlib import Path


def check(path, fixture=False):
    skeleton = json.loads(path.read_text())
    stem = path.with_suffix("") if path.suffix == ".json" else path
    skin = json.loads(Path(str(stem) + ".skin.json").read_text())
    vertices, normals, uvs, faces, objects, groups = [], [], [], [], [], []
    for line in Path(str(stem) + ".obj").read_text().splitlines():
        fields = line.split()
        if not fields or fields[0] == "#":
            continue
        kind, values = fields[0], fields[1:]
        if kind in ("v", "vn", "vt"):
            numbers = tuple(map(float, values))
            assert len(numbers) == (2 if kind == "vt" else 3)
            assert all(math.isfinite(x) for x in numbers)
            {"v": vertices, "vn": normals, "vt": uvs}[kind].append(numbers)
        elif kind in ("o", "g"):
            assert len(values) == 1 and re.fullmatch(r"j\d+_d\d+_p\d+(_env)?", values[0])
            (objects if kind == "o" else groups).append(values[0])
        elif kind == "f":
            assert len(values) == 3
            face = [tuple(map(int, value.split("/"))) for value in values]
            assert all(len(v) == 3 and v[0] == v[1] == v[2] for v in face)
            faces.append(tuple(v[0] for v in face))
    joints = skeleton["joints"]
    assert skeleton["count"] == len(joints) > 0
    assert [j["index"] for j in joints] == list(range(len(joints)))
    for j in joints:
        assert -1 <= j["parent"] < j["index"]
        assert len(j["world_matrix"]) == 3
        assert all(len(row) == 4 and all(math.isfinite(x) for x in row)
                   for row in j["world_matrix"])
    assert vertices and faces and objects == groups and len(set(objects)) == len(objects)
    assert all(int(re.match(r"j(\d+)", name)[1]) < len(joints) for name in objects)
    assert len(vertices) == len(normals) == len(uvs) == skin["vertex_count"]
    assert all(abs(sum(x*x for x in n) - 1) < 0.002 for n in normals)
    assert all(1 <= v <= len(vertices) for f in faces for v in f)
    assert skin["space"] == "world" and skin["vertex_index_base"] == 1
    assert skin["complete"], "Exporter reported an incomplete output set; inspect stderr"
    assert skin["joint_index_base"] == 0
    assert [v["vertex"] for v in skin["vertices"]] == list(range(1, len(vertices) + 1))
    for v in skin["vertices"]:
        assert 0 <= v["owner"] < len(joints) and 0 <= v["matrix_slot"] < 10
        assert len(v["joints"]) == len(v["weights"]) > 0
        assert all(0 <= j < len(joints) for j in v["joints"])
        assert all(math.isfinite(w) and w >= 0 for w in v["weights"])
        assert abs(sum(v["weights"]) - 1) < 0.002
    if fixture:
        assert objects == ["j0_d0_p0", "j0_d0_p1", "j1_d0_p0_env", "j1_d0_p1"]
        assert len(vertices) == 21 and len(faces) == 9
        assert vertices[0] == (12, 0, 0)
        assert vertices[3] == (1, 0, 30)
        assert vertices[6] == (-3, 5, 22.5)
        assert abs(normals[0][0] - 0.832050294) < 1e-6
        assert abs(normals[0][1] - 0.554700196) < 1e-6
        assert uvs[:3] == [(0, 0), (1, 0), (0, 1)]
        assert skin["vertices"][3]["joints"] == [2]
        assert skin["vertices"][6]["joints"] == [1, 2]
        assert skin["vertices"][6]["weights"] == [0.25, 0.75]
        assert faces[-4:] == [(14, 15, 16), (16, 15, 17), (18, 19, 20), (18, 20, 21)]
    bounds = [(min(v[i] for v in vertices), max(v[i] for v in vertices)) for i in range(3)]
    print(f"OK: {len(joints)} joints, {len(objects)} groups, {len(vertices)} vertices, "
          f"{len(faces)} triangles; world bounds {bounds}")


def self_test(build_dir):
    repo = Path(__file__).resolve().parents[2]
    cache = (repo / build_dir / "CMakeCache.txt").read_text()
    compiler = re.search(r"^CMAKE_C_COMPILER:\w+=(.+)$", cache, re.M)[1]
    scratch = Path(os.environ["LOCALAPPDATA"]) / "Temp" / "opencode"
    scratch.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="zoid-e2-", dir=scratch) as directory:
        directory = Path(directory)
        exe = directory / "zoid_dump_test.exe"
        subprocess.run([
            compiler, "-nostdinc", "-include", "include/pc_compat.h", "-I", "include",
            "-Dfree=zoids_free", "-ffreestanding", "-fno-builtin", "-Wall", "-Wextra",
            "-Werror", "-Wno-macro-redefined", "port/tools/zoid_dump_test.c",
            "port/game/zoid_dump.c", "port/game/mtx.c", "src/sdk/math/matrix.c", "-o", str(exe),
        ], cwd=repo, check=True)
        output = directory / "fixture.json"
        subprocess.run([str(exe), str(output)], check=True)
        check(output, fixture=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("path", type=Path, nargs="?")
    parser.add_argument("--fixture", action="store_true")
    parser.add_argument("--self-test", action="store_true",
                        help="compile/run only the synthetic exporter fixture, never the game")
    parser.add_argument("--build-dir", type=Path, default=Path("build-pc"))
    args = parser.parse_args()
    if args.self_test:
        self_test(args.build_dir)
    elif args.path:
        check(args.path, args.fixture)
    else:
        parser.error("provide a skeleton JSON path or --self-test")
