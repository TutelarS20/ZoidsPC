"""Exercise the co-op menu, Workshop and campaign autosave with 2-4 private VS III processes.

This test deliberately eliminates the CPUs with a debug flag to reach the next garage.
Pass --load with an earlier squad test save to exercise the LOAD route on a copy.
"""
import argparse
import hashlib
import concurrent.futures
from pathlib import Path
import re
import shutil
import socket
import struct
import sys
import tempfile
import time
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parent))
import common
from common import Game, SCRATCH, add_common_args


def wait_log(game, match, timeout=50, *, occurrence=1):
    deadline = time.monotonic() + timeout
    while game.proc.poll() is None and time.monotonic() < deadline:
        log = (game.work / "game.log").read_text(errors="replace")
        if log.count(match) >= occurrence:
            return log
        time.sleep(.25)
    raise RuntimeError(f"{game.work} missing {match}")


def owns_model(data, model=44):
    if data[:4] == b"Z4P6":
        return data[16 + 450 + 4 * 51 + model // 8] & (1 << (model % 8))
    return model == 44 and data[:4] in (b"Z4P4", b"Z4P5") and struct.unpack_from("<I", data, -8)[0] & (1 << 4)


def progress(path):
    data = path.read_bytes()
    magic, stage, bp, wins = struct.unpack_from("<4sIII", data)
    if magic == b"ZBC2":
        assert struct.unpack_from("<I", data, 20)[0] == zlib.crc32(data[:20] + data[24:])
        return data[24 + 0x1C8A], struct.unpack_from("<I", data, 24 + 0x1C80)[0]
    crc, = struct.unpack_from("<I", data, len(data) - 4)
    assert crc == zlib.crc32(data[:-4])
    if magic in (b"Z4P5", b"Z4P6"):
        count, total = struct.unpack_from("<BB", data, 12)
        assert count <= stage < 10 and count <= total <= count * 5
    else:
        assert magic in (b"Z4P1", b"Z4P2", b"Z4P3", b"Z4P4") and stage == wins <= 10
    return stage, bp


def press(game, keys):
    for key in keys.split():
        game.press(key, 4, .65)


def submenu(game, keys="A"):
    press(game, keys)
    time.sleep(1.6)


def exercise_shop(host, guest, save):
    """Select Molga under BUY > OPTION, then fit the purchase in SETTING."""
    stage, bp = progress(save)
    submenu(guest, "DOWN A")
    guest.shot(guest.work / "shop.bmp")
    press(guest, "A DOWN DOWN A DOWN A A A")
    wait_log(guest, "ack=1 status=0", 10)
    paid = progress(save)[1]
    assert 0 <= paid < bp
    time.sleep(1.5)
    submenu(guest, "B B B B")
    submenu(guest, "UP A")
    press(guest, "LEFT DOWN DOWN A")
    guest.shot(guest.work / "equip.bmp")
    press(guest, "A")
    wait_log(guest, "ack=2 status=0", 10)
    log = wait_log(host, "action=2 point=8", 10)
    fitted = re.search(r"SQUAD SHOP: seat=(\d+) action=2 point=8 part=(\d+)", log)
    seat, part = map(int, fitted.groups())
    assert progress(save) == (stage, paid)
    return paid, seat, part


def select_fifth_model(game):
    submenu(game)
    press(game, "LEFT A DOWN DOWN DOWN DOWN")
    game.shot(game.work / "choice.bmp")
    submenu(game)


def exercise_fleet(host, guest, other, save):
    initial = progress(save)[1]
    seq = (guest.work / "game.log").read_text(errors="replace").count("SQUAD SHOP: ack=")

    # Wrap to the last catalog entry, which is a native reward on a cleared save.
    model = int(re.findall(r"SQUAD: buy row=\d+ model=(\d+)", wait_log(host, "SQUAD: buy row="))[-1])

    def trade(number, buying, status=0):
        if number == 1:
            submenu(guest, "DOWN A")
        else:
            press(guest, "B B " + ("UP" if buying else "DOWN"))
        if buying:
            press(guest, "A A")
            press(guest, "UP")
            guest.shot(guest.work / "fleet.bmp")
            guest.press("A", 4, 4)
        else:
            press(guest, "A A DOWN DOWN DOWN DOWN A")
        press(guest, "A")
        wait_log(guest, f"ack={seq+number} status={status}", 10)
        time.sleep(1.6)
        return progress(save)[1]

    paid = trade(1, True)
    assert paid < initial
    sold = trade(2, False)
    assert paid < sold <= initial
    balance = trade(3, True)
    assert balance == sold - (initial - paid)
    select_fifth_model(other)
    wait_log(host, f"name=Pilot2 model={model} ", 10)
    assert trade(4, False, 7) == balance
    wait_log(host, "refused=ZOID IN USE", 8)
    guest.shot(guest.work / "protected.bmp")
    submenu(guest, "B B B")
    press(guest, "UP")
    return balance, model


def next_run(each, attempt, bp):
    entries = each(lambda g: wait_log(g, "SQUAD: battle entry pilots=", occurrence=2))
    assert all("credits begin" not in log and "returned to title" not in log for log in entries)
    time.sleep(1)
    each(lambda g: g.shot(g.work / "next-entry.bmp"))
    each(lambda g: press(g, "DOWN A"))
    each(lambda g: wait_log(g, "ZOIDS PREVIEW: end", occurrence=attempt + 1))
    menus = each(lambda g: wait_log(g, "Menu CamPos", occurrence=attempt + 1))
    verify_farm(menus, 0, bp)


def verify_result(logs, attempt, save, stage, bp, count, total, defeat):
    scores = {int(re.search(rf"result panel attempt={attempt} .*total=(\d+)", log)[1]) for log in logs}
    ranks = {re.search(rf"campaign result attempt={attempt} rank=(\d) campaign_rank=(\d)", log).groups()
             for log in logs}
    assert len(scores) == len(ranks) == 1
    rank, grade = map(int, ranks.pop())
    if defeat:
        assert (rank, grade, scores.pop()) == (0, 0, 0)
        assert progress(save) == (stage, bp)
    else:
        assert progress(save) == ((stage + 1) % 10, min(999999999, bp + scores.pop()))
        count += 1
        total += rank
        assert grade == (total // count if stage == 9 else 0)
    assert struct.unpack_from("<BB", save.read_bytes(), 12) == ((0, 0) if grade else (count, total))
    return count, total, grade


ENTRY_MODELS = (2, 6, 12, 9, 44)


def portrait_rows(path, count, x, y, w, h, step):
    """Read Zoid art inside the rows, excluding names, borders and the cursor."""
    bmp = path.read_bytes()
    offset, width, height, planes, bits, compression = struct.unpack_from("<I4xiiHHI", bmp, 10)
    assert bmp[:2] == b"BM" and (planes, bits, compression) == (1, 24, 0) and height > 0
    stride = (width * 3 + 3) & ~3
    scale = height / 1080
    left, right = int(x * scale) * 3, int((x + w) * scale) * 3
    for i in range(count):
        top = y + i * step
        rows = range(int(top * scale), int((top + h) * scale))
        starts = (offset + (height - row - 1) * stride for row in rows)
        yield b"".join(bmp[pos + left:pos + right] for pos in starts)


def verify_faces(games):
    # The moving garage behind the translucent panel slightly affects RGB values.
    def difference(a, b):
        return sum(abs(x - y) for x, y in zip(a, b)) / len(a)

    def check_views(name, *layout):
        views = [list(portrait_rows(g.work / f"{name}.bmp", *layout)) for g in games]
        for game, faces in zip(games, views):
            for seat, face in enumerate(faces):
                context = (game.work, name, seat)
                assert max(face) - min(face) > 40, ("missing portrait", context)
                assert difference(face, views[0][seat]) < 5, ("different portrait", context)
        return views[0]

    check_views("list", len(ENTRY_MODELS), 1598, 274, 70, 36, 72)
    farm = (len(games), 389, 308 + (4 - len(games)) * 69, 67, 39, 138)
    before, after = check_views("before", *farm), check_views("after", *farm)
    for seat, face in enumerate(after):
        assert difference(before[seat], face) > 10, ("unchanged portrait", seat)


def verify_entry_roster(log, expected):
    seat = int(re.search(r"connected player=(\d+)", log)[1])
    assert f"reveal player={seat} " in log, ("wrong local player", seat)
    roster = re.findall(r"roster slot=\d+ identity=(\d+) model=(\d+) ", log)
    actual = {int(player): int(model) for player, model in roster}
    assert actual == expected, (actual, expected)


def exercise_entry(games, each):
    def capture(name):
        # Headless mode uploads pending portraits on rendered frames.
        for _ in range(len(ENTRY_MODELS) + 2):
            each(lambda g: g.shot(g.work / f"{name}.bmp"))

    capture("before")
    each(lambda g: submenu(g, "LEFT A"))
    each(lambda g: submenu(g))
    capture("list")
    expected = {}
    # Start with the spare Zoid, then claim the one just released.
    for i in reversed(range(len(games))):
        game = games[i]
        seat = int(re.search(r"connected player=(\d+)", wait_log(game, "Menu CamPos"))[1])
        model = ENTRY_MODELS[i + 1]
        expected[seat] = model
        press(game, "DOWN A")
        wait_log(games[0], f"selected seat={seat} model={model} ", 12)
        each(lambda g: wait_log(g, f"seat={seat} name=Pilot{i} model={model} ", 12))
    time.sleep(3)
    capture("after")
    each(lambda g: press(g, "DOWN DOWN DOWN DOWN A"))
    logs = each(lambda g: wait_log(g, "reveal player="))
    time.sleep(3)  # Let the battle intro fade in.
    each(lambda g: g.shot(g.work / "battle.bmp"))
    verify_faces(games)
    for log in logs:
        verify_entry_roster(log, expected)
    print("ZOID LIST and FARM portraits verified, BATTLE models by seat", expected)


def verify_farm(logs, stage, balance):
    states = [re.findall(r"SQUAD: FARM stage=(\d+) bp=(\d+) rev=(\d+) stock=(\w+)", log)[-1]
              for log in logs]
    assert len(set(states)) == 1 and states[0][:2] == (str(stage), str(balance)), states
    return states[0][3]


def verify_battle_sync(logs, attempt):
    # UDP samples may be lost. Compare received blocks to the host by tick and HUD recipient.
    rounds = [log.rsplit("LobbyReturned", 1)[-1] for log in logs]
    pattern = rf"SQUAD: pose attempt={attempt} tick=(\d+) part=(\d) player=(\d) hash=(\w+)"
    sent = set(re.findall(pattern, rounds[0]))
    results = [re.search(rf"result panel attempt={attempt} .*total=\d+", log)[0] for log in rounds]
    assert len(set(results)) == 1, results
    rosters = [re.findall(r"roster slot=\d+ identity=\d+ model=\d+ pilot=\d+ .*", log) for log in rounds]
    assert all(rows == rosters[0] for rows in rosters), rosters
    seats = set()
    samples = 0
    for full, log in zip(logs, rounds):
        seat = int(re.search(r"connected player=(\d+)", full)[1])
        seats.add(seat)
        assert f"reveal player={seat} " in log
        for player, model in enumerate(ENTRY_MODELS[:4]):
            assert f"identity={player} model={model} " in log
        if not seat:
            continue
        received = set(re.findall(pattern, log))
        assert received <= sent, (attempt, seat, received - sent)
        assert {(part, player) for _, part, player, _ in received} == {("0", str(seat)), ("1", "0")}
        for part in ("0", "1"):
            ticks = {int(t) for t, p, _, _ in received if p == part}
            assert len(ticks) >= 8 and max(ticks) >= 360, (attempt, seat, part, ticks)
        assert re.search(r"join replica tick=\d+ .*pose_rx=[1-9]\d* shots_rx=[1-9]", log)
        assert re.search(rf"join drawn tick=\d+ pilot={seat} hp=", log)
        samples += len(received)
    assert seats == set(range(4))
    return samples


def exercise_simultaneous(host, each, save):
    # Hold all four at confirmation before racing the same 4800 BP option.
    for batch, copies in enumerate((4, 6), 1):
        if batch == 1:
            each(lambda g: submenu(g, "DOWN A"))
            each(lambda g: press(g, "A DOWN DOWN A DOWN A A"))
        else:
            each(lambda g: press(g, "A"))
        each(lambda g: press(g, "A"))
        balance = 30000 - copies * 4800
        logs = each(lambda g: wait_log(g, f"FARM stage=0 bp={balance} ", 12))
        stock = verify_farm(logs, 0, balance)
        log = wait_log(host, "SQUAD SHOP: seat=", 10, occurrence=batch * 4)
        orders = re.findall(r"SQUAD SHOP: seat=(\d) action=1 point=0 part=372 free=(\d+) bp=(\d+)", log)
        assert sorted(s for s, _, _ in orders[:4]) == list("0123"), orders
        assert [(int(n), int(bp)) for _, n, bp in orders] == [(i, 30000 - i * 4800) for i in range(1, copies + 1)]
        assert progress(save) == (0, balance) and save.read_bytes()[16 + 372] == copies
        refused = re.findall(r"seat=(\d) refused=NOT ENOUGH BP seq=2", log)
        assert sorted([s for s, _, _ in orders[4:]] + refused) == (list("0123") if batch == 2 else [])
        for guest in logs[1:]:
            seat = re.search(r"connected player=(\d+)", guest)[1]
            wait_status = 3 if seat in refused else 0
            assert f"ack={batch} status={wait_status}" in guest
        print("Concurrent purchases", copies, "balance", balance, flush=True)
        time.sleep(2)
    each(lambda g: submenu(g, "B B B B"))
    each(lambda g: press(g, "UP"))
    return balance, stock


def check_routes(log):
    routes = re.findall(r"SQUAD CHECK: route=(\d) stage=0 bp=(\d+) finals=(\w+) catalog=(\d+) pilots=(\d+)", log)
    assert len(routes) == 4 and "SQUAD CHECK: complete" in log
    assert "SQUAD CHECK: invalid" not in log and "SQUAD CHECK: failed" not in log
    models, pilots = 82, 10
    for index, (route, bp, mask, count, people) in enumerate(routes):
        assert int(route) == index and int(bp) == (index + 1) * 10
        assert int(mask, 16) == ((1 << (index + 1)) - 1) * 0x11
        assert int(count) > models and int(people) > pilots
        models, pilots = int(count), int(people)
    assert pilots == 61 and f"SQUAD CHECK: pilots={pilots} seats=4" in log
    print("40 Normal records and cumulative unlocks", routes, flush=True)


def pause_retry(games, each, save, stage, bp):
    def files():
        return [{p.name: p.read_bytes() for p in (g.work / "save").glob("*.sav")} for g in games]

    host = games[0]
    menus = each(lambda g: wait_log(g, "Menu CamPos"))
    stock = verify_farm(menus, stage, bp)
    roster = None
    before = files()
    for attempt in (1, 2):
        each(lambda g: press(g, "DOWN DOWN DOWN DOWN A"))
        logs = each(lambda g: wait_log(g, "reveal player=", occurrence=attempt))
        for seat, log in enumerate(logs):
            assert log.count(f"reveal player={seat} ") == attempt
            assert len(set(re.findall(r"ZOIDS PREVIEW: end B(\d+)", log))) == 1
            assert "result panel" not in log and "RetryAgreed" not in log
            current = re.findall(r"ZOIDS BATTLE: roster (slot=[^\r\n]+)", log.rsplit("LobbyReturned", 1)[-1])
            if roster is None:
                roster = current
            assert len(current) >= len(games) and current == roster, current
        time.sleep(3)
        if attempt == 2:
            assert files() == before
            print("Farm retry PASS", len(games), progress(save), stock, flush=True)
            return
        assert files() == before
        press(games[1], "START")
        each(lambda g: wait_log(g, "pause=1 timer="))
        each(lambda g: press(g, "X") if g is not host else None)
        time.sleep(1)
        each(lambda g: g.shot(g.work / "vote.bmp"))
        assert "PauseRetry" not in wait_log(host, "pause=1 timer=")
        press(host, "X")
        each(lambda g: wait_log(g, "LobbyReturned"))
        menus = each(lambda g: wait_log(g, "Menu CamPos", occurrence=2))
        assert menus[0].count("host PauseRetry ") == 1
        assert verify_farm([log.rsplit("LobbyReturned", 1)[-1] for log in menus], stage, bp) == stock
        assert files() == before and progress(save) == (stage, bp)
        time.sleep(3)
        each(lambda g: g.shot(g.work / "return.bmp"))


def run(games, args):
    load, shop, fleet = args.load, args.shop, args.fleet
    full, defeat, entry = args.full, args.defeat, args.entry
    simultaneous, route = args.simultaneous, args.route
    players = len(games)
    host = games[0]
    save = host.work / "save/zoids-battle-squad-1.sav"
    stage, bp = 0, 30000
    restored = False
    if load:
        legacy = load.read_bytes()[:4] == b"ZBC2"
        source = save.with_name("zoids-battle-online-1.sav") if legacy else save
        shutil.copyfile(load, source)
        if args.pause_retry:
            for guest in games[1:]:
                shutil.copyfile(load, guest.work / "save/zoids-battle-squad-2.sav")
        stage, bp = progress(source)
        stage %= 10
        previous = source.read_bytes()
        if owns_model(previous):
            assert not fleet, "--fleet needs a save without Shield Liger"
            restored = True
    # Wait for every title scene before sending the first menu input.
    for game in games:
        wait_log(game, "scene motion 0 end", timeout=90)
    time.sleep(2)
    with concurrent.futures.ThreadPoolExecutor(players) as pool:
        def each(fn):
            return list(pool.map(fn, games))

        each(lambda g: press(g, "A RIGHT DOWN A" if g is host else "A DOWN A"))
        press(host, "A A" if load else "DOWN A A")
        list(pool.map(lambda g: press(g, "A"), games[1:]))
        if players < 4:
            time.sleep(1)
            host.shot(host.work / "lobby.bmp")
            press(host, "A")
        each(lambda g: wait_log(g, f"participants={players}"))
        each(lambda g: wait_log(g, "Config rev=1 "))
        opening = wait_log(host,"Config rev=1 ")
        if args.check_routes:
            check_routes(opening)
        if not load:
            assert set(re.findall(r"SQUAD: seat=\d name=Pilot\d model=(\d+) .*gen=1", opening)) == set(("2", "6", "12", "9")[:players])
        resumed = stage or (load and previous[:4] == b"Z4P6" and
                            (previous[15] == 1 or (not previous[15] and not previous[-40] & 0xf0)))
        initial_generation = 1 if resumed else 2
        if not resumed:
            each(lambda g: wait_log(g, "SQUAD: battle entry pilots="))
            time.sleep(1)
            each(lambda g: g.shot(g.work / "pilot.bmp"))
            press(host, "UP")
            if route:
                assert stage == 0, "A saved campaign keeps its route until the ending"
                press(host, " ".join(["RIGHT"] * route))
            each(lambda g: press(g, "A"))
        pilot = int(re.findall(r"SQUAD: seat=0 .*gen=\d+ pilot=(\d+)", wait_log(host, "ZOIDS PREVIEW: begin"))[-1])
        previews = each(lambda g: wait_log(g, "ZOIDS PREVIEW: end"))
        if resumed:
            assert all("SQUAD: battle entry pilots=" not in log for log in previews)
        if route:
            assert all(f"ZOIDS PREVIEW: end B{route-1:03d}" in log for log in previews)
        catalog = re.search(r"SQUAD: catalog=(\d+)", opening)[1]
        assert all(f"buy={catalog} " in log for log in previews)
        each(lambda g: wait_log(g, "Menu CamPos"))
        time.sleep(3)
        for i in range(5):
            host.shot(host.work / f"garage{i}.bmp")
        host.shot(host.work / "garage.bmp")
        if args.pause_retry:
            pause_retry(games, each, save, stage, bp)
            assert load.read_bytes() == previous
            print("Source SHA256", hashlib.sha256(previous).hexdigest())
            return
        if entry:
            return exercise_entry(games, each)
        if simultaneous:
            bp, stock = exercise_simultaneous(host, each, save)
        if shop:
            bp, seat, part = exercise_shop(host, games[1], save)
        if fleet:
            bp, purchased = exercise_fleet(host, games[1], games[2], save)
        elif restored and players >= 3:
            select_fifth_model(games[2])
        submenu(host)
        host.shot(host.work / "setting.bmp")
        press(host, "LEFT DOWN DOWN DOWN DOWN A")
        wait_log(host, "SQUAD: workshop model=", 10)
        for i in range(3):
            time.sleep(.6)
            host.shot(host.work / f"workshop{i}.bmp")
        press(host, "B")
        time.sleep(1)
        submenu(host, "B A")
        host.shot(host.work / "back.bmp")
        count, total = (struct.unpack_from("<BB", previous, 12)
                        if load and previous[:4] in (b"Z4P5", b"Z4P6") else (0, 0))
        rounds = 10 - stage if full else 1
        for attempt in range(1, rounds + 1):
            each(lambda g: press(g, "DOWN DOWN DOWN DOWN A"))
            each(lambda g: wait_log(g, "reveal player=", occurrence=attempt))
            if attempt == 1:
                time.sleep(3)
                each(lambda g: g.shot(g.work / "battle.bmp"))
            outcome = 2 if defeat else 3
            logs = each(lambda g: wait_log(g, f"result panel attempt={attempt} outcome={outcome}"))
            assert f"freeze outcome={outcome} live_ticks={120 if defeat else 300}" in logs[0]
            assert "host difficulty=0" in logs[0]
            for log in logs:
                assert re.search(rf"roster slot=\d+ identity=0 model=\d+ pilot={pilot} ", log)
                assert len(set(re.findall(rf"SQUAD: seat=\d name=(Pilot\d) .*enabled=1 gen={initial_generation}\b", log))) == players
                assert set(re.findall(r"identity slot=\d owner=([3-6]) model=", log)) == set("3456"[:players])
                if shop:
                    assert re.search(fr"roster slot=\d+ identity={seat} .*option={part} ", log)
            count, total, grade = verify_result(logs, attempt, save, stage, bp, count, total, defeat)
            if simultaneous:
                print("Matched battle blocks", verify_battle_sync(logs, attempt), flush=True)
            if not defeat:
                time.sleep(3)  # Let the result banner and BP intro finish.
                each(lambda g: press(g, "A"))
                each(lambda g: wait_log(g, f"tally complete attempt={attempt} ", timeout=90))
            time.sleep(1)
            each(lambda g: press(g, "A"))
            each(lambda g: wait_log(g, "LobbyReturned", occurrence=attempt))
            if defeat:
                for log in each(lambda g: wait_log(g, "ZOIDS PREVIEW: end", occurrence=2)):
                    assert len(set(re.findall(r"ZOIDS PREVIEW: end B(\d+)", log))) == 1
            elif stage < 9:
                wait_log(host, f"SQUAD: stage={stage+1} record=")
                each(lambda g: wait_log(g, "ZOIDS PREVIEW: end", occurrence=attempt + 1))
            else:
                next_run(each, attempt, progress(save)[1])
            if not defeat:
                record = int(re.findall(r"ZOIDS PREVIEW: end B(\d+)", logs[0])[-1])
                flags = save.read_bytes()[-54:-4]
                assert record // 4 == stage and flags[10 + record // 8] & (1 << (record % 8))
                if load and previous[:4] == b"Z4P6":
                    assert all((a & b) == a for a, b in zip(previous[-44:-39], flags[10:15]))
            stage, bp = progress(save)
            if simultaneous:
                assert save.read_bytes()[16 + 372] == 6
                if not grade:
                    menus = each(lambda g: wait_log(g, "Menu CamPos", occurrence=attempt + 1))
                    assert verify_farm([m.rsplit("Menu CamPos", 1)[0] for m in menus], stage, bp) == stock
            print("Round passed", stage, bp, flush=True)
            time.sleep(4)
        if shop:
            data = save.read_bytes()
            # Z4P6 header, owned counts, then four kits (name, model and 12 points).
            offset = 16 + 450 + seat * 51 + 25 + 2 + 2 * 8
            assert data[:4] == b"Z4P6" and data[16 + part] > 0
            assert struct.unpack_from("<H", data, offset)[0] == part
        if load and not shop and previous[:4] in (b"Z4P2", b"Z4P3", b"Z4P4", b"Z4P5", b"Z4P6"):
            upgraded = save.read_bytes()
            assert upgraded[:4] == b"Z4P6" and upgraded[16:466] == previous[16:466]
        if fleet or (restored and players >= 3):
            model = purchased if fleet else 44
            assert owns_model(save.read_bytes(), model)
            for log in logs:
                assert re.search(rf"roster slot=\d+ identity=\d+ model={model} ", log)
        each(lambda g: g.shot(g.work / "return.bmp"))
        if load and legacy:
            assert source.read_bytes() == previous
        print(f"{players}P campaign PASS", save, progress(save))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--players", type=int, choices=(2, 3, 4), default=4)
    scenario = parser.add_mutually_exclusive_group()
    scenario.add_argument("--defeat", action="store_true", help="Verify the same stage after a team loss")
    scenario.add_argument("--full", action="store_true", help="Play through the final stage in one session")
    scenario.add_argument("--entry", action="store_true", help="Switch every Zoid and verify Battle identities")
    scenario.add_argument("--pause-retry", action="store_true", help="Vote to retry from a copied Squad save")
    parser.add_argument("--load", type=Path)
    parser.add_argument("--build", type=Path)
    parser.add_argument("--low-vram", action="store_true", help="Use 480p and disable HD textures and effects")
    parser.add_argument("--game-root", type=Path, help="Directory with data-vs3 and save-vs3")
    parser.add_argument("--route", type=int, choices=range(1, 5), help="Override the host pilot on a new run")
    parser.add_argument("--check-routes", action="store_true", help="Check all 40 native records on isolated progress")
    parser.add_argument("--simultaneous", action="store_true", help="Race two rounds of four purchases")
    parser.add_argument("--shop", action="store_true", help="Test a guest purchase using a funded save")
    parser.add_argument("--fleet", action="store_true", help="Test guest purchase and resale of a Zoid")
    args = parser.parse_args()
    if args.build:
        common.EXE = args.build.resolve() / "zoids_bl.exe"
    if args.game_root:
        common.DISC = args.game_root.resolve() / "data-vs3"
        common.SAVE_SRC = args.game_root.resolve() / "save-vs3/card_a"
    if args.pause_retry and (not args.load or args.load.read_bytes()[:4] != b"Z4P6" or
                             args.shop or args.fleet or args.simultaneous):
        parser.error("--pause-retry needs --load with a Z4P6 save and no shop tests")
    if args.simultaneous and (args.players != 4 or args.load or args.entry):
        parser.error("--simultaneous needs a fresh four-player session")
    if args.entry and args.load:
        parser.error("--entry creates its own test save")
    if args.fleet and args.players < 3:
        parser.error("--fleet uses a second guest")
    if (args.shop or args.fleet) and not args.load:
        parser.error("--shop and --fleet need --load with available BP")
    options = argparse.ArgumentParser()
    add_common_args(options)
    scratch = args.build.resolve() if args.build else SCRATCH
    scratch.mkdir(parents=True, exist_ok=True)
    folder = Path(tempfile.mkdtemp(prefix=f"campaign{args.players}-", dir=scratch))
    print(folder, flush=True)
    if args.entry:
        # Give a full room one spare model (Shield Liger) in an isolated Z4P5 save.
        data = struct.pack("<4sIII", b"Z4P5", 0, 30000, 0) + bytes(450 + 4 * 51) + struct.pack("<I", 1 << 4)
        args.load = folder / "entry.sav"
        args.load.write_bytes(data + struct.pack("<I", zlib.crc32(data)))
    with socket.socket(type=socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        port = str(sock.getsockname()[1])
    debug = "--debug-kill-both-humans" if args.defeat else "--debug-kill-enemies=5"
    games = []
    low_vram = args.low_vram or args.pause_retry or args.full or args.fleet or args.simultaneous
    try:
        for i in range(args.players):
            ini = f"[online]\nlast_host_ipv4=127.0.0.1\n[squad]\nname=Pilot{i}\nfinish={i+2}"
            if args.load:
                ini += f"\nmodel_id={ENTRY_MODELS[i]}"
            if low_vram:
                # Local renderers share one GPU across scene changes.
                ini = "hd_textures=0\nshadow_mode=0\npost_fx=0\nbloom=0\ngarage_fx=0\n" + ini
            opt = options.parse_args(["--port", "0", "--ini-extra", ini, "--render-scale", "480p" if low_vram else "720p",
                                      "--work", str(folder / str(i)), "--dbg", "battle_time=120" if args.pause_retry else "battle_time=15"])
            env = {"ZOIDS_LEGACY_SQUAD_TEST": "1", "ZOIDS_LAN_PORT": port, "ZOIDS_MENU_SCENE": "1", "ZOIDS_PAINT_TRACE": "1", "ZOIDS_SQUAD_TRACE": "1"}
            if args.check_routes and not i:
                env["ZOIDS_CHECK_ROUTES"] = "1"
            g = Game("squad", opt, env,
                     menu_scene=1, game_args=[] if i or args.pause_retry else [debug])
            games.append(g)
            g.start()
        run(games, args)
    finally:
        for g in games:
            g.close()


if __name__ == "__main__":
    main()
