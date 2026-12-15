"""Isolated, renderer-readback slope shadow regression captures."""
import argparse
import json
import math
import os
from pathlib import Path
import re
import shutil
import socket
import subprocess
import time


def analyze():
    from PIL import Image, ImageDraw, ImageEnhance
    root = Path(__file__).resolve().parents[3] / "perf-scratch/shadow-slope"
    sheet = Image.new("RGB", (1440, 1140), "#131820")
    for row, name in enumerate(("before", "after")):
        for col, frame in enumerate((900, 1260, 2160)):
            path = root / name / "shots" / f"frame_{frame:05d}.png"
            im = Image.open(path).convert("RGB")
            tile = Image.new("RGB", (480, 420), "#131820")
            tile.paste(im.resize((480, 270)), (0, 24))
            crop = ImageEnhance.Brightness(im.crop((780, 690, 1560, 1080))).enhance(3)
            crop.thumbnail((240, 120))
            tile.paste(crop, (120, 296))
            ImageDraw.Draw(tile).text((8, 6), f"{name} / {frame} (inset: 3x exposure)", fill="white")
            sheet.paste(tile, (col * 480, row * 420))
    for col, (name, frame) in enumerate((("battle", 2700), ("battle-sunset", 3120))):
        path = root / name / "shots" / f"frame_{frame:05d}.png"
        if path.exists():
            sheet.paste(Image.open(path).convert("RGB").resize((480, 270)), (col*480, 864))
            ImageDraw.Draw(sheet).text((col*480+8, 846), f"{name} / {frame}", fill="white")
    sheet.save(root / "sheet.png")
    metrics = {}
    for dest in sorted(root.iterdir()):
        if not dest.is_dir() or not (dest / "stderr.log").exists():
            continue
        text = (dest / "stderr.log").read_text(errors="replace")
        rows = []
        for line in text.splitlines():
            if "sun-projection:" not in line:
                continue
            v = dict(re.findall(r"(\w+)=([-\d.,]+)", line))
            vec = lambda k: [float(x) for x in v[k].split(",")]
            dot = lambda a, b: sum(x*y for x, y in zip(a, b))
            sun = vec("sun")
            depth = dot(sun, vec("fwd"))
            xy = None
            if depth > 0:
                xy = [(1 + dot(sun, vec("right")) / depth / float(v["tan"]) / float(v["aspect"])) * 960,
                      (1 - dot(sun, vec("up")) / depth / float(v["tan"])) * 540]
            rows.append(dict(frame=int(v["frame"]), sun=sun, sun_pixel=xy))
        metrics[dest.name] = dict(
            samples=rows, csm_submitted=bool(re.search(r"CSM CPU \d+/\d+, GPU-TL [1-9]", text)))
    # Analytic ray/plane sanity check, not a renderer pixel-length measurement.
    # +X is sunward; y=slope*x; actual incoming rays travel along -sun.
    sx, sy = math.cos(math.radians(5)), math.sin(math.radians(5))
    distances = {str(slope): sx / (sy - slope*sx) for slope in (0, .04, .2)}
    assert distances["0.04"] > distances["0"] > 0
    assert distances["0.2"] < 0  # backwards intersection: projector UVs cannot reject it
    metrics["analytic_5_degree_length_per_height"] = distances
    (root / "verification.json").write_text(json.dumps(metrics, indent=2))


def run(name):
    from PIL import Image
    repo = Path(__file__).resolve().parents[2]
    dest = repo.parent / "perf-scratch/shadow-slope" / name
    shots = dest / "shots"
    shots.mkdir(parents=True, exist_ok=False)
    shutil.copytree(repo.parent / "save-vs3", dest / "save")
    config = dest / "settings.ini"
    shutil.copyfile(repo / "build-rel/zoids_pc.ini", config)
    env = {k: v for k, v in os.environ.items() if not k.upper().startswith("ZOIDS_")}
    battle = "battle" in name
    env.update(ZOIDS_MENU_SCENE="0" if battle else "1", ZOIDS_SUN_LOG="1")
    if battle:
        env.update(ZOIDS_DEMO_STAGE="26", ZOIDS_DEMO_ZOID="34")
    argv = [str(repo / "build-rel/zoids_bl.exe"), "--direct", "--game", "vs3",
            "--disc", str(repo.parent / "data-vs3"), "--save", str(dest / "save"),
            "--config", str(config), "--headless", "--skip-movies", "--no-interp",
            "--debug-port", "56445", "--shots", str(shots),
            "--shot", "900/60" if "sunset" in name else "900/180"]
    if battle:
        argv += ["--input", "A@600/120", "--dbg",
                 "sky=1,sky_preset=2" if "sunset" in name else "sky=1"]
    (dest / "command.json").write_text(json.dumps({
        "argv": argv, "quoted_command": subprocess.list2cmdline(argv),
        "env": {k: v for k, v in env.items() if k.startswith("ZOIDS_")}}, indent=2))
    last = 3420 if "sunset" in name else 3060 if battle else 2160
    with (dest / "stdout.log").open("wb") as out, (dest / "stderr.log").open("wb") as err:
        p = subprocess.Popen(argv, cwd=repo, env=env, stdout=out, stderr=err)
        (dest / "pid.txt").write_text(str(p.pid))
        try:
            deadline = time.monotonic() + 240
            while not (shots / f"frame_{last:05d}.bmp").exists():
                if p.poll() is not None:
                    raise RuntimeError(f"{name}: exit {p.returncode}")
                if time.monotonic() > deadline:
                    raise TimeoutError(name)
                time.sleep(.2)
            time.sleep(.5)
            with socket.create_connection(("127.0.0.1", 56445), timeout=10) as s:
                s.sendall(b"quit\n")
                print(name, p.pid, s.recv(4096).decode().strip(), flush=True)
            p.wait(timeout=15)
        finally:
            if p.poll() is None:
                # Stop only the process returned by our Popen, never by image name.
                p.terminate()
                p.wait(timeout=15)
    for path in sorted(shots.glob("*.bmp")):
        Image.open(path).save(path.with_suffix(".png"))
    print(dest, flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("name")
    name = parser.parse_args().name
    analyze() if name == "analyze" else run(name)
