"""Blender-side E4 matrix diagnostics.

blender -b test_pose.blend -P this.py -- <e4-scratch> <e2-saber.json>
Checks GAME-local composition independently using mathutils; also reports the
actual Blender bone result (edit-bone axes need not equal the game's axes).
"""
import json
from pathlib import Path
import sys
import math

import bpy
from mathutils import Matrix, Quaternion, Vector, Euler


def matrix(rows):
    return Matrix([list(row) for row in rows] + [[0, 0, 0, 1]])


def error(a, b):
    return max(abs(a[r][c] - b[r][c]) for r in range(3) for c in range(4))


def main():
    scratch, e2 = map(Path, sys.argv[sys.argv.index("--") + 1:])
    plain = json.loads((Path((scratch / "plain.path").read_text()) / "saber.json").read_text())
    posed = json.loads((Path((scratch / "pose.path").read_text()) / "saber.json").read_text())
    rest = json.loads(e2.read_text())
    arm = next(o for o in bpy.data.objects if o.type == "ARMATURE")
    baseline = Matrix([list(row) for row in arm["zoid_import_matrix"]])
    bpy.context.view_layer.update()
    report = []
    for index, degrees in ((11, 20), (33, 30)):
        p = plain["joints"][index]
        actual = matrix(posed["joints"][index]["world_matrix"])
        base = matrix(p["world_matrix"])
        # Postmultiply rotation, keeping local translation unchanged.
        expected = base @ Quaternion(Vector((1, 0, 0)), math.radians(degrees)).to_matrix().to_4x4()
        # For IK joints the unposed world is not parent*SRT: HSD runs an
        # additional solver. E4 bypasses it only on explicitly overridden joints.
        local = (Matrix.Translation(Vector(p["translation"])) @
                 Euler(p["rotation"], "XYZ").to_matrix().to_4x4() @
                 Quaternion(Vector((1, 0, 0)), math.radians(degrees)).to_matrix().to_4x4() @
                 Matrix.Diagonal(Vector((*p["scale"], 1))))
        parent = matrix(posed["joints"][p["parent"]]["world_matrix"])
        local_expected = parent @ local
        bone = arm.pose.bones[f"j{index}"]
        # Bone rest axes differ from GAME JObj axes. Transfer the evaluated
        # rest-relative deformation to the E1 rest world matrix.
        deform = arm.matrix_world @ bone.matrix @ bone.bone.matrix_local.inverted() @ baseline.inverted()
        blender = deform @ matrix(rest["joints"][index]["world_matrix"])
        item = {"joint": index, "game_local_product_max_error": error(expected, actual),
                "parent_times_local_SRT_max_error": error(local_expected, actual),
                "blender_evaluated_world_max_error": error(blender, actual),
                "actual": [list(actual[r]) for r in range(3)],
                "blender": [list(blender[r]) for r in range(3)]}
        report.append(item)
        print(json.dumps(item))
    (scratch / "matrix-comparison.json").write_text(json.dumps(report, indent=2))
    assert all(item["parent_times_local_SRT_max_error"] < 2e-4 for item in report), \
        "E4 GAME-local SRT mismatch; inspect matrix-comparison.json"
    if any(item["blender_evaluated_world_max_error"] >= 1e-3 for item in report):
        raise RuntimeError("GAME-local SRT passes, but supplied Blender fixture parity FAILS; "
                           "inspect matrix-comparison.json and E4 export notes")


if __name__ == "__main__":
    main()
