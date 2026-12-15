"""Isolated E4 captures; run with host Python from the repository root."""
import os
from pathlib import Path
import shutil
import subprocess
import time
import sys
import re
import tempfile

from PIL import Image, ImageDraw


def main():
    repo = Path(__file__).resolve().parents[2]
    if "--self-test" in sys.argv:
        cache = (repo / "build-rel/CMakeCache.txt").read_text()
        compiler = re.search(r"^CMAKE_C_COMPILER:\w+=(.+)$", cache, re.M)[1]
        with tempfile.TemporaryDirectory(
                prefix="zoid-e4-", dir=Path(os.environ["LOCALAPPDATA"]) / "Temp/opencode") as temp:
            exe = str(Path(temp) / "pose_test.exe")
            subprocess.run([compiler, "-nostdinc", "-include", "include/pc_compat.h",
                            "-I", "include", "-ffreestanding", "-fno-builtin",
                            "-Wall", "-Wextra", "-Werror", "-Wno-macro-redefined",
                            "port/tools/zoid_pose_test.c", "src/sdk/math/matrix.c",
                            "port/game/mtx.c", "-o", exe], cwd=repo, check=True)
            subprocess.run([exe], check=True)
        return
    base = repo.parent
    scratch = base / "perf-scratch/zoid-e4"
    scratch.mkdir(exist_ok=True)
    if "--compare" in sys.argv:
        sheet = Image.new("RGB", (1000, 470))
        draw = ImageDraw.Draw(sheet)
        for i, name in enumerate(("plain", "pose")):
            run = Path((scratch / (name + ".path")).read_text())
            with Image.open(run / "shots/frame_01500.png") as image:
                sheet.paste(image.crop((1050, 650, 1550, 1080)), (i * 500, 40))
            draw.text((i * 500 + 10, 10), name, fill="white")
        sheet.save(scratch / "comparison.png")
        print(scratch / "comparison.png")
        return
    for folder in ("data-vs3", "data-pc"):
        if not (scratch / folder).exists():
            shutil.copytree(base / folder, scratch / folder)
    for name in (("pose",) if "--pose-only" in sys.argv else ("plain", "pose")):
        run = scratch / (name + "-" + time.strftime("%Y%m%d-%H%M%S"))
        (run / "shots").mkdir(parents=True)
        shutil.copytree(base / "save-vs3", run / "save")
        shutil.copy2(repo / "build-rel/zoids_pc.ini", run / "check.ini")
        env = {k: v for k, v in os.environ.items() if not k.startswith("ZOIDS_")}
        env.update(ZOIDS_MENU_SCENE="1", ZOIDS_SCENE_MOTION="0,0",
                   ZOIDS_DUMP_ZOID=str(run / "saber.json"))
        if name == "pose":
            env["ZOIDS_SCENE_POSE"] = str(base / "perf-scratch/zoid-e2/test_pose.json")
        args = [str(repo / "build-rel/zoids_bl.exe"), "--direct", "--headless",
                "--skip-movies", "--game", "vs3", "--disc", str(scratch / "data-vs3"),
                "--save", str(run / "save"), "--config", str(run / "check.ini"),
                "--shots", str(run / "shots"), "--shot", "1500"]
        with open(run / "run.out", "w") as out, open(run / "run.err", "w") as err:
            p = subprocess.Popen(args, cwd=repo, env=env, stdout=out, stderr=err)
            try:
                deadline = time.monotonic() + 240
                shot = run / "shots/frame_01500.bmp"
                while p.poll() is None and time.monotonic() < deadline:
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
                    raise RuntimeError(f"capture failed: {run}, exit {p.poll()}")
            finally:
                if p.poll() is None:
                    p.terminate()  # only this Popen's PID
                p.wait()
        log = (run / "run.err").read_text(errors="replace")
        if "zoid dump: wrote" not in log or "scene pose: FAILED" in log:
            raise RuntimeError(f"export failed: {run}")
        print(name, run, flush=True)
        subprocess.run(["python", "-I", "port/tools/zoid_dump_check.py",
                        str(run / "saber.json")], cwd=repo, check=True)
        with open(scratch / (name + ".path"), "w") as stream:
            stream.write(str(run))


if __name__ == "__main__":
    main()
