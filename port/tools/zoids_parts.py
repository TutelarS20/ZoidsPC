"""Blender 5.x sidebar for rigid Zoids VS III variants."""
bl_info = {"name": "ZoidsPC · Piezas", "author": "ZoidsPC", "version": (1, 4, 0),
           "blender": (5, 0, 0), "location": "View3D > Sidebar > ZoidsPC", "category": "Object"}

import datetime
import json
import math
from pathlib import Path
import re
import struct
import tempfile

import bpy
from mathutils import Matrix, Vector


def project():
    if not bpy.data.filepath:
        raise ValueError("Guarda primero el archivo de Blender")
    root = Path(bpy.data.filepath).parent
    arm, = [o for o in bpy.context.scene.objects if o.type == 'ARMATURE' and 'zoid_type' in o]
    source = root / arm["zoid_source"]
    data = json.loads(source.read_text(encoding="utf-8"))
    profile = json.loads((root / "zoids_project.json").read_text(encoding="utf-8-sig"))
    if data["zoid_type"] != arm["zoid_type"] or data["zoid_type"] != profile["based_on"]:
        raise ValueError("El perfil no coincide con el rig")
    if any(not b.matrix_basis.is_identity for b in arm.pose.bones):
        raise ValueError("Vuelve a la pose importada antes de asignar o exportar")
    return arm, data["joints"], profile


def frame(arm, joints, bone):
    rest = Matrix([*joints[int(bone[1:])]["world_matrix"], (0, 0, 0, 1)])
    return Matrix(arm["zoid_import_matrix"]) @ rest


def path_for(joints, index):
    path = []
    while joints[index]["parent"] >= 0:
        parent = joints[index]["parent"]
        path.append([j["index"] for j in joints if j["parent"] == parent].index(index))
        index = parent
    if len(path) > 32 or index != 0:
        raise ValueError("Ruta de hueso no compatible")
    return bytes(reversed(path))


def parts():
    return bpy.data.collections["MOD_PARTS"]


def bound_bone(obj, arm):
    while obj.parent and obj.parent.type == 'EMPTY':
        obj = obj.parent
    if obj.parent == arm and obj.parent_type == 'BONE':
        return obj.parent_bone
    return ""


def bind(obj, arm, bone):
    world = obj.matrix_world.copy()
    obj.parent = arm
    obj.parent_type = 'BONE'
    obj.parent_bone = bone
    bpy.context.view_layer.update()
    obj.matrix_world = world
    bpy.context.view_layer.update()


def check_source(obj):
    if not obj or obj.type != 'MESH' or obj.name not in parts().all_objects or obj.get("zoids_copy"):
        raise ValueError("Selecciona una malla original de MOD_PARTS")
    if any(m.type == 'ARMATURE' for m in obj.modifiers):
        raise ValueError("La pieza debe ser rígida, sin modificador Armature")


def suggest(obj, arm):
    ref, = [o for o in arm.children if o.type == 'MESH' and o.name not in parts().all_objects
            and any(m.type == 'ARMATURE' and m.object == arm for m in o.modifiers)]
    center = obj.matrix_world @ (sum((Vector(v) for v in obj.bound_box), Vector()) / 8)
    point = ref.matrix_world.inverted() @ center
    v = min((v for v in ref.data.vertices if v.groups), key=lambda v: (v.co-point).length_squared)
    return ref.vertex_groups[max(v.groups, key=lambda g: g.weight).group].name


def mirror(obj, arm, joints, profile):
    src = bound_bone(obj, arm)
    for left, right, axis in profile["pairs"]:
        if src in (left, right):
            dst = right if src == left else left
            break
    else:
        raise ValueError("Este hueso no tiene pareja en zoids_project.json")
    if any(o.get("zoids_copy") and any(c.type == 'COPY_TRANSFORMS' and c.target == obj
           for c in o.constraints) for o in parts().all_objects):
        raise ValueError("Ya existe una pareja vinculada")
    reflect = Matrix.Identity(4)
    k = "XYZ".index(axis)
    reflect[k][k] = -1
    mapping = frame(arm, joints, dst) @ reflect @ frame(arm, joints, src).inverted()
    # The empty maps world coordinates of the source into the opposite rest
    # frame. Sharing mesh data allows edits even with an asymmetric stance.
    pivot = bpy.data.objects.new("Simetría " + src + " → " + dst, None)
    parts().objects.link(pivot)
    pivot.empty_display_size = .12
    pivot.matrix_world = mapping
    bind(pivot, arm, dst)
    pivot.hide_select = True
    other = obj.copy()
    parts().objects.link(other)
    other.name = obj.name + "_" + dst
    other["zoids_copy"] = True
    other.animation_data_clear()
    other.constraints.clear()
    other.parent = pivot
    other.parent_type = 'OBJECT'
    other.matrix_parent_inverse = Matrix.Identity(4)
    other.matrix_basis = Matrix.Identity(4)
    follow = other.constraints.new('COPY_TRANSFORMS')
    follow.target = obj
    follow.target_space = 'WORLD'
    follow.owner_space = 'LOCAL'
    bpy.context.view_layer.update()
    return other


def srgb(value):
    value = min(1., max(0., value))
    return round(255 * (12.92*value if value <= .0031308 else 1.055*value**(1/2.4)-.055))


def write_png(image, filename):
    # Read the actual Blender buffer, including packed images and unsaved edits.
    # No dependency on external paths, render view transforms or image.save().
    import numpy as np
    import zlib

    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))

    w, h = image.size
    pixels = np.empty(len(image.pixels), dtype=np.float32)
    image.pixels.foreach_get(pixels)
    rows = pixels.reshape(h, w, -1)[::-1]
    rgb = rows[:, :, :3]
    if rgb.shape[2] < 3:
        rgb = np.repeat(rgb[:, :, :1], 3, axis=2)
    scan = np.zeros((h, 1 + 3*w), dtype=np.uint8)
    for start in range(0, h, 64):
        block = np.clip(rgb[start:start+64], 0, 1)
        encoded = np.where(block <= .0031308, 12.92*block, 1.055*block**(1/2.4)-.055)
        scan[start:start+64, 1:] = np.rint(encoded*255).reshape(len(block), -1)
    filename.write_bytes(b'\x89PNG\r\n\x1a\n' +
                         chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) +
                         chunk(b'IDAT', zlib.compress(scan.tobytes())) + chunk(b'IEND', b''))


def material_info(material, mesh, images):
    if not material:
        return bytes((175, 181, 189, 0, 150, 0)), None
    tree = material.node_tree
    color, metallic, rough = material.diffuse_color, material.metallic, material.roughness
    texture = 0
    layer = None
    if tree:
        output = next((n for n in tree.nodes if n.type == 'OUTPUT_MATERIAL' and n.is_active_output), None)
        surface = output.inputs['Surface'] if output else None
        shader = surface.links[0].from_node if surface and surface.is_linked else None
        if not shader or shader.type != 'BSDF_PRINCIPLED':
            raise ValueError(material.name + ": conecta Principled BSDF a Material Output")
        inputs = shader.inputs
        if any(inputs[k].is_linked for k in ('Metallic', 'Roughness', 'Alpha', 'Normal', 'Emission Color')):
            raise ValueError(material.name + ": solo Base Color admite textura. Hornea las redes complejas")
        if inputs['Alpha'].default_value < .999:
            raise ValueError(material.name + ": solo se admiten materiales opacos")
        metallic = inputs['Metallic'].default_value
        rough = inputs['Roughness'].default_value
        base = inputs['Base Color']
        color = base.default_value
        if base.is_linked:
            link = base.links[0]
            node = link.from_node
            if node.type != 'TEX_IMAGE' or link.from_socket.name != 'Color' or not node.image:
                raise ValueError(material.name + ": conecta Color de Image Texture directamente a Base Color")
            image = node.image
            if image.source not in ('FILE', 'GENERATED') or node.projection != 'FLAT' or node.extension != 'REPEAT':
                raise ValueError(material.name + ": se requiere imagen fija con Flat y Repeat")
            layer = next((uv for uv in mesh.uv_layers if uv.active_render), mesh.uv_layers.active)
            vector = node.inputs['Vector']
            if vector.is_linked:
                uv = vector.links[0]
                if uv.from_node.type == 'UVMAP':
                    if uv.from_node.uv_map:
                        layer = mesh.uv_layers.get(uv.from_node.uv_map)
                elif uv.from_node.type != 'TEX_COORD' or uv.from_socket.name != 'UV':
                    raise ValueError(material.name + ": usa coordenadas UV sin Mapping")
            if not layer:
                raise ValueError(material.name + ": falta el mapa UV")
            w, h = image.size
            if not (0 < w <= 2048 and 0 < h <= 2048):
                raise ValueError(image.name + ": imagen ausente o superior a 2048 por lado")
            if "zoids_atlas" in image:
                letter = image["zoids_atlas"]
                if not re.fullmatch("[A-Z]", letter) or image.is_dirty or (w, h) != (512, 512):
                    raise ValueError(image.name + ": atlas original modificado o no compatible")
                texture = 129 + ord(letter) - ord("A")
            else:
                texture = images.setdefault(image, len(images)+1)
            if len(images) > 32 or sum(i.size[0]*i.size[1] for i in images) > 16777216:
                raise ValueError("Máximo de 32 imágenes y 16 777 216 píxeles en total")
            color = (1., 1., 1.)
    params = bytes([srgb(c) for c in color[:3]] + [round(metallic*255), round(rough*255), texture])
    return params, layer


def bake(obj, arm, joints, bone, graph, images):
    index = int(bone[1:])
    path = path_for(joints, index)
    evaluated = obj.evaluated_get(graph)
    mesh = evaluated.data
    mesh.calc_loop_triangles()
    if not 0 < len(mesh.loop_triangles) <= 4096:
        raise ValueError(f"{obj.name} requiere entre 1 y 4096 triángulos")
    local = frame(arm, joints, bone).inverted() @ evaluated.matrix_world
    flip = local.to_3x3().determinant() < 0
    stream = bytearray(struct.pack('<4sIII32s', b'ZVM2', arm['zoid_type'],
                                  len(mesh.loop_triangles)*3, len(path), path))
    groups = {}
    for tri in mesh.loop_triangles:
        groups.setdefault(tri.material_index, []).append(tri)
    if len(groups) > 32:
        raise ValueError(obj.name + ": máximo de 32 materiales por pieza")
    coords = bytearray()
    ranges = bytearray(struct.pack('<I', len(groups)))
    for slot, triangles in groups.items():
        slots = evaluated.material_slots
        material = slots[slot].material if slot < len(slots) else None
        params, layer = material_info(material, mesh, images)
        if params[5] >= 129 and material.get("zoids_base") != arm["zoid_type"]:
            raise ValueError(material.name + ": material de otro modelo o sin ID base")
        for tri in triangles:
            # Loop UVs preserve seams. Reverse both streams on mirrored geometry.
            for corner in ([2, 1, 0] if flip else [0, 1, 2]):
                pos = local @ mesh.vertices[tri.vertices[corner]].co
                if not all(math.isfinite(v) and abs(v) <= 1000 for v in pos):
                    raise ValueError("Vértice fuera de rango en " + obj.name)
                u, v = layer.data[tri.loops[corner]].uv if layer else (0., 0.)
                if not (abs(u) <= 65536 and abs(1-v) <= 65536):
                    raise ValueError("UV fuera de rango en " + obj.name)
                stream.extend(struct.pack('<3f', *pos))
                coords.extend(struct.pack('<2f', u, 1-v))
        ranges.extend(struct.pack('<I', len(coords)//8) + params)
    return stream + coords + ranges, '/'.join(map(str, path)) or 'root'


def export_mod():
    arm, joints, profile = project()
    folder = profile["folder"]
    if not re.fullmatch(r'[a-z0-9_-]{1,60}', folder):
        raise ValueError("Nombre de carpeta inválido")
    variant_id = profile.get("id", "auto")
    if (variant_id != "auto" and (type(variant_id) != int or not 1 <= variant_id < 300
                                  or variant_id in (143, 197, 198))):
        raise ValueError("Usa auto o un ID de catálogo libre")
    if (not 0 <= profile["based_on"] < 160
            or not 0 < len(profile["display_name"].encode()) <= 30
            or any(not profile[k].strip() or any(c in profile[k] for c in "\r\n")
                   for k in ("name", "version", "display_name"))
            or not 1 <= profile.get("health", 1) <= 32767 or not 1 <= profile.get("armor", 1) <= 9999):
        raise ValueError("Revisa los campos de zoids_project.json")
    meshes = sorted((o for o in parts().all_objects if o.type == 'MESH'), key=lambda o: o.name)
    if not 1 <= len(meshes) <= 32:
        raise ValueError("Se requieren de 1 a 32 mallas en MOD_PARTS")
    graph = bpy.context.evaluated_depsgraph_get()
    files = {}
    images = {}
    engine = profile.get("min_engine", "1.0.0")
    dependencies = profile.get("dependencies", {})
    version_pattern = r"[0-9]{1,3}(?:\.[0-9]{1,3}){0,2}"
    if not re.fullmatch(version_pattern, engine) or not isinstance(dependencies, dict) or len(dependencies) > 16:
        raise ValueError("Revisa min_engine y dependencies")
    manifest = ["[mod]", "name = " + profile["name"], "version = " + profile["version"],
                "game = vs3", "min_engine = " + engine]
    if dependencies:
        manifest.extend(["", "[dependencies]"])
        for dep, minimum in dependencies.items():
            if (not re.fullmatch(r"[a-zA-Z0-9_-]{1,63}", dep) or dep.lower() == folder
                    or not re.fullmatch(version_pattern, minimum)):
                raise ValueError("Dependencia inválida: " + dep)
            manifest.append(f"{dep} = {minimum}")
    manifest.extend(["", "[variant]", f"id = {variant_id}", f"based_on = {arm['zoid_type']}",
                     "name = " + profile["display_name"]])
    limits = {"health": 32767, "armor": 9999, "speed": 2000, "turn": 360,
              "radar_range": 20000, "search_range": 20000, "part_health": 32767,
              "option_energy_permille": 4000, "option_start_percent": 100}
    for key, limit in limits.items():
        if key in profile:
            if type(profile[key]) != int or not 1 <= profile[key] <= limit:
                raise ValueError(f"{key} debe ser un entero entre 1 y {limit}")
            manifest.append(f"{key} = {profile[key]}")
    pods = []
    manifest.extend(["", "[attachments]"])
    for i, obj in enumerate(meshes):
        bone = bound_bone(obj, arm)
        if not bone or not obj.visible_get() or any(m.type == 'ARMATURE' for m in obj.modifiers):
            raise ValueError("Revisa el hueso y la visibilidad de " + obj.name)
        if obj.get("zoids_copy") and not any(c.type == 'COPY_TRANSFORMS' and c.target for c in obj.constraints):
            raise ValueError("Falta la pieza original de " + obj.name)
        slug = re.sub('[^a-zA-Z0-9_-]', '_', obj.name)[:44]
        key = f"p{i:02d}_{slug}_{bone}"
        files[key], path = bake(obj, arm, joints, bone, graph, images)
        target = obj.get("zoids_replace", "").strip()
        if target:
            match = re.fullmatch(r"j([0-9]+)_d([0-9]+)", target)
            if not match or int(match[1]) >= len(joints) or int(match[2]) > 255:
                raise ValueError("Usa jN_dM como en el OBJ de referencia: " + obj.name)
            target_path = "/".join(map(str, path_for(joints, int(match[1])))) or "root"
            path = f"replace:{target_path}@{int(match[2])}:{path}"
        manifest.append(f"{key} = {path}")
        source = (next(c.target for c in obj.constraints if c.type == 'COPY_TRANSFORMS' and c.target)
                  if obj.get("zoids_copy") else obj)
        if source.get("zoids_salvo_part"):
            pods.append((key, source["zoids_salvo_part"], source.get("zoids_per_pod", 1)))
    if pods:
        _, donor, count = pods[0]
        if (len(pods) > 2 or any(p[1:] != (donor, count) for p in pods)
                or type(donor) != int or type(count) != int or not 1 <= donor < 450 or not 1 <= count <= 8):
            raise ValueError("Usa 1 o 2 pods del mismo tipo con 1 a 8 proyectiles por pod")
        manifest.extend(["", "[salvo]", f"part = {donor}", f"per_pod = {count}"])
        manifest.extend(f"pod{i+1} = {p[0]}" for i, p in enumerate(pods))
    parent = Path(bpy.data.filepath).parent / "Exportaciones"
    parent.mkdir(exist_ok=True)
    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S-")
    out = Path(tempfile.mkdtemp(dir=parent, prefix=stamp)) / "mods" / folder
    (out / "models").mkdir(parents=True)
    if images:
        (out / "textures").mkdir()
        for image, number in images.items():
            write_png(image, out / "textures" / f"base_{number:02d}.png")
    for key, stream in files.items():
        (out / "models" / (key + ".zmesh")).write_bytes(stream)
    (out / "mod.ini").write_text("\n".join(manifest) + "\n", encoding="utf-8")
    (out / "README.md").write_text("# " + profile["name"] + "\n\nRequires ZoidsPC with ZVM2 material and installed atlas support. Mods with [salvo] also need VS salvo support.\n\n"
        "Based on the Zoids VS. II decompilation by Jumar Macato: https://github.com/jmacato/ZoidsVSTwo\n", encoding="utf-8")
    return out


class ZOIDS_OT_part(bpy.types.Operator):
    bl_idname = "zoids.part"
    bl_label = "Piezas de ZoidsPC"
    bl_options = {'REGISTER', 'UNDO'}
    action: bpy.props.StringProperty()

    def execute(self, context):
        try:
            if self.action == 'export':
                out = export_mod()
                context.scene["zoids_output"] = str(out)
                self.report({'INFO'}, str(out))
                return {'FINISHED'}
            if self.action == 'open':
                bpy.ops.wm.path_open(filepath=context.scene["zoids_output"])
                return {'FINISHED'}
            obj = context.active_object
            check_source(obj)
            arm, joints, profile = project()
            if self.action == 'same_bone':
                bone = bound_bone(obj, arm)
                if not bone:
                    raise ValueError("Asigna el hueso primero")
                mirror(obj, arm, joints, {"pairs": [[bone, bone, "Z"]]})
                return {'FINISHED'}
            if self.action == 'mirror':
                mirror(obj, arm, joints, profile)
                return {'FINISHED'}
            if self.action == 'suggest':
                context.scene.zoids_bone = suggest(obj, arm)
                return {'FINISHED'}
            bone = context.scene.zoids_bone
            if bone not in arm.data.bones:
                raise ValueError("Elige un hueso")
            if any(o.get("zoids_copy") and any(c.type == 'COPY_TRANSFORMS' and c.target == obj
                   for c in o.constraints) for o in parts().all_objects):
                raise ValueError("Elimina primero la copia antes de reasignar el hueso")
            if self.action == 'pair':
                if not any(bone in pair[:2] for pair in profile["pairs"]):
                    raise ValueError("Este hueso no tiene pareja en el perfil")
                bind(obj, arm, bone)
                mirror(obj, arm, joints, profile)
            elif self.action == 'anchor':
                anchor = bpy.data.objects.new("Anclaje " + obj.name, None)
                parts().objects.link(anchor)
                anchor.empty_display_type = 'ARROWS'
                anchor.empty_display_size = .5
                anchor.matrix_world = obj.matrix_world.normalized()
                bind(anchor, arm, bone)
                world = obj.matrix_world.copy()
                obj.parent = anchor
                obj.parent_type = 'OBJECT'
                obj.matrix_parent_inverse = anchor.matrix_world.inverted()
                obj.matrix_world = world
            else:
                bind(obj, arm, bone)
        except Exception as exc:
            self.report({'ERROR'}, str(exc))
            return {'CANCELLED'}
        return {'FINISHED'}


class ZOIDS_PT_parts(bpy.types.Panel):
    bl_label = "Piezas de variante"
    bl_idname = "ZOIDS_PT_parts"
    bl_space_type = 'VIEW_3D'
    bl_region_type = 'UI'
    bl_category = 'ZoidsPC'

    def draw(self, context):
        layout = self.layout
        arm = next((o for o in context.scene.objects if o.type == 'ARMATURE' and 'zoid_type' in o), None)
        if not arm:
            layout.label(text="Abre un rig de ZoidsPC")
            return
        obj = context.active_object
        col = layout.column()
        col.enabled = context.mode == 'OBJECT'
        if obj:
            col.label(text=obj.name + " · " + (bound_bone(obj, arm) or "sin asignar"))
        col.operator("zoids.part", text="Sugerir por proximidad").action = 'suggest'
        col.prop_search(context.scene, "zoids_bone", arm.data, "bones", text="Hueso")
        bone = arm.data.bones.get(context.scene.zoids_bone)
        if bone and "region" in bone:
            col.label(text=bone["region"])
        col.operator("zoids.part", text="Asignar hueso").action = 'assign'
        col.operator("zoids.part", text="Asignar y reflejar en otra pata").action = 'pair'
        if obj and bound_bone(obj, arm):
            col.prop(obj, "zoids_replace", text="Sustituir (jN_dM)")
            col.label(text="Vacío para añadir sin ocultar")
        if obj and bound_bone(obj, arm) and not obj.get("zoids_copy"):
            col.operator("zoids.part", text="Reflejar asignación actual").action = 'mirror'
            col.operator("zoids.part", text="Reflejar en el mismo hueso (Z local)").action = 'same_bone'
            box = col.box()
            box.label(text="Salva de la variante")
            box.prop(obj, "zoids_salvo_part", text="ID del pod (0 desactiva)")
            if obj.zoids_salvo_part:
                box.prop(obj, "zoids_per_pod", text="Proyectiles por pod")
                box.label(text="La copia hereda estos valores")
        col.operator("zoids.part", text="Crear anclaje virtual").action = 'anchor'
        col.separator()
        col.operator("zoids.part", text="Exportar mod", icon='EXPORT').action = 'export'
        if context.scene.get("zoids_output"):
            col.operator("zoids.part", text="Abrir última exportación").action = 'open'


def register():
    bpy.types.Object.zoids_replace = bpy.props.StringProperty(
        name="Objeto original", description="Grupo del OBJ de referencia, por ejemplo j26_d2",
        get=lambda o: o.get("zoids_replace", ""), set=lambda o, v: o.__setitem__("zoids_replace", v))
    bpy.types.Object.zoids_salvo_part = bpy.props.IntProperty(
        min=0, max=449, get=lambda o: o.get("zoids_salvo_part", 0),
        set=lambda o, v: o.__setitem__("zoids_salvo_part", v))
    bpy.types.Object.zoids_per_pod = bpy.props.IntProperty(
        min=1, max=8, get=lambda o: o.get("zoids_per_pod", 1),
        set=lambda o, v: o.__setitem__("zoids_per_pod", v))
    bpy.types.Scene.zoids_bone = bpy.props.StringProperty(name="Hueso")
    for cls in (ZOIDS_OT_part, ZOIDS_PT_parts):
        bpy.utils.register_class(cls)


def unregister():
    for cls in (ZOIDS_PT_parts, ZOIDS_OT_part):
        bpy.utils.unregister_class(cls)
    del bpy.types.Object.zoids_replace
    del bpy.types.Object.zoids_salvo_part
    del bpy.types.Object.zoids_per_pod
    del bpy.types.Scene.zoids_bone


if __name__ == "__main__":
    register()
