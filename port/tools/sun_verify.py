"""Renderer-only world-fixed sun checks, using isolated scratch saves/configs."""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import socket
import subprocess
import time


def command(text):
    with socket.create_connection(("127.0.0.1", 56440), timeout=10) as s:
        s.sendall((text + "\n").encode())
        return s.recv(4096).decode().strip()


def run(repo, root, name):
    dest = root / name
    shots = dest / "shots"
    shots.mkdir(parents=True, exist_ok=False)
    shutil.copytree(repo.parent / "save-vs3", dest / "save")
    config = dest / "settings.ini"
    shutil.copyfile(repo / "build-rel/zoids_pc.ini", config)
    env = {k: v for k, v in os.environ.items() if not k.upper().startswith("ZOIDS_")}
    battle = "battle" in name
    player = name.startswith("player")
    last = 6000 if player else 3600
    env.update(ZOIDS_MENU_SCENE="0" if battle and not player else "1", ZOIDS_SUN_LOG="1")
    if "csm" in name:
        env["ZOIDS_SHADOW_MODE"] = "csm"
    if battle:
        env.update(ZOIDS_DEMO_STAGE="26", ZOIDS_DEMO_ZOID="34")
    if player:
        env["ZOIDS_FORCE_STAGE"] = "26"
    argv = [str(repo / "build-rel/zoids_bl.exe"), "--direct", "--game", "vs3",
            "--disc", str(repo.parent / "data-vs3"), "--save", str(dest / "save"),
            "--config", str(config), "--headless", "--skip-movies", "--no-interp",
            "--debug-port", "56440", "--shots", str(shots), "--shot", "600/150"]
    if battle:
        script = "DOWN@930,DOWN@960,A@1080,A@1320,A@1500/120" if player else "A@600/120"
        argv += ["--input", script, "--dbg", "sky=1,sky_weather=1"]
    (dest / "command.json").write_text(json.dumps({
        "argv": argv, "quoted_command": subprocess.list2cmdline(argv),
        "env": {k: v for k, v in env.items() if k.startswith("ZOIDS_")}}, indent=2))
    with (dest / "stdout.log").open("wb") as out, (dest / "stderr.log").open("wb") as err:
        p = subprocess.Popen(argv, cwd=repo, env=env, stdout=out, stderr=err)
        (dest / "pid.txt").write_text(str(p.pid))
        try:
            deadline = time.monotonic() + 240
            turned = released = False
            while not (shots / f"frame_{last:05d}.bmp").exists():
                if p.poll() is not None:
                    if battle and (shots / "frame_03450.bmp").exists() and "reset requested" in (dest / "stderr.log").read_text(errors="replace"):
                        print(name, "natural attract-demo reset after frame 3450", flush=True)
                        break
                    raise RuntimeError(f"{name} exited: {p.returncode}")
                if time.monotonic() > deadline:
                    raise TimeoutError(name)
                if battle and not turned and (shots / ("frame_04500.bmp" if player else "frame_02700.bmp")).exists():
                    print(command("cstick 80 0"), flush=True)
                    turned = True
                if battle and not released and (shots / ("frame_05400.bmp" if player else "frame_03300.bmp")).exists():
                    print(command("release"), flush=True)
                    released = True
                time.sleep(.2)
            time.sleep(.5)
            if p.poll() is None:
                print(name, command("quit"), flush=True)
            p.wait(timeout=15)
        finally:
            if p.poll() is None:
                p.terminate()  # only our own subprocess handle
                p.wait(timeout=15)
    analyze(root)


def analyze(root):
    import numpy as np
    from PIL import Image, ImageDraw
    metrics = {}
    tiles = []
    for dest in sorted(root.glob("*")):
        if not dest.is_dir() or not (dest / "stderr.log").exists():
            continue
        records = {}
        for line in (dest / "stderr.log").read_text(errors="replace").splitlines():
            if "sun-projection:" not in line:
                continue
            line = line[line.index("sun-projection:"):]
            values = dict(re.findall(r"(\w+)=([-\d.,]+)", line))
            records[int(values["frame"])] = values
        rows = []
        for path in sorted((dest / "shots").glob("frame_*.bmp")):
            if "_" in path.stem[6:]:
                continue
            frame = int(path.stem[6:])
            im = Image.open(path).convert("RGB")
            im.save(path.with_suffix(".png"))
            record = records.get(frame)
            row = {"frame": frame}
            if record:
                vec = lambda key: np.array([float(x) for x in record[key].split(",")])
                sun, fwd, right, up = [vec(k) for k in ("sun", "fwd", "right", "up")]
                depth = float(sun @ fwd)
                ndc = [float(sun @ right) / depth / float(record["tan"]) / float(record["aspect"]),
                       float(sun @ up) / depth / float(record["tan"])]
                expected = [(ndc[0]+1)*im.width/2, (1-ndc[1])*im.height/2]
                a = np.asarray(im)
                # Solar core is almost white; restrict to the sky, not terrain/HUD.
                mask = (a[:, :, 0] >= 250) & (a[:, :, 1] >= 240) & (a[:, :, 2] >= 180)
                mask[int(im.height*.68):] = False
                if "battle" in dest.name:
                    yy_grid, xx_grid = np.indices(mask.shape)
                    mask &= (abs(xx_grid-expected[0]) < 80) & (abs(yy_grid-expected[1]) < 80)
                    if depth <= 0:
                        mask[:] = False
                yy, xx = np.where(mask)
                centroid = [float(xx.mean())+.5, float(yy.mean())+.5] if len(xx) else None
                observed = None
                if len(xx):
                    # A ridge can hide the lower disc. Fit the visible UPPER
                    # circular arc, not a biased centroid of the remaining cap.
                    columns = np.unique(xx)
                    edge_x = columns[2:-2].astype(float) + .5
                    edge_y = np.array([np.where(mask[:, x])[0][0] for x in columns[2:-2]], dtype=float)
                    if len(edge_x) >= 8:
                        origin = np.array([edge_x.mean(), edge_y.mean()])
                        x, y = edge_x-origin[0], edge_y-origin[1]
                        fit = np.linalg.lstsq(np.column_stack([2*x, 2*y, np.ones(len(x))]),
                                             x*x+y*y, rcond=None)[0]
                        observed = (fit[:2]+origin).tolist()
                row.update(sun=sun.tolist(), fwd=fwd.tolist(), expected=expected,
                           observed=observed, visible_core_centroid=centroid, core_pixels=len(xx), depth=depth,
                           error_px=float(np.linalg.norm(np.array(observed)-expected)) if observed else None)
            rows.append(row)
            if frame in ((3900, 4500, 4800, 5100, 5700) if "player" in dest.name else (900, 1500, 2100, 2700, 3300)):
                tile = Image.new("RGB", (480, 384), "#131820")
                thumb = im.copy()
                thumb.thumbnail((480, 350))
                tile.paste(thumb, (0, 28))
                draw = ImageDraw.Draw(tile)
                draw.text((8, 7), f"{dest.name} / {frame}", fill="white")
                if dest.name.startswith("player") and "sun" not in row:
                    draw.text((8, 365), "SETUP ONLY - no battle sky sample", fill="#ffcc88")
                if row.get("observed"):
                    x, y = row["expected"]
                    x, y = x*thumb.width/im.width, 28+y*thumb.height/im.height
                    draw.ellipse((x-9, y-9, x+9, y+9), outline="#00ffff", width=1)
                    draw.text((8, 365), f"world projection error {row['error_px']:.3f}px", fill="#00ffff")
                tiles.append(tile)
        metrics[dest.name] = rows
    if tiles:
        sheet = Image.new("RGB", (480*5, 384*((len(tiles)+4)//5)), "#131820")
        for i, tile in enumerate(tiles):
            sheet.paste(tile, ((i%5)*480, (i//5)*384))
        sheet.save(root / "sheet.png")
    (root / "metrics.json").write_text(json.dumps(metrics, indent=2))
    summary = {}
    for name, rows in metrics.items():
        if name.startswith("player"):
            rows = [r for r in rows if r["frame"] >= 4500]
        errors = [r["error_px"] for r in rows if r.get("error_px") is not None]
        suns = [r["sun"] for r in rows if "sun" in r]
        span = np.ptp(suns, axis=0).tolist() if suns else None
        observed = [r["observed"] for r in rows if r.get("observed")]
        fwds = np.array([r["fwd"] for r in rows if "fwd" in r])
        yaw_span = float(np.ptp(np.unwrap(np.arctan2(fwds[:, 0], fwds[:, 2])))*180/np.pi) if len(fwds) else None
        summary[name] = dict(frames=len(rows), sun_component_span=span,
                             sky_frames=len(suns),
                             disc_error_max_px=max(errors) if errors else None,
                             camera_yaw_span_degrees=yaw_span,
                             sun_elevation_degrees=float(np.arcsin(suns[0][1])*180/np.pi) if suns else None,
                             observed_x_span_px=float(np.ptp(np.array(observed)[:, 0])) if observed else None)
        print(name, summary[name], flush=True)
        if "battle" not in name and len(rows) >= 21:
            assert max(span) < 1e-7, f"{name}: sun changed in world space"
            assert len(errors) == len(rows) and max(errors) < 1.5, f"{name}: projection mismatch"
            assert summary[name]["observed_x_span_px"] > 100, f"{name}: screen-locked disc"
        if "battle" in name and suns:
            assert max(span) < 1e-7, f"{name}: battle sun changed with the camera"
    (root / "summary.json").write_text(json.dumps(summary, indent=2))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("mode")
    parser.add_argument("--root", type=Path, default=(Path(__file__).resolve().parents[3] / "perf-scratch/sun-fix"))
    args = parser.parse_args()
    if args.mode == "analyze":
        analyze(args.root)
    else:
        run(Path(__file__).resolve().parents[2], args.root, args.mode)
