"""Two loopback clients. Only the separate probe executable forces menu choices and results."""
import argparse
import os
from pathlib import Path
import re
import subprocess
import tempfile
import time

import bl_campaign_verify as fixture


def instrument(src, edits):
    text = src.read_bytes().decode("latin1").replace("\r\n", "\n")
    for anchor, code in edits:
        if anchor not in text:
            raise ValueError(f"Missing probe anchor in {src}: {anchor}")
        text = text.replace(anchor, anchor + "\n" + code)
    return text.encode("latin1")


PROBES = {
    "src/ui/ttl_main_vs3_title.cpp": [
        ("menu_input(saves, save_info, choice);",
         "choice = {1, port_campaign, PORT_MAIN_MENU_SELECTOR_NEW, -1, 0};")],
    "src/ui/ttl_main_vs3_mission.cpp": [
        ("story_farm_open();", """
        if (net_story_role() == NET_JOIN && PORT_IS_BL_CAMPAIGN && IveSave[0].stage == 0) {
            IveSave[0].zoid_slot = 1;
            IveSave[0].field_15F4 = IveSave[0].owned_zoids[1];
        }
        """),
        ("menufarmmn[menumode], menufarmmh[menumode]);",
         "if (!menumode) { menufarmcl[0] = menufarmsl[0] = 4; sPad1->pressed_a = 1; }")],
    "src/ui/ttl_main_demo.cpp": [("menu_sDispMissionDemo();", "MenuDemoSkipFlag = 1;")],
    "src/game/main_unit_vs3_a.cpp": [
        ("s32 calcEndMission_vs3(void)\n{", """
        static int frames;
        if (!gameStartF && ++frames > 310)
            return getenv("STORY_TEST_LOSS") ? 3 : 1;
        """)],
}


# Exercise the same controller events as a player, including cancelling a
# waiting room and reopening the port before the second player joins.
MENU_INPUT = """
    static int frame;
    int f = ++frame;
    bool guest = getenv("STORY_TEST_GUEST") != nullptr;
    sPad1->pressed_a = sPad1->field_63 = sPad1->field_5E = 0;
    sPad1->field_50 = sPad1->field_52 = 0;
    if (f == 5 || (f == 15 && getenv("STORY_TEST_BL")) || f == 25) sPad1->field_50 = 1;
    if (f == 10 || f == 20 || f == 35) sPad1->pressed_a = 1;
    if (guest) {
        if (f == 120) sPad1->pressed_a = 1;
    } else {
        if (f == 30) sPad1->field_52 = 1;
        if (f == 40 || f == 45 || f == 55 || f == 60 || f == 65) sPad1->pressed_a = 1;
        if (f == 50) sPad1->field_5E = 1;
    }
"""


def verify_combat(host, guest, impair):
    from simulation_combat import rows, check_flights, verify_views

    # Require a new HUD clock and an empty projectile pool after the farm.
    second = guest.split("STORY: result=", 1)[1]
    assert not re.search(r"SIM (?:shots|pose|applied) 1 ", second)
    assert re.search(r"SIM shots 2 [2468] 0 ", second)
    host, guest = (s.split("STORY: result=")[0] for s in (host, guest))
    assert not re.search(r"SIM (launch|contact|impact|intercept|shield) ", guest)
    source = {(int(a), int(t), int(s)): list(map(float, values))
              for a, t, s, *values in rows(host, "source")}
    slots = {s for a, t, s in source}
    for slot in (0, 2):
        assert len({tuple(v[:3]) for (_, _, i), v in source.items() if i == slot}) > 10
    mask = format(sum(1 << s for s in slots), "x")
    views = verify_views(guest, source, 1, [(1, "", mask)])
    for sent, applied in (("pose", "pose"), ("hud", "applied"), ("shots", "shots"), ("effect", "effect")):
        expected = {tuple(r) for r in rows(host, sent)}
        actual = [tuple(r) for r in rows(guest, applied)]
        assert actual and set(actual) <= expected, (applied, list(set(actual) - expected)[:1])
        if sent == "effect":
            assert len(actual) == len(set(actual))
        else:
            assert len(set(actual)) >= .65 * len(expected), applied
        if impair and sent == "pose":
            assert len(set(actual)) < min(len(expected), len(actual)), "no loss or duplication"

    damage = {int(after) for _, _, slot, before, after, *_ in rows(host, "impact")
              if slot == "2" and int(after) < int(before)}
    health = set()
    for tick, slot, hp in rows(guest, "health"):
        assert slot == "2" and int(hp) == source[1, int(tick), 2][4], (tick, slot, hp)
        health.add(int(hp))
    assert damage & health, ("missing guest damage", damage, health)

    bullets = {int(t): {} for _, t, *_ in rows(host, "shots")}
    bullets[0] = {}
    for t, key, kind, *pos in rows(host, "bullet"):
        bullets[int(t)][int(key)] = (int(kind), *map(float, pos))
    check_flights(guest, bullets, shot_loss=False)
    trails = {(t, key, j): tuple(map(float, xyz)) for t, key, j, *xyz in rows(host, "trail")}
    phases = {(t, key): state for t, key, *state in rows(host, "phase")}
    crossings = list(rows(host, "intercept"))
    assert crossings, "missing missile interception"
    points = 0
    presented_hits = set()
    for marker, line in re.findall(r"SIM (sample|phase|trail) ([^\r\n]+)", guest):
        if marker == "sample":
            tick, prev, blend = line.split()
            continue
        t, key, *state = line.split()
        assert tick == t
        if marker == "phase":
            expected = phases[t, key]
            if float(blend) < 1:
                expected = phases.get((prev, key), expected)
            assert expected == state, (line, expected)
            if int(state[0]) and state[1] == "1":
                presented_hits.add(int(key) & 255)
            continue
        j, *xyz = state
        end = trails[t, key, j]
        start = trails.get((prev, key, j), end)
        for a, b, value in zip(start, end, xyz):
            assert abs(float(value) - (a + float(blend) * (b - a))) <= .0081, line
        points += 1
    assert points
    assert any({int(a), int(b)} <= presented_hits for a, b, *_ in crossings), crossings
    mounts = {tuple(r[:3]): r[3:] for r in rows(host, "mount")}
    firing = 0
    for r in rows(guest, "mount"):
        if r[0] == "0":
            continue
        want = mounts[tuple(r[:3])]
        assert want[:2] == r[3:5] and abs(float(want[2]) - float(r[5])) <= .032, (r, want)
        firing += r[4] == "2"
    assert firing
    actions = {(t, slot): state for t, slot, *state in rows(host, "action")}
    motion = {}
    for marker, line in re.findall(r"SIM (motion|action) ([^\r\n]+)", guest):
        a, b, *state = line.split()
        if marker == "motion":
            motion[a] = b
            assert actions[b, a][:2] == state, line
        else:
            # Pose and equipment use independent datagrams.
            body = actions[motion[b], b]
            expected = body[:2] + actions[a, b][2:-1] + body[-1:]
            assert state == expected, (line, expected)
    print("views", views, "guest damage states", len(damage & health),
          "interceptions", len(crossings), "trail points", points, "firing mounts", firing, flush=True)


def run(exe, data, campaign, loss, menu, combat, impair):
    work = Path(tempfile.mkdtemp(prefix="story-", dir=exe.parent))
    print(work, flush=True)
    env = dict(os.environ, ZOIDS_MENU_SCENE="1", ZOIDS_LAN_PORT="29532")
    env.pop("STORY_TEST_LOSS", None)
    env.pop("STORY_TEST_BL", None)
    if campaign == "bl":
        env["STORY_TEST_BL"] = "1"
    if loss:
        env["STORY_TEST_LOSS"] = "1"
    logs, processes = [], []
    try:
        for role in ("host", "join"):
            cmd = [exe, "--direct", "--game", "vs3", "--campaign", "vs3" if menu and role == "join" else campaign,
                   "--disc", data, "--config", work / (role + ".ini"), "--save", work / role,
                   "--headless", "--mute", "--no-fsr-fg", "--skip-movies", "--input", "A@30/8"]
            if combat:
                cmd[-1] += ",STICK_UP@200+45/95,X@300+2/80,Z@320+6/150"
                flags = "sim_trace=4"
                if impair:
                    flags += ",lan_drop_every=11,lan_duplicate_every=7"
                cmd.extend(["--dbg", flags])
            if menu:
                env.pop("STORY_TEST_GUEST", None)
                if role == "join":
                    env["STORY_TEST_GUEST"] = "1"
                    (work / "join.ini").write_text("[online]\nlast_host_ipv4=127.0.0.1\n")
            else:
                cmd.extend(["--coop-story", "--" + role])
                if role == "join":
                    cmd.append("127.0.0.1")
            logs.append(work / (role + ".log"))
            with logs[-1].open("wb") as out:
                processes.append(subprocess.Popen(cmd, env=env, cwd=exe.parent,
                                                  stdout=out, stderr=subprocess.STDOUT))
        deadline = time.monotonic() + 100
        while time.monotonic() < deadline:
            if any(p.poll() is not None for p in processes):
                raise RuntimeError(f"Unexpected exit. See {work}")
            host, guest = [log.read_text(errors="replace") for log in logs]
            attempts = [re.findall(r"STORY: (?:join|host) campaign=(\d) map=(\d+) attempt=(\d+)", s)
                        for s in (host, guest)]
            if min(map(len, attempts)) >= 2:
                if combat and not re.search(r"SIM applied 2 (?:[3-9]\d|\d{3}) ", guest):
                    time.sleep(.1)
                    continue
                if menu:
                    assert "STORY: menu connected role=1" in host
                    assert "STORY: menu connected role=2" in guest
                assert attempts[0][:2] == attempts[1][:2]
                farm = r"stage=(\d+) models=(\d+) pilots=(\d+) parts=(\d+)"
                inventories = [re.findall("STORY FARM: " + role + " " + farm, log)
                               for role, log in (("host", host), ("join", guest))]
                assert len(inventories[0]) >= 2 and inventories[0][:2] == inventories[1][:2]
                assert host.count("STORY FARM: accepted") >= 2
                if campaign == "bl":
                    for log in (host, guest):
                        assert "Zoid[0] role=host species=12 team=0" in log
                        assert "Zoid[2] role=join species=2 team=0" in log
                first, second = attempts[0][:2]
                assert first[0] == second[0] == str(int(campaign == "bl"))
                assert (first[1] == second[1]) == loss
                assert (first[2], second[2]) == ("1", "2")
                for log in (host, guest):
                    assert f"STORY: result={3 if loss else 1} attempt=1" in log
                    assert "mission camera=1 pad=1 zoid=2" in log
                assert re.search(r"mission replica tick=\d+ .*hud=[1-9]", guest)
                if combat:
                    verify_combat(host, guest, impair)
                print(campaign, first, second, "PASS", flush=True)
                return
            time.sleep(.25)
        raise TimeoutError(work)
    finally:
        for process in processes:
            if process.poll() is None:
                process.terminate()
            process.wait()


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--build", type=Path, default=fixture.BUILD)
    parser.add_argument("--data", type=Path, default=fixture.ROOT.parent / "data-vs3")
    parser.add_argument("--loss", action="store_true")
    parser.add_argument("--menu", action="store_true")
    parser.add_argument("--combat", action="store_true")
    parser.add_argument("--impair", action="store_true")
    args = parser.parse_args()
    if args.combat or args.impair:
        # First missions can start with no enemies. Exercise native collision
        # against the guest, without writing HP or injecting a hit result.
        PROBES["src/weapon/s_missile_vs3_a.cpp"] = [
            ("void sMissileZoid_vs3(void)\n{", """
            static unsigned step;
            ++step;
            if ((step == 91 || step == 431) && Zoid[0].joint && Zoid[2].joint) {
                MisMtx path = {{1,0,0,150},{0,1,0,80},{0,0,1,30}};
                sMissileSet_vs3(&Zoid[0], nullptr, nullptr, -1, path, 73, 0);
                path[0][3] += 10.6f;
                path[0][0] = path[2][2] = -1;
                sMissileSet_vs3(&Zoid[2], nullptr, nullptr, -1, path, 5, 0);
            }
            if (step % 90 == 15 && step < 600 && Zoid[0].joint && Zoid[2].joint) {
                const auto &p = Zoid[2].position;
                MisMtx path = {{1,0,0,p[0]-30},{0,1,0,p[1]+5},{0,0,1,p[2]}};
                sMissileSet_vs3(&Zoid[0], &Zoid[2], nullptr, -1, path, 5, 0);
            }
            """)]
    if args.menu:
        PROBES["src/ui/ttl_main_vs3_title.cpp"] = [
            ("extern \"C\" int port_menu_scene_input(void)\n{", MENU_INPUT)]
    fixture.BUILD = args.build.resolve()
    probe = fixture.BUILD / "story_coop_test.exe"
    fixture.build(PROBES, instrument, probe)
    for story in ("vs3", "bl"):
        run(probe, args.data.resolve(), story, args.loss, args.menu, args.combat or args.impair, args.impair)
