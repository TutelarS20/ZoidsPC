"""Isolated main-menu renderer verification; no protected save/config writes."""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import socket
import subprocess
import time


def run(repo, root, name, script, last, scene=True, config_source=None, config_test=False):
    dest = root / name
    shots = dest / "shots"
    shots.mkdir(parents=True, exist_ok=False)
    shutil.copytree(repo.parent / "save-vs3", dest / "save")
    config = dest / "settings.ini"
    shutil.copyfile(config_source or repo / "build-rel/zoids_pc.ini", config)
    if config_test:
        # Normalize only our scratch fixture; do not force runtime options whose
        # values would obscure the save/reboot persistence test.
        source = config.read_text()
        for key, value in {"window_width": "1280", "window_height": "720",
                           "fullscreen": "0", "frame_interpolation": "0", "menu_scene": "1"}.items():
            source = re.sub(rf"(?m)^(\s*{key}\s*=)[^\r\n]*", rf"\g<1> {value}", source)
        config.write_text(source)
        shutil.copyfile(config, dest / "before.ini")
    env = {k: v for k, v in os.environ.items() if not k.upper().startswith("ZOIDS_")}
    env.update(ZOIDS_SHOT_UI="1", ZOIDS_MENU_SCENE="1" if scene else "0")
    if config_test:
        env.pop("ZOIDS_MENU_SCENE", None)
    with socket.socket() as reservation:
        reservation.bind(("127.0.0.1", 0))
        port = reservation.getsockname()[1]
    argv = [str(repo / "build-rel/zoids_bl.exe"), "--direct", "--game", "vs3",
            "--disc", str(repo.parent / "data-vs3"), "--save", str(dest / "save"),
            "--config", str(config), "--skip-movies", "--windowed", "--window", "1280x720",
            "--no-interp", "--dbg", "scene_input_log=1", "--debug-port", str(port), "--shots", str(shots),
            "--shot", "900/120", "--input", script]
    (dest / "command.json").write_text(json.dumps({"argv": argv, "env": {
        k: v for k, v in env.items() if k.startswith("ZOIDS_")}}, indent=2))
    if config_test:
        argv.remove("--no-interp")
        (dest / "command.json").write_text(json.dumps({"argv": argv, "command": subprocess.list2cmdline(argv),
            "env": {"ZOIDS_SHOT_UI": "1"}}, indent=2))
    with (dest / "stdout.log").open("wb") as out, (dest / "stderr.log").open("wb") as err:
        p = subprocess.Popen(argv, cwd=repo, env=env, stdout=out, stderr=err)
        (dest / "pid.txt").write_text(str(p.pid))
        try:
            deadline = time.monotonic() + 180
            target = shots / f"frame_{last:05d}.bmp"
            stick_started = stick_released = False
            while not target.exists():
                if p.poll() is not None:
                    raise RuntimeError(f"{name}: exited {p.returncode}")
                if time.monotonic() > deadline:
                    raise TimeoutError(str(target))
                # Exercise an actual analog movement input alongside --input's
                # digital weapon/boost holds. Horizontal stick does not change rows.
                action = None
                if "LEFT@" in script:
                    if not stick_started and (shots / "frame_00900.bmp").exists():
                        action = "stick 85 0"
                        stick_started = True
                    if stick_started and not stick_released and (shots / "frame_01980.bmp").exists():
                        action = "release"
                        stick_released = True
                if action:
                    with socket.create_connection(("127.0.0.1", port), timeout=10) as s:
                        s.sendall((action + "\n").encode())
                        print(name, action, s.recv(1024).decode().strip(), flush=True)
                time.sleep(.2)
            time.sleep(1)  # finish same-frame final-ImGui readback before requesting quit
            with socket.create_connection(("127.0.0.1", port), timeout=10) as s:
                s.sendall(b"quit\n")
                print(name, s.recv(1024).decode().strip(), flush=True)
            p.wait(timeout=15)
        finally:
            if p.poll() is None:
                p.terminate()  # only this owned process handle
                p.wait(timeout=15)
    convert(root, compact=config_test)
    if config_test:
        import difflib
        (dest / "ini.diff").write_text("".join(difflib.unified_diff(
            (dest / "before.ini").read_text().splitlines(True), config.read_text().splitlines(True),
            fromfile="before.ini", tofile="settings.ini")))


def convert(root, compact=False):
    from PIL import Image, ImageDraw
    tiles = []
    for folder in sorted(root.glob("*/shots")):
        for source in sorted(folder.glob("frame_*.bmp")):
            if "_copy" in source.stem:
                continue
            im = Image.open(source).convert("RGB")
            im.save(source.with_suffix(".png"))
            tile = Image.new("RGB", (640, 384), "#10151c")
            tile.paste(im.resize((640, 360)), (0, 24))
            ImageDraw.Draw(tile).text((8, 6), folder.parent.name + " / " + source.stem, fill="white")
            tiles.append(tile)
    if tiles and not compact:
        sheet = Image.new("RGB", (640*3, 384*((len(tiles)+2)//3)), "#10151c")
        for i, tile in enumerate(tiles):
            sheet.paste(tile, ((i%3)*640, (i//3)*384))
        sheet.save(root / "sheet.png")


def config_verify(repo, root, name):
    import configparser
    from PIL import Image, ImageDraw
    first = name or "config-flow"
    script = ("UP@930,A@990,R@1050,R@1170,DOWN@1290,DOWN@1320,DOWN@1350,A@1380,"
              "R@1530,R@1650,A@1770,R@1890,L@2010,L@2130,L@2250,L@2370,L@2490,L@2610,B@2730")
    run(repo,root,first,script,2820,config_test=True)
    config = root / first / "settings.ini"
    before = configparser.ConfigParser(); before.read(root / first / "before.ini")
    after = configparser.ConfigParser(); after.read(config)
    assert after["video"]["vsync"] != before["video"]["vsync"]
    assert after["video"]["volumetric_fog"] != before["video"].get("volumetric_fog","1")
    log = (root / first / "stderr.log").read_text(errors="replace")
    assert "scene config saved" in log and "scene select: CONFIG" not in log
    tabs = [int(x) for x in re.findall(r"scene config tab=(\d+)",log)]
    assert tabs == [1,2,3,4,0,4,3,2,1,0,4], tabs
    reboot = first+"-reboot"
    run(repo,root,reboot,"UP@930,A@990,R@1050,R@1170,R@1290,R@1410,B@1650",1740,
        config_source=config,config_test=True)
    persisted = configparser.ConfigParser(); persisted.read(root / reboot / "before.ini")
    for key in ("vsync","volumetric_fog"):
        assert after["video"][key] == persisted["video"][key]
    cases = [(first,1020,"AUDIO"),(first,1140,"GAMEPLAY"),(first,1500,"DISPLAY / VSync changed"),
             (first,1620,"CONTROLS"),(first,1860,"ENHANCEMENTS / fog changed"),
             (reboot,1500,"SECOND BOOT / saved fog")]
    sheet = Image.new("RGB",(1280,384*3),"#10151c")
    for i,(folder,frame,label) in enumerate(cases):
        im = Image.open(root / folder / "shots" / f"frame_{frame:05d}.png").convert("RGB")
        tile = Image.new("RGB",(640,384),"#10151c")
        tile.paste(im.resize((640,360)),(0,24))
        ImageDraw.Draw(tile).text((8,6),label,fill="white")
        sheet.paste(tile,((i%2)*640,(i//2)*384))
    sheet.save(root / "sheet.png")
    (root / "verification.json").write_text(json.dumps({
        "tabs_forward_backward_wrap": tabs, "display_vsync": after["video"]["vsync"],
        "enhancements_volumetric_fog": after["video"]["volumetric_fog"],
        "second_boot_retained": True, "captures":cases},indent=2))

def summary(root):
    from PIL import Image, ImageDraw
    cases = [
        ("vs-load-slot-final", 900, "Main menu"),
        ("vs-load-slot-final", 1020, "Mission submenu"),
        ("vs-load-slot-final", 1260, "VS III story save-slot list"),
        ("vs-load-slot-final", 3300, "Selected slot loaded into farm"),
        ("bl-load-empty-back", 1260, "BL LOAD list / empty slots"),
        ("bl-load-empty-back", 1740, "B returns from BL save list"),
        ("difficulty-menu-final", 1380, "Easy / Normal submenu"),
        ("difficulty-menu-final", 3300, "New campaign opening"),
    ]
    sheet = Image.new("RGB", (1920, 384*((len(cases)+2)//3)), "#10151c")
    for i, (name, frame, label) in enumerate(cases):
        im = Image.open(root / name / "shots" / f"frame_{frame:05d}.png").convert("RGB")
        tile = Image.new("RGB", (640, 384), "#10151c")
        tile.paste(im.resize((640, 360)), (0, 24))
        ImageDraw.Draw(tile).text((8, 6), label, fill="white")
        sheet.paste(tile, ((i%3)*640, (i//3)*384))
    sheet.save(root / "sheet.png")
    load_log = (root / "vs-load-slot-final/stderr.log").read_text(errors="replace")
    new_log = (root / "difficulty-menu-final/stderr.log").read_text(errors="replace")
    assert "scene direct load: card=ZOIDSVS2.TEA sector=2 stage=3" in load_log
    assert "scene country choice=0" in new_log and "GameStart 101" in new_log
    result = {"story_direct_load": "sector 2, stage 3, farm reached",
              "new_game_difficulty": "Easy selected; campaign opening reached",
              "bl_card": "no valid save in copied card; list/back path captured",
              "sheet": str(root / "sheet.png"), "captures": cases}
    (root / "verification.json").write_text(json.dumps(result, indent=2))
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("case", choices=["config", "idle", "bl", "vs", "load", "vsload", "blload", "new", "back", "off", "convert", "summary"])
    ap.add_argument("--root", type=Path, default=(Path(__file__).resolve().parents[3] / "perf-scratch/main-menu2"))
    ap.add_argument("--name")
    args = ap.parse_args()
    repo = Path(__file__).resolve().parents[2]
    cases = {
        "idle": ("LEFT@1000+180,RIGHT@1200+180,Z@1400+240,X@1400+240,Y@1400+240,"
                 "L@1400+240,R@1400+240,A@1700+180,B@1700+180,A@2100,B@2400", 2700),
        "bl": ("DOWN@930,A@1020,DOWN@1140,A@1260,DOWN@1380,A@1500,"
               "UP@1740,A@1860,A@2220", 2820),
        "vs": ("DOWN@930,DOWN@960,A@1080,A@1320", 1980),
        "load": ("A@930,DOWN@990,A@1050,DOWN@1110,A@1170,B@1350,B@1500", 1740),
        "vsload": ("DOWN@930,A@990,A@1050,DOWN@1110,A@1170,A@1290", 3300),
        "blload": ("DOWN@930,A@990,DOWN@1050,A@1110,DOWN@1170,A@1230,B@1410", 1740),
        "new": ("DOWN@930,A@990,A@1050,B@1110,B@1170,A@1230,A@1290,A@1350,A@1470", 3300),
        "back": ("A@930,B@1050,DOWN@1170,A@1290,B@1410,B@1530", 1740),
        "off": ("START@930", 1500),
    }
    if args.case == "config":
        config_verify(repo,args.root,args.name)
    elif args.case == "convert":
        convert(args.root)
    elif args.case == "summary":
        summary(args.root)
    else:
        script, last = cases[args.case]
        run(repo, args.root, args.name or args.case, script, last, args.case != "off")
