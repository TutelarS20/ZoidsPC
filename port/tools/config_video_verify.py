"""Isolated CONFIG video regression. Copies only; stops only its own PID."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[2]
BASE = ROOT.parent / "perf-scratch" / "cfg2"

def main():
    name = sys.argv[1] if len(sys.argv) > 1 else "headless"
    run = BASE / name
    if not run.exists():
        run.mkdir(parents=True)
        shutil.copytree(ROOT.parent / "save-vs3", run / "save")
        shutil.copy2(ROOT / "build-rel" / "zoids_pc.ini", run / "zoids_pc.ini")
        (run / "shots").mkdir()
    if "prepare" in sys.argv:
        print(run)
        return
    assert not (run / "run.err").exists(), "do not overwrite evidence"
    env = {k: v for k, v in os.environ.items() if not k.startswith("ZOIDS_")}
    env["ZOIDS_SHADOW_MODE"] = "csm"
    script = (
        "UP@930,A@990,R@1050,R@1090,"
        "DOWN@1170,RIGHT@1210,DOWN@1250,A@1290,DOWN@1330,RIGHT@1370,"
        "DOWN@1410,RIGHT@1450,DOWN@1490,RIGHT@1530,"
        "R@1570,RIGHT@1610,UP@1650,A@1690,"
        # Preset, Post FX, Shadow Mode. Start at CSM and cycle through all public modes.
        "R@1730,DOWN@1770,DOWN@1810,RIGHT@1850,RIGHT@1890,RIGHT@1930,"
        "DOWN@1970,RIGHT@2010,RIGHT@2050,RIGHT@2090,"
        "DOWN@2130,DOWN@2170,DOWN@2210,A@2250,A@2290,A@2330,"
        "DOWN@2370,A@2410,A@2450,B@2610")
    if "window" in name:
        # Also exercise fullscreen and its restoration on the SDL window owner.
        script = script.replace("R@1090,", "R@1090,A@1120,A@1150,")
    args = [str(ROOT / "build-rel" / "zoids_bl.exe"), "--game", "vs3",
            "--disc", str(ROOT.parent / "data-vs3"), "--save", str(run / "save"),
            "--config", str(run / "zoids_pc.ini"), "--skip-movies", "--direct",
            "--scale", "1.5", "--aspect", "4:3", "--window", "960x540", "--windowed",
            "--vsync", "--interp", "--upscaler", "off", "--no-fsr-fg", "--input", script,
            "--shot", "1080/240", "--shots", str(run / "shots")]
    if "window" not in name:
        args.append("--headless")
    saved_at = None
    with (run / "run.out").open("wb") as out, (run / "run.err").open("wb") as err:
        p = subprocess.Popen(args, cwd=run, env=env, stdout=out, stderr=err)
        print(f"owned PID {p.pid}; {run}", flush=True)
        try:
            deadline = time.monotonic() + 210
            while p.poll() is None and time.monotonic() < deadline:
                text = (run / "run.err").read_text(errors="replace")
                if "scene config save complete" in text and saved_at is None:
                    saved_at = time.monotonic()
                if saved_at and time.monotonic() - saved_at >= 60:
                    break
                if "[watchdog]" in text:
                    break
                time.sleep(1)
        finally:
            if p.poll() is None:
                p.terminate()
            p.wait(timeout=10)
    text = (run / "run.err").read_text(errors="replace")
    for line in text.splitlines():
        if any(s in line for s in ("scene config", "live targets", "window:", "[watchdog]")):
            print(line)
    assert saved_at and time.monotonic() - saved_at >= 60, "no post-save minute"
    assert "[watchdog]" not in text and not (run / "zoids_hang.txt").exists()
    for expected in ("SHADOW MODE=OFF", "RENDER SCALE=960p", "ASPECT RATIO=16:9",
                     "VSYNC=OFF", "SHADOW MAP SIZE=1024", "SHADOW MAP SIZE=2048",
                     "SHADOW MAP SIZE=4096", "SHADOW MODE=CSM", "INDIRECT LIGHT (SSGI)=ON",
                     "INDIRECT LIGHT (SSGI)=OFF", "INDIRECT LIGHT (SSGI)=TEMPORAL",
                     "VOLUMETRIC LIGHTS=ON", "VOLUMETRIC LIGHTS=OFF", "scene config saved",
                     "gfx: live targets EFB 1706x1056"):
        assert expected in text, f"script missed {expected}"
    shots = sorted((run / "shots").glob("*.bmp"))
    assert any(int(p.stem.split("_")[1]) > 6000 for p in shots), "no sustained frame progress"
    if "window" in name:
        assert "window: live size 1040x620" in text, "window resize not applied"
    print("PASS: scripted CONFIG + 60 post-save seconds; inspect captures:", run / "shots")

if __name__ == "__main__":
    main()
