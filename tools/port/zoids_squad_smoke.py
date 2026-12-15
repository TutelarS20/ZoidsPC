"""Run B005 and one unanimous retry on localhost, with four private VS III saves."""
import os
from pathlib import Path
import re
import socket
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / "build-rel"


def start(out, index, port, *, enemies=None):
    role = ["join", "127.0.0.1"] if index else ["host"]
    config = out / f"{index}.ini"
    scale = "480p" if enemies else "720p"
    settings = f"[video]\nrenderer = vulkan\nrender_scale = {scale}\nupscaler = off\nmax_fps = 60\n"
    if enemies:
        settings += "hd_textures=0\nshadow_mode=0\npost_fx=0\nbloom=0\n"
    config.write_text(settings)
    debug = f"battle_time=20,squad_enemies={enemies}" if enemies else "battle_time=12,zb_result_retry=1"
    args = [
        BUILD / "zoids_bl.exe", "--headless", "--mute", "--direct", "--game", "vs3",
        "--campaign", "vs3", "--disc", ROOT.parent / "data-vs3",
        "--save", out / f"save{index}", "--config", config, "--no-fsr-fg",
        "--squad-test", *role, "--arena", "B005", "--dbg", debug,
        "--input", f"STICK_UP@{120+index*20}+260,A@{180+index*25}+35/90",
    ]
    with (out / f"{index}.log").open("wb") as log:
        return subprocess.Popen(args, cwd=BUILD, stdout=log, stderr=subprocess.STDOUT,
                                env=dict(os.environ, ZOIDS_LAN_PORT=str(port)))


def verify(out):
    seats = set()
    matches = []
    for index in range(4):
        log = (out / f"{index}.log").read_text(errors="replace")
        seat = int(re.search(r"SQUAD: connected player=(\d)", log)[1])
        seats.add(seat)
        slot = (0, 1, 2, 4)[seat]
        assert log.count(f"camera={seat} pad={seat} zoid={slot} local={seat}") == 2, index
        assert log.count("loaded roster humans=4 cpu=2") == 2, index
        assert "RetryAgreed" in log and log.count("LobbyReturned") == 2, index
        rosters = re.findall(r"post-load roster attempt=(\d+) identity=(\w+) slots=003f", log)
        results = re.findall(r"result panel attempt=(\d+) outcome=(\d+) reason=(\d+) elapsed=(\d+) remaining=\d+ bp=(\S+) total=(\d+)", log)
        assert len(rosters) == len(results) == 2, index
        matches.append((rosters, results))
        if index:
            assert seat and set(re.findall(r"join drawn tick=\d+ pilot=(\d+)", log)) == {str(seat)}, index
        else:
            assert seat == 0 and log.count("host human shots mask=f ") == 2, index
    assert seats == {0, 1, 2, 3}
    assert all(match == matches[0] for match in matches)
    print("4P B005 passed", matches[0])


def run(out, *, enemies=None):
    print(out, file=sys.stderr if enemies else sys.stdout, flush=True)
    with socket.socket(type=socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]
    procs = []
    try:
        for index in range(4):
            procs.append(start(out, index, port, enemies=enemies))
        deadline = time.monotonic() + 155
        while any(p.poll() is None for p in procs):
            if time.monotonic() > deadline or any(p.poll() not in (0, None) for p in procs):
                raise RuntimeError([p.poll() for p in procs])
            time.sleep(.25)
        assert all(p.returncode == 0 for p in procs)
    finally:
        for p in procs:
            if p.poll() is None:
                p.terminate()
            p.wait()


def main():
    scratch = ROOT.parent / "perf-scratch"
    scratch.mkdir(exist_ok=True)
    out = Path(tempfile.mkdtemp(prefix="squad-", dir=scratch))
    run(out)
    verify(out)


if __name__ == "__main__":
    main()
