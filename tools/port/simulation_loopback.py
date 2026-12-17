"""Run a real classic VS rematch through an impaired localhost UDP relay."""
import argparse
import heapq
import os
from pathlib import Path
import random
import re
import select
import socket
import subprocess
import tempfile
import time

TRACE = re.compile(rb"SIM (host|replica) round=(\d+) tick=(\d+) ack=(\d+) state=(\w+) timer=(-?\d+) win=(\d+)")


def read_trace(path, expected):
    result = {}
    last = {}
    for role, rnd, tick, ack, digest, timer, win in TRACE.findall(path.read_bytes()):
        key = int(rnd), int(tick)
        previous_tick, previous_ack = last.get(rnd, (0, 0))
        if role != expected or int(tick) <= previous_tick or not int(ack) or int(ack) < previous_ack:
            raise ValueError((path, key, role, ack))
        last[rnd] = int(tick), int(ack)
        result[key] = digest, int(ack), int(timer), int(win)
    return result


def private_mib(proc):
    if os.name != "nt":
        return None
    import ctypes as c
    # Windows PROCESS_MEMORY_COUNTERS_EX: two DWORDs and nine SIZE_T values.
    class Counters(c.Structure):
        _fields_ = [("size", c.c_uint32), ("faults", c.c_uint32), ("values", c.c_size_t * 9)]
    counters = Counters()
    counters.size = c.sizeof(counters)
    if c.windll.psapi.GetProcessMemoryInfo(c.c_void_p(int(proc._handle)), c.byref(counters), counters.size):
        return round(counters.values[8] / 1048576, 1)
    return None


def run(build, disc, rtt, loss, jitter, disconnect, rounds=1):
    if rounds < 1 or min(rtt, jitter, loss) < 0 or loss >= 100:
        raise ValueError("invalid network profile or round count")
    out = Path(tempfile.mkdtemp(dir=build, prefix="sim-"))
    print(out, rtt, loss, jitter, flush=True)
    rng = random.Random(177)
    procs = []
    logs = [out / "host.log", out / "join.log"]
    with socket.socket(type=socket.SOCK_DGRAM) as relay:
        relay.bind(("127.0.0.1", 0))
        with socket.socket(type=socket.SOCK_DGRAM) as probe:
            probe.bind(("127.0.0.1", 0))
            host = probe.getsockname()
        client = None
        queue = []
        sent = dropped = 0
        try:
            for i, role in enumerate((["--host"], ["--join", "127.0.0.1"])):
                port = relay.getsockname()[1] if i else host[1]
                with logs[i].open("wb") as log:
                    procs.append(subprocess.Popen([
                        build / "zoids_bl.exe", "--game", "vs3", "--disc", disc,
                        "--save", out / str(i), "--config", out / f"{i}.ini", "--mute", "--headless",
                        "--dbg", "enemy_near=120,battle_time=6,sim_trace=1",
                        "--input", "A@350+25/30,Y@540+2/240" if i else "", *role],
                        cwd=build, stdout=log, stderr=subprocess.STDOUT,
                        env=dict(os.environ, ZOIDS_LAN_PORT=str(port))))
            start = time.monotonic()
            deadline = start + 45 + 40 * rounds
            offset = current = 0
            pending = b""
            check = 0
            while time.monotonic() < deadline:
                now = time.monotonic()
                if now >= check:
                    check = now + .25
                    if any(p.poll() is not None for p in procs):
                        raise RuntimeError([p.poll() for p in procs])
                    with logs[1].open("rb") as reader:
                        reader.seek(offset)
                        lines = (pending + reader.read()).split(b"\n")
                        pending = lines.pop()
                        offset = reader.tell()
                    for line in lines:
                        sample = TRACE.search(line)
                        if sample and int(sample[2]) > current:
                            current = int(sample[2])
                            print("round", current, "elapsed", round(now-start, 2),
                                  "private MiB", [private_mib(p) for p in procs], flush=True)
                    if current > rounds:
                        break
                while queue and queue[0][0] <= now:
                    _, _, data, target = heapq.heappop(queue)
                    relay.sendto(data, target)
                timeout = min(.01, max(0, queue[0][0] - now)) if queue else .01
                if not select.select([relay], [], [], timeout)[0]:
                    continue
                data, source = relay.recvfrom(2048)
                if source != host:
                    if client and client != source:
                        continue
                    client = source
                target = client if source == host else host
                if rng.random() < loss / 100:
                    dropped += 1
                    continue
                delay = max(0, rtt / 2 + rng.uniform(-jitter, jitter))
                sent += 1
                heapq.heappush(queue, (time.monotonic() + delay / 1000, sent, data, target))
            else:
                raise TimeoutError(out)
            if disconnect:
                gone = 0 if disconnect == "host" else 1
                procs[gone].terminate()
                if (procs[1-gone].wait(timeout=25) != 1 or
                        b"LAN: peer timed out" not in logs[1-gone].read_bytes()):
                    raise RuntimeError("missing disconnect")
        finally:
            for p in procs:
                if p.poll() is None:
                    p.terminate()
                p.wait()
    authority = read_trace(logs[0], b"host")
    replica = read_trace(logs[1], b"replica")
    for key, state in replica.items():
        if authority.get(key) != state:
            raise ValueError((key, authority.get(key), state))
    decided = {r for (r, _), (_, _, _, win) in replica.items() if win}
    missing = set(range(1, rounds + 1)) - decided
    if missing:
        raise ValueError(("no authoritative winner", missing))
    print("matched", len(replica), "snapshots, dropped", dropped, flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("build", type=Path)
    parser.add_argument("disc", type=Path)
    parser.add_argument("--rtt", type=int, default=0)
    parser.add_argument("--loss", type=float, default=0)
    parser.add_argument("--jitter", type=float, default=0)
    parser.add_argument("--disconnect", nargs="?", const="join", choices=("host", "join"))
    parser.add_argument("--rounds", type=int, default=1)
    args = parser.parse_args()
    run(args.build.resolve(), args.disc.resolve(), args.rtt, args.loss, args.jitter, args.disconnect, args.rounds)
