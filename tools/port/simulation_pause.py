"""Check Battle pause on both peers with separate presentation rates."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import subprocess
import tempfile
import time


def run(build, disc, offset=0):
    out = Path(tempfile.mkdtemp(dir=build, prefix="battle-pause-"))
    print(out, flush=True)
    paths = [out / "host.log", out / "join.log"]
    with ExitStack() as resources:
        peers = []
        for i, fps in enumerate((30, 60)):
            config = out / f"{i}.ini"
            config.write_text(f"vsync = 0\nmax_fps = {fps}\n")
            role = ["join", "127.0.0.1"] if i else ["host"]
            controls = (f"START@{600+offset}+4,B@{1140+offset}+4" if i else
                        f"B@{780+offset}+4,START@{961+offset}+4")
            log = resources.enter_context(paths[i].open("wb"))
            proc = subprocess.Popen([
                build / "zoids_bl.exe", "--mute", "--desktop", "2", "--config", config,
                "--windowed", "--window", "800x600", "--no-fsr-fg",
                "--game", "vs3", "--campaign", "vs3", "--disc", disc,
                "--save", out / str(i), "--dbg", "battle_time=60",
                "--input", controls, "--zoids-battle-debug", *role, "--arena", "B005"],
                cwd=out, stdout=log, stderr=subprocess.STDOUT)
            peers.append(proc)
            resources.callback(proc.wait)
            resources.callback(proc.terminate)
        deadline = time.monotonic() + 60
        while True:
            logs = [path.read_bytes() for path in paths]
            transitions = [re.findall(rb"ZOIDS BATTLE: pause=(\d) timer=(-?\d+)", log) for log in logs]
            if all(len(seq) >= 4 for seq in transitions):
                break
            if time.monotonic() > deadline or any(p.poll() is not None for p in peers):
                raise RuntimeError(transitions)
            time.sleep(.25)
        for path, log, seq in zip(paths, logs, transitions):
            rates = re.findall(rb"window: ([\d.]+) pictures/s", log)
            print(path.stem, rates, seq)
            if not rates or [state for state, _ in seq] != [b"1", b"0"] * 2:
                raise ValueError(seq)
            a, b, c, d = (int(timer) for _, timer in seq)
            if not (a == b > c == d > 0):
                raise ValueError(seq)
        if transitions[0] != transitions[1]:
            raise ValueError(("different frozen clocks", transitions))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("build", type=Path)
    parser.add_argument("disc", type=Path)
    parser.add_argument("--offset", type=int, choices=(0, 1), default=0)
    args = parser.parse_args()
    run(args.build.resolve(), args.disc.resolve(), args.offset)
