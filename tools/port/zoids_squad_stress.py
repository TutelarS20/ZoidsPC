"""Measure B005 with 4–7 opponents. Standalone test, no campaign save or map edits."""
import argparse
import csv
from collections import Counter
from pathlib import Path
import re
from statistics import mean
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
from zoids_squad_smoke import ROOT, run


def timing(intervals):
    # First interval includes the intro. One update per battle loop iteration.
    samples = sorted(intervals[1:])
    return round(1e6 / mean(samples), 2), round(samples[int(.95 * len(samples))] / 1000, 2)


def packets(log, first, last):
    return {int(t): (int(active), int(count), digest)
            for t, active, count, digest in re.findall(r"LOADTEST shots (\d+) (-?\d+) (\d+) (\w+)", log)
            if first <= int(t) <= last}


def analyze(folder, enemies):
    logs = [(folder / f"{i}.log").read_text(errors="replace") for i in range(4)]
    for log in logs:
        assert f"loaded roster humans=4 cpu={enemies}" in log and "LobbyReturned" in log, folder
    for pattern in (r"post-load roster attempt=1 identity=(\w+ slots=\w+)",
                    r"result panel attempt=1 (outcome=.*?total=\d+)"):
        assert len({re.search(pattern, log)[1] for log in logs}) == 1, folder
    assert "host human shots mask=f " in logs[0], folder
    frames = [(int(t), int(us), int(mask), ids) for t, us, mask, ids in
              re.findall(r"LOADTEST host (\d+) (\d+) (\d+) ([1234x-]+)", logs[0])]
    first, last = frames[0][0], frames[-1][0]
    assert len(frames) == last - first + 1 and all(len(row[3]) == enemies for row in frames)
    sent = packets(logs[0], first, last)
    assert all(t in sent for t in range(first + first % 2, last + 1, 2))
    assert all(count == active for active, count, _ in sent.values()), folder
    active = [a for a, _, _ in sent.values()]
    omitted = sum(a - n for a, n, _ in sent.values())
    fps, p95 = timing([us for _, us, _, _ in frames])
    row = dict(enemies=enemies, ticks=len(frames), host_fps=fps, host_p95_ms=p95,
               snapshots=len(sent), peak=max(active), above_old_limit=sum(a > 30 for a in active),
               active=sum(active), omitted=omitted, packets_expected=3 * len(sent),
               missing=0, mismatches=0, skipped=0, display_errors=0)
    ids = [(int(all_ids), int(tx)) for t, all_ids, tx in
           re.findall(r"LOADTEST ids (\d+) (\d+) (\d+)", logs[0]) if first <= int(t) <= last]
    assert len(ids) == len(sent), folder
    row["unique"], row["transmitted"] = ids[-1]
    assert row["unique"] == row["transmitted"], folder
    for i, log in enumerate(logs[1:], 1):
        received = packets(log, first, last)
        row["missing"] += len(sent.keys() - received.keys())
        row["mismatches"] += sum(received[t][1:] != sent[t][1:] for t in sent.keys() & received.keys())
        display = [(int(t), int(us), int(n)) for t, us, n in
                   re.findall(r"LOADTEST display (\d+) (\d+) (\d+)", log) if first <= int(t) <= last]
        row["skipped"] += len(received.keys() - {t for t, _, _ in display})
        row["display_errors"] += sum(received[t][1] != n for t, _, n in display)
        row[f"client{i}_fps"], row[f"client{i}_p95_ms"] = timing([us for _, us, _ in display])
    # Only compare focus while all humans and all opponents are alive.
    intact = [(t, ids) for t, _, mask, ids in frames if mask == 15 and "x" not in ids]
    targets = [ids for _, ids in intact]
    assert targets, folder
    counts = Counter("".join(targets))
    # Count direct changes of lock, excluding initial acquisitions and deaths.
    switches = sum(a != b and "-" not in (a, b)
                   for (t, prev), (u, curr) in zip(intact, intact[1:]) if u == t + 1
                   for a, b in zip(prev, curr))
    row.update(full_frames=len(targets), untargeted=counts["-"],
               switches=switches, covered4=sum(set(ids) >= set("1234") for ids in targets),
               focus3=sum(max(ids.count(p) for p in "1234") >= 3 for ids in targets),
               focus_all=sum(ids == ids[0] * enemies and ids[0] != "-" for ids in targets))
    row.update({f"p{p}": counts[p] for p in "1234"})
    return row


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--analyze", type=Path, help="Analyze an existing run without launching games")
    parser.add_argument("--baseline", action="store_true", help="Include the original pair of opponents")
    args = parser.parse_args()
    scratch = ROOT.parent / "perf-scratch"
    scratch.mkdir(exist_ok=True)
    root = args.analyze or Path(tempfile.mkdtemp(prefix="stress4-", dir=scratch))
    rows = []
    for enemies in ([2] if args.baseline else []) + [4, 5, 6, 7]:
        folder = root / str(enemies)
        if not args.analyze:
            folder.mkdir()
            run(folder, enemies=enemies)
        rows.append(analyze(folder, enemies))
    writer = csv.DictWriter(sys.stdout, fieldnames=rows[0].keys(), lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    if any(r["missing"] or r["mismatches"] or r["display_errors"] for r in rows):
        raise SystemExit("Projectile replication failed. See CSV and logs.")


if __name__ == "__main__":
    main()
