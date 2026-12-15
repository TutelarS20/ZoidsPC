"""Read-only audit of the VS III M071 and V000 dash fixtures.

Usage: python tools/port/audit_vs3_dash.py <disc files> <converted data-vs3> [--trace game.log]
"""

import argparse
from pathlib import Path
import re
from struct import unpack_from


ANIMATIONS = (8, *range(25, 41))
PARAMETERS = (0x04, 0x98, 0xA0, 0xA4, 0xC4, 0xC8, 0xCC, 0xD0,
              0xF4, 0xF8, 0xFC, 0x100, 0x314, 0x338, 0x33C)
AI_WORDS = (0x28, *range(0x2E, 0x38, 2), *range(0x3A, 0x46, 2),
            *range(0x48, 0x64, 2), *range(0x66, 0x8E, 2),
            *range(0xA2, 0xCA, 2), 0xCC, 0xD0, 0xD6, 0xD8, 0xDA,
            0xDE, 0xE0, 0xE4, 0xE8, 0xEA, 0xEC, 0xF0)


def scalar(data, endian, fmt, offset):
    return unpack_from(endian + fmt, data, offset)[0]


def animations(data, endian):
    """Read the AObj descriptors on the root of each VS III action animation."""
    header = unpack_from(endian + "8I", data)
    _, section_size, relocations, publics, externs, *_ = header
    table_offset = 32 + section_size + 4 * relocations
    strings = table_offset + 8 * (publics + externs)
    scene = None
    for index in range(publics):
        offset, name = unpack_from(endian + "II", data, table_offset + 8 * index)
        if data.startswith(b"scene_data\0", strings + name):
            scene = offset
            break
    if scene is None:
        raise ValueError("animation archive has no scene_data")

    width, kind = (4, "I") if endian == ">" else (8, "Q")

    def pointer(offset):
        return scalar(data, endian, kind, 32 + offset)

    model = pointer(pointer(scene))
    joint_table = pointer(model + width)
    result = []
    for index in ANIMATIONS:
        wrapper = pointer(joint_table + width * index)
        descriptor = pointer(pointer(wrapper) + 2 * width)
        flags, end_frame = unpack_from(endian + "If", data, 32 + descriptor)
        result.append((index, f"{flags:#010x}", end_frame))
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("disc", type=Path)
    parser.add_argument("converted", type=Path)
    parser.add_argument("--trace", action="append", type=Path, default=[],
                        help="compare ZOIDS_DASH_LOG=1 output to disc values")
    args = parser.parse_args()
    failures = 0

    def files(name):
        return (args.disc / name).read_bytes(), (args.converted / name).read_bytes()

    def check(label, raw, converted):
        nonlocal failures
        equal = raw == converted
        failures += not equal
        print(f"{label}: {raw!r} / {converted!r}" + ("" if equal else "  MISMATCH"))

    def fields(name, offsets, fmt):
        big, little = files(name)
        for offset in offsets:
            check(f"{name}+{offset:#06x}", scalar(big, ">", fmt, offset),
                  scalar(little, "<", fmt, offset))

    raw, converted = files("etc/n_Zoid.dat")
    expected = {}
    clips = {}
    motion = {}
    for model, stem in ((171, "a48"), (231, "b05")):
        base = model * 0x7FC
        # Signed 16-bit parallel arrays in VS III's zdAnimEffect, not a BL struct.
        for anim in ANIMATIONS:
            offsets = [base + start + 2 * anim for start in (0xEE, 0x24C, 0x3AA, 0x508)]
            motion[model, anim] = tuple(scalar(raw, ">", "h", i) for i in offsets)
            check(f"n_Zoid[{model}] anim {anim} (se, volume, effect, mount)", motion[model, anim],
                  tuple(scalar(converted, "<", "h", i) for i in offsets))
        param = f"zoid/IDP/zoid_{model:03d}.prm"
        fields(param, PARAMETERS, "i")
        param_raw, _ = files(param)
        pa_raw, pa_pc = files(f"zoid/mdp/{stem}.p_a")
        check(f"{stem}.p_a 0x70A..0x751 (bytes)", pa_raw[0x70A:].hex(), pa_pc[0x70A:].hex())
        expected[model] = {
            f"prm_{offset:x}": scalar(param_raw, ">", "i", offset)
            for offset in (0xD0, 0xF8, 0xFC, 0x314)
        }
        expected[model]["pa_70c"] = pa_raw[0x70C]
        anim_raw, anim_pc = files(f"zoid/{stem}_b.dat")
        for gc, pc in zip(animations(anim_raw, ">"), animations(anim_pc, "<"), strict=True):
            check(f"{stem}_b.dat anim {gc[0]} (flags, end frame)", gc[1:], pc[1:])
            clips[model, gc[0]] = gc[2]

    for map_id in ("M071", "M072", "M073", "V000"):
        name = f"menu/map_info_dat/{map_id}.mg"
        fields(name, (0x2AA4, 0x2AA8, 0x2AD4, 0x322C, 0x3230, 0x3234,
                      0x3248, 0x324C, 0x3250, 0x3254), "i")
        fields(name, range(0x307C, 0x3092, 2), "h")
        big, little = files(name)
        check(f"{name}+0x321C (bytes)", big[0x321C:0x322C].hex(),
              little[0x321C:0x322C].hex())

    # These two AI banks were opened in the fixtures. A bank can contain more
    # than one record. The human controller never uses these values for launch.
    for ai_id in (0, 215):
        name = f"etc/ai/ai_{ai_id:04d}.dat"
        big, little = files(name)
        if len(big) != len(little) or len(big) % 0x160:
            raise ValueError(f"{name}: invalid VS III AI record size")
        for base in range(0, len(big), 0x160):
            check(f"{name} record {base // 0x160} (s16 words)",
                  tuple(scalar(big, ">", "h", base + i) for i in AI_WORDS),
                  tuple(scalar(little, "<", "h", base + i) for i in AI_WORDS))

    for trace in args.trace:
        rows = 0
        differences = set()
        for line in trace.read_text(errors="replace").splitlines():
            if not line.startswith("dash-input vs3 "):
                continue
            row = dict(re.findall(r"(\w+)=([^\s]+)", line))
            model, anim = int(row["type"]), int(row["anim"])
            if model not in expected or (model, anim) not in clips:
                continue
            rows += 1
            reference = dict(expected[model], end=clips[model, anim], rate=1.0)
            reference.update(zip(("se", "vol", "effect", "mount"), motion[model, anim]))
            for field, target in reference.items():
                if float(row[field]) != target:
                    differences.add((model, anim, field, target, row[field]))
        for model, anim, field, target, actual in sorted(differences):
            check(f"{trace} model {model} anim {anim} runtime {field}", target, actual)
        print(f"{trace}: {rows} matching-model step animation rows, "
              f"{len(differences)} distinct runtime mismatches")
        if not rows:
            failures += 1

    print(f"{failures} mismatches")
    return bool(failures)


if __name__ == "__main__":
    raise SystemExit(main())
