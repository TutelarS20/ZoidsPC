"""Same-frame AO/CSM coverage check; isolated config/save, owned PID only."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[2]
BASE = ROOT.parent / "perf-scratch" / "ao1"


def analyze(run):
    """No launch: quantify saved pairs and make full-resolution dust crops."""
    import re
    import statistics
    import numpy as np
    from PIL import Image, ImageDraw
    pairs = re.findall(r"ao_off_ms=([\d.]+) ao_on_ms=([\d.]+)",
                       (run / "run.err").read_text(errors="replace"))
    off, on = zip(*[(float(a), float(b)) for a, b in pairs])
    print(f"{len(pairs)} pairs: full replay median off={statistics.median(off):.4f} "
          f"on={statistics.median(on):.4f} "
          f"paired delta={statistics.median(b-a for a,b in zip(off,on)):.4f} ms")
    shots = run / "shots"
    for path in sorted(shots.glob("*_coverage.png")):
        stem = path.stem.removesuffix("_coverage")
        def load(suffix):
            return np.asarray(Image.open(shots / (stem + suffix + ".png")).convert("RGB")).astype(float)
        mask = load("_coverage")[:, :, 0]
        fixed, old, noao, nocsm = map(load, ("_ao_on", "_unmasked", "_ao_off", "_csm_off"))
        # A small pixel halo avoids linearly filtered coverage boundaries.
        from PIL import ImageFilter
        zero = np.asarray(Image.fromarray(mask.astype("uint8")).filter(ImageFilter.MaxFilter(3))) == 0
        covered = mask > 128
        change = (fixed - old).mean(axis=2)
        ao = (noao - fixed).mean(axis=2)
        csm = (nocsm - fixed).mean(axis=2)
        print(stem, "covered", int(covered.sum()),
              "covered brightening", round(float(change[covered].mean()), 3) if covered.any() else 0,
              "clear AO pixels", int(((ao > 1) & zero).sum()),
              "clear CSM pixels", int(((csm > 1) & zero).sum()))
        assert np.max(np.abs((fixed-old)[zero]), initial=0) <= 1, "uncovered surface changed"
        assert np.min(fixed-old) >= -1, "mask unexpectedly darkened scene"
        if covered.sum() > 5000:
            suffixes = ("_unmasked", "_ao_on", "_ao_off", "_ao_view", "_coverage", "_csm_off")
            crop = (650, 650, 1350, 1000)
            sheet = Image.new("RGB", (1400, 1050))
            draw = ImageDraw.Draw(sheet)
            for i, suffix in enumerate(suffixes):
                im = Image.open(shots / (stem + suffix + ".png")).crop(crop)
                x, y = i % 2 * 700, i // 2 * 350
                sheet.paste(im, (x, y))
                draw.text((x + 5, y + 5), suffix, fill="yellow")
            sheet.save(run / (stem + "_inspection.png"))


def main():
    name = sys.argv[1] if len(sys.argv) > 1 else "battle"
    run = BASE / name
    if "analyze" in sys.argv:
        analyze(run)
        return
    run.mkdir(parents=True, exist_ok=False)
    shutil.copytree(ROOT.parent / "save-vs3", run / "save")
    shutil.copy2(ROOT / "build-rel" / "zoids_pc.ini", run / "zoids_pc.ini")
    (run / "shots").mkdir()
    env = {k: v for k, v in os.environ.items() if not k.startswith("ZOIDS_")}
    env.update(ZOIDS_MENU_SCENE="0", ZOIDS_DEMO_NOW="1", ZOIDS_DEMO_STAGE="6",
               ZOIDS_SHADOW_MODE="csm", ZOIDS_GTAO="1", ZOIDS_POST_VIEW="7",
               ZOIDS_SURFACE_COMPARE="1", ZOIDS_NO_AUDIO="1", ZOIDS_RAIN_OVERRIDE="0.5")
    args = [str(ROOT / "build-rel" / "zoids_bl.exe"), "--game", "vs3",
            "--disc", str(ROOT.parent / "data-vs3"), "--save", str(run / "save"),
            "--config", str(run / "zoids_pc.ini"), "--direct", "--headless",
            "--skip-movies", "--shot", "2400/120", "--shots", str(run / "shots")]
    with (run / "run.out").open("wb") as out, (run / "run.err").open("wb") as err:
        p = subprocess.Popen(args, cwd=run, env=env, stdout=out, stderr=err)
        print(f"owned PID {p.pid}; {run}", flush=True)
        try:
            deadline = time.monotonic() + 200
            while p.poll() is None and time.monotonic() < deadline:
                # A demo can finish and soft-reset before frame 3360. Stop
                # after three complete comparisons and a broad effect instead.
                from PIL import Image
                masks = list((run / "shots").glob("*_coverage.bmp"))
                broad = False
                for mask in masks:
                    try:
                        histogram = Image.open(mask).getchannel("R").histogram()
                        broad |= sum(histogram[129:]) > 5000
                    except OSError:
                        pass  # readback is still saving
                if (len(masks) >= 3 and broad) or (run / "shots" / "frame_03360_coverage.bmp").exists():
                    break
                time.sleep(0.5)
        finally:
            if p.poll() is None:
                p.terminate()
            p.wait(timeout=10)
    assert len(list((run / "shots").glob("*_coverage.bmp"))) >= 3, "capture incomplete"
    assert not (run / "zoids_hang.txt").exists(), "watchdog fired"
    from PIL import Image
    for path in (run / "shots").glob("*.bmp"):
        Image.open(path).save(path.with_suffix(".png"))
    print("PASS: inspect same-frame ao_on/off, unmasked, csm_off, ao_view and coverage PNGs")


if __name__ == "__main__":
    main()
