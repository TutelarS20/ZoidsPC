#!/usr/bin/env python3
"""Read-only dumper for Battle Legends (VS III family) memory-card saves."""

from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path

RECORD_SIZE = 0x1A90
VS3_RECORD_SIZE = 0x1CB0
BLOCK_SIZE = 0x2000
CARD_SIZE = 0x14000
SIGNATURE = b"Tears"


def signed(value: int, bits: int) -> int:
    sign = 1 << (bits - 1)
    return (value ^ sign) - sign


def i16(data: bytes, offset: int) -> int:
    return struct.unpack_from("<h", data, offset)[0]


def i32(data: bytes, offset: int) -> int:
    return struct.unpack_from("<i", data, offset)[0]


def validate(data: bytes) -> tuple[bool, list[str]]:
    problems: list[str] = []
    if len(data) not in (RECORD_SIZE, VS3_RECORD_SIZE):
        return False, [f"tamaño de registro {len(data):#x}, esperado {RECORD_SIZE:#x} o {VS3_RECORD_SIZE:#x}"]
    sig_offset = len(data) - 5
    if data[sig_offset:sig_offset + 5] != SIGNATURE:
        problems.append(f"firma {data[sig_offset:sig_offset + 5]!r}, esperada {SIGNATURE!r}")
    checksum = sum(data[:-10]) & 0xFF
    stored = data[-6]
    if checksum != stored:
        problems.append(f"checksum incorrecto: almacenado 0x{stored:02X}, calculado 0x{checksum:02X}")
    if i32(data, 0) not in (0, 1):
        problems.append(f"has_data fuera de rango: {i32(data, 0)}")
    return not problems, problems


def parse_record(data: bytes) -> dict:
    # BL's compact layout offsets are documented by save_rec_from_bl(); full
    # VS III records retain the superset offsets in include/game_save.h.
    full = len(data) == VS3_RECORD_SIZE
    off = (lambda bl, vs3: vs3 if full else bl)
    zoids = [i16(data, 4 + 2 * n) for n in range(30)]
    parts = [i16(data, 0x42 + 2 * n) for n in range(450)]
    per_zoid_parts = [
        [i16(data, 0xB0E + 2 * (n * 28 + p)) for p in range(28)]
        for n in range(30)
    ]
    pilots_off = off(0x181F, 0x1A11)
    pilot_got_off = off(0x1610, 0x1610)
    flags_off = off(0x1A2C, 0x1C4E)
    pilots = [signed(data[pilots_off + n], 8) for n in range(71 if not full else 120)]
    pilot_got = [signed(data[pilot_got_off + n], 8) for n in range(71 if not full else 120)]
    flags = [signed(data[flags_off + n], 8) for n in range(50)]
    stage = signed(data[off(0x1A68, 0x1C88)], 8)
    next_stage = signed(data[off(0x1A6A, 0x1C8A)], 8)
    result = {
        "has_data": i32(data, 0),
        "owned_count": data[0x40],
        "zoids": zoids,
        "parts": parts,
        "zoid_parts": per_zoid_parts,
        "part_count": i16(data, 0x3C6),
        "pilot_count": signed(data[off(0x1866, 0x1A89)], 8),
        "pilots": pilots,
        "pilot_got": pilot_got,
        "money": i32(data, off(0x1A60, 0x1C80)),
        "map": i16(data, off(0x1A64, 0x1C84)),
        "stage": stage,
        "next_stage": next_stage,
        "country": data[off(0x1A6E, 0x1C8E)],
        "flags": flags,
        "zoid_list_count": signed(data[off(0x1786, 0x18E2)], 8),
        "zoid_list": [i16(data, off(0x165A, 0x168A) + 2 * n) for n in range(150)],
        "zoid_got": [signed(data[off(0x1787, 0x18E3) + n], 8) for n in range(150)],
        "checksum": data[-6],
        "year": i16(data, off(0x1A72, 0x1C92)),
        "month": signed(data[off(0x1A74, 0x1C94)], 8),
        "day": signed(data[off(0x1A75, 0x1C95)], 8),
        "size": len(data),
    }
    return result


def check_ranges(record: dict) -> list[str]:
    issues: list[str] = []
    z = record["zoids"]
    actual_z = [v for v in z if v != -1]
    if record["owned_count"] != len(actual_z):
        issues.append(f"owned_zoid_count={record['owned_count']} pero hay {len(actual_z)} IDs")
    for slot, value in enumerate(z):
        if value != -1 and not 0 <= value < 300:
            issues.append(f"zoid slot {slot}: ID {value} fuera de 0..299")
    actual_parts = [v for v in record["parts"] if v != -1]
    if record["part_count"] != len(actual_parts):
        issues.append(f"owned_part_count={record['part_count']} pero hay {len(actual_parts)} IDs")
    for slot, value in enumerate(record["parts"]):
        if value != -1 and not 0 <= value < 450:
            issues.append(f"pieza slot {slot}: ID {value} fuera de 0..449")
    pilots = record["pilots"]
    actual_pilots = [v for v in pilots if v != -1]
    if record["pilot_count"] != len(actual_pilots):
        issues.append(f"person_count={record['pilot_count']} pero hay {len(actual_pilots)} IDs")
    pilot_max = 120 if record["size"] == VS3_RECORD_SIZE else 71
    for slot, value in enumerate(pilots):
        if value != -1 and not 0 <= value < pilot_max:
            issues.append(f"piloto slot {slot}: ID {value} fuera de 0..{pilot_max - 1}")
    for label, count, maximum in (
        ("money", record["money"], 99999999),
        ("stage", record["stage"], 59),
        ("next_stage", record["next_stage"], 59),
        ("country", record["country"], 2),
        ("zoid_list_count", record["zoid_list_count"], 150),
        ("pilot_count", record["pilot_count"], pilot_max),
        ("part_count", record["part_count"], 450),
    ):
        if count < 0 or count > maximum:
            issues.append(f"{label}={count} fuera de 0..{maximum}")
    for slot, values in enumerate(record["zoid_parts"]):
        for pos, value in enumerate(values):
            if value != -1 and not 0 <= value < 450:
                issues.append(f"zoid {slot}, pieza montada {pos}: ID {value} fuera de 0..449")
    return issues


def summarize(data: bytes, slot: int) -> str:
    ok, validation = validate(data)
    r = parse_record(data)
    if r["has_data"] == 0:
        lines = [
            f"### Slot {slot} (offset archivo 0x{slot * BLOCK_SIZE:05X})",
            f"- Registro firmado; checksum {'OK' if ok else 'INVÁLIDO'}; `has_data=0` (slot vacío, el contenido restante no se interpreta).",
        ]
        lines.extend(f"- **MARCAR:** {problem}" for problem in validation)
        return "\n".join(lines)
    issues = validation + check_ranges(r)
    owned_zoids = [(i, v, r["zoid_parts"][i]) for i, v in enumerate(r["zoids"]) if v != -1]
    owned_parts = [(i, v) for i, v in enumerate(r["parts"]) if v != -1]
    pilots = [(i, v, r["pilot_got"][v] if 0 <= v < 71 else None) for i, v in enumerate(r["pilots"]) if v != -1]
    completed = [i for i in range(150) if r["zoid_got"][i] == 1]
    checksum_calc = sum(data[:-10]) & 255
    out = [
        f"### Slot {slot} (offset archivo 0x{slot * BLOCK_SIZE:05X})",
        f"- Cabecera: {'válida' if ok else 'INVÁLIDA'}; has_data={r['has_data']}; firma={data[-5:]!r}; registro {r['size']:#x} bytes.",
        f"- Checksum: almacenado `0x{r['checksum']:02X}`, calculado `0x{checksum_calc:02X}` — {'OK' if data[-6] == checksum_calc else 'ERROR'}.",
        f"- Dinero: {r['money']:,}; etapa {r['stage']}, mapa {r['map']}, siguiente etapa {r['next_stage']}, país {r['country']}.",
        f"- Zoids: {r['owned_count']} declarados; IDs por slot: " + (", ".join(f"{s}:{v}" for s, v, _ in owned_zoids) or "ninguno"),
        f"- Piezas: {r['part_count']} declaradas; inventario ID@slot: " + (", ".join(f"{v}@{s}" for s, v in owned_parts) or "ninguna"),
        "- Piezas montadas (slot Zoid: IDs): " + ("; ".join(f"{s}: " + ",".join(str(p) for p in ps if p != -1) for s, _, ps in owned_zoids if any(p != -1 for p in ps)) or "ninguna"),
        f"- Pilotos: {r['pilot_count']} declarados; ID@slot (person_got): " + (", ".join(f"{v}@{s} (got={got})" for s, v, got in pilots) or "ninguno"),
        f"- Progreso: {len(completed)}/150 entradas zoid_got activas; flags de sistema no nulos: " + (", ".join(f"{i}={v}" for i, v in enumerate(r["flags"]) if v) or "ninguno"),
        "- Misiones completadas: no se asigna una lista de misiones a `system_flags` en el layout; se muestran los flags en bruto arriba y `zoid_got` como desbloqueos, no como equivalencia garantizada a misiones.",
        f"- Fecha guardada: {r['year']:04d}-{r['month']:02d}-{r['day']:02d}.",
        "- Inconsistencias/rangos: " + ("ninguna detectada" if not issues else ""),
    ]
    if issues:
        out.extend(f"  - **MARCAR:** {issue}" for issue in issues)
    return "\n".join(out)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("save", type=Path, help="copia del archivo de memory card")
    args = parser.parse_args()
    raw = args.save.read_bytes()
    print(f"Archivo: {args.save} ({len(raw)} bytes / 0x{len(raw):X})")
    if len(raw) != CARD_SIZE:
        print(f"AVISO: tamaño habitual esperado {CARD_SIZE} bytes (0x{CARD_SIZE:X}).")
    found = 0
    # Campaign save slots reside in sectors 2..5; records occupy the first 0x1A90 bytes.
    for start in range(0, len(raw) - RECORD_SIZE + 1, BLOCK_SIZE):
        record_size = VS3_RECORD_SIZE if raw[start + VS3_RECORD_SIZE - 5:start + VS3_RECORD_SIZE] == SIGNATURE else RECORD_SIZE
        record = raw[start : start + record_size]
        if len(record) == record_size and record[-5:] == SIGNATURE:
            print()
            print(summarize(record, start // BLOCK_SIZE))
            found += 1
    if not found:
        print("No se encontró ningún registro firmado en los límites de bloque de 0x2000.")
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
