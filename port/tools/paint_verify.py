"""Isolated paint verification. Only writes into the explicit scratch root.

Uses renderer readbacks, never desktop/PrintWindow capture. Owned PIDs only.
Run after both builds; requires Pillow/numpy for the final sheet/metrics.
"""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import socket
import statistics
import subprocess
import time


def command(port, text):
    with socket.create_connection(("127.0.0.1", port), timeout=10) as s:
        s.sendall((text + "\n").encode())
        reply = s.makefile("rb").readline().decode().strip()
    if not reply.startswith("ok"):
        raise RuntimeError((text, reply))
    return reply


def run(repo, root, name, build, title, fallback=False):
    dest = root / name
    shots = dest / "shots"
    shots.mkdir(parents=True, exist_ok=False)
    shutil.copytree(repo.parent / "save-vs3", dest / "save")
    config = dest / "settings.ini"
    shutil.copyfile(repo / "build-rel" / "zoids_pc.ini", config)
    # The copy is the only config we edit; never pass an original to the game.
    text = config.read_text()
    text = re.sub(r"(?m)^vsync\s*=.*", "vsync = 0", text)
    text = re.sub(r"(?m)^renderer\s*=.*", "renderer = " + ("sdlgpu" if fallback else "vulkan"), text)
    config.write_text(text)
    env = {k: v for k, v in os.environ.items() if not k.upper().startswith("ZOIDS_")}
    env.update(ZOIDS_PAINT_DIR=str(repo / "build-rel" / "paint"),
               ZOIDS_PAINT="b02:B", ZOIDS_MENU_SCENE="1" if title else "0",
               ZOIDS_SHOT_UI="1", ZOIDS_PAINT_COMPARE="1")
    if title:
        env["ZOIDS_PAINT"] = "b02:gunmetal;metal=.9;rough=.2"
    else:
        env.update(ZOIDS_DEMO_ZOID="34", ZOIDS_DEMO_ZOID2="34",
                   ZOIDS_DEMO_STAGE="6", ZOIDS_FORCE_COLOR="1")
    port = 56220 + (1 if title else 2 if fallback else 0)
    first = 900 if title else 2700
    period = 120
    argv = [str(repo / build / "zoids_bl.exe"), "--direct", "--game", "vs3",
            "--disc", str(repo.parent / "data-vs3"), "--save", str(dest / "save"),
            "--config", str(config), "--skip-movies", "--windowed", "--window", "1280x720",
            "--no-vsync", "--no-interp", "--debug-port", str(port),
            "--shots", str(shots), "--shot", f"{first}/{period}"]
    if not title:
        argv += ["--input", "A@600/120"]
    if fallback:
        argv += ["--headless"]
    cases = [("reference", "b02:B"), ("desert", "b02:desert;metal=0;rough=1"),
             ("gunmetal", "b02:gunmetal;metal=.95;rough=.15"),
             ("wear", "b02:desert;metal=.2;rough=.8;wear=.7"),
             ("two", "p1=b02:desert;metal=0;rough=1,p2=b02:gunmetal;metal=.95;rough=.15"),
             ("two-swapped", "p1=b02:gunmetal;metal=.95;rough=.15,p2=b02:desert;metal=0;rough=1"),
             ("vanilla", "off"), ("restored", "b02:B")]
    if title:
        cases = [("title-gunmetal", env["ZOIDS_PAINT"])]
    if fallback:
        cases = [("cpu-reference", "b02:B"), ("cpu-desert", "b02:desert")]
    record = {"argv": argv, "env": {k: v for k, v in env.items() if k.startswith("ZOIDS_")}, "cases": []}
    (dest / "command.json").write_text(json.dumps(record, indent=2))
    with (dest / "stdout.log").open("wb") as out, (dest / "stderr.log").open("wb") as err:
        p = subprocess.Popen(argv, cwd=repo, env=env, stdout=out, stderr=err)
        (dest / "pid.txt").write_text(str(p.pid))
        try:
            deadline = time.monotonic() + 240
            for index, (label, spec) in enumerate(cases):
                frame = first + index * period
                # Native final-UI readback is emitted after the same-frame comparisons.
                shot = shots / f"frame_{frame:05d}.bmp"
                while not shot.exists() or shot.stat().st_size < 100:
                    if p.poll() is not None:
                        raise RuntimeError(f"{name}: process exited {p.returncode}")
                    if time.monotonic() > deadline:
                        raise TimeoutError(f"{name}: waiting for {shot}")
                    time.sleep(.1)
                # Wait for GPU comparison and final UI readback completion in the log,
                # not just the existence of the initially saved BMP.
                if not fallback and spec != "off":
                    marker = f"frame={frame} pair=9"
                    while marker not in (dest / "stderr.log").read_text(errors="replace"):
                        if p.poll() is not None or time.monotonic() > deadline:
                            raise RuntimeError(f"{name}: missing paint comparisons at {frame}")
                        time.sleep(.1)
                record["cases"].append({"label": label, "spec": spec, "frame": frame})
                print(name, frame, label, flush=True)
                if index + 1 < len(cases):
                    reply = command(port, "paint " + cases[index+1][1])
                    record["cases"][-1]["next_reply"] = reply
                    # This tests the queued live API, not restart-only environment parsing.
            command(port, "quit")
            p.wait(timeout=15)
        finally:
            if p.poll() is None:
                p.terminate()  # only the process handle created above
                p.wait(timeout=15)
            (dest / "protocol.json").write_text(json.dumps(record, indent=2))
    return dest


def analyze(root):
    from PIL import Image, ImageDraw
    import numpy as np
    rows, metrics = [], {}
    for protocol in sorted(root.glob("*/protocol.json")):
        record = json.loads(protocol.read_text())
        for case in record["cases"]:
            stem = protocol.parent / "shots" / f"frame_{case['frame']:05d}"
            path = Path(str(stem) + "_paint_on.bmp")
            if not path.exists():
                path = Path(str(stem) + ".bmp")
            if not path.exists():
                continue
            im = Image.open(path).convert("RGB")
            # Reviewed reference bounding crop, including the foreground Zoid's
            # head/feet/tail but excluding the HUD/sky. Other poses use a broad crop.
            w, h = im.size
            box = ((int(w*.28), int(h*.29), int(w*.83), int(h*.89))
                   if case["label"] == "reference" else
                   (int(w*.45), int(h*.53), int(w*.73), int(h*.98))
                   if case["label"] == "title-gunmetal" else
                   (int(w*.25), int(h*.22), int(w*.78), int(h*.85)))
            off = Path(str(stem) + "_paint_off.bmp")
            if off.exists() and case["label"] == "reference":
                vanilla = Image.open(off).convert("RGB")
                vanilla.save(protocol.parent / "same-tick-vanilla.png")
                tile = Image.new("RGB", (1000, 330), "#151923")
                tile.paste(vanilla.resize((540, 304)), (0, 26))
                vcrop = vanilla.crop(box)
                vcrop.thumbnail((450, 300))
                tile.paste(vcrop, (550, 26))
                ImageDraw.Draw(tile).text((8, 6), protocol.parent.name+" / SAME-TICK VANILLA", fill="white")
                rows.append(tile)
            crop = im.crop(box)
            crop.save(protocol.parent / (case["label"] + "-crop.png"))
            im.save(protocol.parent / (case["label"] + ".png"))
            tile = Image.new("RGB", (1000, 330), "#151923")
            tile.paste(im.resize((540, 304)), (0, 26))
            crop.thumbnail((450, 300))
            tile.paste(crop, (550, 26))
            ImageDraw.Draw(tile).text((8, 6), protocol.parent.name + " / " + case["label"], fill="white")
            rows.append(tile)
            if off.exists():
                a = np.asarray(im.crop(box), dtype=float)
                b = np.asarray(Image.open(off).convert("RGB").crop(box), dtype=float)
                delta = a-b
                changed = np.max(abs(delta), axis=2) > 1
                mse = float(np.mean(delta*delta))
                metrics[protocol.parent.name+"/"+case["label"]] = {
                    "crop": box, "mae": float(np.mean(abs(delta))),
                    "rmse": mse**.5, "psnr": float(10*np.log10(255**2/mse)) if mse else 999,
                    "on_mean": float(a.mean()), "off_mean": float(b.mean()),
                    "on_clipped_fraction": float(np.mean(np.max(a, axis=2) >= 254)),
                    "changed_pixels": int(changed.sum()),
                    "changed_on_mean": float(a[changed].mean()) if changed.any() else 0,
                    "changed_off_mean": float(b[changed].mean()) if changed.any() else 0,
                    "changed_on_clipped_fraction": float(np.mean(np.max(a[changed], axis=1) >= 254)) if changed.any() else 0}
    if rows:
        sheet = Image.new("RGB", (1000, 330*len(rows)))
        for i, row in enumerate(rows):
            sheet.paste(row, (0, 330*i))
        sheet.save(root / "sheet.png")
    for log in root.glob("*/stderr.log"):
        pairs = re.findall(r"paint-bench: frame=(\d+) pair=\d+ off_ms=([\d.]+) on_ms=([\d.]+)", log.read_text(errors="replace"))
        if pairs:
            off = [float(x[1]) for x in pairs]
            on = [float(x[2]) for x in pairs]
            metrics[log.parent.name+"/timing"] = {
                "samples": len(pairs), "off_median_ms": statistics.median(off),
                "on_median_ms": statistics.median(on),
                "paired_delta_median_ms": statistics.median(b-a for a,b in zip(off,on))}
            for frame in sorted({x[0] for x in pairs}):
                subset = [(float(a), float(b)) for f,a,b in pairs if f == frame]
                metrics[log.parent.name+"/timing/"+frame] = {
                    "off_median_ms": statistics.median(a for a,b in subset),
                    "on_median_ms": statistics.median(b for a,b in subset),
                    "paired_delta_median_ms": statistics.median(b-a for a,b in subset)}
    (root / "metrics.json").write_text(json.dumps(metrics, indent=2))
    print(json.dumps(metrics, indent=2), flush=True)


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", type=Path, required=True)
    ap.add_argument("--mode", choices=["battle", "title", "fallback", "analyze"], required=True)
    ap.add_argument("--run-name")
    args = ap.parse_args()
    repo = Path(__file__).resolve().parents[2]
    args.root.mkdir(parents=True, exist_ok=True)
    if args.mode == "analyze":
        analyze(args.root)
    else:
        run(repo, args.root, args.run_name or args.mode, "build-pc" if args.mode == "fallback" else "build-rel",
            args.mode == "title", args.mode == "fallback")
