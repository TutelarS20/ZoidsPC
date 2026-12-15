"""Run an uninterrupted NEW campaign with host-side test deaths at tick 300."""
import argparse
from contextlib import ExitStack
from pathlib import Path
import re
import shutil
import struct
import tempfile
import time

from online_pilots_smoke import pilots
from lan_loopback import check_zoids_loaded, check_zoids_result
from online_campaign_smoke import (BALANCE, DIFFICULTY_OFFSET, FLAGS, HEADER, NEXT_STAGE,
                                   PLAY_TIME, STAGE, Sessions, crc, debug, snapshot, start_peer)


def new_game(peers):
    peers.wait(lambda: all("scene motion 0" in peers.log(p) for p in range(2)))
    time.sleep(2)
    peers.press(0, "A", "DOWN", "RIGHT", "A", "A", "A")
    peers.press(0, "B", "A", "DOWN", "A")
    time.sleep(1)
    peers.wait(lambda: "new slot=1 difficulty=1 pilots=" in peers.log(0))
    peers.press(1, "A", "DOWN", "RIGHT", "A", "DOWN", "A", "A")
    pilots(peers.press, peers.log, peers.wait)
    peers.wait(lambda: all(peers.farm(p) for p in range(2)), 60)


def play(peers, work):
    def seen(marker, count=1):
        return all(peers.log(p).count(marker) >= count for p in range(2))

    new_game(peers)
    print("NEW EASY, both in FARM", flush=True)
    for n in range(1, 11):
        print("Starting", n, flush=True)
        peers.ready(0)
        peers.ready(1)
        peers.wait(lambda: seen("result panel attempt=", n), 70)
        time.sleep(0.8)
        print(peers.log(0).split("result panel attempt=")[-1].splitlines()[0], flush=True)
        peers.press(1, "A")
        peers.wait(lambda: seen("LobbyReturned", n), 40)
        if n == 10:
            peers.wait(lambda: seen("credits begin"), 60)
            time.sleep(2)
            for p in range(2):
                peers.press(p, "START")
            peers.wait(lambda: seen("credits end, showing rank="), 45)
            time.sleep(1)
            for p in range(2):
                peers.press(p, "A")
            peers.wait(lambda: seen("epilogue end"), 45)
            pilots(peers.press, peers.log, peers.wait, first=1, visit=2)
        peers.wait(lambda: all(peers.farm(p) for p in range(2)), 60)
        peers.wait(lambda: f" wins={n} losses=0 draws=0 " in peers.log(1))
        save = work / "0/save-test/zoids-battle-online-1.sav"
        shutil.copyfile(save, work / f"stage-{n:02d}.sav")
        print("FARM", n, peers.log(1).split("join snapshot rev=")[-1].splitlines()[0], flush=True)


def verify(work, rounds=10):
    text = [(work / str(p) / "game.log").read_text(errors="replace") for p in range(2)]
    logs = [s.splitlines() for s in text]
    check_zoids_loaded(logs)
    results = check_zoids_result(logs, rounds, 3, 1)
    ranks = [re.findall(r"campaign result attempt=\d+ rank=(\d+) campaign_rank=(\d+)", s)
             for s in text]
    assert ranks[0] == ranks[1] and len(ranks[0]) == rounds, ranks
    assert text[0].count("ZOIDS CAMPAIGN: saved ") == rounds
    assert "ZOIDS CAMPAIGN: saved " not in text[1]
    assert text[0].count("ZOIDS BATTLE: host difficulty=1") == rounds
    for s in text:
        assert s.count("ZOIDS PILOTS: open") == 1 + (rounds == 10)
        assert s.count("ZOIDS PILOTS: complete") == 1 + (rounds == 10)
        arenas = re.findall(r"arena B(\d+) stage=\d+ loaded roster", s)
        assert list(map(int, arenas)) == list(range(0, rounds * 4, 4)), arenas
    balance, seconds, rank_sum = 30000, 0, 0
    for n, row in enumerate(results, 1):
        record = (work / f"stage-{n:02d}.sav").read_bytes()
        assert record[:4] == b"ZBC2" and struct.unpack_from("<I", record, 20)[0] == crc(record)
        stage = n % 10
        arena = stage * 4
        assert struct.unpack_from("<IIII", record, 4) == (arena, n, 0, 0)
        assert record[STAGE:NEXT_STAGE + 1] == bytes((stage, arena, stage))
        assert record[DIFFICULTY_OFFSET] == 1
        balance += row[-1]
        seconds += row[3] // 60
        assert struct.unpack_from("<i", record, BALANCE)[0] == balance
        assert struct.unpack_from("<i", record, PLAY_TIME)[0] == seconds
        rank, final = map(int, ranks[0][n - 1])
        rank_sum += rank
        assert final == (max(1, rank_sum // 10) if n == 10 else 0)
        for completed in range(0, n * 4, 4):
            for offset in (10, 30):
                assert record[FLAGS + offset + completed // 8] & (1 << (completed % 8))
        if n == 10:
            # B036 completion flag, pilot 4 and Zoid 25 from the first unlock row.
            assert record[FLAGS] and record[HEADER + 0x1610 + 4]
            count = record[HEADER + 0x18E2]
            assert 25 in struct.unpack_from(f"<{count}h", record, HEADER + 0x168A)
        expected = (f"arena=B{arena:03d} bp={balance} wins={n} losses=0 draws=0 "
                    f"time={seconds} cleared={record[FLAGS + 14]:02x} status=0")
        assert expected in text[1], expected
        print(f"PASS {n}: +{row[-1]} BP, balance={balance}, rank={rank}, next=B{arena:03d}")
    if rounds == 10:
        for s in text:
            assert f"credits end, showing rank={final}" in s and "epilogue end" in s
        print(f"Campaign complete, final rank={final}")


def run(backup, disc, port):
    scratch = debug.REPO.parent / "perf-scratch"
    scratch.mkdir(exist_ok=True)
    if scratch.is_relative_to(backup) or not (backup / "card_a/ZOIDSVS2.TEA.dat").is_file():
        raise ValueError("Expected a backup directory containing a VS III memory card")
    original = snapshot(backup)
    if Path("zoids-battle-online-1.sav") in original:
        raise ValueError("NEW requires an empty first online slot in the fixture")
    work = Path(tempfile.mkdtemp(prefix="full-run-", dir=scratch))
    print(work, flush=True)
    with ExitStack() as resources:
        processes = []
        for p in range(2):
            folder = work / str(p)
            shutil.copytree(backup, folder / "save-test")
            flags = ["--no-fsr-fg"]
            if not p:
                flags += ["--debug-kill-enemies=30", "--dbg", "zb_test_terminal=2"]
            processes.append(start_peer(resources, folder, port + p, disc, flags))
        resources.callback(debug._close_sock)
        play(Sessions(work, port, processes), work)
    verify(work)
    for p in range(2):
        files = snapshot(work / str(p) / "save-test")
        if not p:
            assert files.pop(Path("zoids-battle-online-1.sav")) == (work / "stage-10.sav").read_bytes()
        assert files == original, f"Unexpected save writes by player {p}"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("backup", type=Path)
    parser.add_argument("--disc", type=Path, default=debug.REPO.parent / "data-vs3")
    parser.add_argument("--port", type=int, default=47822)
    args = parser.parse_args()
    if "save-vs3" in (part.lower() for part in args.backup.resolve().parts):
        parser.error("use a backup save directory, not save-vs3")
    run(args.backup.resolve(), args.disc.resolve(), args.port)
