"""Exercise shared pause and bilateral retry with temporary campaign saves."""
import re
import time
from online_presentation_smoke import debug, new_game, run_pair


def play(peers, work):
    def transitions(p):
        return re.findall(r"ZOIDS BATTLE: pause=(\d) timer=(-?\d+)", peers.log(p))

    def changed(n):
        return all(len(transitions(p)) >= n for p in range(2))

    new_game(peers)
    peers.ready(0)
    peers.ready(1)
    peers.wait(lambda: "host AckStart " in peers.log(0), 60)
    time.sleep(7)
    peers.press(1, "START")
    peers.wait(lambda: changed(1), 8)
    time.sleep(2)
    peers.press(0, "B")
    peers.wait(lambda: changed(2), 8)
    for p in range(2):
        start, end = transitions(p)[:2]
        assert start[0] == "1" and end == ("0", start[1]), (start, end)
    print("Client pause froze both clocks", transitions(0), transitions(1), flush=True)
    time.sleep(2)
    peers.press(0, "START")
    peers.wait(lambda: changed(3), 8)
    peers.press(1, "DOWN", "A")
    peers.wait(lambda: peers.log(0).count("host Paused ") >= 3, 6)
    assert all(int(transitions(p)[2][1]) < int(transitions(p)[0][1]) for p in range(2))
    time.sleep(16)
    assert not changed(4) and "RetryAgreed" not in peers.log(0)
    for p in range(2):
        peers.use(p)
        debug.tool_shot({"scale": 1, "save_as": str(work / f"pause-{p}.png")})
    peers.press(0, "X")
    peers.wait(lambda: all(peers.farm(p) for p in range(2)), 45)
    assert "PauseRetry" in peers.log(0)
    for p in range(2):
        peers.use(p)
        debug.tool_shot({"scale": 1, "save_as": str(work / f"farm-{p}.png")})
    peers.ready(1)
    peers.wait(lambda: peers.log(0).count("host PeerReady ") == 2, 8)
    time.sleep(2)
    assert all(peers.farm(p) and peers.log(p).count("arena B000 stage=") == 1 for p in range(2))
    peers.ready(0)
    peers.wait(lambda: peers.log(0).count("host AckStart ") == 2, 60)
    assert all("RetryAgreed" not in peers.log(p) and peers.log(p).count("arena B000 stage=") == 2 for p in range(2))
    assert "ZOIDS CAMPAIGN: saved " not in peers.log(0)
    print("Retry -> FARM -> both Ready -> B000 passed", flush=True)


if __name__ == "__main__":
    run_pair(play, "pause-", ["--dbg", "battle_time=120"])
