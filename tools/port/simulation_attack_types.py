"""Type-level VS III attack probes in isolated Battle and Squad quick matches."""
import argparse
import re
import struct
from pathlib import Path

from simulation_battle import verify_views
from simulation_combat import check_flights, rows
from simulation_pause_loss import Relay, exercise


class EquipmentLoss(Relay):
    def forward(self):
        data, src = self.sock.recvfrom(4096)
        if src != self.host:
            self.join = src
            self.sock.sendto(data, self.host)
            return
        if data[5] == 50 and 524 <= struct.unpack_from("<I", data, 28)[0] < 536:
            self.events.add("trail gap")
            return
        if data[5] == self.FRAME and data[32] == 1:
            tick = struct.unpack_from("<I", data, 28)[0]
            if tick == 410:
                self.pending[tick] = data
                return
            if tick == 412 and 410 in self.pending:
                self.sock.sendto(data, self.join)
                self.sock.sendto(self.pending.pop(410), self.join)
                self.events.add("reorder")
                return
            if tick == 458:
                self.sock.sendto(data, self.join)
                self.events.add("duplicate")
            if 650 <= tick < 662:
                self.events.add("loss")
                return
        self.sock.sendto(data, self.join)


def run(build, disc, players, profile):
    def controls(i):
        if profile == 6:
            return "A@480+50,Z@700+170" if not i else "X@334+5,A@478+70,Y@600+4,A@650+80"
        if profile >= 3:
            return "X@334+4,X@390+4,A@478+80,Y@600+4,A@650+95,Z@783+130"
        if not i:
            return "A@348+60,X@348+60,Z@630+150,A@820+60"
        return "X@340+4,X@395+4,A@490+60,Y@600+4,A@650+65,Z@850+65"

    def finished(logs, peers, links):
        return all(re.search(rb"SIM applied 1 (?:9[6-9]\d|1\d{3}) ", log) for log in logs[1:])

    logs, links = exercise(build, disc, False, players, controls, lambda s, h, p, _: EquipmentLoss(s, h, p),
                           finished, prefix=f"types{players}", trace=4 if profile == 6 else 3,
                           debug_options=f",weapon_probe={profile},no_ai=1")
    for link in links:
        if link.events != {"loss", "duplicate", "reorder", "trail gap"}:
            raise ValueError(link.events)
    verify([log.decode(errors="replace") for log in logs], players, profile)


def damage_frames(host):
    # Several hitboxes can hit one target before the next two-tick snapshot.
    pending = {}
    frames = {}
    for marker, data in re.findall(r"SIM (contact|impact|source) ([^\r\n]+)", host):
        fields = data.split()
        if marker == "source":
            _, tick, slot = map(int, fields[:3])
            if slot in pending:
                hp, routes = pending.pop(slot)
                if int(fields[-2]) != hp:
                    raise ValueError(("damage snapshot", tick, slot, hp, fields[-2]))
                frames[tick, slot] = hp, routes
            continue
        route = fields[0] if marker == "contact" else "projectile"
        start = 1 if marker == "contact" else 2
        slot, before, after = map(int, fields[start:start + 3])
        if after < before:
            routes = pending.setdefault(slot, (before, set()))[1]
            routes.add(route)
            pending[slot] = after, routes
    return frames


def verify_defense(host, guests):
    aerial = [r for r in rows(host, "aerial") if float(r[2]) > float(r[3]) and int(r[4]) > int(r[5])]
    intercepts = list(rows(host, "intercept"))
    shields = [tuple(map(int, r)) for r in rows(host, "shield")]
    if not aerial or len(intercepts) < 2 or len(shields) < 2:
        raise ValueError(("missing defense", aerial, intercepts, shields))
    if len({r[1] for r in shields}) != 2 or len(shields) != 2:
        raise ValueError(("duplicate shield debit", shields))
    hp = {int(i): int(values[-2]) for _, t, i, *values in rows(host, "source") if t == "750"}
    for slot, index, before, after, health in shields:
        if before - after != 200 or health != hp[slot]:
            raise ValueError(("shield failed", slot, before, after, health, hp[slot]))
    control = [(int(t), int(values[-2])) for _, t, i, *values in rows(host, "source")
               if i == "0" and 750 <= int(t) <= 950]
    if any(value != hp[0] for t, value in control if t < 905) or control[-1][1] >= hp[0]:
        raise ValueError(("guarded vs unguarded HP", hp[0], control[-1]))
    phases = {(int(t), int(key)): (int(hit), int(clip)) for t, key, hit, clip in rows(host, "phase")}
    trails = {(int(t), int(key), int(j)): tuple(map(float, xyz))
              for t, key, j, *xyz in rows(host, "trail")}
    # Identify both sides of each crossing by generation, not just pool slot.
    required = set()
    for left, right, *_ in intercepts:
        for slot in (int(left), int(right)):
            flights = {key for (_, key), (hit, _) in phases.items() if key & 255 == slot and not hit}
            impacts = {key for (_, key), (hit, clip) in phases.items() if key & 255 == slot and hit and clip == 1}
            if not flights & impacts:
                raise ValueError(("interception without a flight", slot))
            required.update(flights & impacts)
    shield_ids = {r[1] for r in shields}
    required.update(key for (_, key), (hit, _) in phases.items() if hit and key & 255 in shield_ids)
    if not shield_ids <= {key & 255 for key in required}:
        raise ValueError("missing shield impact")
    effects = {r[0]: r[1:] for r in rows(host, "effect")}
    points = {}
    for t, key, j in trails:
        points.setdefault(t, set()).add((key, j))
    print("air", aerial, "intercepts", intercepts, "shield", shields)
    for seat, log in enumerate(guests, 1):
        if re.search(r"SIM (aerial|intercept|shield) ", log):
            raise ValueError(("guest ran collision", seat))
        seen = set()
        for serial, *payload in rows(log, "effect"):
            if serial in seen or effects.get(serial) != payload:
                raise ValueError(("duplicate or divergent effect", seat, serial))
            seen.add(serial)
        if any(int(payload[0]) < 940 and serial not in seen for serial, payload in effects.items()):
            raise ValueError(("missing effect", seat))
        hits = set()
        count = recovered = 0
        missing = set()
        worst = 0
        for marker, line in re.findall(r"SIM (sample|phase|trail) ([^\r\n]+)", log):
            fields = line.split()
            if marker == "sample":
                if missing:
                    raise ValueError(("missing trail points", seat, tick, len(missing)))
                tick, previous = map(int, fields[:2])
                missing = points.get(tick, set()).copy()
                blend = float(fields[2])
                if 524 <= tick < 536:
                    raise ValueError(("unexpected shot in gap", tick))
                continue
            t, key, j = map(int, fields[:3])
            if t != tick:
                raise ValueError(("stale trace", tick, line))
            if marker == "phase":
                expected = phases[t, key]
                if blend < 1:
                    expected = phases.get((previous, key), expected)
                if expected != (j, int(fields[3])):
                    raise ValueError(("projectile phase", seat, line, expected))
                if j and int(fields[3]) == 1:
                    hits.add(key)
                continue
            missing.remove((key, j))
            end = trails[t, key, j]
            start = trails.get((previous, key, j), end)
            for a, b, actual in zip(start, end, map(float, fields[3:])):
                error = abs(actual - (a + blend * (b - a)))
                if not error <= .0081:
                    raise ValueError(("trail drift", seat, line, start, end, blend, error))
                worst = max(worst, error)
            count += 1
            recovered += 536 <= tick <= 550 and j > 0
        if missing or required - hits or not recovered:
            raise ValueError(("missing hit or recovery", seat, required - hits, recovered))
        print("seat", seat, "trail points", count, "max error", worst, "after loss", recovered)


def verify(logs, players, profile):
    host = logs[0]
    if profile == 6:
        verify_defense(host, logs[1:])
    roster = re.findall(r"post-load roster attempt=(\d+) identity=(\w+) slots=(\w+)", host)
    source = {(int(a), int(t), int(i)): list(map(float, state))
              for a, t, i, *state in rows(host, "source")}
    actions = {(t, i): fields for t, i, *fields in (list(map(int, r)) for r in rows(host, "action"))}
    mounts = {tuple(r[:3]): r[3:] for r in rows(host, "mount")}
    launches = {int(kind) for kind, hit, bullet in rows(host, "launch")}
    options = {v[3] for v in actions.values() if v[4] and v[8] > 0}
    # A one-shot mine can consume the entire gauge between two snapshots.
    if 4 in launches and any(v[3] == 5 for v in actions.values()):
        options.add(5)
    contacts = [r for r in rows(host, "contact") if int(r[-1]) < int(r[-2])]
    if "SIM ai disabled" not in host or len(roster) != 1 or not contacts:
        raise ValueError(("missing disabled AI, roster or melee damage", roster, contacts))
    needed = {1: {3, 4}, 2: set(), 3: {0, 1}, 4: {2, 5}, 5: {6}, 6: {0, 1}}[profile]
    expected = {1: {4, 5}, 2: {1, 3}, 3: {2, 6}, 4: set(), 5: set(), 6: {1}}[profile]
    if players == 4 and profile <= 2:
        needed, expected = {3, 4}, {1, 3, 4, 5}
    if not needed <= launches or not expected <= options:
        raise ValueError(("coverage", launches, options, needed, expected))
    if profile <= 2 and not any(v[2] == 19 and 77 <= v[1] <= 80 for v in actions.values()):
        raise ValueError("EX did not activate")
    if profile <= 2 and not any(r[0] == "mount" for r in contacts):
        raise ValueError("missing mounted contact damage")
    if 3 in expected and not any(v[6] == 2 for v in actions.values()):
        raise ValueError("cloak never reached invisibility")
    print("kinds", sorted(launches), "options", sorted(options), "contacts", len(contacts))
    bullets = {int(t): {} for _, t, *_ in rows(host, "shots")}
    bullets[0] = {}
    for t, key, kind, *pos in rows(host, "bullet"):
        bullets[int(t)][int(key)] = (int(kind), *map(float, pos))
    hits = damage_frames(host)
    expected_hits = set().union(*(routes for hp, routes in hits.values()))
    if "melee" not in expected_hits:
        raise ValueError(("missing damage", expected_hits))
    for seat, log in enumerate(logs[1:], 1):
        check_flights(log, bullets, shot_loss=False)
        views = verify_views(log, source, seat, roster)
        damage = set()
        for _, tick, slot, *values in rows(log, "view"):
            hit = hits.get((int(tick), int(slot)))
            if hit and int(values[-2]) == hit[0]:
                damage.update(hit[1])
        if damage != expected_hits:
            raise ValueError((seat, "missing damage routes", expected_hits - damage))
        if re.search(r"SIM (launch|contact|impact) ", log):
            raise ValueError(("guest simulated combat", seat))
        for marker, applied in (("pose", "pose"), ("hud", "applied"), ("shots", "shots")):
            sent = {tuple(r) for r in rows(host, marker)}
            received = {tuple(r) for r in rows(log, applied)}
            if len(received) < 300 or received - sent:
                raise ValueError((seat, applied, len(received), next(iter(received - sent), None)))
        # A body can be interpolated from the previous pose while the independent
        # equipment block is newer or still in transit. Compare each source tick.
        motion = {}
        last = samples = firing = 0
        for key, line in re.findall(r"SIM (motion|action) ([^\r\n]+)", log):
            a, b, *state = map(int, line.split())
            if key == "motion":
                motion[a] = b
                if actions[b, a][:2] != state:
                    raise ValueError((seat, key, line, actions[b, a]))
                continue
            body = actions[motion[b], b]
            ref = body[:2] + actions[a, b][2:-1] + body[-1:]
            if last > a or a == 410 or 650 <= a < 662 or state != ref:
                raise ValueError((seat, key, last, line, ref))
            last = a
        for r in rows(log, "mount"):
            want = mounts[tuple(r[:3])]
            if want[:2] != r[3:5] or abs(float(want[2]) - float(r[5])) > .032:
                raise ValueError((seat, "mount", r, want))
            samples += 1
            firing += r[4] == "2"
        if last < 950 or not firing:
            raise ValueError((seat, last, firing))
        print(players, profile, seat, "views", views, "mounts", samples, "firing", firing)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("disc", type=Path)
    parser.add_argument("--players", type=int, choices=(2, 4), required=True)
    parser.add_argument("--profile", type=int, choices=range(1, 7), required=True,
                        help="1 smoke/mines, 2 shield/cloak, 3 booster/flight, "
                             "4 flame/bomb, 5 electromagnetic area, 6 interception/shield/air/trails")
    args = parser.parse_args()
    run(args.build.resolve(), args.disc.resolve(), args.players, args.profile)
