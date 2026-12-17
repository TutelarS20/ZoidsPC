"""Measure the VS III Vulkan host with an empty and a reused private pipeline cache."""
import argparse
import os
from pathlib import Path
import re
import socket
import subprocess
import tempfile
import time

import simulation_parity as parity


def measure(build, disc, exe, out, label):
    with socket.socket(type=socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]
    config = out / "host.ini"
    config.write_text("vsync = 0\nmax_fps = 30\n")
    paths = [out / f"{label}-{name}.log" for name in ("host", "client")]
    procs = []
    try:
        for index, flags in enumerate((
                ["--host", "--vk-hidden", "--windowed", "--window", "800x600", "--config", config],
                ["--join", "127.0.0.1", "--headless"])):
            with paths[index].open("wb") as log:
                procs.append(subprocess.Popen([
                    exe, "--direct", "--mute", "--game", "vs3", "--coop", "--no-fsr-fg",
                    "--disc", disc, "--save", out / f"{label}-{index}",
                    "--dbg", "battle_time=10,enemy_near=120", *flags],
                    cwd=out, stdout=log, stderr=subprocess.STDOUT,
                    env=dict(os.environ, ZOIDS_LAN_PORT=str(port), ZOIDS_MENU_SCENE="0")))
        limit = time.monotonic() + 55
        while True:
            data = paths[0].read_bytes()
            if b"CLOCK 300 " in data and b"window: " in data and b"pictures/s" in data:
                break
            if time.monotonic() > limit or any(p.poll() is not None for p in procs):
                raise RuntimeError(paths)
            time.sleep(.2)
    finally:
        for proc in procs:
            if proc.poll() is None:
                proc.terminate()
            proc.wait()
    clocks = dict((int(t), int(v)) for t, v in re.findall(rb"CLOCK (\d+) (\d+)", data))
    gaps = [(round((clocks[t+1] - clocks[t]) / 40500, 2), t) for t in range(300)]
    intro, battle = data.split(b"CLOCK 0 ", 1)
    key = rb"pipeline 0x263F8 created in ([\d.]+) ms"
    print(label, "startup", re.findall(key, intro), "battle", re.findall(key, battle),
          "tick 1->2 ms", gaps[1][0], "worst (ms, tick)", max(gaps), flush=True)
    return bool(re.search(key, intro)) and not re.search(key, battle)


def run(build, disc, baseline):
    parity.fixture.BUILD = build
    exe = build / "simulation_pipeline.exe"
    edits = dict(parity.EDITS)
    # Save on the window thread, as in normal window shutdown. The probe
    # terminates its private processes without closing any desktop windows.
    edits["port/src/window.c"] = [
        ("            if (port_renderer_vulkan())\n                port_vk_report_frame_rates",
         "            port_vk_save_cache();\n            if (port_renderer_vulkan())\n                port_vk_report_frame_rates")]
    parity.fixture.build(edits, parity.instrument, exe)
    out = Path(tempfile.mkdtemp(dir=build, prefix="pipeline-"))
    print(out, flush=True)
    cold = measure(build, disc, exe, out, "cold")
    if (out / "vk_pipeline_cache.bin").stat().st_size == 0:
        raise RuntimeError("empty Vulkan cache")
    warm = measure(build, disc, exe, out, "warm")
    if not baseline and not (cold and warm):
        raise ValueError("expected 0x263F8 at startup only")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("build", type=Path)
    parser.add_argument("disc", type=Path)
    parser.add_argument("--baseline", action="store_true")
    args = parser.parse_args()
    run(args.build.resolve(), args.disc.resolve(), args.baseline)
