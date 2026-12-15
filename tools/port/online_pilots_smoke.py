"""Shared checks for the online pilot selection barrier."""
import re
import time


def pilots(press, log, wait, first=0, visit=1, capture=None):
    wait(lambda: all(log(p).count("ZOIDS PILOTS: open") >= visit for p in range(2)))
    time.sleep(0.8)
    opening = re.findall(r"ZOIDS PILOTS: open player=0 local=(\d+) partner=(\d+)", log(0))[-1]
    if opening == ("0", "1") and first == 0:
        press(0, "A", "DOWN", "DOWN", "A")
        wait(lambda: "player=0 action=1 item=" in log(0))
        press(1, "A", "DOWN", "DOWN", "A")
        wait(lambda: "player=1 action=1 item=" in log(0))
    elif opening == ("2", "3") and first == 1:
        # Try the occupied row first. The selector must remain open.
        previous = log(0).count("player=0 action=1 item=")
        press(0, "A", "DOWN", "A")
        assert log(0).count("player=0 action=1 item=") == previous
        press(0, "UP", "UP", "UP", "A")
        wait(lambda: "player=0 action=1 item=0 " in log(0))
        press(1, "A", "UP", "UP", "A")
        wait(lambda: "player=1 action=1 item=1 " in log(0))
    else:
        for player in range(2):
            press(player, "RIGHT")
    before = log(0).count("ZOIDS PILOTS: player=")
    press(first, "A")
    wait(lambda: log(0).count("ZOIDS PILOTS: player=") > before)
    assert f"player={first} ready=1 phase={4 | (1 << first)}" in log(0)
    if capture:
        capture("pilots")
    assert all(log(p).count("ZOIDS PILOTS: complete") == visit - 1 for p in range(2))
    press(first, "A")
    wait(lambda: log(0).count("ZOIDS PILOTS: player=") == before + 2)
    assert f"player={first} ready=0 phase=4" in log(0)
    press(1 - first, "A")
    wait(lambda: log(0).count("ZOIDS PILOTS: player=") == before + 3)
    assert all(log(p).count("ZOIDS PILOTS: complete") == visit - 1 for p in range(2))
    press(first, "A")
    wait(lambda: all(log(p).count("ZOIDS PILOTS: complete") >= visit for p in range(2)))
    pairs = [re.findall(r"ZOIDS PILOTS: complete local=(\d+) partner=(\d+)", log(p))[-1]
             for p in range(2)]
    assert pairs[0] == pairs[1][::-1] and pairs[0][0] != pairs[0][1], pairs
    print("Both pilot votes required, local/partner", pairs, flush=True)
    return pairs[0]
