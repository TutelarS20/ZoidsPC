"""B005: verify live replica models, projectile paths and damage under selective UDP loss."""
import argparse
import math
from pathlib import Path
import re
import struct

from simulation_battle import verify_views
from simulation_pause_loss import Relay, exercise


class Combat(Relay):
    SHOTS, VFX = 50, 53

    def forward(self):
        data, src = self.sock.recvfrom(4096)
        if src != self.host:
            self.join = src
            self.sock.sendto(data, self.host)
            return
        kind = data[5]
        if kind in (self.SHOTS, self.FRAME):
            tick = struct.unpack_from("<I", data, 28)[0]
            if kind == self.SHOTS and 560 <= tick < 690:
                # Hold one full frame and deliver it long after its pose.
                if tick == 564:
                    self.pending.setdefault("late", []).append(data)
                if tick == 650:
                    for old in self.pending.pop("late", []):
                        self.sock.sendto(old, self.join)
                        self.events.add("late")
                self.events.add("gap")
                return
            if kind == self.FRAME and tick in (480, 482):
                self.events.add("lost pose")
                return
            if kind == self.SHOTS and tick == 740:
                self.pending.setdefault("reorder", []).append(data)
                return
            if kind == self.SHOTS and tick == 742:
                self.sock.sendto(data, self.join)
                for old in self.pending.pop("reorder", []):
                    self.sock.sendto(old, self.join)
                    self.events.add("reorder")
                return
        if kind == self.VFX:
            self.events.add("duplicate")
            self.sock.sendto(data, self.join)
        self.sock.sendto(data, self.join)


def run(build, disc, players, graphics):
    def finished(logs, peers, links):
        return all(re.search(rb"SIM applied 1 (?:9[6-9]\d|1\d{3}) ", log) for log in logs[1:])

    logs, links = exercise(build, disc, graphics, players,
                           lambda i: f"STICK_UP@{320+i*5}+410,A@{345+i*4}+35/90",
                           lambda s, h, p, _: Combat(s, h, p), finished, prefix=f"combat{players}", trace=2)
    for link in links:
        if link.events != {"duplicate", "gap", "late", "lost pose", "reorder"}:
            raise ValueError(link.events)
    if graphics:
        for log in logs:
            rates = re.findall(rb"window: ([\d.]+) pictures/s", log)
            if not rates:
                raise ValueError("missing presentation samples")
            print("pictures/s", [float(rate) for rate in rates])
    verify([log.decode(errors="replace") for log in logs], players)


def rows(log, marker):
    return (row.split() for row in re.findall(r"SIM " + marker + r" ([^\r\n]+)", log))


def check_flights(log, bullets, shot_loss=True):
    samples = interpolated = cleared = restored = 0
    stale = []
    last_tick = 0
    for frame in re.finditer(r"SIM flight (\d+) (\d+) (\d+) (\S+)\r?\n((?:SIM drawn [^\r\n]+\r?\n)*)", log):
        tick, previous, hud = map(int, frame.group(1, 2, 3))
        t = float(frame[4])
        if tick:
            if tick < last_tick or (shot_loss and tick in (564, 740)):
                raise ValueError(("late projectile frame", last_tick, tick))
            last_tick = tick
        if previous > tick or not 0 <= t <= 1:
            raise ValueError(("invalid projectile blend", previous, tick, t))
        drawn = list(rows(frame[5], "drawn"))
        ids = [int(row[0]) for row in drawn]
        if sorted(ids) != sorted(bullets[tick]):
            raise ValueError(("native pool", tick, ids, list(bullets[tick])))
        if hud >= tick + 24 and drawn:
            stale.append((hud, tick, len(set(ids) - bullets[hud].keys())))
        if shot_loss and 590 <= hud < 690 and not drawn:
            cleared += 1
        if shot_loss and 690 <= tick <= 720 and drawn:
            restored += 1
        for key, kind, *position in drawn:
            end = bullets[tick][int(key)]
            start = bullets[previous].get(int(key), end)
            if start[0] != end[0]:
                start = end
            if int(kind) != end[0]:
                raise ValueError(("bullet type", tick, key, kind, end))
            for axis, value in enumerate(position, 1):
                expected = start[axis] + t * (end[axis] - start[axis])
                if not math.isclose(float(value), expected, abs_tol=4e-5, rel_tol=2e-6):
                    raise ValueError(("flight", tick, key, axis, value, expected))
            samples += 1
            interpolated += 0 < t < 1 and start != end
    print("projectile samples", samples, "interpolated", interpolated,
          "empty during loss", cleared, "recovered", restored, flush=True)
    if stale:
        raise ValueError(("stale shots (hud, shots, removed IDs)", stale[0], stale[-1]))
    if not interpolated or (shot_loss and (not cleared or not restored)):
        raise ValueError("missing projectile coverage")


def verify(logs, players):
    host = logs[0]
    roster = re.findall(r"post-load roster attempt=(\d+) identity=(\w+) slots=(\w+)", host)
    source = {(int(a), int(t), int(s)): list(map(float, values))
              for a, t, s, *values in rows(host, "source")}
    slots = {int(player): int(slot) for slot, player in re.findall(r"roster slot=(\d+) identity=(\d+)", host)}
    for player in range(players):
        positions = {tuple(state[:3]) for (_, _, slot), state in source.items() if slot == slots[player]}
        if len(positions) < 10:
            raise ValueError(("missing human movement", player))
    if f"host human shots mask={(1 << players) - 1:x} " not in host:
        raise ValueError("missing human fire")
    bullets = {int(t): {} for _, t, *_ in rows(host, "shots")}
    bullets[0] = {}
    for t, key, kind, *pos in rows(host, "bullet"):
        bullets[int(t)][int(key)] = (int(kind), *map(float, pos))
    effects = {serial: event for serial, *event in rows(host, "effect")}
    # Native collision callbacks precede the next two-step snapshot. Several
    # missiles can hit one victim before that snapshot records its final HP.
    hits = {}
    pending = {}
    for marker, data in re.findall(r"SIM (impact|source) ([^\r\n]+)", host):
        fields = data.split()
        if marker == "impact":
            slot, before, after = map(int, fields[2:5])
            if before > after:
                pending[slot] = after
        else:
            tick, slot = map(int, fields[1:3])
            if slot in pending:
                hp = pending.pop(slot)
                if int(fields[-2]) > hp:
                    raise ValueError(("impact HP", tick, slot, hp, fields))
                hits[tick, slot] = int(fields[-2])
    if not hits or not effects or len(roster) != 1:
        raise ValueError(("missing combat coverage", len(hits), len(effects), roster))
    for seat, log in enumerate(logs[1:], 1):
        views = verify_views(log, source, seat, roster)
        shown = {(int(t), int(slot)): int(fields[-2]) for _, t, slot, *fields in rows(log, "view")}
        end = max(t for t, _ in shown)
        player = int(re.search(r"SQUAD: connected player=(\d+)", log)[1]) if players == 4 else seat
        health = list(rows(log, "health"))
        if not health or len(health) != len(list(rows(log, "applied"))):
            raise ValueError(("missing health samples", player))
        for tick, slot, hp in health:
            if int(slot) != slots[player] or shown.get((int(tick), int(slot))) != int(hp):
                raise ValueError(("HUD health", player, tick, slot, hp))
        damage = sum(shown.get(key) == hp for key, hp in hits.items())
        if not damage or "SIM impact " in log:
            raise ValueError(("damage or local collision", seat, damage))
        seen = set()
        for serial, *event in rows(log, "effect"):
            if serial in seen or effects.get(serial) != event:
                raise ValueError(("duplicate or wrong world effect", seat, serial, event))
            seen.add(serial)
        missing = [key for key, event in effects.items() if int(event[0]) <= end - 16 and key not in seen]
        if missing:
            raise ValueError(("missing world effects", seat, missing[:5]))
        print(players, "players, seat", player, "views", views, "HUD", len(health), "damage samples", damage,
              "world effects", len(seen), flush=True)
        check_flights(log, bullets)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("disc", type=Path)
    parser.add_argument("--players", type=int, choices=(2, 4))
    parser.add_argument("--graphics", action="store_true", help="Use 30/60 FPS windows on desktop 2")
    args = parser.parse_args()
    for players in ([args.players] if args.players else (2, 4)):
        run(args.build.resolve(), args.disc.resolve(), players, args.graphics)
