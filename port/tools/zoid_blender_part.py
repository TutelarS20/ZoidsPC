"""Bake MOD_PARTS from the saved modeling scene into one joint-local ZVM1 mesh.
blender -b model.blend -P zoid_blender_part.py -- j47 path/to/parts.zmesh
"""
import json
import math
from pathlib import Path
import struct
import sys

import bpy
from mathutils import Matrix


def bake(bone, output):
    arm, = [o for o in bpy.context.scene.objects if o.type == 'ARMATURE' and 'zoid_type' in o]
    source = Path(bpy.data.filepath).parent / arm['zoid_source']
    data = json.loads(source.read_text(encoding='utf-8'))
    joints = data['joints']
    index = int(bone.removeprefix('j'))
    if not 0 <= index < len(joints) or data['zoid_type'] != arm['zoid_type']:
        raise ValueError('Invalid joint or base ID')
    if any(not b.matrix_basis.is_identity for b in arm.pose.bones):
        raise ValueError('Use the imported rest pose')
    path = []
    joint = joints[index]
    while joint['parent'] >= 0:
        siblings = [j['index'] for j in joints if j['parent'] == joint['parent']]
        path.append(siblings.index(joint['index']))
        joint = joints[joint['parent']]
    if len(path) > 32 or joint['index'] != 0:
        raise ValueError('Unsupported joint path')
    rest = Matrix([*joints[index]['world_matrix'], (0, 0, 0, 1)])
    local = (Matrix(arm['zoid_import_matrix']) @ rest).inverted()
    stream = bytearray()
    graph = bpy.context.evaluated_depsgraph_get()
    for obj in bpy.data.collections['MOD_PARTS'].all_objects:
        if obj.type != 'MESH' or obj.parent or not obj.visible_get() or obj.data.users > 1:
            raise ValueError('Expected an independent visible mesh: ' + obj.name)
        evaluated = obj.evaluated_get(graph)
        mesh = evaluated.data
        mesh.calc_loop_triangles()
        transform = local @ evaluated.matrix_world
        for tri in mesh.loop_triangles:
            for vertex in tri.vertices:
                pos = transform @ mesh.vertices[vertex].co
                if not all(math.isfinite(v) and abs(v) <= 1000 for v in pos):
                    raise ValueError('Invalid vertex')
                stream.extend(struct.pack('<3f', *pos))
    count = len(stream) // 12
    if not 0 < count <= 12288:
        raise ValueError('Expected 1..4096 triangles')
    with Path(output).open('xb') as f:
        f.write(struct.pack('<4sIII32s', b'ZVM1', data['zoid_type'], count, len(path), bytes(reversed(path))))
        f.write(stream)
    print('Baked', count // 3, 'triangles for joint', index, 'path', path[::-1])


if __name__ == '__main__':
    bake(*sys.argv[sys.argv.index('--') + 1:])
