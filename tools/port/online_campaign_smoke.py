"""LOAD each online slot, test early defeat, late advance and both final unlock rows."""
import argparse
from contextlib import ExitStack
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile
import time
import zlib

from offline_garage_smoke import until
from online_garage_smoke import DIFFICULTY_OFFSET
from online_pilots_smoke import pilots
from lan_loopback import check_zoids_loaded, check_zoids_result
import zoids_mcp as debug


HEADER = 24
FLAGS = HEADER + 0x1CB0
BALANCE, PLAY_TIME = HEADER + 0x1C80, HEADER + 0x1C9C
STAGE, ARENA, NEXT_STAGE = (HEADER + n for n in (0x1C88, 0x1C89, 0x1C8A))
RANK_SUM = HEADER + 0x1C4E + 48
SCENARIOS = (
    (33, 0, 3, 37, None),
    (5, 1, 2, 5, None),
    (37, 0, 3, 0, (17, 18)),
    (38, 1, 3, 0, (41, 33)),
)


def snapshot(root):
    return {p.relative_to(root): p.read_bytes() for p in root.rglob("*") if p.is_file()}


def crc(record):
    return zlib.crc32(record[HEADER:], zlib.crc32(record[:20]))


def seed_slots(root, template):
    assert template[:4] == b"ZBC2" and struct.unpack_from("<I", template, 20)[0] == crc(template)
    for slot, (arena, difficulty, *_rest) in enumerate(SCENARIOS, 1):
        record = bytearray(template)
        struct.pack_into("<IIII", record, 4, arena, 0, 0, 0)
        struct.pack_into("<i", record, PLAY_TIME, 0)
        record[STAGE: NEXT_STAGE + 1] = bytes((arena // 4, arena, arena // 4))
        record[DIFFICULTY_OFFSET] = difficulty
        record[RANK_SUM] = 40 if arena // 4 == 9 else 0
        record[FLAGS:] = bytes(50)
        record[FLAGS + 3] = 1  # Cross-campaign flag must combine with final clear into flag 8.
        struct.pack_into("<I", record, 20, crc(record))
        (root / f"zoids-battle-online-{slot}.sav").write_bytes(record)


class Sessions:
    def __init__(self, work, port, processes):
        self.work, self.port, self.processes = work, port, processes

    def log(self, player):
        return (self.work / str(player) / "game.log").read_text(errors="replace")

    def wait(self, check, timeout=30):
        until(self.processes[0], check, timeout)

    def use(self, player):
        if debug.PORT != self.port + player:
            debug._close_sock()
            debug.PORT = self.port + player

    def press(self, player, *keys):
        self.use(player)
        for key in keys:
            debug.game_command(f"press {key} 5")
            time.sleep(0.5)

    def farm(self, player):
        self.use(player)
        view = json.loads(debug.game_command("state", timeout=2))["ui"].get("farm") or {}
        return view if view.get("screen") == 0 else {}

    def ready(self, player):
        for _ in range(12):
            items = self.farm(player).get("item", [])
            current = next((i for i in range(2, len(items)) if items[i] == 4), None)
            if current == 6:
                self.press(player, "A")
                return
            if current is not None:
                self.press(player, "DOWN" if current < 6 else "UP")
            else:
                time.sleep(0.2)
        raise AssertionError(f"Ready not reached: {self.farm(player)}")


def stop(process):
    if process.poll() is None:
        process.terminate()
    process.wait(10)


def check_unlocks(record, arena, ending):
    mask = 1 << (arena % 8)
    assert record[FLAGS + 10 + arena // 8] == mask
    assert record[FLAGS + 30 + arena // 8] == mask
    if ending:
        zoid, pilot = ending
        assert record[FLAGS] == record[FLAGS + 8] == 1
        assert record[HEADER + 0x1610 + pilot] == 1
        count = record[HEADER + 0x18E2]
        assert zoid in struct.unpack_from(f"<{count}h", record, HEADER + 0x168A)


def check_saved(before, after, original, save, slot, scenario, result):
    arena, difficulty, outcome, next_arena, ending = scenario
    record = after.pop(save)
    assert struct.unpack_from("<I", record, 20)[0] == crc(record)
    assert after == {k: v for k, v in before.items() if k != save}, f"slot {slot} wrote other data"
    assert struct.unpack_from("<IIII", record, 4) == (next_arena, outcome == 3, outcome == 2, 0)
    assert record[STAGE:NEXT_STAGE + 1] == bytes((next_arena // 4, next_arena, next_arena // 4))
    assert record[DIFFICULTY_OFFSET] == difficulty
    expected_bp = struct.unpack_from("<i", original, BALANCE)[0] + result[-1]
    assert struct.unpack_from("<i", record, BALANCE)[0] == expected_bp
    seconds = result[3] // 60
    assert struct.unpack_from("<i", record, PLAY_TIME)[0] == seconds
    if outcome == 3:
        check_unlocks(record, arena, ending)
    else:
        assert record[FLAGS:] == original[FLAGS:]
    return expected_bp, seconds, record[FLAGS + 14]


def check_return_offline(peers, root):
    before = snapshot(root)
    # The title demo may reuse a cached scene motion instead of logging it again.
    marker = "main loop start   ----"
    starts = peers.log(0).count(marker)
    peers.press(0, "B")
    peers.wait(lambda: peers.log(0).count(marker) > starts)
    time.sleep(2)
    peers.press(0, "A", "A", "A")
    peers.wait(lambda: "scene select: ZOIDS BATTLE selector=1" in peers.log(0) and peers.farm(0))
    assert snapshot(root) == before, "return to offline LOAD wrote files"
    print("PASS same process: online FARM -> title -> offline LOAD 1 -> FARM", flush=True)


def start_peer(resources, folder, port, disc, flags):
    output = resources.enter_context((folder / "game.log").open("wb"))
    p = subprocess.Popen([
        debug.EXE, "--direct", "--game", "vs3", "--disc", disc, "--save", "./save-test",
        "--mute", "--desktop", "2", "--skip-movies", "--window", "800x600",
        "--debug-port", str(port), "--dbg", "battle_time=10", *flags,
    ], cwd=folder, env=dict(os.environ, ZOIDS_MENU_SCENE="1"), stdout=output, stderr=subprocess.STDOUT)
    resources.callback(stop, p)
    return p


def load_both(peers, slot, arena):
    peers.wait(lambda: all("scene motion 0" in peers.log(p) for p in range(2)))
    time.sleep(2)
    peers.press(0, "A", "DOWN", "A", "A", *("DOWN",) * (slot - 1), "A")
    peers.wait(lambda: f"loaded slot={slot} arena=B{arena:03d} " in peers.log(0))
    peers.press(1, "A", "DOWN", "RIGHT", "A", "DOWN", "A", "A")
    peers.wait(lambda: peers.farm(0) and peers.farm(1))
    assert all("ZOIDS PILOTS: open" not in peers.log(p) for p in range(2))


def finish_battle(peers, ending):
    peers.ready(0)
    peers.ready(1)
    peers.wait(lambda: all("result panel attempt=1 " in peers.log(p) for p in range(2)), 60)
    time.sleep(0.5)
    peers.press(1, "A")
    peers.wait(lambda: all("LobbyReturned" in peers.log(p) for p in range(2)))
    if ending:
        peers.wait(lambda: all("credits begin" in peers.log(p) for p in range(2)))
        time.sleep(2)
        for player in range(2):
            peers.press(player, "START")
        peers.wait(lambda: all("credits end, showing rank=4" in peers.log(p) for p in range(2)))
        time.sleep(1)
        for player in range(2):
            peers.press(player, "A")
        peers.wait(lambda: all("epilogue end" in peers.log(p) for p in range(2)))
        pilots(peers.press, peers.log, peers.wait, first=1)
    peers.wait(lambda: all(peers.farm(p) for p in range(2)))


def verify_round(peers, roots, baseline, slot):
    scenario = SCENARIOS[slot - 1]
    arena, difficulty, outcome, next_arena, ending = scenario
    save = Path(f"zoids-battle-online-{slot}.sav")
    logs = [peers.log(p).splitlines() for p in range(2)]
    assert all(any(f"arena B{arena:03d} " in row and "loaded roster" in row for row in lines)
               for lines in logs)
    assert f"ZOIDS BATTLE: host difficulty={difficulty}" in logs[0]
    check_zoids_loaded(logs)
    results = check_zoids_result(logs, 1, outcome, 1)
    ranks = [re.search(r"campaign result attempt=1 rank=(\d+) campaign_rank=(\d+)", peers.log(p)).groups()
             for p in range(2)]
    assert ranks[0] == ranks[1] and (int(ranks[0][0]) != 0) == (outcome == 3)
    assert int(ranks[0][1]) == (4 if ending else 0)
    assert peers.log(0).count("ZOIDS CAMPAIGN: saved ") == 1
    assert snapshot(roots[1]) == baseline[1] and "ZOIDS CAMPAIGN: saved " not in peers.log(1)
    bp, seconds, clears = check_saved(baseline[0], snapshot(roots[0]), baseline[0][save],
                                       save, slot, scenario, results[0])
    expected = (f"arena=B{next_arena:03d} bp={bp} wins={int(outcome == 3)} losses={int(outcome == 2)} "
                f"draws=0 time={seconds} cleared={clears:02x} status=0")
    peers.wait(lambda: expected in peers.log(1))
    print(f"PASS slot {slot}: B{arena:03d} -> B{next_arena:03d}, difficulty={difficulty}, "
          f"outcome={outcome}, BP={results[0][-1]}, rank={ranks[0][0]}, epilogue={bool(ending)}", flush=True)


def play(backup, template, disc, work, port, slot):
    arena, _, outcome, _, ending = SCENARIOS[slot - 1]
    roots, baseline, processes = [], [], []
    with ExitStack() as resources:
        for player in range(2):
            folder = work / str(player)
            root = folder / "save-test"
            shutil.copytree(backup, root)
            if player == 0:
                seed_slots(root, template)
            roots.append(root)
            baseline.append(snapshot(root))
            flags = ["--debug-kill-enemies=30", "--dbg", f"zb_test_terminal={outcome - 1}"] if player == 0 else []
            processes.append(start_peer(resources, folder, port + player, disc, ["--no-fsr-fg", *flags]))
        resources.callback(debug._close_sock)
        peers = Sessions(work, port, processes)
        load_both(peers, slot, arena)
        assert [snapshot(root) for root in roots] == baseline, "LOAD changed a save"
        finish_battle(peers, ending)
        verify_round(peers, roots, baseline, slot)
        if slot == len(SCENARIOS):
            check_return_offline(peers, roots[0])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("backup", type=Path)
    parser.add_argument("template", type=Path, help="ZBC2 made by online_garage_smoke.py")
    parser.add_argument("--disc", type=Path, default=debug.REPO.parent / "data-vs3")
    parser.add_argument("--port", type=int, default=47822)
    parser.add_argument("--slot", type=int, choices=range(1, 5))
    args = parser.parse_args()
    backup = args.backup.resolve()
    if "save-vs3" in (part.lower() for part in backup.parts):
        parser.error("use a backup save directory, not save-vs3")
    template = args.template.read_bytes()
    (debug.REPO.parent / "perf-scratch").mkdir(exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="online-campaign-", dir=debug.REPO.parent / "perf-scratch"))
    print(f"Logs and save copies: {work}", flush=True)
    for slot in [args.slot] if args.slot else range(1, 5):
        play(backup, template, args.disc.resolve(), work / str(slot), args.port, slot)
