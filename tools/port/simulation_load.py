"""VS III B005 mounted trails and bounded UDP shot bursts, one room at a time."""
import argparse
from collections import Counter
from pathlib import Path
import re
import struct

from simulation_pause_loss import Relay, exercise
from simulation_combat import rows


class Load(Relay):
    def __init__(self, sock, host, players):
        super().__init__(sock, host, players)
        self.offered = Counter()
        self.blocked = Counter()

    def forward(self):
        data, src = self.sock.recvfrom(4096)
        if src != self.host:
            self.join = src
            self.sock.sendto(data, self.host)
            return
        if data[5] == 50:
            tick, total, part = struct.unpack_from("<IHH", data, 28)
            self.offered[tick] += len(data)
            # Budget per snapshot, including the 24-byte UDP application envelope.
            if ((412 <= tick < 456 and self.offered[tick] > 14000) or
                    (500 <= tick < 540 and self.offered[tick] > 5000)):
                self.blocked[tick] += 1
                return
            if 464 <= tick < 474 and part == 1:
                self.events.add("partial")
                return
            if tick == 480 and part == 0:
                self.pending[0] = data
                return
            if tick == 484 and 0 in self.pending:
                self.sock.sendto(data, self.join)
                self.sock.sendto(self.pending.pop(0), self.join)
                self.events.add("late")
                return
        if data[5] == 59:
            tick = struct.unpack_from("<I", data, 28)[0]
            if 400 <= tick < 410:
                self.events.add("ribbon gap")
                return
            if tick == 420:
                self.pending["ribbon"] = data
                return
            if tick == 424 and "ribbon" in self.pending:
                self.sock.sendto(data, self.join)
                self.sock.sendto(self.pending.pop("ribbon"), self.join)
                self.events.add("ribbon reorder")
        if data[5] == self.FRAME and data[32] == 1:
            tick = struct.unpack_from("<I", data, 28)[0]
            if 380 <= tick < 390:
                self.events.add("mount gap")
                return
        self.sock.sendto(data, self.join)


def verify_pressure(logs, links):
    source = {int(t): (int(count), digest) for _, t, count, digest in rows(logs[0], "shots")}
    for seat, (log, link) in enumerate(zip(logs[1:], links), 1):
        received = {int(t): (int(count), digest) for _, t, count, digest in rows(log, "shots")}
        samples = [tuple(map(int, r)) for r in rows(log, "pressure")]
        full = [t for t, (n, _) in source.items() if n == 200]
        during = [t for t in received if 412 <= t < 456]
        print("seat", seat, "full frames", len(full), "peak bytes", max(link.offered.values()),
              "budget drops", sum(link.blocked.values()), "accepted under cap", len(during),
              "events", link.events, flush=True)
        if len(full) < 30 or not samples or not {"late", "partial"} <= link.events:
            raise ValueError("incomplete pressure run")
        for t, state in received.items():
            if state != source[t] or 464 <= t < 474 or t == 480:
                raise ValueError(("incomplete or stale", seat, t, state))
        for hud, tick, count in samples:
            if tick and (count != source[tick][0] or hud >= tick + 24):
                raise ValueError(("wrong pool", seat, hud, tick, count))
        if not any(482 <= tick < 510 and count for _, tick, count in samples):
            raise ValueError("no recovery")
        if not any(526 <= hud < 540 and not count for hud, tick, count in samples):
            raise ValueError("expired pool remained visible")
        if not any(540 <= tick < 570 and count for hud, tick, count in samples):
            raise ValueError("pool did not recover after severe cap")
        if len(during) < 16:
            raise ValueError("projectile starvation under cap")


def verify_mount(logs, links):
    def points(log):
        for t, owner, pool, joint, *xyz in rows(log, "ribbon"):
            yield (int(t), int(owner), int(pool), int(joint)), tuple(map(float, xyz))
    ref = dict(points(logs[0]))
    print("host trail samples", len(ref), "owners", sorted({k[1] for k in ref}), flush=True)
    for seat, log in enumerate(logs[1:], 1):
        if not {"ribbon gap", "ribbon reorder", "mount gap"} <= links[seat-1].events:
            raise ValueError(links[seat-1].events)
        counts = Counter()
        last = worst = count = 0
        for key, pos in points(log):
            tick = key[0]
            if tick < last or 400 <= tick < 410 or tick == 420:
                raise ValueError(("late ribbon", seat, tick, last))
            last = tick
            counts[key] += 1
            error = max(abs(x-y) for x, y in zip(ref[key], pos))
            if not error <= .01:
                raise ValueError(("mounted trail", seat, key, pos, ref[key]))
            count += 1
            worst = max(worst, error)
        print("seat", seat, "points", count, "max error", worst, flush=True)
        active = {key[0] for key in counts}
        if len(active) < 280 or last < 650 or any(key not in counts for key in ref if key[0] in active):
            raise ValueError("mounted trail mismatch")


def run(build, disc, players, pressure):
    def controls(i):
        if pressure:
            return "STICK_UP@320+40"
        return "A@345+60,X@345+60,STICK_UP@500+120" if not i else "X@340+4,STICK_UP@460+150"

    def finished(logs, peers, links):
        return all(re.search(rb"SIM applied 1 (?:6[6-9]\d|[789]\d\d) ", log) for log in logs[1:])

    logs, links = exercise(build, disc, False, players, controls, lambda s, h, p, i: Load(s, h, p),
                           finished, prefix="pressure" if pressure else "mounted", trace=1 if pressure else 5,
                           debug_options=",no_ai=1" + (",net_pressure=1" if pressure else ",weapon_probe=1"))
    decoded = [log.decode(errors="replace") for log in logs]
    if pressure:
        verify_pressure(decoded, links)
    else:
        verify_mount(decoded, links)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("disc", type=Path)
    parser.add_argument("--players", type=int, choices=(2, 4), required=True)
    parser.add_argument("--case", choices=("mount", "pressure"), required=True)
    args = parser.parse_args()
    run(args.build.resolve(), args.disc.resolve(), args.players, args.case == "pressure")
