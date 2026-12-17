"""Farm room integration. One room, private card copies and local UDP only."""
import argparse
import hashlib
from pathlib import Path
import shutil
import socket
import re
import sys
import tempfile
import time
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parent))
import common
from squad import Game, add_common_args, wait_log, press, submenu


def hashes(folder):
    return {p.name: hashlib.sha256(p.read_bytes()).digest() for p in folder.glob("*") if p.is_file()}


def battle_slot(folder, sector=6):
    card = (folder / "ZOIDSVS2.TEA.dat").read_bytes()
    data = card[sector * 8192:][:0x1cb0]
    assert data[-5:] == b"Tears" and sum(data[:-10]) % 256 == data[-6]
    return data


def prepare_copy(folder, args):
    """Only patch the host seed, never an input card or a guest's card."""
    seed = folder / "seed"
    shutil.copytree(common.SAVE_SRC, seed)
    data = bytearray(battle_slot(seed))
    if args.fourth or args.heavy:
        if data[0x40] != 3 or data[4:10] != bytes((2, 0, 6, 0, 9, 0)):
            raise ValueError("Test fleet expects Cannon Tortoise, Molga and Helcat")
        models = (87, 131, 134, 135) if args.heavy else (2, 6, 9, 12)
        data[0x40] = len(models)
        for i in range(0 if args.heavy else 3, len(models)):
            data[4+2*i:6+2*i] = models[i].to_bytes(2, "little")
            # Empty mounts. Farm builds the factory kit on assignment.
            offset = 0xb0e + i * 56
            data[offset:offset+56] = b"\xff" * 56
            data[0x119e+2*i:0x11a0+2*i] = bytes(2)
            data[0x11da+6*i:0x11e0+6*i] = bytes(6)
            data[0x128e+i] = 0
            data[0x12ac+28*i:0x12c8+28*i] = bytes(28)
        for offset in (0x15f4, 0x15fa):
            slot = int.from_bytes(data[offset+2:offset+4], "little")
            if slot < len(models):
                data[offset:offset+2] = models[slot].to_bytes(2, "little")
    if args.easy:
        data[0x1c63] = 1
    if args.record is not None:
        data[0x1c88] = data[0x1c8a] = args.record // 4
        data[0x1c89] = args.record
        arena = common.DISC / "menu/map_info_dat" / f"B{args.record:03d}.mg"
        data[0x1c84:0x1c86] = arena.read_bytes()[0x2ad4:0x2ad6]
    data[-6] = sum(data[:-10]) % 256
    with (seed / "ZOIDSVS2.TEA.dat").open("r+b") as out:
        out.seek(6 * 8192)
        out.write(data)
    return seed


def play_attempt(games):
    """Use the debug pad only. The host motor determines the result."""
    host = games[0]
    for g in games:
        wait_log(g, "reveal player=", 45)
    deadline = time.monotonic() + 150
    turn = 0
    with (host.work / "game.log").open(errors="replace") as events:
        while time.monotonic() < deadline:
            if "motor Result=" in events.read():
                break
            for i, g in enumerate(games):
                g.cmd("stick 0 95" if turn < 12 or turn % 30 < 6 else "stick 0 0")
                g.cmd("hold A+Z" if turn % 6 else "hold Z")
                if turn % 20 == 0:
                    g.press("R", 3, 0)
                elif turn % 14 == 7:
                    g.press("Y", 3, 0)
                elif (turn + i) % 3 == 0:
                    g.press("X", 3, 0)
            turn += 1
            time.sleep(.25)
        else:
            raise TimeoutError("No native battle result")
    results = set()
    for g in games:
        g.cmd("release")
        log = wait_log(g, "result panel attempt=1", 35)
        results.add(re.search(r"result panel attempt=1 outcome=(\d+) reason=(\d+)", log).groups())
    assert len(results) == 1, results
    outcome, reason = results.pop()
    print("Natural outcome", outcome, "reason", reason, flush=True)
    assert outcome in ("1", "2", "3")
    return outcome == "3"


def verify_round(logs, attempt, stage, variant):
    """Compare authoritative data, allowing UDP losses and local animation timing."""
    rounds = [log.split("LobbyReturned")[attempt - 1] for log in logs]
    for pattern in (r"roster slot=.*", rf"native selection stage={stage} variant={variant} fingerprint=\w+",
                    rf"result panel attempt={attempt} outcome=3 .*total=\d+"):
        rows = [re.findall(pattern, log) for log in rounds]
        assert rows[0] and all(row == rows[0] for row in rows), (attempt, rows)
    pattern = rf"pose attempt={attempt} tick=(\d+) part=(\d) player=(\d) hash=(\w+)"
    sent = set(re.findall(pattern, rounds[0]))
    for full, log in zip(logs[1:], rounds[1:]):
        seat = re.search(r"connected player=(\d+)", full)[1]
        received = set(re.findall(pattern, log))
        assert received <= sent, (attempt, seat, received - sent)
        assert {(part, player) for _, part, player, _ in received} == {("0", seat), ("1", "0")}
    return int(rows[0][0].rsplit("=", 1)[1])


def check(games, args):
    win, shop, drop, sell, switch = args.win, args.shop, args.drop, args.sell, args.switch
    source = battle_slot(common.SAVE_SRC)
    stage, variant = source[0x1c88], source[0x1c89] % 4
    difficulty = int(bool(source[0x1c63]))
    target = (stage + int(win)) % 10
    host, *guests = games
    for g in games:
        wait_log(g, "scene motion 0 end", timeout=90)
    time.sleep(2)
    if args.menu_host:
        press(host, "UP UP A DOWN A RIGHT A")
        host.shot(host.work / "name.bmp")
        press(host, "UP A DOWN DOWN A DOWN RIGHT A A A")
        wait_log(host, "FARM ROOM: waiting started=1", 25)
        time.sleep(1)
        host.shot(host.work / "waiting.bmp")
    else:
        press(host, "A A A")
        wait_log(host, "Menu CamPos", 25)
        time.sleep(1)
        submenu(host, "DOWN DOWN DOWN A")
        press(host, "DOWN DOWN DOWN DOWN")
        host.shot(host.work / "system.bmp")
        press(host, "A")
        wait_log(host, "FARM ROOM: waiting", 7)
        host.shot(host.work / "waiting.bmp")
        press(host, "B")
        wait_log(host, "FARM ROOM: joined=0", 6)
        time.sleep(.8)
        submenu(host)
        press(host, "DOWN DOWN DOWN DOWN A")
        wait_log(host, "FARM ROOM: waiting", 6, occurrence=2)
    for g in guests:
        press(g, "A DOWN A A")
    time.sleep(1)
    if not "FARM ROOM: joined=1" in (host.work / "game.log").read_text(errors="replace"):
        press(host, "A")
    wait_log(host, "FARM ROOM: joined=1", 16)
    for g in guests:
        wait_log(g, "Menu CamPos", 30)
    time.sleep(2)
    host.shot(host.work / "online.bmp")
    snapshots = []
    for g in games:
        log = wait_log(g, "SQUAD: FARM")
        snapshots.append(re.findall(r"SQUAD: FARM ([^\r\n]+)", log)[-1])
    assert len(set(snapshots)) == 1, snapshots
    print("Matched", snapshots[0], flush=True)
    initial = int(re.search(r"bp=(\d+)", snapshots[0])[1])
    assert initial == int.from_bytes(source[0x1c80:0x1c84], "little")
    assert f"record={4*stage+variant} difficulty={difficulty}" in snapshots[0]
    flags = battle_slot(common.SAVE_SRC, 1)[0x1c4e:0x1c80]
    assert f"flags={zlib.crc32(flags):08x}" in snapshots[0]
    if args.menu_host:
        for g in games:
            wait_log(g, "name=Pilot0AB model=", 5)
    roster = re.findall(r"SQUAD: seat=(\d+) name=Pilot\d+(?:AB)? model=(\d+)", wait_log(host, "SQUAD: seat="))
    assert len(set(dict(roster).values())) == len(games), roster
    if drop:
        submenu(host, {"shop": "UP UP A A A", "setting": "UP UP UP A LEFT A", "system": "A"}[drop])
        host.shot(host.work / "disconnect.bmp")
        guests[0].close(force=True)
        guests[0].proc = None
        wait_log(host, f"Battle offline stage={stage} bp={initial}", 30)
        host.shot(host.work / "restored.bmp")
        return
    if switch:
        guest = guests[0]
        assert source[0x11a0:0x11a2] == (372).to_bytes(2, "little")
        for model, keys in [(9, "DOWN DOWN"), (6, "DOWN")]:
            submenu(guest)
            submenu(guest, "LEFT A")
            press(guest, keys + " A")
            wait_log(host, f"selected seat=1 model={model} ", 12)
            wait_log(host, f"name=Pilot1 model={model} ", 12, occurrence=2 if model == 6 else 1)
            time.sleep(2)
        for g in games:
            updated = wait_log(g, "SQUAD: FARM", occurrence=3)
            assert re.findall(r"stock=(\w+)", updated)[-1] == re.search(r"stock=(\w+)", snapshots[0])[1]
    if sell:
        buyer = guests[0]
        submenu(buyer, "DOWN A")
        press(buyer, "DOWN A A DOWN DOWN A A")
        wait_log(buyer, "ack=1 status=0", 10)
        transaction = wait_log(host, "action=5 ", 10)
        sold, balance = map(int, re.search(r"action=5 .*part=(\d+) .*bp=(\d+)", transaction).groups())
        assert balance > initial
        initial = balance
    if shop:
        buyer = guests[0]
        submenu(buyer, "DOWN A")
        press(buyer, "A DOWN DOWN A DOWN A A A")
        wait_log(buyer, "ack=1 status=0", 10)
        transaction = wait_log(host, "SQUAD SHOP: seat=", 10)
        paid = int(re.search(r"SQUAD SHOP: seat=\d+ action=1 .*bp=(\d+)", transaction)[1])
        assert 0 <= paid < initial
        time.sleep(1.5)
        submenu(buyer, "B B B B")
        submenu(buyer, "UP A")
        press(buyer, "LEFT DOWN DOWN A")
        time.sleep(1)
        buyer.shot(host.work / "equip.bmp")
        press(buyer, "A")
        time.sleep(1)
        buyer.shot(host.work / "after.bmp")
        wait_log(buyer, "ack=2 status=0", 10)
        log = wait_log(host, "action=2 point=8", 10)
        fitted = int(re.search(r"action=2 point=8 part=(\d+) free=0", log)[1])
        initial = paid
    cleared = []
    rounds = 10 if args.full else int(win or args.natural)
    for attempt in range(1, rounds + 1):
        target = (stage + 1) % 10
        press(host, "DOWN A" if attempt == 1 and not args.menu_host else "DOWN DOWN DOWN DOWN A")
        for g in guests:
            press(g, "DOWN DOWN DOWN DOWN A")
        if args.hud and attempt == 1:
            for g in games:
                wait_log(g, "pose attempt=1 tick=360 ", 60)
                g.shot(g.work / "allies.bmp")
        if args.natural:
            win = play_attempt(games)
            if not win:
                time.sleep(1)
                for g in games:
                    press(g, "A")
                for g in games:
                    wait_log(g, "LobbyReturned")
                    wait_log(g, f"SQUAD: FARM stage={stage} bp={initial} ", occurrence=2)
                assert hashes(host.work / "save/card_a") == hashes(common.SAVE_SRC)
                if args.require_win:
                    raise AssertionError("Natural battle did not end in victory")
                return
        logs = [wait_log(g, f"result panel attempt={attempt} outcome=3", 55) for g in games]
        score = verify_round(logs, attempt, stage, variant)
        balance = min(initial + score, 999999999)
        wait_log(host, f"host difficulty={difficulty}", 5, occurrence=attempt)
        time.sleep(3)
        for g in games:
            press(g, "A")
        for g in games:
            log = wait_log(g, f"tally complete attempt={attempt} ", 60)
            assert re.search(rf"tally complete attempt={attempt} frame=\d+ bp={score}\b", log)
        for g in games:
            press(g, "A")
        for g in games:
            wait_log(g, "LobbyReturned", occurrence=attempt)
        if stage == 9:
            wait_log(host, f"SQUAD: cleared B{4*stage+variant:03d}")
            for g in games:
                wait_log(g, "SQUAD: battle entry pilots=")
            for g in games:
                press(g, "RIGHT RIGHT RIGHT DOWN A" if g is host else "DOWN A")
        for g in games:
            wait_log(g, "Menu CamPos", occurrence=attempt + 1)
        time.sleep(2)
        returned = []
        for g in games:
            log = wait_log(g, f"SQUAD: FARM stage={target} bp={balance} ")
            snapshots = re.findall(r"SQUAD: FARM ([^\r\n]+)", log.rsplit("LobbyReturned", 1)[1])
            assert snapshots and all(s.startswith(f"stage={target} bp={balance} ") for s in snapshots), snapshots
            returned.append(snapshots[-1])
        assert len(set(returned)) == 1, returned
        print("Returned", returned[0], flush=True)
        expected = 2 if stage == 9 else 4 * target + variant
        assert f"record={expected} difficulty={difficulty}" in returned[0]
        cleared.append(stage * 4 + variant)
        if attempt < rounds:
            initial = balance
            stage = target
        else:
            host.shot(host.work / "post.bmp")
    if win or shop or sell or switch:
        if win:
            submenu(host, "DOWN DOWN DOWN A")
        else:
            submenu(host)
        press(host, "A")
        log = wait_log(host, "FARM ROOM: Battle offline", 8)
        bp = balance if win else initial
        assert f"Battle offline stage={target} bp={bp}" in log
        time.sleep(2)
        host.shot(host.work / "save.bmp")
        press(host, "A")
        time.sleep(1)
        host.shot(host.work / "confirm.bmp")
        press(host, "A")
        time.sleep(1.5)
        press(host, "A")
        time.sleep(4)
        host.shot(host.work / "saved.bmp")
        data = battle_slot(host.work / "save/card_a")
        if win:
            flags = battle_slot(host.work / "save/card_a", 1)[0x1c4e:0x1c80]
            previous = battle_slot(common.SAVE_SRC, 1)[0x1c4e:0x1c80]
            assert f"flags={zlib.crc32(flags):08x}" in returned[0], flags.hex()
            for base in (10, 30):
                for record in cleared:
                    assert flags[base + record // 8] & (1 << (record % 8)), flags.hex()
                assert all(flags[i] & previous[i] == previous[i] for i in range(base, base + 5))
            if stage == 9:
                assert flags[0] and data[0x1c7e:0x1c80] == bytes(2)
            print("Clear bits", flags[10:15].hex(), flags[30:35].hex(), flush=True)
        if switch:
            assert data[0x11a0:0x11a2] == source[0x11a0:0x11a2]
            assert data[0x3c6:0x3c8] == source[0x3c6:0x3c8]
        assert data[0x1c63] == source[0x1c63]
        expected_record = 2 if stage == 9 and win else 4 * target + variant
        assert data[0x1c89] == expected_record, (data[0x1c89], expected_record)
        if win:
            assert f"record={expected_record} difficulty={difficulty}" in returned[0]
            arena = common.DISC / "menu/map_info_dat" / f"B{expected_record:03d}.mg"
            assert data[0x1c84:0x1c86] == arena.read_bytes()[0x2ad4:0x2ad6]
        if sell:
            assert data[0x40] == source[0x40] - 1
            assert sold not in [int.from_bytes(data[i:i+2], "little") for i in range(4, 4 + 2 * data[0x40], 2)]
        if shop:
            models = [int.from_bytes(data[i:i+2], "little") for i in range(4, 4 + 2 * data[0x40], 2)]
            offset = 0x119e + 2 * models.index(6)
            assert int.from_bytes(data[offset:offset+2], "little") == fitted
        assert data[0x1c88] == target and int.from_bytes(data[0x1c80:0x1c84], "little") == bp
        print("Saved", target, bp, "record", data[0x1c89], flush=True)
        return
    submenu(host, "DOWN DOWN DOWN A" if args.menu_host else "A")
    press(host, "DOWN DOWN A")
    time.sleep(.7)
    host.shot(host.work / "close.bmp")
    press(host, "LEFT A")
    host.shot(host.work / "offline.bmp")
    log = wait_log(host, "FARM ROOM: Battle offline", 6)
    assert f"Battle offline stage={stage} bp={initial}" in log


def story(games, mode):
    host, guest = games
    for g in games:
        wait_log(g, "scene motion 0 end", timeout=90)
    time.sleep(2)
    campaign = "DOWN A DOWN A" if mode == "bl" else "DOWN A A"
    press(host, campaign)
    host.shot(host.work / "campaign.bmp")
    press(host, "DOWN RIGHT A DOWN A A")
    press(guest, campaign + " DOWN A A")
    wait_log(host, "STORY: menu connected role=1", 16)
    wait_log(host, "scene direct load:", 20)
    wait_log(guest, "STORY FARM: join", 25)
    for g in games:
        wait_log(g, "Menu CamPos", 24)
    time.sleep(2)
    host.shot(host.work / "online.bmp")
    submenu(host, "DOWN DOWN A")
    press(host, "DOWN DOWN A")
    wait_log(host, "FARM ROOM: Mission closed", 5)
    wait_log(guest, "FARM ROOM: Mission closed", 8)
    host.shot(host.work / "offline.bmp")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--game-root", type=Path, required=True)
    parser.add_argument("--menu-host", action="store_true", help="Edit pilot name and host from Battle > Host > Load.")
    parser.add_argument("--players", type=int, choices=(2, 3, 4), default=2)
    case = parser.add_mutually_exclusive_group()
    case.add_argument("--story", choices=("bl", "vs3"))
    case.add_argument("--win", action="store_true")
    case.add_argument("--full", action="store_true", help="Ten consecutive forced wins in one room from stage zero.")
    case.add_argument("--natural", action="store_true", help="Drive pads for up to 90 game seconds, without forced kills.")
    parser.add_argument("--require-win", action="store_true", help="Fail --natural on a draw or defeat.")
    case.add_argument("--shop", action="store_true")
    case.add_argument("--drop", choices=("shop", "setting", "system"))
    case.add_argument("--sell", action="store_true")
    case.add_argument("--switch", action="store_true", help="Use a --shop result with option 372 on Molga.")
    fleet = parser.add_mutually_exclusive_group()
    fleet.add_argument("--fourth", action="store_true", help="Add Command Wolf to the private three-model seed.")
    fleet.add_argument("--heavy", action="store_true", help="Use a synthetic late-game fleet on the host copy.")
    parser.add_argument("--easy", action="store_true")
    parser.add_argument("--hud", action="store_true", help="Capture each ally display during --win or --full.")
    parser.add_argument("--record", type=int, choices=range(40))
    parser.add_argument("--card", type=Path, help="Source card_a directory. Only copies are used.")
    case.add_argument("--reload", action="store_true", help="Load a previously saved Battle result offline.")
    args = parser.parse_args()
    if args.require_win and not args.natural:
        parser.error("--require-win needs --natural")
    if args.hud and not (args.win or args.full):
        parser.error("--hud needs --win or --full")
    common.EXE = args.build.resolve() / "zoids_bl.exe"
    common.DISC = args.game_root.resolve() / "data-vs3"
    common.SAVE_SRC = args.card.resolve() if args.card else args.game_root.resolve() / "save-vs3/card_a"
    if args.reload:
        args.players = 1
    if args.story and args.players != 2:
        parser.error("Mission requires two players")
    source = common.SAVE_SRC
    original = hashes(source)
    folder = Path(tempfile.mkdtemp(prefix="farm-room-", dir=common.EXE.parent))
    print(folder, flush=True)
    if args.heavy and not (args.players == 4 and args.natural):
        parser.error("--heavy needs --players 4 --natural")
    if args.fourth or args.heavy or args.easy or args.record is not None:
        if args.story or args.reload:
            parser.error("Battle room fixtures only")
        common.SAVE_SRC = prepare_copy(folder, args)
    seed = common.SAVE_SRC
    if args.full:
        if battle_slot(seed)[0x1c88]:
            parser.error("--full requires stage zero")
        args.win = True
    baseline = hashes(seed)
    if not args.story and not args.reload and battle_slot(seed)[0x40] < args.players:
        parser.error("The first Battle slot needs one owned Zoid per player")
    with socket.socket(type=socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        port = str(sock.getsockname()[1])
    options = add_common_args(argparse.ArgumentParser())
    games = []
    try:
        for i in range(args.players):
            ini = ("hd_textures=0\nshadow_mode=0\npost_fx=0\nbloom=0\ngarage_fx=0\n"
                   f"[online]\nlast_host_ipv4=127.0.0.1\n[squad]\nname=Pilot{i}\n")
            opt = options.parse_args(["--port", "0", "--ini-extra", ini, "--render-scale", "480p",
                                      "--work", str(folder / str(i)), "--dbg",
                                      "battle_time=90" if args.natural else "battle_time=15"])
            env = {"ZOIDS_LAN_PORT": port, "ZOIDS_MENU_SCENE": "1", "ZOIDS_SQUAD_TRACE": "1"}
            common.SAVE_SRC = source if i else seed
            forced = args.win and not i
            g = Game("farm", opt, env, menu_scene=1, game_args=["--debug-kill-enemies=5"] if forced else [])
            games.append(g)
            g.start()
        common.SAVE_SRC = seed
        if args.reload:
            wait_log(g, "scene motion 0 end")
            time.sleep(2)
            press(g, "A A A")
            wait_log(g, f"sector=6 stage={battle_slot(common.SAVE_SRC)[0x1c88]}", 20)
            wait_log(g, "Menu CamPos", 20)
            time.sleep(2)
            g.shot(g.work / "reload.bmp")
        elif args.story:
            story(games, args.story)
        else:
            check(games, args)
        if not (args.win or args.natural or args.shop or args.sell or args.switch):
            assert hashes(games[0].work / "save/card_a") == baseline
    finally:
        for g in games:
            g.close()
        common.SAVE_SRC = source
        assert original == hashes(source) and baseline == hashes(seed)
    for g in games[1:]:
        assert hashes(g.work / "save/card_a") == original
    for g in games:
        assert not list((g.work / "save").glob("*.sav"))
    print("PASS", flush=True)


if __name__ == "__main__":
    main()
