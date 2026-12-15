"""Two real title-menu sessions: native FARM, manual host save and battle."""
import argparse
from contextlib import ExitStack
import json
import os
from pathlib import Path
import re
import shutil
import stat
import struct
import subprocess
import tempfile
import time

from offline_garage_smoke import until
from online_pilots_smoke import pilots
from lan_loopback import check_zoids_loaded, check_zoids_result, check_zoids_retry
import zoids_mcp as debug


EASY_DIFFICULTY = 1
DIFFICULTY_OFFSET = 24 + 0x1C4E + 21  # ZBC2 header + native system_flags[21]
PERSON_STRIDE, PERSON_VARIANT = 0x68, 0x2E
MAP_STAGE_OFFSET = 0x2AD4
CSM_SHADOW_MODE = 3


def quality_options(folder):
    config = folder / "visual-quality.ini"
    config.write_text(f"[video]\ngarage_fx = 1\nshadow_mode = {CSM_SHADOW_MODE}\nenv_cubemap = 1\n",
                      encoding="ascii")
    return ["--config", config, "--upscaler", "fsr", "--upscale-preset", "quality", "--anisotropy", "16"]


def run(fixture, disc, work, port, kill_enemies=False, visual=False, quality=False):
    def log(player):
        return (work / str(player) / "game.log").read_text(errors="replace")

    def files(player):
        save = work / str(player) / "save-test"
        return {p.relative_to(save): p.read_bytes() for p in save.rglob("*") if p.is_file()}

    def use(player):
        if debug.PORT != port + player:
            debug._close_sock()
            debug.PORT = port + player

    def shot(player, path):
        use(player)
        debug.tool_shot({"scale": 1, "save_as": str(path)})

    def press(player, *keys):
        use(player)
        for key in keys:
            key, delay = key if isinstance(key, tuple) else (key, 0.5)
            debug.game_command(f"press {key} 5")
            time.sleep(delay)

    def farm_view(player):
        use(player)
        try:
            ui = json.loads(debug.game_command("state", timeout=2))["ui"]
            return ui.get("farm") or {}
        except debug.GameError:
            return {}

    def farm(player, item):
        view = farm_view(player)
        return view.get("screen") == 0 and view["item"][item] == 4

    def ready_focus(host, join):
        return (farm_view(0).get("ready") == [host, join] and
                farm_view(1).get("ready") == [join, host])

    def select(player, item):
        # Native FARM stops at both ends; after toggling Ready the cursor is
        # still below SAVE, so moving only DOWN can never reach it.
        for _ in range(10):
            view = farm_view(player)
            if view.get("screen") == 0:
                current = next((i for i in range(2, 7) if view["item"][i] == 4), None)
                if current == item:
                    return
                if current is not None:
                    press(player, "UP" if current > item else "DOWN")
                    continue
            time.sleep(0.1)
        raise AssertionError(f"FARM item {item} not reached on player {player}: {farm_view(player)}")

    def ready(player):
        select(player, 6)
        press(player, "A")

    def pair(screen):
        for player, role in enumerate(("host", "join")):
            shot(player, work / f"online-{screen}-{role}.png")

    def battle_visual():
        until(processes[1], lambda: re.search(r"join drawn tick=(?:360|480)\b", log(1)), 35)
        pair("battle-idle")
        for player in range(2):
            use(player)
            debug.game_command("press A 180")
        until(processes[0], lambda: "host human shots mask=3" in log(0), 8)
        pair("battle-launch")
        pair("battle")

    def farm_world():
        return all("garage_active=1 garage_valid=1 garage_depth_valid=1" in
                   log(p).split("MenuZoidBattle", 1)[-1] for p in range(2))

    with ExitStack() as resources:
        processes = []
        original = []
        for player in range(2):
            folder = work / str(player)
            shutil.copytree(fixture, folder / "save-test")
            original.append(files(player))
            output = resources.enter_context((folder / "game.log").open("wb"))
            process = subprocess.Popen([
                debug.EXE, "--direct", "--game", "vs3", "--disc", disc, "--save", "./save-test",
                "--mute", "--no-fsr-fg", "--desktop", "2", "--skip-movies", "--window",
                "960x540" if visual else "800x600",
                *(["--aspect", "16:9"] if visual else []),
                "--debug-port", str(port + player), "--dbg", "battle_time=10,zb_trail_log=1",
                *(quality_options(folder) if quality else []),
                *(["--debug-kill-enemies=5"] if kill_enemies and player == 0 else []),
            ], cwd=folder, env=dict(os.environ, ZOIDS_MENU_SCENE="1", ZOIDS_SHOT_UI="1"),
                stdout=output, stderr=subprocess.STDOUT)
            processes.append(process)

            def stop(p=process):
                if p.poll() is None:
                    p.terminate()
                p.wait(10)

            resources.callback(stop)
        resources.callback(debug._close_sock)
        until(processes[0], lambda: all("scene motion 0" in log(p) for p in range(2)))
        time.sleep(2)
        press(0, "A", "DOWN", "RIGHT", "A", "A", "A")
        press(0, "B", "A", "DOWN", ("A", 1.5))  # Back to slot, reenter at NORMAL, then EASY
        new_game = f"new slot=1 difficulty={EASY_DIFFICULTY} pilots="
        until(processes[0], lambda: new_game in log(0))
        press(1, "A", "DOWN", "RIGHT", "A", "DOWN", "A", "A")
        picks = pilots(press, log, lambda check: until(processes[0], check), capture=pair if visual else None)
        assert picks[0] not in ("0", "1"), f"expected a different starting pilot: {picks}"
        person_data = (disc / "etc/n_Person.dat").read_bytes()
        variant = struct.unpack_from(">h", person_data, int(picks[0]) * PERSON_STRIDE + PERSON_VARIANT)[0]
        variant = variant if 0 <= variant < 4 else 0
        arena = (disc / f"menu/map_info_dat/B{variant:03d}.mg").read_bytes()
        physical_stage = struct.unpack_from("<i", arena, MAP_STAGE_OFFSET)[0]
        until(processes[0], lambda: all("Config rev=1" in log(p) and "MenuZoidBattle" in log(p)
                                        for p in range(2)))
        assert all(files(p) == original[p] for p in range(2)), "garage wrote a save"
        until(processes[1], lambda: farm(1, 2))
        print("Both peers entered native FARM; save copies unchanged", flush=True)

        if quality:
            if os.environ.get("ZOIDS_GARAGE_FX_LOG") == "1":
                until(processes[0], farm_world)
            pair("farm")
            ready(0)
            ready(1)
            until(processes[0], lambda: all(" Start rev=" in log(p) for p in range(2)), 35)
            battle_visual()
            print("VISUAL QUALITY PASS: FARM and combat captured on both peers", flush=True)
            return

        for player, marked in ((0, (1, 0)), (1, (0, 1))):
            ready(player)
            until(processes[player], lambda: ready_focus(*marked))
            ready(player)
            until(processes[player], lambda: ready_focus(0, 0))
        assert all(" Prepare " not in log(p) for p in range(2))
        select(1, 2)
        print("Both Ready buttons toggled; both FARM cards returned to EDITING", flush=True)

        press(1, "DOWN", ("A", 1.25), "A", "DOWN", ("A", 0.9), "A", "A", ("A", 1.25))
        until(processes[0], lambda: "player=1 action=4 item=75 bp=22500" in log(0))
        press(1, ("A", 1.25), "DOWN", "A", "DOWN", ("A", 0.9), "A", ("A", 1.25))
        until(processes[0], lambda: "player=1 action=6 item=75 bp=26250" in log(0))
        press(1, "UP", ("A", 1.25), "UP", "A", ("A", 1.25))
        until(processes[0], lambda: "player=1 action=9 item=0 bp=26250" in log(0))
        until(processes[1], lambda: farm(1, 2))
        press(1, ("A", 1.25), ("X", 1.25))
        until(processes[0], lambda: "player=1 action=8" in log(0))
        color = int(re.search(r"player=1 action=8 item=(\d+)", log(0))[1]) % 128
        until(processes[1], lambda: farm(1, 2))
        assert all(files(p) == original[p] for p in range(2)), "transaction wrote a save"
        print(f"Join bought and sold part 75, reset mounts and selected color {color}", flush=True)

        select(0, 5)
        press(0, "A")
        until(processes[0], lambda: "manual save ok" in log(0))
        manual_record = files(0)[Path("zoids-battle-online-1.sav")]
        assert manual_record[:4] == b"ZBC2"
        assert struct.unpack_from("<I", manual_record, 4)[0] == variant, "wrong NEW arena in save"
        assert manual_record[DIFFICULTY_OFFSET] == EASY_DIFFICULTY
        assert struct.unpack_from("<i", manual_record, 24 + 0x1C80)[0] == 26250
        save_commits = log(0).count("ZOIDS CAMPAIGN: saved ")
        assert save_commits == 1, "manual SAVE should commit exactly once"
        assert files(1) == original[1], "join wrote a save"
        print("Host SAVE persisted the shared garage draft; Join wrote nothing", flush=True)
        pair("farm")
        if visual and os.environ.get("ZOIDS_GARAGE_FX_LOG") == "1":
            assert farm_world(), "no valid FARM world"

        online_path = work / "0" / "save-test" / "zoids-battle-online-1.sav"
        os.chmod(online_path, stat.S_IREAD)
        try:
            select(0, 5)
            press(0, "A")
            until(processes[0], lambda: "manual save failed" in log(0))
            assert processes[0].poll() is None, "read-only SAVE stopped the host"
            assert files(0)[Path("zoids-battle-online-1.sav")] == manual_record
        finally:
            os.chmod(online_path, stat.S_IWRITE | stat.S_IREAD)
        print("Host SAVE reported a read-only slot without hanging", flush=True)

        ready(0)
        until(processes[0], lambda: "host Ready" in log(0))
        ready(1)
        until(processes[0], lambda: all(" Start rev=" in log(p) for p in range(2)), 35)
        if visual and not kill_enemies:
            battle_visual()
        def result_visible(attempt):
            return all(f"result panel attempt={attempt} " in log(p) for p in range(2))

        until(processes[0], lambda: result_visible(1), 60)
        suffix = "victory" if kill_enemies else "draw"
        for player, role in enumerate(("host", "join")):
            shot(player, work / f"online-result-{suffix}-{role}.png")
        time.sleep(0.5)
        press(0, "X")
        until(processes[0], lambda: "host RetryReady " in log(0))
        time.sleep(6)
        assert all("LobbyReturned" not in log(p) for p in range(2)), "one Ready closed the panel"
        press(1, "X")
        attempts = 1 if kill_enemies else 2
        if not kill_enemies:
            until(processes[0], lambda: result_visible(2), 60)
            time.sleep(0.5)
            press(1, "A")
        until(processes[0], lambda: all(log(p).count("LobbyReturned") == attempts for p in range(2)), 60)
        until(processes[0], lambda: farm(0, 2) and farm(1, 2), 35)
        logs = [log(p).splitlines() for p in range(2)]
        for lines in logs:
            assert sum(f"arena B{variant:03d} stage={physical_stage} loaded roster" in line
                       for line in lines) == attempts
            assert sum(f"native selection stage=0 variant={variant} " in line for line in lines) == attempts
            assert sum("human team=0 MapUnit[" in line for line in lines) == 2 * attempts
        check_zoids_loaded(logs)
        outcome, reason = (3, 1) if kill_enemies else (1, 2)
        results = check_zoids_result(logs, attempts, outcome, reason)
        if not kill_enemies:
            check_zoids_retry(logs)
        else:
            assert all("RetryAgreed" not in log(p) for p in range(2))
        rosters = [re.findall(r"ZOIDS BATTLE: roster slot=.*", log(p)) for p in range(2)]
        assert all(rosters) and set(rosters[0]) == set(rosters[1])
        assert any(f" color={color} " in row and "slot=1 identity=1 model=6" in row for row in rosters[1])
        saved = files(0)
        record = saved.pop(Path("zoids-battle-online-1.sav"))
        assert record[:4] == b"ZBC2"
        assert struct.unpack_from("<III", record, 8) == ((1, 0, 0) if kill_enemies else (0, 0, 2))
        assert struct.unpack_from("<i", record, 24 + 0x1C80)[0] == 26250 + sum(r[-1] for r in results)
        assert struct.unpack_from("<i", record, 24 + 0x1C9C)[0] == sum(r[3] // 60 for r in results)
        assert record[24 + 0x1C88] == int(kill_enemies), "replay advanced the campaign stage twice"
        next_record = int(kill_enemies) * 4 + variant
        assert struct.unpack_from("<I", record, 4)[0] == record[24 + 0x1C89] == next_record
        assert record[DIFFICULTY_OFFSET] == EASY_DIFFICULTY
        assert log(0).count(f"ZOIDS BATTLE: host difficulty={EASY_DIFFICULTY}") == attempts
        assert struct.unpack_from("<hh", record, 24 + 0x1600) == tuple(map(int, picks))
        assert saved == original[0] and files(1) == original[1]
        assert log(0).count("ZOIDS CAMPAIGN: saved ") == save_commits + len(results)
        assert "ZOIDS CAMPAIGN: saved " not in log(1)
        assert all("fatal" not in log(p).lower() for p in range(2))
        print("ONLINE PASS: matching roster/result/BP, EASY, two human allies, "
              + ("victory advanced the stage without replay" if kill_enemies else "bilateral retry and Join Continue")
              + ", correct play time and only host save written")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("backup", type=Path, help="backup save directory, not save-vs3")
    parser.add_argument("--disc", type=Path, default=debug.REPO.parent / "data-vs3")
    parser.add_argument("--kill-enemies", action="store_true", help="verify victory, BP and advance without replay")
    parser.add_argument("--visual", action="store_true", help="capture both FARM and battle views at 16:9")
    parser.add_argument("--visual-quality", action="store_true",
                        help="capture at 16:9 with FSR Quality and 16x AF in both peers")
    parser.add_argument("--port", type=int, default=os.environ.get("ZOIDS_TEST_PORT_BASE", 47822),
                        help="first of two debug TCP ports (ZOIDS_TEST_PORT_BASE or 47822 by default)")
    args = parser.parse_args()
    fixture = args.backup.resolve()
    if "save-vs3" in (piece.lower() for piece in fixture.parts):
        parser.error("use a backup save directory, not save-vs3")
    (debug.REPO.parent / "perf-scratch").mkdir(exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="online-garage-", dir=debug.REPO.parent / "perf-scratch"))
    print(f"Logs and save copies: {work}", flush=True)
    run(fixture, args.disc.resolve(), work, args.port, args.kill_enemies,
        args.visual or args.visual_quality, args.visual_quality)
