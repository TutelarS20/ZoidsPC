#!/usr/bin/env python3
"""Build a Blender rest-pose rig from a Zoids E2 JSON/OBJ/skin export.

Run with Blender 5.x:
  blender -b --factory-startup -P port/tools/zoid_blender_import.py -- <dump-dir-or-json>
"""
import json
import math
import os
import sys

import bpy
from mathutils import Matrix, Vector


def read_obj(path):
    vertices, uvs, normals, faces = [], [], [], []
    for raw in open(path, encoding="utf-8"):
        fields = raw.split()
        if not fields:
            continue
        kind = fields[0]
        if kind == "v":
            vertices.append(tuple(map(float, fields[1:4])))
        elif kind == "vt":
            uvs.append(tuple(map(float, fields[1:3])))
        elif kind == "vn":
            normals.append(tuple(map(float, fields[1:4])))
        elif kind == "f":
            face = []
            for token in fields[1:]:
                indices = token.split("/")
                vi = int(indices[0])
                vi = vi - 1 if vi > 0 else len(vertices) + vi
                ti = int(indices[1]) - 1 if len(indices) > 1 and indices[1] else None
                ni = int(indices[2]) - 1 if len(indices) > 2 and indices[2] else None
                face.append((vi, ti, ni))
            # E2 emits triangles; fan triangulation also handles any future n-gons.
            faces.extend((face[0], face[i], face[i + 1])
                         for i in range(1, len(face) - 1))
    return vertices, uvs, normals, faces


def matrix4(rows):
    return Matrix((tuple(rows[0]), tuple(rows[1]), tuple(rows[2]), (0, 0, 0, 1)))


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    if len(argv) != 1:
        raise SystemExit("usage: blender -b -P zoid_blender_import.py -- <dump-dir-or-json>")
    source = os.path.abspath(argv[0])
    custom = os.path.isfile(source)
    root = os.path.dirname(source) if custom else source
    stem = os.path.splitext(os.path.basename(source))[0] if custom else "saber"
    label = stem if custom else "Saber"
    with open(os.path.join(root, stem + ".json"), encoding="utf-8") as f:
        skeleton = json.load(f)
    with open(os.path.join(root, stem + ".skin.json"), encoding="utf-8") as f:
        skin = json.load(f)
    joints = skeleton["joints"]
    if skin.get("space") != "world" or skin.get("vertex_index_base") != 1:
        raise ValueError("expected E2 world-space skin sidecar with 1-based OBJ vertices")

    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    verts, uvs, normals, face_corners = read_obj(os.path.join(root, stem + ".obj"))
    if not verts:
        raise ValueError("empty OBJ vertex stream")
    # Game coordinates are Y-up. Rotate once at the common parent and offset
    # the resulting Blender-space bounding box onto the ground at the origin.
    mins = [min(v[i] for v in verts) for i in range(3)]
    maxs = [max(v[i] for v in verts) for i in range(3)]
    center_x = (mins[0] + maxs[0]) * 0.5
    center_z = (mins[2] + maxs[2]) * 0.5
    ground_y = mins[1]
    arm_data = bpy.data.armatures.new(label + "Rig")
    arm = bpy.data.objects.new(label + "Rig", arm_data)
    bpy.context.collection.objects.link(arm)
    arm.show_in_front = True
    arm_data.show_names = True
    # (x,y,z) game -> (x,-z,y) Blender, then center X/Y and put the feet on Z=0.
    axis_conversion = Matrix.Rotation(math.radians(90), 4, "X")
    conversion = Matrix.Translation(Vector((-center_x, center_z, -ground_y))) @ axis_conversion
    origin = Vector([row[3] for row in joints[0]["world_matrix"]])
    arm.matrix_world = conversion @ Matrix.Translation(origin)
    arm["zoid_axis_conversion"] = [list(row) for row in axis_conversion]
    arm["zoid_import_matrix"] = [list(row) for row in conversion]
    arm["zoid_rig_origin"] = list(origin)
    arm["zoid_source"] = stem + ".json"
    arm["zoid_type"] = int(skeleton["zoid_type"])
    bpy.context.view_layer.objects.active = arm
    arm.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    edit_bones = []
    world_matrices = [matrix4(j["world_matrix"]) for j in joints]
    for j in joints:
        eb = arm_data.edit_bones.new("j%d" % j["index"])
        edit_bones.append(eb)
        world = world_matrices[j["index"]]
        head_world = world.translation
        child = next((c for c in joints if c["parent"] == j["index"]), None)
        if child is not None:
            tail_world = world_matrices[child["index"]].translation
        else:
            axis = world.to_3x3().col[1].normalized()
            if axis.length < 1e-6:
                axis = Vector((0, 1, 0))
            tail_world = head_world + axis * 0.25
        # Mesh and bones share GAME axes and a common translated rig origin.
        # Applying inverse parent only to bones displaced the old rig's pivots.
        eb.head = head_world - origin
        eb.tail = tail_world - origin
        if (eb.tail - eb.head).length < 1e-5:
            eb.tail = eb.head + Vector((0, 0.05, 0))
    for j, eb in zip(joints, edit_bones):
        if j["parent"] >= 0:
            eb.parent = edit_bones[j["parent"]]
            eb.use_connect = False
    bpy.ops.object.mode_set(mode="OBJECT")

    # Anatomical coordinates remove scene placement/heading: +Z is forward,
    # +Y up. Classify actual influenced geometry, never edit-bone heads.
    root_inverse = world_matrices[0].inverted()
    sums = [Vector((0, 0, 0)) for j in joints]
    totals = [0.0 for j in joints]
    for record in skin["vertices"]:
        position = root_inverse @ Vector(verts[record["vertex"] - 1])
        for index, weight in zip(record["joints"], record["weights"]):
            if weight > 0:
                sums[index] += position * weight
                totals[index] += weight
    centroids = [s / t if t else None for s, t in zip(sums, totals)]
    lateral = max(abs(p.x) for p in centroids if p is not None) * 0.5
    # Different body lengths make the original Saber thresholds unsuitable.
    rear = min((root_inverse @ Vector(v)).z for v in verts)
    tail_start = rear * 0.60 if custom else -5.0
    region_names = ("Front Left Leg", "Front Right Leg", "Rear Left Leg",
                    "Rear Right Leg", "Head and Neck", "Tail", "Body")
    for name in region_names:
        arm_data.collections.new(name)
    helpers = arm_data.collections.new("Helpers")
    helpers.is_visible = False
    weighted_regions = {}
    for j, centroid in zip(joints, centroids):
        point = centroid
        if point is None:
            point = root_inverse @ world_matrices[j["index"]].translation
        if abs(point.x) > lateral:
            region = ("Front " if point.z >= 0 else "Rear ") + ("Left Leg" if point.x < 0 else "Right Leg")
        elif point.z > 3:
            region = "Head and Neck"
        elif point.z < tail_start:
            region = "Tail"
        else:
            region = "Body"
        bone = arm_data.bones["j%d" % j["index"]]
        if centroid is not None:
            bone["weighted_centroid"] = list(centroid)
            bone["region"] = region
            weighted_regions.setdefault(region, []).append(j["index"])
            arm_data.collections[region].assign(bone)
            bone.color.palette = {
                "Front Left Leg": "THEME04", "Front Right Leg": "THEME05",
                "Rear Left Leg": "THEME06", "Rear Right Leg": "THEME07",
                "Head and Neck": "THEME01", "Tail": "THEME03", "Body": "THEME02",
            }[region]
        else:
            helpers.assign(bone)
    for region in region_names:
        if not weighted_regions.get(region):
            if custom:
                continue  # A model may lack a tail or a pair of legs.
            raise ValueError("region has no weighted joints: " + region)
        print(region, "weighted joints:", weighted_regions[region])
    print("Helpers:", sum(centroid is None for centroid in centroids))

    mesh_data = bpy.data.meshes.new(label + "Mesh")
    polygons = [tuple(c[0] for c in face) for face in face_corners]
    mesh_data.from_pydata([Vector(v) - origin for v in verts], [], polygons)
    mesh_data.update()
    mesh = bpy.data.objects.new(label, mesh_data)
    bpy.context.collection.objects.link(mesh)
    uv_layer = mesh_data.uv_layers.new(name="UV0")
    for poly, face in zip(mesh_data.polygons, face_corners):
        for loop_index, corner in zip(poly.loop_indices, face):
            if corner[1] is not None:
                uv_layer.data[loop_index].uv = uvs[corner[1]]
    groups = [mesh.vertex_groups.new(name="j%d" % j["index"]) for j in joints]
    for record in skin["vertices"]:
        vertex = record["vertex"] - 1
        if not 0 <= vertex < len(verts):
            raise ValueError("skin vertex index outside OBJ vertex stream")
        for joint, weight in zip(record["joints"], record["weights"]):
            if weight > 0:
                groups[joint].add([vertex], float(weight), "REPLACE")
    mesh.parent = arm
    mesh.matrix_parent_inverse = Matrix.Identity(4)
    mesh.matrix_basis = Matrix.Identity(4)
    modifier = mesh.modifiers.new(label + "Rig", "ARMATURE")
    modifier.object = arm
    arm_data.display_type = "OCTAHEDRAL"
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.select_all(action="DESELECT")
    arm.select_set(True)
    bpy.ops.object.mode_set(mode="POSE")
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(root, stem + "_rig.blend"))
    print("Imported %d joints, %d vertices, %d triangles" %
          (len(joints), len(verts), len(mesh_data.polygons)))


if __name__ == "__main__":
    main()
