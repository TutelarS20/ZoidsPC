"""Check NEW -> preview -> FARM -> victory -> next preview with disposable saves."""
from contextlib import ExitStack
import os
from pathlib import Path
import shutil
import sys
import tempfile
import time

from online_campaign_smoke import Sessions, debug, snapshot, start_peer
from online_full_run import new_game
from lan_loopback import check_zoids_loaded, check_zoids_result


def play(peers, work):
    def seen(marker):
        return all(marker in peers.log(p) for p in range(2))

    def shot(name):
        for p in range(2):
            peers.use(p)
            debug.tool_shot({"scale": 1, "save_as": str(work / f"{name}-{p}.png")})

    new_game(peers)
    assert seen("ZOIDS PREVIEW: end B000")
    print("Opening preview complete", flush=True)
    peers.ready(0)
    peers.ready(1)
    peers.wait(lambda: seen("result panel attempt=1"), 65)
    time.sleep(0.65)
    shot("banner")
    time.sleep(2)
    shot("count")
    peers.press(1, "B")
    peers.press(0, "B")
    time.sleep(1)
    shot("total")
    peers.press(1, "A")
    peers.wait(lambda: seen("ZOIDS PREVIEW: begin B004"), 45)
    time.sleep(1.6)
    shot("preview")
    time.sleep(1.35)
    shot("names")
    time.sleep(3.65)
    shot("opponents")
    peers.wait(lambda: seen("ZOIDS PREVIEW: end B004"), 35)
    peers.wait(lambda: all(peers.farm(p) for p in range(2)), 35)
    logs = [peers.log(p).splitlines() for p in range(2)]
    check_zoids_loaded(logs)
    check_zoids_result(logs, 1, 3, 1)
    assert all(peers.log(p).count("ZOIDS PREVIEW: begin") == 2 for p in range(2))
    assert peers.log(0).count("ZOIDS CAMPAIGN: saved ") == 1
    print("Preview, results and advance passed", flush=True)


def run_pair(scenario, prefix, host_flags):
    backup = Path(sys.argv[1]).resolve()
    scratch = debug.REPO.parent / "perf-scratch"
    if not backup.is_relative_to(scratch) or (backup / "zoids-battle-online-1.sav").exists():
        raise ValueError("Use a scratch backup with slot 1 empty")
    work = Path(tempfile.mkdtemp(prefix=prefix, dir=scratch))
    print(work, flush=True)
    os.environ["ZOIDS_SHOT_UI"] = "1"
    port = 47822
    with ExitStack() as resources:
        processes = []
        for p in range(2):
            folder = work / str(p)
            shutil.copytree(backup, folder / "save-test")
            flags = ["--no-fsr-fg", "--aspect", "16:9"]
            if p == 0:
                flags += host_flags
            processes.append(start_peer(resources, folder, port + p, debug.REPO.parent / "data-vs3", flags))
        resources.callback(debug._close_sock)
        scenario(Sessions(work, port, processes), work)
    assert snapshot(work / "1/save-test") == snapshot(backup)


if __name__ == "__main__":
    run_pair(play, "presentation-", ["--debug-kill-enemies=30", "--dbg", "zb_test_terminal=2"])
