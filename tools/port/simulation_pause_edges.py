"""Exercise B005 startup, extended outages and peer loss using real local UDP peers."""
import argparse
import json
from concurrent.futures import ThreadPoolExecutor
import socket
import re
import struct
import time
from pathlib import Path

from simulation_pause_loss import Relay, exercise, verify_frozen


# (opening seat, closing seat, resume button). Check both directions and
# the same player dismissing their own menu, with all other guests watching.
MENU_CYCLES = ((0, 1, "B"), (1, 0, "B"), (0, 0, "A"), (1, 1, "START"))


class Boundary(Relay):
    ACK_START = 47
    OUTAGE_SECONDS = 9

    def __init__(self, sock, host, players, case, seat):
        super().__init__(sock, host, players)
        self.case = case
        self.seat = seat
        self.requested = False
        self.lost = 0
        self.outage = None
        self.recovered_at = None
        self.vote = False
        self.cut = False
        self.pause_tick = None
        self.resumed = False
        self.first_frame = None
        self.record = None

    def forward(self):
        data, src = self.sock.recvfrom(4096)
        if self.cut:
            return  # The peer has gone. Do not generate Windows UDP port-unreachable errors.
        host = src == self.host
        if not host:
            self.join = src
        dst = self.join if host else self.host
        kind = data[5]
        now = time.monotonic()
        if self.record and host and kind == self.FRAME and self.outage is None:
            tick = struct.unpack_from("<I", data, 28)[0]
            if tick >= 400:
                self.record("before")
        if self.case == "initial" and self.seat == 1 and not host and kind == self.ACK_START and not self.requested:
            # Deliver the guest's START before its load acknowledgement. No
            # host step can run until the next ACK_START retransmission.
            self.lost += 1
            return
        if self.case == "live" and host and kind == self.FRAME and self.outage is None:
            if struct.unpack_from("<I", data, 28)[0] >= 430:
                self.outage = now
                self.resumed = True
        if kind == self.PAUSE:
            gen, value, tick = struct.unpack_from("<IBI", data, 64)
            if not host and gen == 0 and value == 1:
                self.requested = True
            if host and gen == 2 and self.recovered_at is not None:
                self.resumed = True
            if host and gen == 1:
                self.pause_tick = tick
                if value and not value & 1:
                    self.vote = True
                if self.case in ("outage", "resume") and self.outage is None:
                    self.outage = now
                    self.sock.sendto(data, dst)
                    return
        if self.outage is not None:
            if now - self.outage < self.OUTAGE_SECONDS:
                self.lost += 1
                return
            if self.recovered_at is None:
                self.recovered_at = now
        if self.case in ("outage", "resume") and host and kind == self.FRAME and self.outage is None:
            # Keep the very last pair from reaching the guest before blackout.
            part = data[32]
            old = self.pending.get(part)
            self.pending[part] = data
            if old:
                self.sock.sendto(old, dst)
            return
        if host and self.case in ("live", "resume") and kind == self.FRAME and self.recovered_at:
            # SIM view samples multiples of 30. Isolate the first recovered
            # pose so another datagram in the same poll cannot hide a rewind.
            tick = struct.unpack_from("<I", data, 28)[0]
            if self.first_frame is None and self.resumed and tick % 30 == 0:
                self.first_frame = tick
                if self.record:
                    self.record("recovery")
            if self.first_frame is None or self.first_frame < tick < self.first_frame + 12:
                self.lost += 1
                return
        self.sock.sendto(data, dst)


def debug_command(port, line):
    with socket.create_connection(("127.0.0.1", port), timeout=5) as client:
        client.sendall((line + "\n").encode())
        with client.makefile() as stream:
            reply = stream.readline()
        if not reply.startswith("ok"):
            raise RuntimeError(reply)
        return reply[3:]


def menu_visible(port):
    return json.loads(debug_command(port, "state"))["ui"]["pause"] is not None


def capture_guest(stack, relay, out, ports):
    port = ports[1]
    # The debug command waits for a picture. Keep it off the UDP thread.
    worker = stack.enter_context(ThreadPoolExecutor(1))
    requests = {}

    def shoot(name):
        path = out / (name + ".bmp")
        debug_command(port, f"shot {path} 1")
        if not path.is_file():
            raise RuntimeError(path)
        if name in ("during", "late", "recovery-11"):
            expected = relay.case == "resume" and name != "recovery-11"
            if menu_visible(port) != expected:
                raise RuntimeError(("unexpected guest pause menu", name, expected))
        print(name, round(time.monotonic() - (relay.recovered_at or relay.outage or start), 3), flush=True)

    def burst(name):
        if name == "before":
            shoot(name)
            time.sleep(3)
            shoot("during")
            time.sleep(5)
            shoot("late")
        else:
            for i in range(12):
                shoot(f"recovery-{i:02d}")
                time.sleep(.06 if i < 8 else .22)

    def record(name):
        if name not in requests:
            requests[name] = worker.submit(burst, name)

    def check():
        if set(requests) != {"before", "recovery"}:
            raise RuntimeError("missing capture trigger")
        for request in requests.values():
            request.result()

    start = time.monotonic()
    relay.record = record
    stack.callback(check)


def watch_menus(stack, relay, out, ports):
    # Poll each UI on its own connection so a screenshot never stalls UDP.
    def observe(seat):
        path = out / ("host.log" if not seat else f"join{seat}.log")
        deadline = time.monotonic() + 40
        delays = []
        for index in range(len(MENU_CYCLES)):
            for paused in (1, 0):
                marker = f"ZOIDS BATTLE: pause={paused} timer=".encode()
                while path.read_bytes().count(marker) <= index:
                    if time.monotonic() > deadline:
                        raise RuntimeError((seat, index, marker))
                    time.sleep(.01)
                start = time.monotonic()
                while menu_visible(ports[seat]) != bool(paused):
                    if time.monotonic() - start > 1:
                        raise RuntimeError(("stuck menu", seat, index, paused))
                    time.sleep(.01)
                delays.append(round((time.monotonic() - start) * 1000))
                time.sleep(.35)
                debug_command(ports[seat], f"shot {out / f'seat{seat}-{index}-{paused}.bmp'} 1")
        print("seat", seat, "menu delays ms", delays, flush=True)
        return delays

    pool = stack.enter_context(ThreadPoolExecutor(len(ports)))
    jobs = [pool.submit(observe, seat) for seat in ports]

    def check():
        delays = [job.result() for job in jobs]
        if any(ms >= 150 for row in delays for ms in row[1::2]):
            raise RuntimeError(("old pause overlay after resume", delays))

    stack.callback(check)


def run(build, disc, graphics, players, case, capture=False):
    cut = {"drop-host": 0, "drop-guest": 1}.get(case)

    def controls(i):
        if case == "shared":
            keys = []
            for turn, (opener, closer, button) in enumerate(MENU_CYCLES):
                start = 480 + turn * 360
                if i == opener:
                    keys.append(f"START@{start}+4")
                if i == closer:
                    keys.append(f"{button}@{start + 180}+4")
            return ",".join(keys)
        if case == "initial":
            return "START@60+4" if i == 1 else ("B@240+4" if not i else "")
        if cut is not None:
            return "START@400+4" if not i else ("X@520+4" if i == 1 else "")
        if case == "live":
            return "STICK_UP@340+1000"
        end = 650 if case == "resume" else 1160
        return "STICK_UP@340+1000" + (f",START@440+4,B@{end}+4" if not i else "")

    removed_at = None

    def finished(logs, peers, relays):
        nonlocal removed_at
        if cut is not None:
            if removed_at is None and all(r.vote for r in relays):
                removed_at = time.monotonic()
                for r in relays:
                    r.cut = cut == 0 or r.seat == cut
                peers[cut].terminate()
                peers[cut].wait()
                print("removed", cut, "after guest vote", flush=True)
            if removed_at is None:
                return False
            for i, peer in enumerate(peers):
                if i != cut and peer.poll() not in (0, None):
                    raise ValueError(("unclean exit", i, peer.returncode))
            return all(peer.poll() is not None for peer in peers)
        if case in ("resume", "live"):
            return all(r.first_frame and any(int(t) >= r.first_frame + (150 if capture else 12)
                                             for t in re.findall(rb"SIM applied 1 (\d+) ", log))
                       for r, log in zip(relays, logs[1:]))
        target = {"initial": 370, "shared": 375 + 180 * len(MENU_CYCLES)}.get(case, 510)
        return all(any(int(t) >= target for t in re.findall(rb"SIM applied 1 (\d+) ", log))
                   for log in logs[1:])

    logs, relays = exercise(build, disc, graphics, players, controls,
                            lambda s, h, p, i: Boundary(s, h, p, case, i), finished,
                            prefix=case, allow_exit=cut is not None,
                            capture=watch_menus if case == "shared" else capture_guest if capture else None)
    for log in logs:
        for marker in (b"RetryAgreed", b"PauseRetry", b"ZOIDS CAMPAIGN: saved ",
                       b"ZOIDS BATTLE: result", b"SIM pose 2 ", b"attempt=2"):
            if marker in log:
                raise ValueError(("unexpected completion", marker))
    transitions = [re.findall(rb"ZOIDS BATTLE: pause=(\d) timer=(-?\d+)", log) for log in logs]
    print(case, players, transitions, "ticks", [r.pause_tick for r in relays], "lost", [r.lost for r in relays])
    if cut is not None:
        reasons = [re.findall(rb"disconnected reason=(\d+)", log) for log in logs]
        print("disconnect reasons", reasons, "clean exits after", round(time.monotonic() - removed_at, 2))
        for i, reason in enumerate(reasons):
            if i == cut:
                continue
            if reason != [b"3" if cut == 0 or i == 0 else b"2"]:
                raise ValueError(("unexpected disconnect", i, reason))
        if any(not seq or seq[0] != transitions[0][0] for seq in transitions):
            raise ValueError("not all peers paused")
        return
    if any(b"disconnected reason=" in log for log in logs):
        raise ValueError("unexpected disconnect")
    if case == "shared":
        expected = [b"1", b"0"] * len(MENU_CYCLES)
        if any(seq != transitions[0] for seq in transitions) or [s for s, _ in transitions[0]] != expected:
            raise ValueError(transitions)
        timers = [int(t) for _, t in transitions[0]]
        if timers[::2] != timers[1::2] or timers[::2] != sorted(set(timers), reverse=True):
            raise ValueError(transitions)
        verify_frozen(logs, players, timers[::2])
        return
    if case == "initial":
        if not relays[0].lost or not relays[0].requested or any(r.pause_tick != 0 for r in relays):
            raise ValueError("missed step zero")
        if any(b"SIM pose " in log.split(b"pause=0 timer=", 1)[0] for log in logs):
            raise ValueError("advanced before resume")
    else:
        if any(not r.lost or not r.recovered_at or r.recovered_at - r.outage < r.OUTAGE_SECONDS for r in relays):
            raise ValueError("blackout not exercised")
    if case in ("resume", "live"):
        for relay, log in zip(relays, logs[1:]):
            tick = relay.first_frame
            if not tick or tick <= (relay.pause_tick or 430):
                raise ValueError("no post-outage pose")
            snaps = re.findall(rb"SIM camera snap 1 " + str(tick).encode() + rb" (\d+)", log)
            if not snaps or len(set(snaps)) != len(snaps):
                raise ValueError(("missing or repeated camera reset", tick, snaps))
            views = re.findall(rb"SIM view 1 " + str(tick).encode() + rb" ([^\r\n]+)", log)
            expected = {slot: fields for slot, fields in re.findall(
                rb"SIM source 1 " + str(tick).encode() + rb" (\d+) ([^\r\n]+)", logs[0])}
            if not views or not expected or {row.split()[0] for row in views} != set(expected):
                raise ValueError(("missing recovery sample", tick))
            if case == "resume":
                if not relay.pause_tick or not relay.resumed:
                    raise ValueError("pause was not crossed")
                after = log.rsplit(b"ZOIDS LOBBY: join Running ", 1)[-1]
                if any(int(t) < relay.pause_tick for t in re.findall(rb"SIM applied 1 (\d+) ", after)):
                    raise ValueError("pre-pause HUD applied after resume")
            print("recovered", tick, len(views), "model samples", flush=True)
            for row in views:
                fields = row.split()
                if int(fields[1]) != tick and float(fields[2]) < 1:
                    raise ValueError(("rewind after outage", tick, row))
                if b" ".join(fields[3:]) != expected[fields[0]]:
                    raise ValueError(("wrong recovery pose", tick, row, expected[fields[0]]))
    else:
        if any(seq != transitions[0] for seq in transitions) or [s for s, _ in transitions[0]] != [b"1", b"0"]:
            raise ValueError("pause transitions differ")
        timer = int(transitions[0][0][1])
        if int(transitions[0][1][1]) != timer:
            raise ValueError("clock moved")
        verify_frozen(logs, players, [timer])
    source = {(t, seat): fields for t, seat, fields in re.findall(
        rb"SIM hud 1 (\d+) (\d+) ([^\r\n]+)", logs[0])}
    for log in logs[1:]:
        applied = re.findall(rb"SIM applied 1 (\d+) (\d+) ([^\r\n]+)", log)
        if not applied or any(source.get((t, seat)) != fields for t, seat, fields in applied):
            raise ValueError("HUD differs after resume")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("build", type=Path)
    parser.add_argument("disc", type=Path)
    parser.add_argument("--graphics", action="store_true")
    parser.add_argument("--players", type=int, default=2, choices=(2, 4))
    parser.add_argument("--case", required=True, choices=("shared", "initial", "outage", "resume", "live", "drop-host", "drop-guest"))
    parser.add_argument("--capture", action="store_true", help="Capture the first guest during live or resume")
    args = parser.parse_args()
    if (args.capture or args.case == "shared") and not args.graphics:
        parser.error("menu checks require --graphics")
    if args.capture and args.case not in ("live", "resume"):
        parser.error("--capture requires live or resume")
    run(args.build.resolve(), args.disc.resolve(), args.graphics, args.players, args.case, args.capture)
