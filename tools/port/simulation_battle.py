"""Check every received Battle/Squad frame against its B005 host across a retry."""
import argparse
import math
import os
from pathlib import Path
import re
import socket
import subprocess
import tempfile
import time


def play(build, disc, players, scenario="timeout"):
    out = Path(tempfile.mkdtemp(dir=build, prefix=f"b005-{players}p-"))
    print(out, flush=True)
    with socket.socket(type=socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]
    procs = []
    try:
        for i in range(players):
            role = ["join", "127.0.0.1"] if i else ["host"]
            triggers = {"victory": "--debug-kill-human-victory", "defeat": "--debug-kill-both-humans",
                        "leader": "--debug-kill-human=host"}
            flags = [] if i or scenario == "timeout" else [triggers[scenario]]
            with (out / f"{i}.log").open("wb") as log:
                procs.append(subprocess.Popen([
                    build / "zoids_bl.exe", "--headless", "--mute", "--direct",
                    "--game", "vs3", "--campaign", "vs3", "--disc", disc,
                    "--save", out / f"save{i}", "--config", out / f"{i}.ini",
                    "--squad-test" if players == 4 else "--zoids-battle-debug",
                    *role, *flags, "--arena", "B005", "--dbg", "battle_time=12,zb_result_retry=1,sim_trace=1",
                    "--input", f"STICK_UP@{120+i*20}+260,A@{180+i*25}+35/90"],
                    cwd=out, stdout=log, stderr=subprocess.STDOUT,
                    env=dict(os.environ, ZOIDS_LAN_PORT=str(port))))
        limit = time.monotonic() + 145
        while any(p.poll() is None for p in procs):
            if time.monotonic() > limit or any(p.poll() not in (None, 0) for p in procs):
                raise RuntimeError([p.poll() for p in procs])
            time.sleep(.25)
        if any(p.returncode for p in procs):
            raise RuntimeError([p.returncode for p in procs])
    finally:
        for p in procs:
            if p.poll() is None:
                p.terminate()
            p.wait()
    return out


def verify_views(log, source, seat, roster):
    observed = set()
    count = 0
    for line in re.findall(r"SIM view ([^\r\n]+)", log):
        fields = line.split()
        attempt, tick, slot, previous = map(int, fields[:4])
        blend = float(fields[4])
        if previous > tick or not 0 <= blend <= 1:
            raise ValueError(("invalid interpolation", seat, line))
        before = source[attempt, previous, slot]
        after = source[attempt, tick, slot]
        for axis, actual in enumerate(map(float, fields[5:9])):
            delta = after[axis] - before[axis]
            if axis == 3 and abs(delta) > 3.14159:
                delta -= math.copysign(6.28318, delta)
            expected = before[axis] + blend * delta
            if not math.isclose(actual, expected, rel_tol=2e-6, abs_tol=2e-5):
                raise ValueError(("pose", seat, line, axis, expected))
        hp, dead = map(int, fields[9:])
        if dead != after[5] or hp != (0 if dead else after[4]):
            raise ValueError(("health", seat, line, after))
        if 0 < blend < 1:
            observed.add((attempt, slot))
        count += 1
    expected = {(int(a), slot) for a, _, mask in roster for slot in range(16)
                if int(mask, 16) & (1 << slot)}
    if observed != expected:
        raise ValueError(("missing interpolation", seat, expected - observed))
    return count


def verify(out, players, scenario="timeout"):
    logs = [(out / f"{i}.log").read_text(errors="replace") for i in range(players)]
    seats = set()
    authority = {}
    total = [0, 0, 0, 0]
    for i, log in enumerate(logs):
        seat = int(re.search(r"SQUAD: connected player=(\d+)", log)[1]) if players == 4 else i
        if seat in seats or not 0 <= seat < players or (i == 0) != (seat == 0):
            raise ValueError(("seat", i, seat))
        seats.add(seat)
        roster = re.findall(r"post-load roster attempt=(\d+) identity=(\w+) slots=(\w+)", log)
        results = re.findall(r"result panel attempt=(\d+) (outcome=\d+ reason=\d+ elapsed=\d+ "
                             r"remaining=\d+ bp=\S+ total=\d+)", log)
        if ([r[0] for r in roster] != ["1", "2"] or [r[0] for r in results] != ["1", "2"]
                or log.count("LobbyReturned") != 2 or "RetryAgreed" not in log
                or log.count(f"loaded roster humans={players} cpu=2") != 2):
            raise ValueError(("lifecycle", seat, roster, results))
        if i == 0:
            reference = roster, results
            source = {(int(a), int(t), int(s)): list(map(float, values.split()))
                      for a, t, s, values in re.findall(r"SIM source (\d+) (\d+) (\d+) ([^\r\n]+)", log)}
            if scenario == "leader":
                for a in (1, 2):
                    if not source[a, 900, 0][5] or source[a, 900, 1][5]:
                        raise ValueError(("expected dead leader and surviving ally", a))
            expected = {"timeout": "outcome=1 reason=2 elapsed=720 remaining=0 ",
                        "leader": "outcome=1 reason=2 elapsed=720 remaining=0 ",
                        "victory": "outcome=3 reason=1 ", "defeat": "outcome=2 reason=1 "}[scenario]
            if any(not row.startswith(expected) for _, row in results):
                raise ValueError((scenario, results))
            if log.count(f"host human shots mask={(1 << players) - 1:x} ") != 2:
                raise ValueError("missing human fire")
        elif (roster, results) != reference:
            raise ValueError(("outcome", seat, roster, results, reference))

        # A native log prefix can share a line with OSReport. Match the marker
        # anywhere, and index by attempt before comparing repeated tick numbers.
        seen = set()
        last = {}
        for kind, attempt, tick, payload in re.findall(
                r"SIM (pose|shots|hud|applied) (\d+) (\d+) ([^\r\n]+)", log):
            a, t = int(attempt), int(tick)
            fields = payload.split()
            part, target = 0, 0
            if kind == "pose":
                part, target = map(int, fields[:2])
            elif kind in ("hud", "applied"):
                target = int(fields[0])
                if not i and scenario in ("timeout", "leader"):
                    # The 300 intro ticks do not consume the 12-second clock.
                    expected_time = max(0, 720 - max(0, t - 300))
                    if int(fields[1]) != expected_time:
                        raise ValueError(("clock", a, t, fields[1], expected_time))
            if i and target != (0 if part or kind == "shots" else seat):
                raise ValueError(("wrong recipient", seat, kind, a, t, payload))
            key = (a, t, "hud" if kind == "applied" else kind, part, target)
            if not i:
                if key in authority and authority[key] != payload:
                    raise ValueError(("conflicting host state", key))
                authority[key] = payload
            elif authority.get(key) != payload:
                raise ValueError(("divergence", seat, key, authority.get(key), payload))
            if kind == "applied":
                if not i or (a, t, "hud", 0) not in seen:
                    raise ValueError(("HUD applied before reception", seat, a, t))
                if t < last.get(a, 0):
                    raise ValueError(("HUD regressed", seat, a, t))
                last[a] = t
            seen.add((a, t, kind, part))
        if not i:
            continue
        total[3] += verify_views(log, source, seat, roster)
        for a in (1, 2):
            for kind, part in (("pose", 0), ("pose", 1), ("hud", 0), ("shots", 0), ("applied", 0)):
                ticks = {t for n, t, k, p in seen if (n, k, p) == (a, kind, part)}
                # Allow UDP gaps while requiring intro, live play and the outro.
                end = 300 + int(re.search(r"elapsed=(\d+)", results[a-1][1])[1])
                if len(ticks) < end // 4 or min(ticks) > 300 or max(ticks) < end:
                    raise ValueError(("coverage", seat, a, kind, part, len(ticks)))
                if kind != "hud":
                    total[("pose", "shots", "applied").index(kind)] += len(ticks)
    print(players, "players, 2 attempts, matched pose blocks, projectile frames, applied HUDs, views", total)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("build", type=Path)
    parser.add_argument("disc", type=Path)
    parser.add_argument("--scenario", choices=("timeout", "victory", "defeat", "leader"), default="timeout")
    parser.add_argument("--players", type=int, choices=(2, 4))
    args = parser.parse_args()
    for count in ([args.players] if args.players else (2, 4)):
        folder = play(args.build.resolve(), args.disc.resolve(), count, args.scenario)
        verify(folder, count, args.scenario)
