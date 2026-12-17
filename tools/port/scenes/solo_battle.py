"""Offline Battle regression using a disposable copy of the VS III card."""
import argparse
from pathlib import Path
import re
import struct
import sys
import tempfile
import time

sys.path.insert(0, str(Path(__file__).resolve().parent))
from farm_room import Game, common, add_common_args, hashes, wait_log, press, battle_slot


def depart(game, visit):
    wait_log(game, "Menu CamPos", 60, occurrence=visit)
    time.sleep(2)
    press(game, "DOWN DOWN DOWN DOWN A A")


def check_pause(game):
    wait_log(game, "SOLO: tick=60 ", 60)
    press(game, "START")
    wait_log(game, "SOLO: pause=1 ", 5)
    game.shot(game.work / "opening.bmp")
    time.sleep(2)
    game.shot(game.work / "paused.bmp")
    assert game.state()["ui"]["pause"] == {"sel": 0}
    press(game, "DOWN")
    assert game.state()["ui"]["pause"] == {"sel": 1}
    press(game, "UP")
    press(game, "B")
    log = wait_log(game, "SOLO: pause=0 ", 5)
    samples = re.findall(r"SOLO: pause=\d tick=(\d+) timer=(\d+) hp=(\d+)", log)
    assert len(samples) == 2 and samples[0] == samples[1], samples
    tick = int(samples[0][0])
    wait_log(game, f"SOLO: tick={(tick // 60 + 1) * 60} ", 5)
    print("Pause", samples, flush=True)


def check_continue(game, case, stage):
    for visit, action in enumerate(("retry", "reset") if case == "loss" else ("expire",), 1):
        depart(game, visit)
        log = wait_log(game, "gameEndF=5", 90, occurrence=visit)
        if case != "timeout":
            assert log.count("sim_tick=300 mask=0001") == visit
        time.sleep(1)
        outcome = 2 if case == "timeout" else 3
        assert log.count(f"SOLO: result={outcome} ") == visit
        game.shot(game.work / f"result-{visit}.bmp")
        wait_log(game, "gameEndF=9 tm=540 ", 40, occurrence=visit)
        if action == "reset":
            press(game, "RIGHT")
        game.shot(game.work / f"{action}.bmp")
        if action != "expire":
            press(game, "A")
        if action == "reset":
            log = wait_log(game, "GameStart01 GameMode.Type=9 GameMode.win=0", 30)
            assert "gameEndF=10" in log.rsplit("gameEndF=5", 1)[1]
        else:
            log = wait_log(game, f"GameStart loss Continue stage={stage}", 40)
            wait_log(game, "Menu CamPos", 45, occurrence=visit + 1)
        ticks = [int(t) for t in re.findall(r"gameEndF=9 tm=(\d+)", log.rsplit("gameEndF=5", 1)[1])]
        assert ticks == list(range(660, ticks[-1] - 1, -1))
        assert (ticks[-1] == 1) == (action == "expire")
        print(action, ticks[0], ticks[-1], flush=True)


def save_slot(game, second=False):
    press(game, "A")
    time.sleep(1.6)
    press(game, "A")
    time.sleep(3)
    if second:
        press(game, "DOWN")
    game.shot(game.work / "save.bmp")
    for delay in (1, 1.5, 4):
        press(game, "A")
        time.sleep(delay)
    game.shot(game.work / "saved.bmp")


def check_farm(game, source, balance):
    wait_log(game, "Menu CamPos", 60)
    time.sleep(2)
    for keys, screen in (("A", 1), ("DOWN A", 2), ("DOWN A", 4)):
        press(game, keys)
        time.sleep(2)
        game.shot(game.work / f"farm-{screen}.bmp")
        state = game.state()["ui"]["farm"]
        assert state and state["screen"] == screen and "ready" not in state, state
        if screen == 2:
            press(game, "A DOWN DOWN A DOWN A A A")
            time.sleep(2)
            game.shot(game.work / "bought.bmp")
            press(game, "B B B")
        if screen == 4:
            time.sleep(3)  # Map Info finishes its briefing before enabling Exit.
        press(game, "B" if screen == 2 else "A")
        time.sleep(3)
        game.shot(game.work / f"back-{screen}.bmp")
        state = game.state()["ui"]["farm"]
        assert state and state["screen"] == 0, state
    press(game, "DOWN")
    save_slot(game, second=True)
    card = game.work / "save/card_a"
    assert battle_slot(card) == source
    saved = battle_slot(card, 7)
    assert saved[0x1c88] == source[0x1c88]
    assert int.from_bytes(saved[0x1c80:0x1c84], "little") == balance - 4800
    assert struct.unpack_from("<450h", saved, 0x42).count(372) == struct.unpack_from("<450h", source, 0x42).count(372) + 1
    assert saved[0xb0e:0x119e] == source[0xb0e:0x119e]


def save_and_check(game, stage, balance):
    time.sleep(2)
    press(game, "DOWN DOWN DOWN")
    save_slot(game)
    card = game.work / "save/card_a"
    data = battle_slot(card)
    assert data[0x1c88] == stage and int.from_bytes(data[0x1c80:0x1c84], "little") == balance
    log = (game.work / "game.log").read_text(errors="replace")
    record = int(re.findall(r"clear battle (\d+)", log)[-1])
    flags = battle_slot(card, 1)[0x1c4e:0x1c80]
    assert flags[10 + record // 8] & (1 << (record % 8)), flags.hex()
    print("Saved", stage, balance, record, flush=True)


def check_wins(game, stage, balance, full):
    for visit in range(1, (10 - stage if full else 1) + 1):
        depart(game, visit)
        log = wait_log(game, "gameEndF=5", 90, occurrence=visit)
        assert log.count("SOLO: result=1 ") == visit
        time.sleep(1)
        game.shot(game.work / f"result-{visit}.bmp")
        wait_log(game, "gameEndF=11", 45, occurrence=visit)
        time.sleep(2)
        game.shot(game.work / f"tally-{visit}.bmp")
        press(game, "A")
        wait_log(game, "gameEndF=13", 60, occurrence=visit)
        game.shot(game.work / f"bp-{visit}.bmp")
        press(game, "A")
        if stage == 9:
            wait_log(game, "epilogue start", 45)
            time.sleep(4)
            credits = game.work / "credits.bmp"
            game.shot(credits)
            bmp = credits.read_bytes()
            offset = struct.unpack_from("<I", bmp, 10)[0]
            assert bmp[:2] == b"BM" and struct.unpack_from("<H", bmp, 28)[0] == 24
            assert any(bmp[offset:]), "Battle credits rendered an entirely black frame"
            press(game, "START")
            time.sleep(5)
            game.shot(game.work / "rank.bmp")
            press(game, "A")
            wait_log(game, "Youre Win 12", 45)
            time.sleep(2)
            game.shot(game.work / "final.bmp")
            break
        stage += 1
        log = wait_log(game, f"GameStart Win Next {stage} ", 45)
        bp = int(re.search(rf"GameStart Win Next {stage} time=\d+ bp=(\d+)", log)[1])
        assert bp > balance
        balance = bp
        print("stage", stage, "bp", bp, flush=True)
        wait_log(game, "Menu CamPos", 60, occurrence=visit + 1)
        if not full:
            save_and_check(game, stage, balance)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("case", choices=("loss", "expire", "timeout", "win", "full", "pause", "farm"))
    parser.add_argument("--card", type=Path, help="Input card_a. Only a private copy is used.")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[4]
    common.EXE = root / "build/zoids_bl.exe"
    common.DISC = root.parent / "data-vs3"
    common.SAVE_SRC = args.card.resolve() if args.card else root.parent / "save-vs3/card_a"
    before = hashes(common.SAVE_SRC)
    data = battle_slot(common.SAVE_SRC)
    stage = data[0x1c88]
    balance = int.from_bytes(data[0x1c80:0x1c84], "little")
    folder = Path(tempfile.mkdtemp(prefix="solo-", dir=common.EXE.parent))
    print(folder, flush=True)
    options = ["--port", "0", "--work", str(folder / "game"), "--render-scale", "480p"]
    trace = "solo_trace=1"
    flags = []
    if args.case == "timeout":
        trace += ",battle_time=4"
    elif args.case in ("loss", "expire"):
        flags.append("--debug-kill-human=host")
    elif args.case in ("win", "full"):
        flags.append("--debug-kill-enemies=3")
    opt = add_common_args(argparse.ArgumentParser()).parse_args(options + ["--dbg", trace])
    g = Game("solo", opt, {"ZOIDS_MENU_SCENE": "1"}, menu_scene=1, game_args=flags)
    try:
        g.start()
        wait_log(g, "scene motion 0 end", 90)
        time.sleep(2)
        press(g, "A A A")
        wait_log(g, f"sector=6 stage={stage}", 25)
        if args.case == "farm":
            check_farm(g, data, balance)
        elif args.case == "pause":
            depart(g, 1)
            check_pause(g)
        elif args.case in ("win", "full"):
            check_wins(g, stage, balance, args.case == "full")
        else:
            check_continue(g, args.case, stage)
        log = (g.work / "game.log").read_text(errors="replace")
        assert "result panel attempt=" not in log and "SQUAD: FARM" not in log
    finally:
        g.close()
        assert before == hashes(common.SAVE_SRC)
    if args.case not in ("win", "farm"):
        assert before == hashes(g.work / "save/card_a")
    print("PASS", args.case, flush=True)


if __name__ == "__main__":
    main()
