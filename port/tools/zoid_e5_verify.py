"""E5 isolated capture (host Python) and pose/mesh comparison (Blender Python).

Host: python -I port/tools/zoid_e5_verify.py plain|pose|sheet
Blender: blender -b saber_rig.blend -P this.py -- fixture|compare
"""
import json
import os
from pathlib import Path
import sys

REPO = Path(__file__).resolve().parents[2]
SCRATCH = REPO.parent / "perf-scratch/zoid-e5"
DUMP = REPO.parent / "perf-scratch/zoid-e2"


def capture(name):
    import shutil
    import subprocess
    import time
    from PIL import Image
    SCRATCH.mkdir(exist_ok=True)
    for folder in ("data-vs3", "data-pc"):
        if not (SCRATCH / folder).exists():
            shutil.copytree(REPO.parent / folder, SCRATCH / folder)
    run = SCRATCH / (name + "-" + time.strftime("%Y%m%d-%H%M%S"))
    (run / "shots").mkdir(parents=True)
    shutil.copytree(REPO.parent / "save-vs3", run / "save")
    shutil.copy2(REPO / "build-rel/zoids_pc.ini", run / "check.ini")
    env = {k: v for k, v in os.environ.items() if not k.startswith("ZOIDS_")}
    env.update(ZOIDS_MENU_SCENE="1", ZOIDS_SCENE_MOTION="0,0",
               ZOIDS_DUMP_ZOID=str(run / "saber.json"))
    if name == "pose":
        env["ZOIDS_SCENE_POSE"] = str(DUMP / "test_pose.json")
    args = [str(REPO / "build-rel/zoids_bl.exe"), "--direct", "--headless",
            "--skip-movies", "--game", "vs3", "--disc", str(SCRATCH / "data-vs3"),
            "--save", str(run / "save"), "--config", str(run / "check.ini"),
            "--shots", str(run / "shots"), "--shot", "1500"]
    with open(run / "run.out", "w") as out, open(run / "run.err", "w") as err:
        process = subprocess.Popen(args, cwd=REPO, env=env, stdout=out, stderr=err)
        try:
            deadline = time.monotonic() + 240
            shot = run / "shots/frame_01500.bmp"
            while process.poll() is None and time.monotonic() < deadline:
                if shot.exists():
                    try:
                        with Image.open(shot) as image:
                            image.load()
                            image.save(shot.with_suffix(".png"))
                        break
                    except OSError:
                        pass
                time.sleep(0.5)
            else:
                raise RuntimeError(f"capture failed: {run}")
        finally:
            if process.poll() is None:
                process.terminate()  # Only the PID owned by this Popen.
            process.wait()
    log = (run / "run.err").read_text(errors="replace")
    if "zoid dump: wrote" not in log or "scene pose: FAILED" in log:
        raise RuntimeError(f"dump/pose failed: {run}")
    subprocess.run([sys.executable, "-I", str(REPO / "port/tools/zoid_dump_check.py"),
                    str(run / "saber.json")], check=True)
    (SCRATCH / (name + ".path")).write_text(str(run))
    if name == "plain":
        for suffix in (".json", ".obj", ".skin.json"):
            shutil.copy2(run / ("saber" + suffix), DUMP / ("saber" + suffix))
    print(run, flush=True)


def sheet():
    from PIL import Image, ImageDraw
    result = Image.new("RGB", (1000, 500))
    draw = ImageDraw.Draw(result)
    for index, name in enumerate(("plain", "pose")):
        run = Path((SCRATCH / (name + ".path")).read_text())
        with Image.open(run / "shots/frame_01500.png") as image:
            crop = image.crop((1070, 690, 1570, 1080))
            result.paste(crop, (index * 500, 40))
        draw.text((index * 500 + 10, 10), name + " (j36 front leg + j48 head)" if index else
                  "plain held idle", fill="white")
    result.save(SCRATCH / "comparison.png")
    print(SCRATCH / "comparison.png")


def blender(mode):
    import bpy
    import math
    import numpy as np
    from mathutils import Matrix, Quaternion, Vector
    arm = next(o for o in bpy.data.objects if o.type == "ARMATURE")
    if mode == "fixture":
        # Weighted front-right upper leg and actual weighted head, not j11.
        for index, angle in ((36, 25), (48, 20)):
            bone = arm.pose.bones[f"j{index}"]
            bone.rotation_mode = "QUATERNION"
            bone.rotation_quaternion = Quaternion((0, 1, 0), math.radians(angle))
        bpy.context.view_layer.update()
        bpy.ops.wm.save_as_mainfile(filepath=str(DUMP / "test_pose.blend"))
        return
    sys.path.insert(0, str(REPO / "port/tools"))
    from zoid_blender_import import read_obj
    posed = Path((SCRATCH / "pose.path").read_text())
    game_vertices = read_obj(posed / "saber.obj")[0]
    mesh = next(o for o in bpy.data.objects if o.type == "MESH")
    evaluated = mesh.evaluated_get(bpy.context.evaluated_depsgraph_get())
    C_inv = np.linalg.inv(np.array(arm["zoid_import_matrix"], dtype=np.float64))
    transform = C_inv @ np.array(evaluated.matrix_world)
    blender_vertices = [(transform @ np.array([*v.co, 1.0]))[:3]
                        for v in evaluated.data.vertices]
    if len(game_vertices) != len(blender_vertices):
        raise ValueError("vertex counts differ")
    distances = [float(np.linalg.norm(np.array(g) - b))
                 for g, b in zip(game_vertices, blender_vertices)]
    rest = json.loads((DUMP / "saber.json").read_text())
    game = json.loads((posed / "saber.json").read_text())
    errors = []
    origin = np.array(Matrix.Translation(Vector(arm.get("zoid_rig_origin", (0, 0, 0)))))
    for joint, actual in zip(rest["joints"], game["joints"]):
        bone = arm.pose.bones[f"j{joint['index']}"]
        rest_world = np.array([*joint["world_matrix"], (0, 0, 0, 1)])
        correction = np.linalg.inv(origin @ np.array(bone.bone.matrix_local)) @ rest_world
        expected = C_inv @ np.array(arm.matrix_world) @ np.array(bone.matrix) @ correction
        errors.append(float(np.max(np.abs(expected[:3] - np.array(actual["world_matrix"])))))
    report = {"vertex_count": len(distances), "max_vertex_distance": max(distances),
              "rms_vertex_distance": math.sqrt(sum(d*d for d in distances) / len(distances)),
              "max_actual_game_joint_matrix_error": max(errors)}
    (SCRATCH / "mesh-parity.json").write_text(json.dumps(report, indent=2))
    print(report)


if __name__ == "__main__":
    if "--" in sys.argv:
        blender(sys.argv[sys.argv.index("--") + 1])
    elif sys.argv[1] == "sheet":
        sheet()
    else:
        capture(sys.argv[1])
