"""VS III Title -> Battle -> Load -> FARM -> Setting/Shop -> System/Save.

Use a backup card whose first battle slot has Shadow Fox S (64) selected
with a Hybrid Cannon (65) on point 0, and whose second battle slot is empty.
The input file is only read; the game runs against a disposable ./save-test.
"""
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import time

import save_dump
import zoids_mcp as debug


def until(process, check, timeout=20):
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        if process.poll() is not None:
            raise RuntimeError(f"game exited: {process.returncode}")
        try:
            if check():
                return
        except debug.GameError:
            pass
        time.sleep(0.1)
    raise RuntimeError(f"timed out: {check.__name__}")


def run(fixture, disc, scratch, port):
    size = save_dump.VS3_RECORD_SIZE
    a, b = (6 * save_dump.BLOCK_SIZE, 7 * save_dump.BLOCK_SIZE)
    card = scratch / "save-test" / "card_a" / "ZOIDSVS2.TEA.dat"
    card.parent.mkdir(parents=True)
    shutil.copyfile(fixture, card)
    shutil.copyfile(fixture.with_suffix(".stat"), card.with_suffix(".stat"))
    before = card.read_bytes()
    old = before[a:a + size]
    slot = save_dump.i16(old, 0x15F6)
    original = save_dump.parse_record(old)
    assert save_dump.validate(old)[0] and original["has_data"] == 1
    assert original["zoids"][slot] == 64 and original["zoid_parts"][slot][0] == 65
    assert save_dump.i32(before, b) == 0, "fixture's battle slot 2 must be empty"

    log = scratch / "game.log"
    debug.PORT = port
    with log.open("wb") as output:
        process = subprocess.Popen([
            debug.EXE, "--direct", "--game", "vs3", "--disc", disc, "--save", "./save-test",
            "--mute", "--desktop", "2", "--skip-movies", "--window", "800x600",
            "--debug-port", str(port),
        ], cwd=scratch, env=dict(os.environ, ZOIDS_MENU_SCENE="1"),
            stdout=output, stderr=subprocess.STDOUT)
        try:
            def lines():
                return log.read_bytes()

            def press(button, delay=0.55):
                debug.game_command(f"press {button} 5")
                time.sleep(delay)

            def farm(screen, item=None):
                state = json.loads(debug.game_command("state", timeout=2))["ui"]
                view = state.get("farm") or {}
                return view.get("screen") == screen and (item is None or view["item"][item] >= 4)

            until(process, lambda: b"scene motion 0" in lines())
            time.sleep(2)
            for _ in range(3):
                press("A", 0.9)  # title ZOIDS BATTLE, LOAD, battle slot 1
            until(process, lambda: farm(0))
            assert b"scene select: ZOIDS BATTLE selector=1" in lines()

            press("A", 1)
            until(process, lambda: farm(1))
            press("LEFT")
            press("DOWN")
            press("A", 1)
            press("L")
            until(process, lambda: b"Parts=65 WepPOint=0" in lines())
            press("B", 1)
            press("B", 1)
            press("A", 1)  # EXIT in Setting
            until(process, lambda: farm(0))

            press("DOWN")
            press("A", 1)
            until(process, lambda: farm(2))
            press("B", 1)
            until(process, lambda: farm(0))
            press("DOWN")
            press("DOWN")
            until(process, lambda: farm(0, 5))
            press("A", 1)
            until(process, lambda: farm(0, 5) and
                  (json.loads(debug.game_command("state", timeout=2))["ui"]["farm"]["sl"][0] == 3))
            time.sleep(1.5)  # The tab highlights before the native animation releases A.
            press("A", 4)  # Card mount plus native save list reveal.
            press("DOWN", 0.8)
            press("A", 1.2)
            press("A", 1.2)
            until(process, lambda: save_dump.i32(card.read_bytes(), b) == 1)
            after = card.read_bytes()
            saved = after[b:b + size]
            record = save_dump.parse_record(saved)
            assert save_dump.validate(saved)[0] and after[a:a + size] == old
            assert record["part_count"] == original["part_count"] + 1
            assert record["parts"].count(65) == original["parts"].count(65) + 1
            assert record["zoid_parts"][slot][0] == -1 and record["money"] == original["money"]
            assert b"fatal" not in lines().lower()
            print("OFFLINE PASS: loaded, opened Setting/Shop, removed cannon and saved slot 2")
        except Exception:
            if process.poll() is None:
                try:
                    debug.tool_shot({"save_as": "build-rel/offline-garage-failure.png"})
                except debug.GameError:
                    pass
            print(lines()[-3000:].decode(errors="replace"))
            raise
        finally:
            debug._close_sock()
            if process.poll() is None:
                process.terminate()
            process.wait(10)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("card", type=Path, help="backup copy of ZOIDSVS2.TEA.dat with matching .stat")
    parser.add_argument("--disc", type=Path, default=debug.REPO.parent / "data-vs3")
    parser.add_argument("--port", type=int, default=os.environ.get("ZOIDS_TEST_PORT_BASE", 47821),
                        help="debug TCP port (ZOIDS_TEST_PORT_BASE or 47821 by default)")
    args = parser.parse_args()
    fixture = args.card.resolve()
    if "save-vs3" in (piece.lower() for piece in fixture.parts):
        parser.error("use a backup card, not save-vs3")
    with tempfile.TemporaryDirectory(prefix="offline-garage-", dir=debug.REPO / "build-rel") as work:
        run(fixture, args.disc.resolve(), Path(work), args.port)
