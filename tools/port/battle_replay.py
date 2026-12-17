"""Record the B005 host's actual commands, then replay offline with the same roster.

The private probe borrows the normal Prepare loader for unit placement, cameras
and ownership. Before the first simulated step it closes the in-memory fixture
and uses BattleAction::Local, with no sockets or peer. Only reuse the raw files
within this run and executable. They are not save files or a network protocol.
"""
import argparse
from itertools import zip_longest
import os
from pathlib import Path
import re
import socket
import struct
import subprocess
import tempfile
import time

import simulation_parity as parity

EDITS = {k: parity.EDITS[k] for k in ("port/game/net_shots.cpp", "port/game/net_equipment.cpp")}
EDITS["port/game/net_shots.cpp"] = [(a, b.replace("unsigned xyz[3];", r"""
        OSReport("AIM %d %d %d %d\n", tick, i, m.owner ? m.owner->index : -1,
                 m.target_zoid ? m.target_zoid->index : -1);
        unsigned xyz[3];""")) for a,b in EDITS["port/game/net_shots.cpp"]]
EDITS["port/game/net_equipment.cpp"] = [(a, b.replace("    for (int w", r"""
    OSReport("TARGET %d %d %d %d\n", gametime, slot, unit.target_pending, unit.target_slot);
    for (int w""")) for a,b in EDITS["port/game/net_equipment.cpp"]]
EDITS.update({
    "port/src/net_zoids_lobby.c": [
        ("int zoids_take_prepare(ZoidsNetPrepare *prepare)\n{", r"""
PortPad *replay_pads;
unsigned replay_count;
int replay_load(void) {
    if (!SDL_getenv("B005_REPLAY")) return 0;
    size_t length;
    void *config = SDL_LoadFile("roster.bin", &length);
    if (!config || length != sizeof lobby.config) abort();
    memcpy(&lobby.config, config, length);
    SDL_free(config);
    replay_pads = SDL_LoadFile("pads.bin", &length);
    if (!replay_pads || length != 1020 * 4 * sizeof(PortPad)) abort();
    lobby.attempt.attempt_id = 1;
    replay_count = lobby.party.players = zoids_config_players(&lobby.config);
    if (replay_count != 2 && replay_count != 4) abort();
    lobby.squad = replay_count == 4;  // B005 uses distinct start positions for Squad.
    lobby.prepare_pending = 1;
    lobby.state = ZOIDS_STATE_PREPARING;
    return 1;
}
void replay_local(void) { lobby.state = ZOIDS_STATE_OFF; }
int zoids_take_prepare(ZoidsNetPrepare *prepare)
{
    if (!lobby.player && !replay_pads) SDL_SaveFile("roster.bin", &lobby.config, sizeof lobby.config);
""")],
    "port/game/net_battle.cpp": [
        ("int port_net_prepare_vs(void)\n{", """int replay_load(void);
int port_net_prepare_vs(void)
{
    if (replay_load()) return zoids_prepare_attempt();""")],
    "port/game/net_step.cpp": [
        ("int net_step_pad(int channel, PortPad *pad)\n{", r"""
extern PortPad *replay_pads;
extern unsigned replay_count;
extern u32 battle_sim_tick;
int net_step_pad(int channel, PortPad *pad)
{
    if (replay_pads && (unsigned)channel < replay_count && battle_sim_tick < 1020) {
        *pad = replay_pads[4*battle_sim_tick+channel];
        return 1;
    }""")],
    "port/game/sdk_pad.c": [
        ("s32 PADInit()", "_Static_assert(sizeof(PortPad) == 8, \"pad size\");\nunsigned long long replay_input[4];\ns32 PADInit()"),
        ("        s->button = p.buttons;", """        s->button = p.buttons;
        __builtin_memcpy(replay_input + chan, &p, sizeof p);""")],
    "src/game/main_unit_vs3_loop.cpp": [
        ("u32 battle_sim_tick;", """u32 battle_sim_tick;
extern PortPad *replay_pads;
extern unsigned long long replay_input[4];
void replay_local(void);
void parity_shots(int);
int parity_energy(int);
void parity_weapons(int, int);"""),
        ("    battle_sim_tick = 0;", "    *__hsd_rand_seed_hold = 1;\n    battle_sim_tick = 0;"),
        ("const BattleSession session{zoids_battle_attempt,", "const BattleSession session{zoids_battle_attempt && !replay_pads,"),
        ("if (battle_attempt_valid) port_battle_loading_begin();", "if (battle_attempt_valid && !replay_pads) port_battle_loading_begin();"),
        ("bool loading = battle_attempt_valid && zoids_commit_attempt_roster", """if (replay_pads) replay_local();
    bool loading = !replay_pads && battle_attempt_valid && zoids_commit_attempt_roster"""),
        ("if (zoids_battle_attempt && !loading) {", "if (!replay_pads && zoids_battle_attempt && !loading) {"),
        ("                game1();", r"""                game1();
                const unsigned n = battle_sim_tick;
                if (n <= 1020) {
                    OSReport("SEED %u %08x\n", n, *__hsd_rand_seed_hold);
                    OSReport("INPUT %u %016llx %016llx %016llx %016llx\n", n,
                             replay_input[0], replay_input[1], replay_input[2], replay_input[3]);
                    for (int i = 0; i < 16; ++i) {
                        const auto &z = Zoid[i];
                        if (!z.joint) continue;
                        unsigned pos[3], angle;
                        memcpy(pos, z.position, sizeof pos);
                        memcpy(&angle, &z.heading, 4);
                        OSReport("UNIT %u %d %08x %08x %08x %08x %d %d %d %d %d %d %d\n",
                                 n, i, pos[0], pos[1], pos[2], angle, z.health, z.death_started,
                                 parity_energy(i), z.selected_weapon_mount, z.weapon_mount, gameStartF, gameTime);
                        parity_weapons(n, i);
                    }
                    parity_shots(n);
                    if (n == 1020) OSReport("REPLAY_END %d %d\n", gameTime, net_zoids_session());
                }""")],
})


def launch(exe, disc, out, port, local, players, shield):
    mode = "--squad-test" if players == 4 else "--zoids-battle-debug"
    roles = [("local", [])] if local else [("host", ["host"])] + [
        (f"guest{i}", ["join", "127.0.0.1"]) for i in range(1, players)]
    procs = []
    try:
        for i, (name, role) in enumerate(roles):
            env = dict(os.environ, ZOIDS_LAN_PORT=str(port), ZOIDS_MENU_SCENE="0")
            env.pop("B005_REPLAY", None)
            if local:
                env["B005_REPLAY"] = "1"
            with (out / (name + ".log")).open("wb") as log:
                procs.append(subprocess.Popen([
                    exe, "--headless", "--mute", "--direct", "--game", "vs3", "--campaign", "vs3",
                    "--config", out / (name + ".ini"), "--disc", disc, "--save", out / name,
                    "--dbg", "battle_time=12,shield_test=1,no_ai=1,sim_trace=4" if shield else "battle_time=12",
                    "--input", ("Z@700+170" if not i else "X@350+4") if shield else
                    f"STICK_UP@{120+i*20}+260,A@{180+i*25}+35/90",
                    *([] if local else [mode, *role, "--arena", "B005"])],
                    cwd=out, env=env, stdout=log, stderr=subprocess.STDOUT))
        path = out / (roles[0][0] + ".log")
        deadline = time.monotonic() + 65
        while time.monotonic() < deadline:
            data = path.read_bytes()
            if (b"REPLAY_END 0 0" if local else b"REPLAY_END 0 1") in data:
                return data
            if any(p.poll() is not None for p in procs):
                break
            time.sleep(.3)
        raise RuntimeError(path)
    finally:
        for p in procs:
            if p.poll() is None:
                p.terminate()
            p.wait()


def run(build, disc, exe, players, shield):
    with socket.socket(type=socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]
    out = Path(tempfile.mkdtemp(dir=build, prefix=f"replay-{players}p-"))
    print(out, flush=True)
    host = launch(exe, disc, out, port, False, players, shield)
    inputs = re.findall(rb"INPUT (\d+) (\w+) (\w+) (\w+) (\w+)", host)
    if [int(row[0]) for row in inputs] != list(range(1, 1021)):
        raise ValueError("missing host inputs")
    if any(not any(int(row[i], 16) for row in inputs[300:]) for i in range(1, players + 1)):
        raise ValueError("inactive player")
    (out / "pads.bin").write_bytes(b"".join(
        struct.pack("<4Q", *(int(x, 16) for x in row[1:])) for row in inputs))
    local = launch(exe, disc, out, port, True, players, shield)
    if shield:
        for data in (host, local):
            blocks = re.findall(rb"SIM shield (\d+) (\d+) (\d+) (\d+) (\d+)", data)
            hits = re.findall(rb"SIM impact \d+ 5 0 (\d+) (\d+)", data)
            if (len(blocks) != 2 or any(int(r[2]) - int(r[3]) != 200 for r in blocks)
                    or len(hits) != 1 or not int(hits[0][0]) > int(hits[0][1])
                    or any(r[4] != hits[0][0] for r in blocks)):
                raise ValueError(("shield control", blocks, hits))
            print("blocks", blocks, "unprotected", hits)
    traces = [re.findall(rb"(?:UNIT|INPUT|WEAPON|SHOT|SEED|TARGET|AIM) \d+ [^\r\n]+", data) for data in (host, local)]
    units = [(int(t), int(s)) for t, s in re.findall(rb"UNIT (\d+) (\d+) ", host)]
    slots = range(6) if players == 4 else (0, 1, 3, 5)
    if units != [(t, s) for t in range(1, 1021) for s in slots]:
        raise ValueError("incomplete B005 roster trace")
    if not all(any(line.startswith(tag) for line in traces[0])
               for tag in (b"SHOT ", b"WEAPON ", b"SEED ", b"TARGET ", b"AIM ")):
        raise ValueError("missing combat samples")
    for a, b in zip_longest(*traces):
        if a != b:
            tick = int((a or b).split()[1])
            raise ValueError((a, b, inputs[tick - 1]))
    print(players, "players, B005 matched 1020 ticks", len(traces[0]), "observations", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("build", type=Path)
    parser.add_argument("disc", type=Path)
    parser.add_argument("--players", type=int, choices=(2, 4))
    parser.add_argument("--shield", action="store_true", help="compare two native blocks and an unprotected shot")
    args = parser.parse_args()
    if args.shield:
        # Only the disposable probe injects shots. Both simulations use the
        # same native collision pass and the same recorded controller input.
        EDITS["port/src/net_zoids_squad.c"] = [
            ("    return p;", '    if (!player && port_dbg_int("shield_test")) build->option_id = 103;\n    return p;')]
        EDITS["src/ai/zoid_ai_vs3.cpp"] = [
            ("(!arena || (zoids_battle_debug_active()", '(!arena || port_dbg_int("shield_test") || (zoids_battle_debug_active()')]
        EDITS["src/game/main_unit_vs3_loop.cpp"] += [
            ("void replay_local(void);", "void replay_local(void);\nvoid zb_debug_defense(unsigned);"),
            ("const unsigned n = battle_sim_tick;", """const unsigned n = battle_sim_tick;
                if (n == 302 || n == 755 || n == 785 || n == 905) zb_debug_defense(n);""")]
    parity.fixture.BUILD = build = args.build.resolve()
    exe = build / "battle_replay.exe"
    parity.fixture.build(EDITS, parity.instrument, exe)
    for count in ([args.players] if args.players else (2, 4)):
        run(build, args.disc.resolve(), exe, count, args.shield)
