"""Check the authoritative pad across an input-only outage in ZOIDS BATTLE."""
import re

DROP_TICKS = 90
TIMEOUT_TICKS = 24
NEUTRAL = (0,) * 7
HOST_PAD_PREFIX = "ZOIDS BATTLE: host pad "
HOST_PAD = re.compile(rf"{HOST_PAD_PREFIX}tick=(\d+) seq=(\d+) pad=(-?\d+(?:,-?\d+){{6}})")


def check_remote_pad(host, join):
    events = [m.groups() for line in join
              if (m := re.fullmatch(r"ZOIDS BATTLE: join pad (cut|resume) seq=(\d+)", line))]
    if [event for event, _ in events] != ["cut", "resume"]:
        raise RuntimeError(f"Join did not cut and resume input once: {events}")
    cut, resume = (int(seq) for _, seq in events)
    if resume - cut != DROP_TICKS:
        raise RuntimeError(f"Wrong duration of Join input cut: {cut}..{resume}")

    samples = [(int(m[1]), int(m[2]), tuple(map(int, m[3].split(","))))
               for line in host if (m := HOST_PAD.fullmatch(line))]
    if any(cut <= seq < resume for _, seq, _ in samples):
        raise RuntimeError("Host applied a Join sample from inside the cut")
    recovery = next((i for i, (_, seq, _) in enumerate(samples) if seq >= resume), None)
    if not recovery or not samples[recovery - 1][1]:
        raise RuntimeError("Host did not receive Join samples before and after the cut")

    last_seq = samples[recovery - 1][1]
    first = next(i for i, (_, seq, _) in enumerate(samples) if seq == last_seq)
    tick, _, held = samples[first]
    if not (held[0] & 0x100 and held[2] > 0):
        raise RuntimeError(f"Join was not holding fire and movement before the cut: {held}")
    for elapsed, sample in enumerate(samples[first:recovery]):
        expected = held if elapsed < TIMEOUT_TICKS else NEUTRAL
        if sample != (tick + elapsed, last_seq, expected):
            raise RuntimeError(f"Unexpected host pad {elapsed} ticks after last sample: {sample}")
    recovered_tick, recovered_seq, recovered = samples[recovery]
    if (recovered_tick != tick + recovery - first or recovered_tick <= tick + TIMEOUT_TICKS
            or recovered != held):
        raise RuntimeError(f"Host did not restore the held pad on its first new sample: {samples[recovery]}")
    print(f"ZOIDS PAD TIMEOUT PASS: Join cut seq={cut}..{resume - 1}; "
          f"host last seq={last_seq} tick={tick}, neutral at tick={tick + TIMEOUT_TICKS}, "
          f"restored seq={recovered_seq} tick={recovered_tick}", flush=True)
