"""BL story integration probe for the Windows VS III Release build.
Run --build then --route 0000,0111,1000,1111 or pass a single route.
First digit is country, remaining digits are story choices. Synthetic objectives
exercise the actual win checks and transitions, not combat feasibility.
"""
import argparse
import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / "build-rel"
EXE = BUILD / "bl_campaign_test.exe"

PROBES = {
    "src/ui/ttl_main_vs3_title.cpp": [
        ('    menu_input(saves, save_info, choice);', r'''
    static const char *route = getenv("ZOIDS_BL_TEST");
    if (bl_completed) {
        OSReport("BLTEST TITLE\n");
        bl_completed = 0;
        route = route[4] ? route + 5 : nullptr;
        bl_path = nullptr;
    }
    if (route && !bl_path) {
        bl_path = route + 1;
        choice = {1, 1, PORT_MAIN_MENU_SELECTOR_NEW, -1, route[0]-'0'};
        OSReport("BLTEST START %.4s\n", route);
    }''')],
    "src/ui/ttl_main_demo.cpp": [
        ("    GameMode.map = no;", r'''
    OSReport("BLTEST SCRIPT %d\n", no);'''),
        ("        menu_sDispMissionDemo();", "\n        MenuDemoSkipFlag = 1;"),
        ("menudemoselect = menuDemoSelectMenu(menudemoselect);", r'''
            if (!bl_path || !*bl_path || *bl_path == ',') {
                OSReport("BLTEST FAIL missing choice\n");
                return 0;
            }
            menudemoselect = *bl_path++ - '0';
            sPad1->pressed_a = 1;
            OSReport("BLTEST CHOICE %d -> %d\n", menudemoselect, menudemoseljmp[menudemoselect]);''')],
    "src/ui/ttl_main_vs3_main.cpp": [
        ('OSReport("mission --");', r'''
        OSReport("BLTEST RETURN %d win=%d\n", GameMode.map, GameMode.win);'''),
        ('OSReport("after epilogue ---");', r'''
                OSReport("BLTEST EPILOGUE\n");'''),
        (r'OSReport("save end \n");', r'''
                bl_completed = 1;
                OSReport("BLTEST SAVEDIALOG\n");''')],
    "src/ui/ttl_main_vs3_mission.cpp": [
        (r'OSReport("MenuMission\n");', r'''
    OSReport("BLTEST FARM %d\n", GameMode.map);'''),
        ('menufarmmn[menumode], menufarmmh[menumode]);', r'''
        if (PORT_IS_BL_CAMPAIGN && menumode == 0) {
            menufarmcl[0] = menufarmsl[0] = 4;
            sPad1->pressed_a = 1;
        }''')],
    "port/game/sdk_vi.c": [],
    "src/stage/s_grd.cpp": [],
    "src/game/main_unit_vs3_a.cpp": [
        ("gameStartTm++;", " gameStartTm += 9;"),
        ("gameEndTm++;", " gameEndTm += 4;")],
}

WRAPPER = r'''
extern "C" int bl_radar_test;
s32 calcEndMission_vs3(void)
{
    static int last = -1, ticks;
    if (!PORT_IS_BL_CAMPAIGN || gameStartF) return evaluate_objective();
    if (last != GameMode.map) {
        ticks = 0;
        last = GameMode.map;
        OSReport("BLTEST PLAY %d kind=%d condition=%d\n", last, mgI.kind, mgI.condition);
    }
    if (++ticks < 45) return evaluate_objective();
    ZoidState *player = Zoid;
    int targets = 0;
    static ZoidState backup[16];
    int timer = gameTime;
    for (int i = 0; i < 16; ++i) {
        ZoidState &z = Zoid[i];
        backup[i] = z;
        if (!z.joint) continue;
        bool enemy = z.slot != player->slot;
        if (enemy && (mgI.kind == 0 || (mgI.kind == 6 && z.type == mgI.id))) {
            z.death_started = 1;
            z.field_1F58 = 0;
            ++targets;
        } else if (enemy && mgI.kind == 2 && z.type == mgI.id) {
            z.health = 0;
            ++targets;
        } else if ((mgI.kind == 3 && i == 0) ||
                   (mgI.kind == 7 && i && !enemy && z.type == mgI.id)) {
            z.position[0] = mgI.x;
            z.position[2] = mgI.z;
            ++targets;
        }
    }
    if (mgI.kind == 1) {
        targets = grdObjAlive(mgI.id);
        bl_radar_test = 1;
    }
    if (mgI.kind == 4) player->kills = mgI.kills;
    if (mgI.kind == 5) gameTime = 0;
    int result = evaluate_objective();
    bl_radar_test = 0;
    gameTime = timer;
    for (int i = 0; i < 16; ++i) Zoid[i] = backup[i];
    if (ticks == 45) OSReport("BLTEST OBJECTIVE %d targets=%d result=%d\n", last, targets, result);
    return result;
}
'''


def instrument(src, edits):
    s = src.read_bytes().decode("latin1").replace("\r\n", "\n")
    for anchor, extra in edits:
        at = s.index(anchor) + len(anchor)
        s = s[:at] + extra + s[at:]
    if src.name == "ttl_main_vs3_title.cpp":
        s = 'extern "C" { const char *bl_path; int bl_completed; }\n' + s
    if src.name in {"ttl_main_demo.cpp", "ttl_main_vs3_main.cpp"}:
        s = 'extern "C" { extern const char *bl_path; extern int bl_completed; }\n' + s
    if src.name == "sdk_vi.c":
        s = s.replace("TICKS_PER_RETRACE_DEN 60000ll", "TICKS_PER_RETRACE_DEN 1200000ll")
    if src.name == "s_grd.cpp":
        at = s.index("return count;", s.index("s32 grdObjAlive(s32 type)\n{"))
        s = 'extern "C" { int bl_radar_test; }\n' + s[:at] + "if (bl_radar_test) return 0;\n    " + s[at:]
    if src.name == "main_unit_vs3_a.cpp":
        signature = "s32 calcEndMission_vs3(void)\n{"
        at = s.index("\n}\n#endif", s.index(signature)) + 2
        s = (s[:at].replace(signature, "static s32 evaluate_objective(void)\n{")
             + WRAPPER + s[at:])
    return s.encode("latin1")


def build(probes=PROBES, transform=instrument, exe=EXE):
    cache = (BUILD / "CMakeCache.txt").read_text()
    def setting(key):
        return re.search(rf"(?m)^CMAKE_{key}:[^=]+=(.+)", cache)[1]
    env = os.environ.copy()
    env["PATH"] = str(Path(setting("CXX_COMPILER")).parent) + os.pathsep + env["PATH"]
    out = BUILD / (exe.stem + "-src")
    out.mkdir(exist_ok=True)
    ninja = (BUILD / "build.ninja").read_text()
    link = re.search(r"(?m)^build zoids_bl\.exe: .*\n(?:  .*\n)+", ninja)[0]
    for filename, edits in probes.items():
        src = ROOT / filename
        dest = out.name + "/" + src.name
        data = transform(src, edits)
        if not (BUILD / dest).exists() or (BUILD / dest).read_bytes() != data:
            (BUILD / dest).write_bytes(data)
        match = re.search(r"(?m)^build ([^:\n]+/" + re.escape(src.name) + r"\.obj): .*\n(?:  .*\n)+", ninja)
        old, new = match[1], dest + ".obj"
        if old not in link:
            raise ValueError(f"{old} not linked into game")
        link = link.replace(old, new)
        block = match[0].replace(old, new).replace(old.replace("/", "\\"), new)
        block = block.replace(src.as_posix().replace(":", "$:").replace(" ", "$ "), dest)
        if " " + dest + " " not in block:
            raise ValueError(f"Cannot isolate {src}")
        ninja += "\n" + block.replace("  INCLUDES = ", f'  INCLUDES = -iquote "{src.parent.as_posix()}" ')
    link = (link.replace("zoids_bl.exe", exe.name)
            .replace("libzoids_bl.dll.a", f"lib{exe.stem}.dll.a")
            .replace("zoids_bl.rsp", exe.stem + ".rsp"))
    manifest = exe.stem + ".ninja"
    (BUILD / manifest).write_text(ninja + "\n" + link)
    subprocess.run([setting("MAKE_PROGRAM"), "-f", manifest, exe.name], cwd=BUILD, env=env, check=True)


def expected(route):
    """Follow the actual BL dialogue bytecode independently of game state."""
    stage = 19 if route[0] == "1" else 0
    flags, scripts, battles = {}, [], []
    choices = iter(route[1:])
    while stage not in scripts:
        scripts.append(stage)
        path = ROOT.parent / f"data-vs3/etc/demo_US/DEMO_{stage:03d}.BIN"
        for row in struct.iter_unpack(">11h", path.read_bytes()):
            op, _, dest, flag, value = row[:5]
            if op == -2:
                offset = 2 + int(next(choices)) * 5
                dest, flag, value = row[offset:offset+3]
                flags[flag] = value
                stage = dest
                break
            if op == -3 and flags.get(flag, 0) == value:
                stage = dest
                break
            if op == -4:
                flags[flag] = value
                if flag == 0 and value == 100:
                    return scripts, battles
            if op == -1:
                battles.append(stage)
                stage += 1
                break
        else:
            raise ValueError(f"Missing script terminator in {path}")
    raise ValueError(f"Cycle in {route} at {stage}")


def verify(events):
    """Fail on skipped battles, missing targets, wrong branches or incomplete endings."""
    transcript = events.read_text()
    visited, played, endings = set(), set(), set()
    for block in transcript.split("START ")[1:]:
        route = block.splitlines()[0]
        scripts, battles = expected(route)
        def ids(pattern):
            return [int(n) for n in re.findall("^" + pattern, block, re.M)]
        checks = {
            "SCRIPT": scripts,
            "FARM": battles,
            "PLAY": battles,
            "OBJECTIVE": battles,
            "RETURN": battles + [100],
        }
        for tag, required in checks.items():
            observed = ids(tag + r" (\d+)")
            if observed != required:
                raise ValueError(f"{route} {tag} expected {required}, observed {observed}")
        if ids(r"RETURN (\d+) win=2") != battles + [100]:
            raise ValueError(f"{route} incomplete wins")
        if ids(r"OBJECTIVE (\d+) targets=\d+ result=1") != battles:
            raise ValueError(f"{route} failed objective")
        if set(ids(r"OBJECTIVE (\d+) targets=0")) - set(ids(r"PLAY (\d+) kind=[45] ")):
            raise ValueError(f"{route} missing targets")
        if not block.strip().endswith("EPILOGUE\nSAVEDIALOG\nTITLE"):
            raise ValueError(f"{route} did not return to title")
        print(f"{route} OK | {len(battles)} battles | ending {scripts[-1]}")
        visited.update(scripts)
        played.update(battles)
        endings.add(scripts[-1])
    if not played:
        raise ValueError("No campaigns recorded")
    all_paths = [expected(f"{n:04b}") for n in range(16)]
    for name, seen, total in [
        ("battles", played, {m for _, b in all_paths for m in b}),
        ("scripts", visited, {m for s, _ in all_paths for m in s}),
        ("endings", endings, {s[-1] for s, _ in all_paths}),
    ]:
        print(f"{name} {len(seen)}/{len(total)} | missing {sorted(total - seen)}")


def run(route):
    endings = {f"SCRIPT {expected(code)[0][-1]}" for code in route.split(",")}
    parent = ROOT.parent / "perf-scratch"
    parent.mkdir(exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix=f"bl-{route}-", dir=parent))
    print(work, flush=True)
    (work / "save/card_a").mkdir(parents=True)
    (work / "paint").mkdir()
    (work / "config.ini").write_text("[video]\nmenu_scene = 1\n")
    env = dict(os.environ, ZOIDS_BL_TEST=route, ZOIDS_MENU_SCENE="1", ZOIDS_PAINT_SAVE_DIR=str(work / "paint"))
    cmd = [EXE, "--game", "vs3", "--disc", ROOT.parent / "data-vs3",
           "--save", work / "save", "--config", work / "config.ini", "--mute",
           "--skip-movies", "--direct", "--headless", "--no-fsr-fg", "--input", "A@30/8"]
    log = work / "game.log"
    with log.open("wb") as output, (work / "events.txt").open("w") as events, log.open("rb") as reader:
        proc = subprocess.Popen(cmd, cwd=BUILD, env=env, stdout=output, stderr=subprocess.STDOUT)
        deadline = time.monotonic() + 45
        remaining = route.split(",")
        finished = False
        pending = b""
        try:
            while time.monotonic() < deadline:
                lines = (pending + reader.read()).split(b"\n")
                pending = lines.pop()
                for line in lines:
                    if b"BLTEST " not in line:
                        continue
                    event = line.split(b"BLTEST ")[1].decode(errors="replace").strip()
                    print(event, flush=True)
                    print(event, file=events, flush=True)
                    deadline = time.monotonic() + (240 if event in endings else 45)
                    if event.startswith("START ") and event != f"START {remaining[0]}":
                        raise SystemExit(f"Unexpected route {event}")
                    if event == "SAVEDIALOG":
                        finished = True
                    if event == "TITLE" and finished:
                        remaining.pop(0)
                        if not remaining:
                            verify(work / "events.txt")
                            return
                        finished = False
                    if event.startswith("FAIL") or "win=3" in event or "result=0" in event:
                        raise SystemExit(event)
                if proc.poll() is not None:
                    raise SystemExit(f"Unexpected exit {proc.returncode}")
                time.sleep(.25)
            raise SystemExit("Story progress timed out")
        finally:
            if proc.poll() is None:
                proc.kill()
            proc.wait()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    action = parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--build", action="store_true")
    action.add_argument("--route", type=str)
    action.add_argument("--verify", type=Path, metavar="EVENTS")
    args = parser.parse_args()
    if args.build:
        build()
    elif args.verify:
        verify(args.verify)
    elif re.fullmatch("[01]{4}(?:,[01]{4})*", args.route):
        run(args.route)
    else:
        parser.error("expected four binary digits per route")
