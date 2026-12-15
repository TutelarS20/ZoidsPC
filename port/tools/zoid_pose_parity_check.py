"""Compare exported deltas with the Blender pose and report weighted joints.

Run in Blender:
  blender -b test_pose.blend -P this.py -- saber.json saber.skin.json pose.json
"""
import json
import sys

import bpy
import numpy as np
from mathutils import Matrix, Quaternion, Vector


def matrix(rows):
    return Matrix(tuple(tuple(float(v) for v in row) for row in rows)
                  + ((0.0, 0.0, 0.0, 1.0),))


def max_error(a, b):
    return max(abs(a[r][c] - b[r][c]) for r in range(3) for c in range(4))


def make_srt(translation, rotation, scale):
    return (Matrix.Translation(Vector(translation)) @
            rotation.to_matrix().to_4x4() @
            Matrix.Diagonal(Vector((*scale, 1.0))))


def main():
    rest_path, skin_path, pose_path = sys.argv[sys.argv.index("--") + 1:]
    rest = json.load(open(rest_path, encoding="utf-8"))
    skin = json.load(open(skin_path, encoding="utf-8"))
    pose = json.load(open(pose_path, encoding="utf-8"))
    arm = next(obj for obj in bpy.data.objects if obj.type == "ARMATURE")
    C = np.array(arm["zoid_import_matrix"], dtype=np.float64)
    C_inv = np.linalg.inv(C)
    origin = np.array(Matrix.Translation(Vector(arm.get("zoid_rig_origin", (0, 0, 0)))))
    def affine(rows):
        return np.array([*rows, (0, 0, 0, 1)], dtype=np.float64)
    # Match the runtime parser's float storage, then double affine arithmetic.
    rest_worlds = [affine(np.array(rows, dtype=np.float32).reshape(3, 4))
                   for rows in pose["base_world"]]
    if len(rest_worlds) != len(rest["joints"]):
        raise ValueError("frozen base joint count differs")
    def apply(local, delta):
        quat = np.array(delta["quat"], dtype=np.float32)
        quat /= np.sqrt(np.sum(quat * quat, dtype=np.float32))
        x, y, z, w = map(float, quat)
        rotation = np.array(((1-2*(y*y+z*z), 2*(x*y-w*z), 2*(x*z+w*y)),
                             (2*(x*y+w*z), 1-2*(x*x+z*z), 2*(y*z-w*x)),
                             (2*(x*z-w*y), 2*(y*z+w*x), 1-2*(x*x+y*y))))
        scales = np.sqrt(np.sum(local[:3, :3]**2, axis=0).astype(np.float32)).astype(np.float64)
        axes = np.divide(local[:3, :3], scales, out=np.zeros((3, 3)), where=scales > 1e-12)
        local[:3, :3] = (axes @ rotation) * scales
        local[:3, 3] += np.array(delta["loc"], dtype=np.float32)
        return local
    deltas = {item["index"]: item for item in pose["joints"]}
    worlds = []
    max_joint_error = 0.0
    for index, joint in enumerate(rest["joints"]):
        parent = joint["parent"]
        local = (rest_worlds[index].copy() if parent < 0 else
                 np.linalg.inv(rest_worlds[parent]) @ rest_worlds[index])
        delta = deltas.get(index)
        if delta:
            apply(local, delta)
        if parent < 0:
            worlds.append(apply(local, pose["root_offset"]))
        else:
            worlds.append(worlds[parent] @ local)

        bone = arm.pose.bones["j%d" % index]
        bone_rest_game = origin @ np.array(bone.bone.matrix_local, dtype=np.float64)
        correction = np.linalg.inv(bone_rest_game) @ rest_worlds[index]
        blender_world = C_inv @ np.array(arm.matrix_world) @ np.array(bone.matrix) @ correction
        error = max_error(worlds[index], blender_world)
        max_joint_error = max(max_joint_error, error)
        print("joint %d world max error %.9g" % (index, error))

    weights = {}
    for record in skin["vertices"]:
        for index, weight in zip(record["joints"], record["weights"]):
            if weight > 0:
                weights.setdefault(index, 0)
                weights[index] += 1
    regions = {}
    for index, count in sorted(weights.items()):
        bone = arm.data.bones["j%d" % index]
        region = next((collection.name for collection in arm.data.collections
                       if bone.name in collection.bones), "Unassigned")
        regions.setdefault(region, []).append((index, count))
    for region, entries in sorted(regions.items()):
        print("%s weighted joints: %s" %
              (region, ", ".join("j%d (%d vertices)" % entry for entry in entries)))
    print("MAX WORLD MATRIX ERROR: %.9g" % max_joint_error)
    from pathlib import Path
    Path(pose_path).with_suffix(".parity.json").write_text(
        json.dumps({"max_world_matrix_error": float(max_joint_error)}, indent=2))
    if max_joint_error >= 1e-4:
        raise SystemExit("parity check failed")


if __name__ == "__main__":
    main()
