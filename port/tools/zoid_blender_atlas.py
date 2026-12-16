"""Import the UV/material groups of a matching single-atlas E2 mesh into Blender.
Run on a clean modeling template with -- <atlas directory> <letter> <new blend>.
"""
import json
from pathlib import Path
import sys
import bpy


def apply_atlas(folder, letter):
    data = json.loads((folder / "materials.json").read_text(encoding="utf-8"))
    stem = data["model"]
    arm, = [o for o in bpy.context.scene.objects if o.type == "ARMATURE" and "zoid_type" in o]
    source = Path(bpy.data.filepath).parent / arm["zoid_source"]
    obj = bpy.data.objects[stem]
    mesh = obj.data
    if source.stem != stem or obj.parent != arm or mesh.materials or letter not in data["letters"]:
        raise ValueError("Use a matching clean template and an installed atlas letter")
    # Face order is the one preserved by zoid_blender_import.py.
    counts = {}
    for line in source.with_suffix(".obj").read_text().splitlines():
        if line.startswith("o "):
            key = line.split()[1].removesuffix("_env")
            counts[key] = 0
        if line.startswith("f "):
            counts[key] += 1
    groups = data["groups"]
    if sum(counts.values()) != len(mesh.polygons) or any(
            groups[k]["triangle_count"] != n for k, n in counts.items()):
        raise ValueError("E2 and HSD face groups differ")
    materials = {}
    for code in data["letters"]:
        image = bpy.data.images.load(str(folder / f"{stem}_{code}.png"), check_existing=False)
        image.pack()
        image["zoids_atlas"] = code
        image.use_fake_user = True
        for group in groups.values():
            d = group["dobj_index"]
            if (code, d) in materials:
                continue
            hsd = group["material"]
            material = bpy.data.materials.new(f"{stem} {code} | HSD {d}")
            materials[code, d] = material
            material.use_fake_user = True
            material["zoids_base"] = arm["zoid_type"]
            material["hsd_rendermode"] = group["rendermode"]
            for key, value in hsd.items():
                material["hsd_" + key] = value
            tree = material.node_tree
            bs = next(n for n in tree.nodes if n.type == 'BSDF_PRINCIPLED')
            bs.inputs["Roughness"].default_value = (2/(hsd["shininess"]+2))**.25
            bs.inputs["Specular Tint"].default_value = [v/255 for v in hsd["specular"][:3]]+[1.]
            bs.inputs["Specular IOR Level"].default_value = sum(hsd["specular"][:3])/1530
            tex = tree.nodes.new("ShaderNodeTexImage")
            tex.location = (-480, 280)
            tex.image = image
            tree.nodes.active = tex
            tree.links.new(tex.outputs["Color"], bs.inputs["Base Color"])
    slots = {}
    offset = 0
    for key, n in counts.items():
        d = groups[key]["dobj_index"]
        if d not in slots:
            slots[d] = len(mesh.materials)
            mesh.materials.append(materials[letter, d])
        for face in mesh.polygons[offset:offset+n]:
            face.material_index = slots[d]
        offset += n
    # Captured UV0 is GX top-down. Blender UVs are bottom-up.
    for loop in mesh.uv_layers.active.data:
        loop.uv.y = 1 - loop.uv.y
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type == "VIEW_3D":
                shading = area.spaces.active.shading
                shading.type = "SOLID"
                shading.color_type = "TEXTURE"
    return materials


if __name__ == "__main__":
    folder, letter, target = sys.argv[sys.argv.index("--")+1:]
    if Path(target).exists():
        raise FileExistsError(target)
    apply_atlas(Path(folder), letter)
    bpy.ops.wm.save_as_mainfile(filepath=target)
