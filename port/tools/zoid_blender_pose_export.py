#!/usr/bin/env python3
"""Export Blender poses as GAME-local Zoids joint deltas.

Run with Blender 5.x:
  blender -b <file.blend> -P port/tools/zoid_blender_pose_export.py -- <out.json>
"""
import json
import os
import sys

import bpy
import numpy as np
from mathutils import Matrix, Vector


TOLERANCE = 1e-4


def matrix_from_rows(rows):
    return Matrix(tuple(tuple(float(value) for value in row) for row in rows))


def clean_quaternion(matrix):
    quat = matrix.to_quaternion().normalized()
    if quat.w < 0:
        quat.negate()
    return quat


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    if len(argv) != 1:
        raise SystemExit("usage: blender -b <file.blend> -P zoid_blender_pose_export.py -- <out.json>")
    arm = next((obj for obj in bpy.data.objects
                if obj.type == "ARMATURE" and "zoid_type" in obj), None)
    if arm is None:
        raise ValueError("no imported Zoids armature (missing zoid_type metadata)")

    rest_path = os.path.join(os.path.dirname(bpy.data.filepath), arm.get("zoid_source", "saber.json"))
    with open(rest_path, encoding="utf-8") as stream:
        skeleton = json.load(stream)
    rest_joints = skeleton["joints"]
    if len(rest_joints) != len(arm.data.bones):
        raise ValueError("Source JSON and Blender armature joint counts differ")

    # C is the importer's fixed game->Blender axis conversion and centering.
    C = matrix_from_rows(arm["zoid_import_matrix"])
    origin = np.array(Matrix.Translation(Vector(arm.get("zoid_rig_origin", (0, 0, 0)))))
    def affine(rows):
        return np.array([*rows, (0, 0, 0, 1)], dtype=np.float64)
    game_rest_world = [affine(joint["world_matrix"]) for joint in rest_joints]
    corrections = []
    max_rest_error = 0.0
    for index, joint in enumerate(rest_joints):
        bone = arm.data.bones.get("j%d" % index)
        if bone is None:
            raise ValueError("missing Blender bone j%d" % index)
        blender_rest_world = origin @ np.array(bone.matrix_local, dtype=np.float64)
        correction = np.linalg.inv(blender_rest_world) @ game_rest_world[index]
        corrections.append(correction)

    # The correction must map every Blender rest bone back to its E2 GAME world.
    # This also validates that the rest hierarchy is the same hierarchy as E2.
    rest_local = []
    for index, joint in enumerate(rest_joints):
        G = origin @ np.array(arm.data.bones["j%d" % index].matrix_local) @ corrections[index]
        parent = joint["parent"]
        L = G if parent < 0 else np.linalg.inv(game_rest_world[parent]) @ G
        if "local_matrix" not in joint:
            raise ValueError("re-dump with E5: missing effective local_matrix")
        expected = affine(joint["local_matrix"])
        error = float(np.max(np.abs(L[:3] - expected[:3])))
        max_rest_error = max(max_rest_error, error)
        if error >= TOLERANCE:
            raise ValueError("rest local j%d differs from effective local_matrix (%.8g)" % (index, error))
        rest_local.append(L)
    print("Maximum recovered effective-local error: %.9g" % max_rest_error)

    posed_world = []
    for index in range(len(rest_joints)):
        pose_bone = arm.pose.bones.get("j%d" % index)
        if pose_bone is None:
            raise ValueError("missing pose bone j%d" % index)
        G = origin @ np.array(pose_bone.matrix, dtype=np.float64) @ corrections[index]
        posed_world.append(G)

    joints = []
    for index, joint in enumerate(rest_joints):
        parent = joint["parent"]
        L = posed_world[index] if parent < 0 else np.linalg.inv(posed_world[parent]) @ posed_world[index]
        R = rest_local[index]
        # Untouched (including zero-scale helper) joints retain their exact base.
        if np.max(np.abs(L - R)) < TOLERANCE:
            continue
        r_loc, r_quat, r_scale = Matrix(R.tolist()).decompose()
        l_loc, l_quat, l_scale = Matrix(L.tolist()).decompose()
        q_delta = r_quat.inverted() @ l_quat
        if q_delta.w < 0:
            q_delta.negate()
        loc = l_loc - r_loc
        # Match runtime R_base * delta * S_base, retaining the effective
        # base columns. Refuse unrepresentable shear/zero-scale edits.
        scales = np.linalg.norm(R[:3, :3], axis=0)
        axes = np.divide(R[:3, :3], scales, out=np.zeros((3, 3)), where=scales > 1e-12)
        recovered = (axes @ np.array(q_delta.to_matrix())) * scales
        if np.max(np.abs(recovered - L[:3, :3])) >= TOLERANCE:
            raise ValueError("joint %d pose requires unsupported shear/scale" % index)
        if any(abs(r_scale[axis] - l_scale[axis]) > TOLERANCE for axis in range(3)):
            raise ValueError("scale animation is unsupported (joint %d)" % index)
        if (abs(q_delta.x) <= TOLERANCE and abs(q_delta.y) <= TOLERANCE
                and abs(q_delta.z) <= TOLERANCE and abs(q_delta.w - 1.0) <= TOLERANCE
                and all(abs(component) <= TOLERANCE for component in loc)):
            continue
        joints.append({
            "index": index,
            "quat": [q_delta.x, q_delta.y, q_delta.z, q_delta.w],
            "loc": [loc.x, loc.y, loc.z],
        })

    root_matrix = Matrix(posed_world[0].tolist())
    target_root = Matrix((np.linalg.inv(np.array(C)) @ np.array(arm.matrix_world)
                         @ np.linalg.inv(origin) @ posed_world[0]).tolist())
    root_quat = clean_quaternion(root_matrix).inverted() @ clean_quaternion(target_root)
    root_loc = target_root.translation - root_matrix.translation
    motion = skeleton.get("scene_motion", "").split(",")
    if len(motion) != 2 or float(motion[0]) != 0:
        raise ValueError("E5 requires a dump captured with ZOIDS_SCENE_MOTION=0,<frame>")
    output = {
        "zoid_type": int(arm["zoid_type"]),
        "joints": joints,
        "root_offset": {
            "quat": [root_quat.x, root_quat.y, root_quat.z, root_quat.w],
            "loc": [root_loc.x, root_loc.y, root_loc.z],
        },
        "base_motion": [float(value) for value in motion],
        "base_world": [[value for row in joint["world_matrix"] for value in row]
                       for joint in rest_joints],
    }
    path = os.path.abspath(argv[0])
    with open(path, "w", encoding="utf-8", newline="\n") as stream:
        json.dump(output, stream, indent=2)
        stream.write("\n")
    print("Exported %d pose deltas to %s" % (len(joints), path))


if __name__ == "__main__":
    main()
