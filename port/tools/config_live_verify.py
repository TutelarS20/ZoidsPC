"""Isolated CONFIG regression; no writes to installed data/save/config."""
import os
from array import array
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[2]
BASE = ROOT.parent / "perf-scratch" / "cfg1"

def check_output(run):
    text = (run / "run.err").read_text(errors="replace")
    states = [(float(g), int(f)) for g, f in re.findall(
        r"mixer: output gain=([0-9.]+) frame=(\d+)", text)]
    samples = array("f")
    with (run / "output.f32").open("rb") as stream:
        samples.frombytes(stream.read())
    assert len(states) >= 4, "device did not observe all three live toggles"
    nonzero_intervals = 0
    for i, (gain, frame) in enumerate(states):
        end = states[i + 1][1] * 2 if i + 1 < len(states) else len(samples)
        segment = samples[frame * 2:end]
        peak = max(map(abs, segment), default=0.0)
        if gain == 0:
            assert peak == 0, "muted device output contains nonzero samples"
        elif peak > 0:
            nonzero_intervals += 1
        print(f"device frames {frame}..{end // 2}: gain={gain:.0f} peak={peak:.6f}")
    assert nonzero_intervals >= 2, "no audible signal before/after live unmute"
    assert "[watchdog]" not in text, "unexpected game watchdog"
    print("device mute/unmute PCM PASS")

def main():
    name = sys.argv[1] if len(sys.argv) > 1 else "fixed"
    run = BASE / name
    if "check" in sys.argv:
        check_output(run)
        return
    if not run.exists():
        run.mkdir(parents=True)
        shutil.copytree(ROOT.parent / "save-vs3", run / "save")
        shutil.copy2(ROOT / "build-rel" / "zoids_pc.ini", run / "zoids_pc.ini")
        (run / "shots").mkdir()
    if "prepare" in sys.argv:
        print(run)
        return
    assert not (run / "run.err").exists(), "never overwrite a previous run"
    env = {k: v for k, v in os.environ.items() if not k.startswith("ZOIDS_")}
    env["ZOIDS_MENU_SCENE"] = "1"
    env["ZOIDS_LOG_BGMVOL"] = "1"
    if "window" in name and not name.startswith("before"):
        env["ZOIDS_AUDIO_OUT_DUMP"] = str(run / "output.f32")
    # Main wraps UP to CONFIG. Audio rows: BGM, voice, SE, mute, language.
    script = ("UP@930,A@990,"
              "LEFT@1050,LEFT@1090,LEFT@1130,"
              "DOWN@1170,LEFT@1210,LEFT@1250,"
              "DOWN@1290,LEFT@1330,LEFT@1370,"
              "DOWN@1410,A@1450,A@1490,A@1530,"
              "DOWN@1570,A@1610,B@1690")
    args = [str(ROOT / "build-rel" / "zoids_bl.exe"), "--game", "vs3",
            "--disc", str(ROOT.parent / "data-vs3"), "--save", str(run / "save"),
            "--config", str(run / "zoids_pc.ini"), "--skip-movies",
            "--direct", "--input", script, "--shots", str(run / "shots"),
            "--shot", "2400/1800"]
    args += ["--window", "960x540", "--windowed"] if "window" in name else ["--headless"]
    with (run / "run.out").open("wb") as out, (run / "run.err").open("wb") as err:
        process = subprocess.Popen(args, cwd=run, env=env, stdout=out, stderr=err)
        print(f"owned PID {process.pid}; {run}", flush=True)
        try:
            # Allow startup/input then a full minute after CONFIG saving.
            deadline = time.monotonic() + 180
            saved_at = None
            while process.poll() is None and time.monotonic() < deadline:
                text = (run / "run.err").read_text(errors="replace")
                if "scene config save complete" in text and saved_at is None:
                    saved_at = time.monotonic()
                if name.startswith("before") and "scene config saved" in text and saved_at is None:
                    saved_at = time.monotonic()
                if saved_at and time.monotonic() - saved_at >= 60:
                    break
                if "[watchdog]" in text:
                    break
                time.sleep(1)
        finally:
            if process.poll() is None:
                process.terminate()
            process.wait(timeout=10)
    text = (run / "run.err").read_text(errors="replace")
    for line in text.splitlines():
        if any(s in line for s in ("scene config", "config voice", "mixer:", "[watchdog]")):
            print(line)
    print("captures:", [p.name for p in (run / "shots").glob("*.bmp")])
    if not name.startswith("before"):
        assert saved_at and time.monotonic() - saved_at >= 60, "no post-save minute"
        assert "[watchdog]" not in text, "watchdog fired"
        assert "VOICE LANGUAGE=" in text and "MUTE=" in text, "script missed CONFIG"
        assert "mixer: BGM" in text and "mixer: SE" in text, "no mixer ticks"
        assert text.count("mixer: master gain=") >= 3, "mute toggles missed"
        assert any(int(p.stem.split("_")[1]) > 2400 for p in (run / "shots").glob("*.bmp")), "no later frame capture"
        if "window" in name:
            assert "mixer: output gain=0.000" in text, "device never muted"
            assert text.count("mixer: output gain=") >= 4, "device missed toggles"

if __name__ == "__main__":
    main()
