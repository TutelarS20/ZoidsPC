"""Run host/join on desktop 2; check duel replication or the ZOIDS BATTLE lobby."""
import argparse
from collections import deque
import os
from pathlib import Path
import re
import shutil
import socket
import subprocess
import tempfile
import threading
import time

from lan_remote_pad import DROP_TICKS, HOST_PAD_PREFIX, check_remote_pad

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / "build-rel"
ACK = re.compile(rb"LAN: (host|replica) tick=(\d+) ack=(\d+)")
ZOIDS_B005_MISSILE = 73


def test_save(scratch, name, fixture):
    path = Path(scratch) / name
    if fixture is not None:
        shutil.copytree(fixture, path)
    return path


def check_mismatch(scratch):
    # Use a private disc fixture: rejection has to happen before combat loads.
    disc = scratch / "incompatible"
    for name in ("menu/map_info_dat/V000.mg", "stage/st00.dat", "zoid/a03.dat",
                 "etc/n_Zoid.dat", "etc/n_Parts.dat", "etc/n_Bullet.dat"):
        path = disc / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(b"incompatible")
    bad = subprocess.run([BUILD / "zoids_bl.exe", "--desktop", "2", "--headless",
                          "--mute", "--game", "vs3", "--disc", disc, "--save", scratch / "bad-save",
                          "--join", "127.0.0.1"], cwd=BUILD, timeout=30,
                         stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if bad.returncode != 1 or b"protocol or duel data mismatch" not in bad.stdout:
        raise RuntimeError(f"Expected incompatible disc rejection: {bad.stdout[-2000:]!r}")


def coop_mission(disc, headless=False):
    # Startup prints thousands of asset lines before the first mission frame.
    # Keep the handshake, roster and samples independently of that output.
    logs = [[], []]
    processes = []
    lock = threading.Lock()

    def read(i, proc):
        for line in proc.stdout:
            text = line.decode(errors="replace").strip()
            if "LAN:" in text or "FATAL" in text:
                with lock:
                    logs[i].append(text)
            print(f"{proc.pid} {text}", flush=True)

    try:
        with tempfile.TemporaryDirectory(dir=BUILD, prefix="coop-m021-") as scratch:
            for i, role in enumerate((["--host"], ["--join", "127.0.0.1"])):
                p = subprocess.Popen(
                    [BUILD / "zoids_bl.exe", "--desktop", "2", "--game", "vs3",
                     "--disc", disc.resolve(), "--save", Path(scratch) / str(i),
                     "--mute", *(["--headless"] if headless else []), "--coop-mission", "21",
                     # Existing --input debug hook. Start after startup/menu
                     # reads so this only drives the mission combat scene.
                     "--input", "A@300+1000000,Y@300+1000000", *role],
                    cwd=BUILD, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
                processes.append(p)
                threading.Thread(target=read, args=(i, p), daemon=True).start()
            deadline = time.monotonic() + 60
            while time.monotonic() < deadline and all(p.poll() is None for p in processes):
                with lock:
                    joined = ["LAN: host protocol" in "\n".join(logs[0]) and
                              "connected" in "\n".join(logs[0]),
                              "LAN: join protocol" in "\n".join(logs[1]) and
                              "connected" in "\n".join(logs[1])]
                    joined_logs = ["\n".join(log) for log in logs]
                if all(joined) and all(
                    all(f"mission human Zoid[{slot}]" in text for slot in (0, 1))
                    for text in joined_logs
                ):
                    reports = [re.findall(
                        r"LAN: mission (?:host|replica) tick=(\d+) zoids=(\d+) shots=(\d+)",
                        text) for text in joined_logs]
                    host, client = reports
                    common = set(host).intersection(client)
                    matched = [row for row in common if int(row[1]) > 0 and int(row[2]) > 0]
                    if matched:
                        if any("FATAL" in text or "peer timed out" in text
                               for text in joined_logs):
                            raise RuntimeError(f"Fatal/timeout in logs: {joined_logs}")
                        tick, alive, shots = matched[0]
                        print(f"COOP M021 PASS: tick={tick} matched_live_zoids={alive} shots={shots}",
                              flush=True)
                        return
                if any("FATAL" in text or "peer timed out" in text for text in joined_logs):
                    raise RuntimeError(f"Fatal/timeout in logs: {joined_logs}")
                time.sleep(.2)
            with lock:
                raise RuntimeError(f"COOP M021 failed/60s elapsed: {list(map(list, logs))}")
    finally:
        for p in processes:
            if p.poll() is None:
                p.kill()
            p.wait()


def flight_rule_disc(disc, target, host):
    map_path = Path("menu/map_info_dat/B000.mg")
    no_flight_offset, stage_offset = 0x321D, 0x2AD4
    arena = bytearray((disc / map_path).read_bytes())
    stage = int.from_bytes(arena[stage_offset:stage_offset + 4], "little")
    arena[no_flight_offset] = 1
    (target / map_path).parent.mkdir(parents=True)
    (target / map_path).write_bytes(arena)
    assets = ["etc/n_Zoid.dat", "etc/n_Parts.dat", "etc/n_Bullet.dat",
              f"stage/st{stage:02}.dat", f"stage/skymap{stage:02}.dat"]
    # The Join has no PRMs in this fixture; only the host may evaluate the rule.
    if host:
        assets += [f"zoid/idp/zoid_{species:03}.prm" for species in (3, 12, 129)]
    for name in assets:
        path = target / name
        path.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(disc / name, path)
    return target


def lobby_sequence(role, expected, text, flight_rule):
    sequence = expected.copy()
    if role == "host":
        ack = sequence.index("AckResult")
        sequence[ack:ack] = ["Continue", "AckStart"]
    else:
        sequence.insert(sequence.index("ReturnLobby"), "PeerContinue")
    if flight_rule:
        reason = ("YOUR PARTNER'S ZOID CANNOT ENTER THIS ARENA" if role == "host"
                  else "YOUR ZOID CANNOT ENTER THIS ARENA")
        before_retry, retry, _ = text.partition("Config rev=2")
        if not retry or f"Ready rejected: {reason}" not in before_retry:
            raise RuntimeError(f"{role} did not reject Ready with the correct reason")
        next_config = sequence.index("Config") + 1
        sequence[next_config:next_config] = ["Proposal", "Config"] if role == "host" else ["Config"]
    return sequence


def assert_ready_toggle(role, rows):
    ready_events = {"Ready", "Unready", "PeerReady", "PeerUnready", "Prepare"}
    got = [event for _, event, *_ in rows if event in ready_events]
    expected = (["Ready", "PeerReady", "Unready", "PeerUnready", "Ready", "PeerReady", "Prepare"]
                if role == "host" else
                ["PeerReady", "Ready", "PeerUnready", "Unready", "PeerReady", "Ready", "Prepare"])
    if got != expected:
        raise RuntimeError(f"{role} prepared without two stable Ready states: {got}")


def zoids_lobby(disc, flight_rule=False, unready=False, save_fixture=None, headless=False):
    expected = ["Connecting", "Connected", "Proposal", "Config", "Ready", "Prepare",
                "Loaded", "Start", "Result", "AckResult", "ReturnLobby",
                "AckReturn", "LobbyReturned"]
    transition = re.compile(
        r"ZOIDS LOBBY: (host|join) (\w+) rev=(\d+) digest=([0-9a-f]{64}) attempt=(\d+)")
    pairs = (("host",), ("join", "127.0.0.1"))
    processes = []
    with tempfile.TemporaryDirectory(dir=BUILD, prefix="zoids-lobby-") as scratch:
        paths = [Path(scratch) / f"{role[0]}.log" for role in pairs]
        try:
            for path, role in zip(paths, pairs):
                root = (flight_rule_disc(disc, Path(scratch) / role[0], role[0] == "host")
                        if flight_rule else disc)
                debug = "zoids_lobby_loss=1,lan_drop_every=7,lan_duplicate_every=11"
                if flight_rule:
                    debug += ",zoids_lobby_fly_rule=1"
                if unready:
                    debug += ",zoids_lobby_unready=1"
                with path.open("wb") as log:
                    processes.append(subprocess.Popen(
                        [BUILD / "zoids_bl.exe", "--mute", "--desktop", "2",
                         "--game", "vs3", "--campaign", "vs3", "--disc", root.resolve(),
                         "--save", test_save(scratch, f"save-{role[0]}", save_fixture), "--dbg", debug,
                         *(["--headless"] if headless else []), "--zoids-lobby-debug", *role],
                        cwd=BUILD, stdout=log, stderr=subprocess.STDOUT))
            deadline = time.monotonic() + 75
            for p in processes:
                p.wait(timeout=max(0, deadline - time.monotonic()))
        finally:
            for p in processes:
                if p.poll() is None:
                    p.kill()
                p.wait()
            logs = [p.read_text(errors="replace") for p in paths if p.exists()]
            for text in logs:
                print(text, end="" if text.endswith("\n") else "\n", flush=True)
        if any(p.returncode != 0 for p in processes):
            raise RuntimeError(f"Lobby debug exit codes: {[p.returncode for p in processes]}")

        tuples = []
        for (role, *_), text in zip(pairs, logs):
            rows = transition.findall(text)
            if unready:
                assert_ready_toggle(role, rows)
                rows.pop(next(i for i, row in enumerate(rows) if row[1] == "Ready"))
                rows = [row for row in rows if row[1] != "Unready"]
            rows = [row for row in rows if row[1] not in {"PeerReady", "PeerUnready"}]
            sequence = lobby_sequence(role, expected, text, flight_rule)
            if any(row[0] != role for row in rows) or [row[1] for row in rows] != sequence:
                raise RuntimeError(f"{role} unexpected lobby transitions: {rows}")
            configs = [row[2:4] for row in rows if row[1] == "Config"]
            if flight_rule and (configs[0][0] != "1" or configs[0][1] == configs[1][1]):
                raise RuntimeError(f"{role} did not replace the blocked config")
            config = configs[-1]
            for _, event, rev, digest, attempt in rows[sequence.index("Ready") - 1:]:
                if (rev, digest) != config or attempt != ("0" if event in ("Config", "Ready") else "1"):
                    raise RuntimeError(f"{role} inconsistent control tuple at {event}")
            tuples.append(configs)
            if ("debug complete result=3 reason=1" not in text or
                    "debug fixture B000" not in text or "humans=2 cpu=1" not in text):
                raise RuntimeError(f"{role} did not complete the B000 fixture")
        if (tuples[0] != tuples[1] or tuples[0][-1][0] != ("2" if flight_rule else "1") or
                int(tuples[0][-1][1], 16) == 0):
            raise RuntimeError(f"Inconsistent accepted revision/digest: {tuples}")
        if (logs[0].count("injected first drop") != 2 or
                logs[1].count("injected first drop") != 1 or
                not any("injected duplicate" in text for text in logs)):
            raise RuntimeError("Loss/duplicate hooks were not exercised")
        print("ZOIDS LOBBY PASS: B000, matched revision/digest/attempt, loss and duplicates", flush=True)
        if flight_rule:
            print("ZOIDS FLIGHT RULE PASS: blocked Ready on both peers; ground Zoid retried in same lobby",
                  flush=True)
        if unready:
            print("ZOIDS UNREADY PASS: both toggled; only final Ready pair reached Prepare", flush=True)


ZB_VISUAL = re.compile(
    r"ZOIDS BATTLE: join visual tick=(\d+) matrices=(\d+) anim=(\d+),(\d+) "
    r"clip=(-?\d+),(-?\d+) weapons=(\d+),(\d+) body=([^, ]+),([^ ]+) "
    r"mount=([^, ]+),([^ ]+) hud_tick=(\d+) pilot=1 hp=(\d+)/(\d+) "
    r"ammo=(\d+) selected=(-?\d+) lock=(\d+) radar=([0-9a-f]+)")
ZB_HUD = re.compile(
    r"ZOIDS BATTLE: (host|join) hud tick=(\d+) pilot=(\d+) selected=(-?\d+) "
    r"ammo=(-?\d+) mount_ammo=(-?\d+(?:,-?\d+){19})")


def check_zoids_visual(log):
    samples = [m.groups() for line in log if (m := ZB_VISUAL.fullmatch(line))]
    if len(samples) < 2:
        raise RuntimeError(f"Missing periodic join visual diagnostics: {samples}")
    first, last = samples[0], samples[-1]
    if not all(int(last[i]) > int(first[i]) for i in (1, 2, 3)):
        raise RuntimeError(f"Join matrices or animation did not advance on both pilots: {samples}")
    if not all(len({row[i] for row in samples}) > 1 for i in (4, 5)):
        raise RuntimeError(f"Join did not change animation clips on both pilots: {samples}")
    for row in samples:
        if not (all(int(v) > 0 for v in row[6:8]) and
                all(0 <= float(v) < 25 for v in row[8:10]) and
                all(0 <= float(v) < .5 for v in row[10:12])):
            raise RuntimeError(f"Join weapon models are missing or detached: {row}")
    hud = [row for row in samples if int(row[12]) > 0]
    if (len(hud) < 2 or int(hud[-1][12]) <= int(hud[0][12]) or
            not any(int(row[13]) > 0 and int(row[14]) > 0 and int(row[15]) > 0 and
                    int(row[16]) >= 0 and int(row[18], 16) & 2 for row in hud) or
            len({row[15:17] for row in hud}) < 2):
        raise RuntimeError(f"Join P2 HUD did not receive changing official weapon data: {hud}")


def check_zoids_ammo(logs):
    rows = []
    for role, lines in zip(("host", "join"), logs):
        for line in lines:
            match = ZB_HUD.fullmatch(line)
            if match:
                rows.append((role, int(match[2]), int(match[3]), int(match[4]),
                             int(match[5]), [int(v) for v in match[6].split(",")]))

    def samples(role, pilot):
        return [row for row in rows if row[0] == role and row[2] == pilot]

    host_local = samples("host", 0)
    host_official = samples("host", 1)
    join_hud = samples("join", 1)
    if min(map(len, (host_local, host_official, join_hud))) < 2:
        raise RuntimeError(f"Missing per-mount HUD ammo diagnostics: {rows}")

    for name, values in (("host local HUD", host_local),
                         ("host official Zoid[1]", host_official),
                         ("join HUD", join_hud)):
        initial = values[0][5]
        dropped = {mount for value in values[1:]
                   for mount, (before, after) in enumerate(zip(initial, value[5]))
                   if before >= 0 and after >= 0 and after < before}
        if len(dropped) < 2:
            raise RuntimeError(f"{name} did not consume cannon and missile mounts: {values}")

    for joined in join_hud:
        peer = min(host_official, key=lambda host: abs(host[1] - joined[1]))
        if abs(peer[1] - joined[1]) > 12:
            raise RuntimeError(f"Join HUD has no same-tick host sample: {joined} vs {host_official}")
        if any(j >= 0 and h >= 0 and j != h for j, h in zip(joined[5], peer[5])):
            raise RuntimeError(f"Join/host per-mount ammo mismatch: {joined} vs {peer}")


def check_zoids_result(logs, rounds, outcome=None, reason=None):
    """Check equal result panels, allowing timeout or an early player defeat.

    A normal B005 smoke run is intentionally not a deterministic victory test:
    an idle player can either survive to timeout or be killed by the CPUs.
    Both are valid only when Host and Join publish the same outcome, reason,
    clocks, BP rows and total, and both peers return to the lobby.
    """
    pattern = (r"ZOIDS BATTLE: (?:host|join) result panel attempt=(\d+) outcome=(\d+) "
               r"reason=(\d+) elapsed=(\d+) remaining=(\d+) bp=(\d+),(\d+),(\d+),(\d+),(\d+) total=(\d+)")
    host, join = [[tuple(map(int, m.groups())) for line in log
                   if (m := re.fullmatch(pattern, line))] for log in logs]
    if len(host) != rounds or host != join:
        raise RuntimeError(f"Missing or unequal result panel data: {host} vs {join}")
    timing = [tuple(map(int, match.groups())) for line in logs[0]
              if (match := re.fullmatch(r"ZOIDS BATTLE: freeze outcome=(\d+) live_ticks=(\d+)", line))]
    expected = [(row[1], {3: 300, 2: 120}.get(row[1], 181)) for row in host]
    if timing != expected:
        raise RuntimeError(f"Unexpected online result timing: {timing} vs {expected}")
    motor = [tuple(map(int, pair)) for line in logs[0] for pair in re.findall(
        r"ZOIDS BATTLE: motor Result=\d+ reason=\w+ sim_tick=(\d+) alive=\w+ timer=(\d+)", line)]
    if motor != [row[3:5] for row in host]:
        raise RuntimeError(f"Panel clocks differ from engine clocks: {host} vs {motor}")
    for attempt, row in enumerate(host, 1):
        _, _, _, elapsed, left, time_bp, hp0, hp1, bonus0, bonus1, total = row
        if row[0] != attempt or not elapsed:
            raise RuntimeError(f"Unexpected result: {row}")
        expected = (outcome, reason) if outcome is not None and reason is not None else None
        if expected is None and row[1:3] not in ((1, 2), (2, 1)):
            raise RuntimeError(f"Unexpected timeout/defeat result: {row}")
        if expected is not None and row[1:3] != expected:
            raise RuntimeError(f"Unexpected requested result: {row}")
        if total != sum((time_bp, hp0, hp1, bonus0, bonus1)):
            raise RuntimeError(f"Wrong BP total: {row}")
        if outcome == 3:
            if time_bp != min(left // 60 * 10, 9999) or not (hp0 or hp1):
                raise RuntimeError(f"Wrong time/HP award on victory: {row}")
        elif total or (reason == 2 and left):
            raise RuntimeError(f"Unexpected BP or time remaining: {row}")
    return host


def check_zoids_retry(logs):
    for role, log in zip(("host", "join"), logs):
        steps = "\n".join(log)
        prepares = re.findall(r"Prepare rev=(\d+) digest=(\w+) attempt=(\d+)", steps)
        if len(prepares) != 2 or prepares[0][:2] != prepares[1][:2] or [p[2] for p in prepares] != ["1", "2"]:
            raise RuntimeError(f"{role}: retry did not preserve the canonical config: {prepares}")
        # Host must see both votes before finishing the first attempt.
        required = ["RetryReady", "AckReturn"]
        if role == "host":
            required.append("PeerRetryReady")
        for event in [*required, "RetryAgreed"]:
            if not re.search(rf"ZOIDS LOBBY: {role} {event} .* attempt=1\n", steps):
                raise RuntimeError(f"{role}: missing {event} for retry")
        second_prepare = steps.index("Prepare rev=", steps.index("RetryReady"))
        if any(steps.index(f" {event} ") > second_prepare for event in [*required, "RetryAgreed"]):
            raise RuntimeError(f"{role}: Prepare before both retry votes were agreed")


def check_zoids_loaded(logs, mismatch=False):
    identities = []
    for lines in logs:
        matches = []
        for line in lines:
            identity = re.search(r"post-load roster attempt=(\d+) identity=(\w+) slots=(\w+)", line)
            if identity:
                matches.append(identity.groups())
            start = re.search(r" Start rev=.* attempt=(\d+)$", line)
            if start and (not matches or matches[-1][0] != start[1]):
                raise RuntimeError(f"Start before materialized roster: {line}")
        assert matches, "No post-load roster identity"
        # Slots 0 and 1 belong to the humans. Slot 2 is reserved for offline AI.
        assert all(int(m[2], 16) & 7 == 3 for m in matches), matches
        identities.append(matches)
    assert (identities[0] != identities[1]) == mismatch, identities


def check_zoids_elimination(logs, seconds, rounds):
    host, join = logs
    kills = [s for s in host if s.startswith("ZOIDS BATTLE: host debug kill enemies ")]
    kill = (re.fullmatch(r"ZOIDS BATTLE: host debug kill enemies trigger=timer "
                         rf"sim_tick={seconds * 60} mask=([0-9a-f]+)", kills[0])
            if len(kills) == rounds and len(set(kills)) == 1 else None)
    mask = int(kill[1], 16) if kill else 0
    if mask != (1 << 3 | 1 << 5):
        raise RuntimeError(f"Expected timed kills of both native B005 rivals per round: {kills}")
    results = [s for s in host if s.startswith("ZOIDS BATTLE: motor Result=")]
    if len(results) != rounds or not all(re.match(
        r"^ZOIDS BATTLE: motor Result=3 reason=elimination sim_tick=\d+ "
        r"alive=0003 timer=[1-9]\d* ", result
    ) for result in results):
        raise RuntimeError(f"Expected engine victory by elimination with both humans alive: {results}")
    if not any(re.fullmatch(r"ZOIDS BATTLE: join replica tick=\d+ zoids=2 shots=\d+ "
                            rf"pose_rx=\d+ shots_rx=\d+ zero_hp={kill[1]}", s) for s in join):
        raise RuntimeError(f"Join did not apply zero HP for the eliminated CPU ({kill[1]})")
    print("ZOIDS BATTLE PASS: victory by elimination, identical BP panels, two-party retry, "
          "both CPUs zero HP on Join, lobby return, both exits 0", flush=True)


def zoids_battle(disc, arena, join_shot=None, kill_enemies=False, pad_timeout=False,
                 roster_mismatch=False, save_fixture=None, kill_human=None,
                 kill_scenario=None):
    """Run the real VS III ZOIDS BATTLE handoff and authoritative arena."""
    kill_seconds = 5
    logs = [[], []]
    tails = [deque(maxlen=20), deque(maxlen=20)]
    processes = []
    readers = []
    shot_ready = threading.Event()
    shot_done = False
    if join_shot:
        join_shot = join_shot.resolve()
        join_shot.parent.mkdir(parents=True, exist_ok=True)
        shot_port = int(os.environ.get("ZOIDS_TEST_PORT_BASE", "0"))
        if not shot_port:
            with socket.socket() as sock:
                sock.bind(("127.0.0.1", 0))
                shot_port = sock.getsockname()[1]

    def read(i, proc):
        for line in proc.stdout:
            text = line.decode(errors="replace").strip()
            if pad_timeout and text.startswith(HOST_PAD_PREFIX):
                logs[i].append(text)
                continue
            tails[i].append(text)
            # Native weapon mounting leaves its last status fragment on the same line.
            if "ZOIDS BATTLE: destination " in text:
                text = text[text.index("ZOIDS BATTLE: destination "):]
            if text.startswith(("ZOIDS BATTLE:", "ZOIDS LOBBY:")) or "fatal" in text.lower():
                logs[i].append(text)
                print(f"{proc.pid} {text}", flush=True)
                if i == 1 and (m := re.match(
                        r"ZOIDS BATTLE: join (?:drawn|visual) tick=(\d+)", text)) and int(m[1]) >= 720:
                    shot_ready.set()

    with tempfile.TemporaryDirectory(dir=BUILD, prefix="zoids-battle-") as scratch:
        try:
            roles = (["--zoids-battle-debug", "host", "--arena", arena],
                     ["--zoids-battle-debug", "join", "127.0.0.1",
                      "--arena", arena])
            for i, role in enumerate(roles):
                video = ["--headless"]
                env = None
                if i == 1 and join_shot:
                    video = ["--windowed", "--window", "960x720", "--debug-port", str(shot_port)]
                    env = dict(os.environ, ZOIDS_SHOT_UI="1")
                debug = "battle_time=30,zb_trail_log=1"
                if roster_mismatch and i:
                    debug += ",zb_roster_mismatch=1"
                if pad_timeout:
                    debug += f",zb_pad_drop_ticks={DROP_TICKS}" if i else ",zb_pad_trace=1"
                    controls = ["--input", "A@1+1000000,STICK_UP@1+1000000"] if i else []
                elif kill_enemies:
                    debug += ",zb_result_retry=1"
                    controls = [f"--debug-kill-enemies={kill_seconds}"] if i == 0 else []
                elif kill_human or kill_scenario:
                    if kill_human:
                        debug += ",zb_result_retry=1"
                    option = (f"--debug-kill-human={kill_human}" if kill_human else
                              "--debug-kill-human-victory" if kill_scenario == "victory" else
                              "--debug-kill-both-humans")
                    controls = [option] if i == 0 else []
                else:
                    # P2 dodges with the C-stick; A fires and Y switches mounts.
                    controls = ["--input", ("STICK_UP@450+1800,A@450+40/67,Y@500+2/269"
                                            + (",CSTICK_RIGHT@400+8/137" if i == 1 else ""))]
                p = subprocess.Popen(
                    [BUILD / "zoids_bl.exe", "--mute", "--desktop", "2", *video,
                     "--game", "vs3", "--campaign", "vs3", "--disc", disc.resolve(),
                     "--save", test_save(scratch, str(i), save_fixture), "--dbg", debug,
                     *controls, *role],
                    cwd=BUILD, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
                processes.append(p)
                readers.append(threading.Thread(target=read, args=(i, p), daemon=True))
                readers[-1].start()
            deadline = time.monotonic() + (20 if (kill_human or kill_scenario) else 120)
            while any(p.poll() is None for p in processes):
                if any(p.returncode not in (None, 0) for p in processes):
                    raise RuntimeError(f"ZOIDS BATTLE process failed: {list(map(list, tails))}")
                if time.monotonic() >= deadline:
                    if kill_human:
                        for p in processes:
                            if p.poll() is None:
                                p.kill()
                            p.wait()
                        break
                    raise RuntimeError(f"ZOIDS BATTLE timed out: {list(map(list, tails))}")
                if join_shot and shot_ready.is_set() and not shot_done:
                    with socket.create_connection(("127.0.0.1", shot_port), timeout=15) as sock:
                        sock.sendall(f"shot {join_shot.as_posix()}\n".encode())
                        with sock.makefile() as stream:
                            reply = stream.readline().strip()
                    if not reply.startswith("ok ") or not join_shot.is_file():
                        raise RuntimeError(f"Join screenshot failed: {reply}")
                    shot_done = True
                    print(f"ZOIDS BATTLE join screenshot: {join_shot} ({reply})", flush=True)
                time.sleep(.1)
            for reader in readers:
                reader.join()

            check_zoids_loaded(logs, mismatch=roster_mismatch)
            if roster_mismatch:
                assert all(p.returncode == 0 for p in processes)
                assert not any(" Start rev=" in line or "motor Result=" in line
                               for log in logs for line in log)
                assert any("host disconnected reason=5" in line for line in logs[0])
                print("ZOIDS BATTLE PASS: post-load roster mismatch rejected before Start", flush=True)
                return

            if kill_human:
                dead_identity = 0 if kill_human == "host" else 1
                dead_zoid = 0 if dead_identity == 0 else 1
                partner_zoid = 1 if dead_identity == 0 else 0
                retarget = (f"camera retarget dead_identity={dead_identity} "
                            f"dead_zoid={dead_zoid} partner_zoid={partner_zoid} ")
                if not any("debug kill human" in s for s in logs[0]):
                    raise RuntimeError(f"Human kill hook did not fire: {logs[0]}")
                if not all(any(retarget in s for s in log) for log in logs):
                    raise RuntimeError(f"Dead-camera retarget missing on both peers: {logs}")
                death_tick = min(int(re.search(r"sim_tick=(\d+)", s)[1])
                                 for s in logs[0] if retarget in s)
                if not all(any(re.search(r"(?:host hud|join replica) tick=(\d+)", s) and
                               int(re.search(r"tick=(\d+)", s)[1]) > death_tick
                               for s in log) for log in logs):
                    raise RuntimeError(f"Simulation did not advance after death: {logs}")
                if any("motor Result=" in s or "peer timed out" in s for log in logs for s in log):
                    raise RuntimeError("A single dead human ended or disconnected the battle")
                if join_shot and not shot_done:
                    raise RuntimeError("Join exited before the post-death screenshot")
                print(f"ZOIDS BATTLE PASS: {kill_human} human dead while peer remains alive; "
                      "both cameras retargeted and simulation advanced", flush=True)
                return

            if kill_scenario:
                expected = 3 if kill_scenario == "victory" else 2
                check_zoids_result(logs, 1, outcome=expected, reason=1)
                print(f"ZOIDS BATTLE PASS: {kill_scenario} scenario agreed on "
                      f"{'VICTORY' if expected == 3 else 'DEFEAT'}", flush=True)
                return

            for role, proc, log in zip(("host", "join"), processes, logs):
                if proc.returncode != 0:
                    raise RuntimeError(f"ZOIDS BATTLE {role} exited with {proc.returncode}")
                if not any(s.startswith(f"ZOIDS BATTLE: arena {arena} ") and
                           "loaded roster humans=2 cpu=2" in s for s in log):
                    raise RuntimeError(f"ZOIDS BATTLE {role} did not load the expected roster")
                for unit in ("Zoid[0] human team=0 MapUnit[3]", "Zoid[1] human team=0 MapUnit[4]",
                             "MapUnit[1] -> Zoid[3] CPU team=1 model=17",
                             "MapUnit[2] -> Zoid[5] CPU team=1 model=86"):
                    if not any(unit in s for s in log):
                        raise RuntimeError(f"ZOIDS BATTLE {role} missing native placement {unit}")
                steps = [s.split()[3] for s in log if s.startswith(f"ZOIDS LOBBY: {role} ")]
                pending = iter(steps)
                for phase in ("Connecting", "Config", "Ready", "Prepare", "Loaded",
                               "Start", "Result", "ReturnLobby", "LobbyReturned"):
                    if phase not in pending:
                        raise RuntimeError(f"ZOIDS BATTLE {role} missing {phase}: {steps}")
            if kill_enemies:
                check_zoids_result(logs, 2, outcome=3, reason=1)
                check_zoids_retry(logs)
                check_zoids_elimination(logs, kill_seconds, 2)
                return
            check_zoids_result(logs, 1)
            if pad_timeout:
                check_remote_pad(*logs)
                return
            if not any(s.startswith("ZOIDS BATTLE: host human shots mask=3 ") for s in logs[0]):
                raise RuntimeError("ZOIDS BATTLE host did not see both players fire")
            if not any(re.search(r"^ZOIDS BATTLE: join replica tick=\d+ zoids=[1-9]\d* shots=[1-9]\d*\b", s)
                       for s in logs[1]):
                raise RuntimeError("ZOIDS BATTLE join did not apply poses and display projectiles")
            check_zoids_visual(logs[1])
            check_zoids_ammo(logs)
            for kind in ("dash", "shot"):
                if not any(re.fullmatch(rf"ZOIDS BATTLE: join vfx {kind} tick=\d+ "
                                        r"started=[1-9]\d* emitters=[1-9]\d* particles=[1-9]\d*", s)
                           for s in logs[1]):
                    raise RuntimeError(f"ZOIDS BATTLE join missing live emitters/particles for {kind}")
            if not any(s.startswith(f"ZOIDS BATTLE: join projectile trail bullet={ZOIDS_B005_MISSILE} ")
                       for s in logs[1]):
                raise RuntimeError("ZOIDS BATTLE Join missile trail never separated from its head")
            if not any(re.match(r"ZOIDS BATTLE: join vfx tick=\d+ events=[1-9]\d* steps=[1-9]\d*\b", s)
                       for s in logs[1]):
                raise RuntimeError("ZOIDS BATTLE join missing replicated effects or footsteps")
            if join_shot and not shot_done:
                raise RuntimeError("Join exited before the screenshot")
            print(f"ZOIDS BATTLE PASS: {arena} roster, poses, projectiles, animation, mounts, HUD, VFX, matching result/BP panels, "
                  "lobby return, both exits 0", flush=True)
        finally:
            for p in processes:
                if p.poll() is None:
                    p.kill()
                p.wait()
            for reader in readers:
                reader.join()


def main():
    global BUILD
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, default=BUILD)
    parser.add_argument("--headless", action="store_true", help="Run without game windows")
    parser.add_argument("--disc", type=Path, default=ROOT.parent / "data-vs3")
    parser.add_argument("--save-fixture", type=Path, help="copy a backup into each duel/lobby/battle save")
    parser.add_argument("--loss", action="store_true", help="drop every 7th data packet, duplicate every 11th")
    parser.add_argument("--mismatch", action="store_true", help="try an incompatible disc before normal join")
    parser.add_argument("--disconnect", choices=("host", "join"), help="end this peer after rematch and verify timeout")
    parser.add_argument("--coop-mission", type=int, choices=(21,),
                        help="run the M021 two-peer replication smoke test")
    parser.add_argument("--zoids-lobby", action="store_true",
                        help="run the engine-free ZOIDS BATTLE lobby with loss and duplicates")
    parser.add_argument("--zoids-flight-rule", action="store_true",
                        help="with --zoids-lobby, reject a flyer then retry with a ground Zoid")
    parser.add_argument("--zoids-unready", action="store_true",
                        help="with --zoids-lobby, revoke and reapply Ready on both sides")
    parser.add_argument("--zoids-battle", action="store_true",
                        help="run the real ZOIDS BATTLE B005 end-to-end smoke test")
    parser.add_argument("--kill-enemies", action="store_true",
                        help="with --zoids-battle, check victory by CPU elimination without firing")
    parser.add_argument("--kill-host", action="store_true",
                        help="with --zoids-battle, kill only Host's human and verify Join keeps battle alive")
    parser.add_argument("--kill-join", action="store_true",
                        help="with --zoids-battle, kill only Join's human and verify Host keeps battle alive")
    parser.add_argument("--kill-human-victory", action="store_true",
                        help="with --zoids-battle, kill one human then rivals and verify VICTORY")
    parser.add_argument("--kill-both-humans", action="store_true",
                        help="with --zoids-battle, kill both humans and verify DEFEAT")
    parser.add_argument("--pad-timeout", action="store_true",
                        help="with --zoids-battle, cut Join input and check neutral pad and recovery")
    parser.add_argument("--zoids-roster-mismatch", action="store_true",
                        help="with --zoids-battle, reject a different post-load identity before Start")
    parser.add_argument("--join-shot", type=Path,
                        help="with --zoids-battle, capture the join window as a BMP "
                             "(debug TCP port from ZOIDS_TEST_PORT_BASE, otherwise automatic)")
    args = parser.parse_args()
    BUILD = args.build.resolve()
    if args.headless and args.join_shot:
        parser.error("--headless cannot capture --join-shot")
    if args.save_fixture:
        args.save_fixture = args.save_fixture.resolve()
        if not args.save_fixture.is_dir() or "save-vs3" in map(str.lower, args.save_fixture.parts):
            parser.error("--save-fixture must be a backup directory, not save-vs3")
    if args.zoids_flight_rule and not args.zoids_lobby:
        parser.error("--zoids-flight-rule requires --zoids-lobby")
    if args.zoids_unready and (not args.zoids_lobby or args.zoids_flight_rule):
        parser.error("--zoids-unready requires --zoids-lobby without --zoids-flight-rule")
    if args.join_shot and not args.zoids_battle:
        parser.error("--join-shot requires --zoids-battle")
    if args.kill_enemies and (not args.zoids_battle or args.join_shot):
        parser.error("--kill-enemies requires --zoids-battle without --join-shot")
    kill_modes = sum(bool(x) for x in (args.kill_host, args.kill_join,
                                       args.kill_human_victory, args.kill_both_humans))
    if kill_modes > 1:
        parser.error("human kill modes are mutually exclusive")
    if kill_modes and (not args.zoids_battle or args.kill_enemies or
                       args.pad_timeout or (args.join_shot and not args.kill_join)):
        parser.error("human kill modes require --zoids-battle alone")
    if args.pad_timeout and (not args.zoids_battle or args.kill_enemies or args.join_shot):
        parser.error("--pad-timeout requires --zoids-battle without --kill-enemies or --join-shot")
    if args.zoids_roster_mismatch and (not args.zoids_battle or args.kill_enemies or
                                      args.pad_timeout or args.join_shot):
        parser.error("--zoids-roster-mismatch requires a plain --zoids-battle")
    if args.zoids_lobby:
        if args.coop_mission or args.mismatch or args.disconnect or args.zoids_battle:
            parser.error("--zoids-lobby cannot be combined with mission/mismatch/disconnect modes")
        zoids_lobby(args.disc, args.zoids_flight_rule, args.zoids_unready, args.save_fixture, args.headless)
        return
    if args.zoids_battle:
        if args.coop_mission or args.mismatch or args.disconnect:
            parser.error("--zoids-battle cannot be combined with mission/mismatch/disconnect modes")
        zoids_battle(args.disc, "B005", args.join_shot, args.kill_enemies, args.pad_timeout,
                      args.zoids_roster_mismatch, args.save_fixture,
                      "host" if args.kill_host else "join" if args.kill_join else None,
                      "victory" if args.kill_human_victory else
                      "defeat" if args.kill_both_humans else None)
        return
    if args.coop_mission:
        coop_mission(args.disc, args.headless)
        return
    processes = []
    tails = [deque(maxlen=35), deque(maxlen=35)]
    ready = [threading.Event(), threading.Event()]
    timed_out = [threading.Event(), threading.Event()]
    winners = [None, None]
    shots = [set(), set()]
    trail_seen = threading.Event()
    particles_seen = threading.Event()

    def read(i, proc):
        for line in proc.stdout:
            tails[i].append(line.decode(errors="replace").strip())
            if b"LAN: peer timed out" in line:
                timed_out[i].set()
            if b"LAN:" in line or b"--desktop" in line or b"fatal" in line:
                print(proc.pid, tails[i][-1], flush=True)
            m = ACK.search(line)
            if i and b"join projectile trail bullet=73 " in line:
                trail_seen.set()
            if i and b"LAN: replica shot fx " in line:
                particles_seen.set()
            shot = re.search(rb"projectile=(\d+)", line)
            if shot:
                shots[i].add(int(shot[1]))
            if m and int(m[3]) > 0 and re.search(rb"win=[1-9]", line) and b"round=1" in line:
                winners[i] = line.partition(b"hp=")[2].strip()
            if m and int(m[3]) > 0 and b"round=2" in line:
                ready[i].set()

    with tempfile.TemporaryDirectory(dir=BUILD) as scratch:
        try:
            for i, role in enumerate((["--host"], ["--join", "127.0.0.1"])):
                if i and args.mismatch:
                    check_mismatch(Path(scratch))
                p = subprocess.Popen(
                    [BUILD / "zoids_bl.exe", "--desktop", "2", "--game", "vs3",
                     "--disc", args.disc.resolve(), "--save", test_save(scratch, str(i), args.save_fixture),
                     "--mute", *(["--headless"] if args.headless else ["--windowed", "--window", "640x480"]),
                     "--dbg", "enemy_near=120,battle_time=10,zb_trail_log=1" +
                     (",lan_drop_every=7,lan_duplicate_every=11" if args.loss else ""),
                     "--input", "A@350+25/30,Y@540+2/240" if i else "", *role],
                    cwd=BUILD, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
                processes.append(p)
                threading.Thread(target=read, args=(i, p), daemon=True).start()
            deadline = time.monotonic() + 90
            while time.monotonic() < deadline and all(p.poll() is None for p in processes):
                if all(event.is_set() for event in ready):
                    if winners[0] is None or winners[0] != winners[1]:
                        raise RuntimeError(f"Different final HP/winner/ammo: {winners}")
                    result = re.fullmatch(rb"(\d+)/(\d+) win=\d+ ammo2=(\d+)/(\d+) round=1", winners[0])
                    if not result or int(result[1]) >= 2200 or int(result[3]) >= 420 or int(result[4]) >= 440:
                        raise RuntimeError(f"Expected damage and expenditure from both mounts: {winners[0]}")
                    if shots[0] != {5, 73} or shots[0] != shots[1]:
                        raise RuntimeError(f"Missing cannon/missile: {shots}")
                    if not trail_seen.is_set() or not particles_seen.is_set():
                        raise RuntimeError(f"Replica VFX missing: trail={trail_seen.is_set()} particles={particles_seen.is_set()}")
                    if args.disconnect:
                        gone = int(args.disconnect == "join")
                        processes[gone].terminate()
                        if processes[1-gone].wait(timeout=25) != 1 or not timed_out[1-gone].wait(2):
                            raise RuntimeError("Expected surviving peer to report a timeout")
                    return
                time.sleep(.2)
            raise RuntimeError(f"Missing live acknowledgements: {list(map(list, tails))}")
        finally:
            for p in processes:
                if p.poll() is None:
                    p.terminate()
                p.wait()


if __name__ == "__main__":
    main()
