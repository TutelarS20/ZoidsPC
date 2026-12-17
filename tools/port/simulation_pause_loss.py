"""B005: lose a freeze frame, reorder another, then retry by unanimous vote."""
import argparse
from contextlib import ExitStack
import os
from pathlib import Path
import re
import select
import socket
import struct
import subprocess
import tempfile
import time


class Relay:
    # ZLZB: 24-byte envelope, then native pose or 40-byte attempt + pause.
    FRAME, RETURN, ACK, PAUSE = 41, 44, 45, 54

    def __init__(self, sock, host, players):
        self.guest_mask = (1 << players) - 2
        self.sock, self.host = sock, host
        self.join = None
        self.pending = {}
        self.generation = 0
        self.events = set()
        self.steps = {}
        self.stale = None
        self.recovered = set()

    def forward(self):
        packet, src = self.sock.recvfrom(4096)
        host = src == self.host
        if not host:
            self.join = src
        dst = self.join if host else self.host
        kind = packet[5]
        # Treat the separate mounted-trail packet as a third frozen block.
        if host and kind == 59 and self.generation < 4:
            if not self.generation % 2:
                previous = self.pending.get(2)
                self.pending[2] = packet
                if previous:
                    self.sock.sendto(previous, dst)
                return
            if self.generation == 1 and struct.unpack_from("<I", packet, 28)[0] == self.steps[1]:
                self.recovered.add(2)
        if host and kind == self.FRAME and self.generation < 4:
            attempt, tick, part = struct.unpack_from("<IIB", packet, 24)
            if attempt == 1 and self.generation == 1 and part and "partial repeat" not in self.events:
                self.events.add("partial repeat")
                return
            if attempt == 1 and self.generation == 1 and tick == self.steps[1]:
                self.recovered.add(part)
            if attempt == 1 and not self.generation % 2:
                # One snapshot of lookahead so the test targets exactly the
                # last frame regardless of how long the arena took to load.
                old = self.pending.get(part)
                self.pending[part] = packet
                if old:
                    self.sock.sendto(old, dst)
                return
        if kind == self.PAUSE:
            gen, value = struct.unpack_from("<IB", packet, 64)
            if host and gen > self.generation:
                self.generation = gen
                if gen in (1, 3):
                    if set(self.pending) != {0, 1, 2}:
                        raise ValueError("missing final pose blocks")
                    self.steps[gen] = struct.unpack_from("<I", packet, 69)[0]
                    if any(struct.unpack_from("<I", b, 28)[0] != self.steps[gen]
                           for b in self.pending.values()):
                        raise ValueError("pause does not identify the last sent pose")
                    if gen == 1:
                        self.events.add("lost pose")
                        self.stale = packet
                        self.pending.clear()
                    else:
                        self.events.add("late pose")
                        self.sock.sendto(packet, dst)
                        for block in reversed(list(self.pending.values())):
                            self.sock.sendto(block, dst)
                        self.pending.clear()
                        self.sock.sendto(self.stale, dst)
                        return
            if not host and gen in self.steps:
                ack = struct.unpack_from("<I", packet, 69)[0]
                if ack and ack != self.steps[gen]:
                    raise ValueError(("wrong pause acknowledgement", gen, ack))
                if gen == 1 and ack and self.recovered != {0, 1, 2}:
                    raise ValueError("client acknowledged an incomplete pose")
                if ack:
                    self.events.add(f"ack {gen}")
            if not host and gen == 3 and value == 2 and "lost vote" not in self.events:
                self.events.add("lost vote")
                return
            if not host and gen == 3 and value == 2 and "duplicate" not in self.events:
                self.events.add("duplicate")
                self.sock.sendto(packet, dst)
            if host and gen == 3 and value == self.guest_mask:
                self.events.add("guest votes")
        if kind in (self.RETURN, self.ACK) and kind not in self.events:
            if "guest votes" not in self.events:
                raise ValueError("return without an acknowledged guest vote")
            self.events.add(kind)
            return
        self.sock.sendto(packet, dst)


def exercise(build, disc, graphics, players, controls, factory, finished,
             prefix="pause-loss", allow_exit=False, capture=None, trace=1, debug_options=''):
    out = Path(tempfile.mkdtemp(dir=build, prefix=prefix + "-"))
    print(out, flush=True)
    paths = [out / "host.log"] + [out / f"join{i}.log" for i in range(1, players)]
    with ExitStack() as stack:
        sockets = []
        for _ in paths[1:]:
            sock = stack.enter_context(socket.socket(type=socket.SOCK_DGRAM))
            sock.bind(("127.0.0.1", 0))
            sockets.append(sock)
        with socket.socket(type=socket.SOCK_DGRAM) as probe:
            probe.bind(("127.0.0.1", 0))
            host = probe.getsockname()
        relays = {sock: factory(sock, host, players, i) for i, sock in enumerate(sockets, 1)}
        peers = []
        debug_ports = {}
        for i, path in enumerate(paths):
            fps = 60 if i else 30
            config = out / f"{i}.ini"
            video = "render_scale=480p\nhd_textures=0\nshadow_mode=0\npost_fx=0\nbloom=0\n" if capture or trace >= 2 else ""
            config.write_text(f"vsync = 0\nmax_fps = {fps}\n{video}")
            role = ["join", "127.0.0.1"] if i else ["host"]
            display = ["--desktop", "2", "--windowed", "--window", "800x600"] if graphics else ["--headless"]
            log = stack.enter_context(path.open("wb"))
            port = sockets[i-1].getsockname()[1] if i else host[1]
            debug = []
            if capture and (i == 1 or prefix == "shared"):
                with socket.socket() as probe:
                    probe.bind(("127.0.0.1", 0))
                    debug_port = probe.getsockname()[1]
                debug_ports[i] = debug_port
                debug = ["--debug-port", str(debug_port)]
            proc = subprocess.Popen([
                build / "zoids_bl.exe", "--direct", "--mute", *display, "--config", config,
                "--no-fsr-fg", "--game", "vs3", "--campaign", "vs3", "--disc", disc,
                "--save", out / str(i), "--dbg", f"battle_time=60,sim_trace={trace}{debug_options}",
                *debug, "--input", controls(i),
                "--squad-test" if players == 4 else "--zoids-battle-debug", *role, "--arena", "B005"],
                cwd=out, stdout=log, stderr=subprocess.STDOUT,
                env=dict(os.environ, ZOIDS_LAN_PORT=str(port), **({"ZOIDS_SHOT_UI": "1"} if debug else {})))
            peers.append(proc)
            stack.callback(proc.wait)
            stack.callback(proc.terminate)
        if capture:
            capture(stack, relays[sockets[0]], out, debug_ports)
        deadline = time.monotonic() + 55
        check = 0
        while True:
            for ready in select.select(sockets, [], [], .02)[0]:
                relays[ready].forward()
            now = time.monotonic()
            if now < check:
                continue
            check = now + .2
            logs = [p.read_bytes() for p in paths]
            links = list(relays.values())
            if finished(logs, peers, links):
                if allow_exit:
                    logs = [p.read_bytes() for p in paths]
                return logs, links
            if now > deadline or (not allow_exit and any(p.poll() is not None for p in peers)):
                raise RuntimeError(([r.events for r in links], [p.poll() for p in peers]))


def run(build, disc, graphics, players, equipment=False):
    def controls(i):
        # Wait for a full cloak gauge, then freeze in the middle of its fade.
        start = 840 if equipment else 600
        buttons = f"B@{start+180}+4,START@{start+360}+4,X@{start+660}+4"
        if i:
            buttons = (f"START@{start}+4," if i == 1 else "") + f"X@{start+450+i*30}+4"
        if equipment:
            return ("Z@826+100," if i else "A@765+60,X@765+60,") + buttons
        return "STICK_UP@400+900," + buttons

    def finished(logs, peers, links):
        return all(b"SIM applied 2 " in log for log in logs[1:]) and b"SIM pose 2 " in logs[0]

    logs, relays = exercise(build, disc, graphics, players, controls,
                            lambda s, h, p, i: Relay(s, h, p), finished,
                            trace=3 if equipment else 1,
                            debug_options=",weapon_probe=2,no_ai=1" if equipment else "")
    for relay in relays:
        print(relay.events, relay.steps)
        if relay.events != {"lost pose", "late pose", "lost vote", "guest votes", "partial repeat",
                            "ack 1", "ack 3", "duplicate", Relay.RETURN, Relay.ACK}:
            raise ValueError(relay.events)
    if logs[0].count(b"host PauseRetry ") != 1:
        raise ValueError("expected one unanimous retry")
    for log in logs:
        if b"ZOIDS CAMPAIGN: saved " in log or b"ZOIDS BATTLE: result=" in log:
            raise ValueError("retry committed a result")
    transitions = [re.findall(rb"ZOIDS BATTLE: pause=(\d) timer=(-?\d+)", log) for log in logs]
    print(transitions)
    if any(seq != transitions[0] for seq in transitions[1:]) or [flag for flag, _ in transitions[0]] != [b"1", b"0"] * 2:
        raise ValueError("pause clocks or transitions differ")
    a, b, c, d = (int(timer) for _, timer in transitions[0])
    if not a == b > c == d > 0:
        raise ValueError(transitions)
    for log in logs:
        if log.count(b"RetryAgreed ") != 1:
            raise ValueError("missing new attempt")
        if graphics:
            rates = re.findall(rb"window: ([\d.]+) pictures/s", log)
            if not rates:
                raise ValueError("missing presentation samples")
            print(rates, "pictures/s")
    verify_frozen(logs, players, (a, c))
    if equipment:
        for timer in (a, c):
            reference = None
            for log in logs:
                pattern = rb"SIM held 1 " + str(timer).encode() + rb"\r?\n((?:SIM (?:mount|action) [^\r\n]+\r?\n)+)"
                samples = re.findall(pattern, log)
                if len(samples) < 60 or len(set(samples)) != 1 or b"SIM mount " not in samples[0]:
                    raise ValueError(("equipment drift during pause", timer, len(samples)))
                if reference is None:
                    reference = samples[0]
                if samples[0] != reference:
                    raise ValueError(("different frozen equipment", timer))
            if timer == a and not re.search(rb"SIM action \d+ 0 \d+ \d+ 19 ", reference):
                raise ValueError("first pause missed EX")
            if timer == a and not re.search(rb"SIM action \d+ 1 \d+ \d+ -?\d+ 3 1 0 1 ", reference):
                raise ValueError("first pause missed cloak fade")
            print(timer, "frozen equipment matched")


def verify_frozen(logs, players, timers):
    slots = [0, 1, 3, 5] if players == 2 else list(range(6))
    count = len(slots)
    for timer in timers:
        samples = []
        for log in logs:
            rows = re.findall(rb"SIM frozen 1 " + str(timer).encode() + rb" ([^\r\n]+)", log)
            if len(rows) < 60 * count or len(rows) % count or [int(r.split()[0]) for r in rows[:count]] != slots:
                raise ValueError(("incomplete B005 pose", timer, len(rows)))
            if rows != rows[:count] * (len(rows) // count):
                raise ValueError(("model moved while paused", timer))
            samples.append(rows[:count])
            print(timer, len(rows) // count, "frozen samples per model")
        for guest in samples[1:]:
            if samples[0] != guest:
                raise ValueError(next((x, y) for x, y in zip(samples[0], guest) if x != y))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("build", type=Path)
    parser.add_argument("disc", type=Path)
    parser.add_argument("--graphics", action="store_true")
    parser.add_argument("--players", type=int, default=2, choices=(2, 4))
    parser.add_argument("--equipment", action="store_true", help="freeze during EX with options active")
    args = parser.parse_args()
    run(args.build.resolve(), args.disc.resolve(), args.graphics, args.players, args.equipment)
