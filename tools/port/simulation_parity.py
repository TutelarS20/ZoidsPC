"""Isolated VS III probe. Same map, roster and P1 script, neutral P2 over UDP."""
import argparse
from itertools import groupby, zip_longest
import os
from pathlib import Path
import re
import socket
import subprocess
import tempfile
import time

import bl_campaign_verify as fixture

# Only the separate probe executable bypasses menu setup and device polling.
EDITS = {
    "port/game/sdk_pad.c": [
        ("s32 PADInit()", "unsigned probe_pad[2];\ns32 PADInit()"),
        ("        s->button = p.buttons;", """        s->button = p.buttons;
        if (chan < 2) probe_pad[chan] = p.buttons | ((unsigned)(u8)p.stick_y << 16);""")],
    "port/game/net_equipment.cpp": [
        ("static bool mission_guard", r"""
void OSReport(const char *, ...);
int zoids_loaded_weapon(int, int *, int *);
int parity_energy(int slot) { return ((ZoidState *)(void *)Zoid)[slot].option_energy; }
void parity_weapons(int gametime, int slot) {
    const auto &unit = ((ZoidState *)(void *)Zoid)[slot];
    for (int w = 0; w < 30; ++w) {
        int color, ammo;
        int type = zoids_loaded_weapon(unit.weapon_slots[w].weapon, &color, &ammo);
        if (type >= 0) OSReport("WEAPON %d %d %d %d %d %d\n",
                                gametime, slot, w, type, color, ammo);
    }
}
static bool mission_guard""")],
    "port/game/net_shots.cpp": [
        ("static unsigned shot_generation", r"""
void OSReport(const char *, ...);
// Read native projectiles without advancing the network generation counters.
void parity_shots(int tick) {
    for (int i = 0; i < NET_SHOT_POOL; ++i) {
        const auto &m = missileStart[i];
        if (!(m.flags & 1) || m.purge_timer || !m.joint) continue;
        unsigned xyz[3];
        for (int j = 0; j < 3; ++j) __builtin_memcpy(xyz+j, &m.matrix[j][3], 4);
        OSReport("SHOT %d %d %d %d %08x %08x %08x\n", tick, i, m.bullet,
                 m.update_count, xyz[0], xyz[1], xyz[2]);
    }
}
static unsigned shot_generation""")],
    "port/game/net_battle.cpp": [
        ("if (!net_role()) return 0;\n    if (net_mission())",
         "if (!net_role()) net_set_coop(1);\n    if (net_mission())")],
    "port/src/input.c": [
        ("int port_pad_read(int chan, PortPad *pad)\n{", r"""
int port_pad_read(int chan, PortPad *pad)
{
    extern int gametime, gameStartF;
    extern int net_role(void);
    memset(pad, 0, sizeof *pad);
    if (chan == 0 && net_role() != 2 && !gameStartF) {
        pad->stick_y = gametime < 90 ? 75 : 0;
        pad->buttons = gametime % 40 < 20 ? 0x100 : 0;
    }
    return chan < 2;
""")],
    "src/game/main_unit_vs3_loop.cpp": [
        ("u32 battle_sim_tick;", """u32 battle_sim_tick;
void parity_shots(int);
extern unsigned probe_pad[2];
int parity_energy(int);
void parity_weapons(int, int);"""),
        ("                oldpause = pause;", r"""                oldpause = pause;
                static int samples;
                if (!net_role() && gametime == 150) {
                    if (samples == 0 || samples == 60) sPad1[0x63] = 1;
                    OSReport("FREEZE %u %d %d %lld\n", battle_sim_tick, gametime, gameTime, port_ticks());
                    ++samples;
                }"""),
        ("void game0_vs3(void)\n{", "void game0_vs3(void)\n{\n    *__hsd_rand_seed_hold = 1;"),
        ("        if (gameEndF == 12) {", r"""        if (gameEndF == 12) {
            OSReport("EXIT %u %d %d\n", battle_sim_tick, winF, GameMode.win);"""),
        ("                winF = gameWin();", r"""                winF = gameWin();
                OSReport("RESULT %d %d\n", gametime, winF);"""),
        ("                game1();", r"""                if (net_role() == NET_JOIN) OSReport("CLIENT_SIM\n");
                game1();
                if (gameEndF)
                    OSReport("ENDSTEP %u %d %d %d %d %u\n", battle_sim_tick, gameEndF,
                             gameEndTm, gameTime, winF, *__hsd_rand_seed_hold);
                static bool finished;
                if (!gameStartF && !finished) {
                    finished = gameEndF >= 4;
                    OSReport("CLOCK %d %lld\n", gametime, port_ticks());
                    OSReport("PAD %d %08x %08x\n", gametime, probe_pad[0], probe_pad[1]);
                    parity_shots(gametime);
                    for (int slot = 0; slot < 4; ++slot) {
                        const auto &unit = Zoid[slot];
                        if (!unit.joint) continue;
                        unsigned pos[3], heading;
                        memcpy(&heading, &unit.heading, sizeof heading);
                        memcpy(pos, unit.position, sizeof pos);
                        OSReport("PARITY %d %d %08x %08x %08x %08x %d %d %d %d %d %d %d %d\n",
                                 gametime, slot, pos[0], pos[1], pos[2], heading,
                                 unit.health, unit.death_started, gameTime, gameEndF, winF,
                                 parity_energy(slot), unit.selected_weapon_mount, unit.weapon_mount);
                        parity_weapons(gametime, slot);
                    }
                }""")],
}


def instrument(src, edits):
    data = src.read_bytes().decode("latin1").replace("\r\n", "\n")
    for anchor, code in edits:
        if data.count(anchor) != 1:
            raise ValueError((src, anchor))
        data = data.replace(anchor, code)
    return data.encode("latin1")


def run(build, disc, graphics, pause=True, skip_fade=False, duel=False):
    fixture.BUILD = build
    exe = build / "simulation_parity.exe"
    edits = EDITS.copy()
    loop = "src/game/main_unit_vs3_loop.cpp"
    slots = 2 if duel else 4
    coop = [] if duel else ["--coop"]
    if duel:
        # Run the same VS setup offline without enabling the four-seat roster.
        edits["port/game/net_battle.cpp"] = [
            ("if (!net_role()) return 0;\n    if (net_mission())", "if (net_mission())")]
    if not pause:
        edits[loop] = [pair for pair in edits[loop] if "oldpause" not in pair[0]]
    if skip_fade:
        draw = "if (now - last < (paced ? 1u : 2u) || draw != 0) {"
        edits[loop] = edits[loop] + [(draw, """if (!(net_role() == NET_HOST &&
                    ((gameEndF >= 2 && gameEndF <= 4) || gameEndF == 6 || gameEndF == 7)) &&
                (now - last < (paced ? 1u : 2u) || draw != 0)) {""")]
    fixture.build(edits, instrument, exe)
    out = Path(tempfile.mkdtemp(dir=build, prefix="parity-"))
    print(out, flush=True)
    with socket.socket(type=socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]
    paths = [out / f"{p}.log" for p in ("offline", "host", "client")]
    processes = []
    try:
        for i, role in enumerate(([], ["--host", *coop], ["--join", "127.0.0.1", *coop])):
            display = ["--headless"]
            if graphics:
                config = out / f"{i}.ini"
                config.write_text(f"vsync = 0\nmax_fps = {(60, 30, 60)[i]}\n")
                display = ["--config", config, "--windowed", "--window", "800x600", "--no-fsr-fg"]
            with paths[i].open("wb") as log:
                processes.append(subprocess.Popen([
                    exe, "--direct", *display, "--mute", "--game", "vs3",
                    "--disc", disc, "--save", out / str(i),
                    "--dbg", "battle_time=10,enemy_near=120", *role],
                    cwd=out, stdout=log, stderr=subprocess.STDOUT,
                    env=dict(os.environ, ZOIDS_LAN_PORT=str(port), ZOIDS_MENU_SCENE="0")))
        limit = time.monotonic() + 55
        while not all(re.search(rb"EXIT \d+ \d+ \d+\r?\n", p.read_bytes()) for p in paths[:2]):
            if time.monotonic() > limit or any(p.poll() is not None for p in processes):
                raise RuntimeError(out)
            time.sleep(.25)
    finally:
        for p in processes:
            if p.poll() is None:
                p.terminate()
            p.wait()
    logs = [p.read_bytes() for p in paths]
    if b"CLIENT_SIM" in logs[2] or b"PARITY " in logs[2]:
        raise ValueError("client simulated")
    freeze = re.findall(rb"FREEZE (\d+ \d+ \d+) (\d+)", logs[0])
    if pause and (len(freeze) != 61 or len(set(row[0] for row in freeze)) != 1):
        raise ValueError(("local pause", freeze[:2], len(freeze)))
    for i, log in enumerate(logs):
        if graphics:
            rates = re.findall(rb"window: ([\d.]+) pictures/s", log)
            if not rates:
                raise ValueError(("missing presentation samples", paths[i]))
            print(paths[i].stem, [float(rate) for rate in rates], "pictures/s")
        if i < 2:
            clocks = dict(re.findall(rb"CLOCK (\d+) (\d+)", log))
            elapsed = int(clocks[b"540"]) - int(clocks[b"0"])
            if pause and not i:
                elapsed -= int(freeze[-1][1]) - int(freeze[0][1])
            print(paths[i].stem, round(540 * 40500000 / elapsed, 2), "ticks/s")
    traces = [re.findall(rb"(?:PAD|PARITY|WEAPON|SHOT|RESULT|ENDSTEP|EXIT) \d+ [^\r\n]+",
                         log[:re.search(rb"EXIT \d+ \d+ \d+", log).end()]) for log in logs[:2]]
    pads = [None, None]
    for a, b in zip_longest(*traces):
        for i, row in enumerate((a, b)):
            if row and row.startswith(b"PAD "):
                pads[i] = row
        if a != b:
            raise ValueError((a, b, pads))
    local = [row for row in traces[0] if row.startswith(b"PARITY ")]
    result = [row for row in traces[0] if row.startswith(b"RESULT ")]
    ending = [row.split() for row in traces[0] if row.startswith(b"ENDSTEP ")]
    phases = [int(row[2]) for row in ending]
    if (not ending or [phase for phase, _ in groupby(phases)] != [1, 2, 3, 4, 5, 12] or
            any(int(row[1]) != 900 + i for i, row in enumerate(ending)) or
            phases.index(4) - phases.index(2) != 12 // slots or
            len(local) != (600 + phases.index(4)) * slots or
            len(result) != 1 or not re.fullmatch(rb"RESULT 599 [123]", result[0]) or
            traces[0][-1].split()[2] != result[0].split()[2]):
        raise ValueError((len(local), traces[0][-1]))
    winners = set(re.findall(rb"LAN: replica tick=\d+ [^\r\n]* win=([123]) [^\r\n]*round=1\b", logs[2]))
    if winners != {result[0].split()[2]}:
        raise ValueError(("replica winners", winners, result))
    for kind in (b"SHOT ", b"WEAPON ", b"PAD "):
        if not any(row.startswith(kind) for row in traces[0]):
            raise ValueError(("empty trace", kind))
    for index in range(len(local)):
        prefix = f"PARITY {min(index // slots, 599)} {index % slots} ".encode()
        if not local[index].startswith(prefix):
            raise ValueError(local[index])
    if local[0].split()[3:6] == local[100 * slots].split()[3:6]:
        raise ValueError("P1 never moved")
    print(len(local) // slots, f"ticks matched across {slots} slots", result[0].decode(),
          "decision tick", int(ending[phases.index(4)][1]), traces[0][-1].decode())


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("build", type=Path)
    parser.add_argument("disc", type=Path)
    parser.add_argument("--graphics", action="store_true")
    parser.add_argument("--no-pause", action="store_true")
    parser.add_argument("--skip-fade", action="store_true",
                        help="omit host draws during the result transitions")
    parser.add_argument("--duel", action="store_true", help="two pilots without CPU allies")
    args = parser.parse_args()
    run(args.build.resolve(), args.disc.resolve(), args.graphics, not args.no_pause, args.skip_fade, args.duel)
