#!/usr/bin/env python3
"""Read-only scanner for VS III / Battle Legends mission .mg files."""
import argparse
import collections
import json
import pathlib
import struct

UNIT_BASE, UNIT_SIZE, UNIT_COUNT = 0x12C, 0x24C, 18
GENE_BASE, GENE_SIZE, GENE_COUNT = 0x2C6C, 0x68, 10
TYPE_NAMES = {1: "human", 3: "enemy", 4: "companion"}
SPECIES = {6: "Molga", 34: "Saber Tiger"}


def i32(data, offset):
    # These extracted .mg files are already in the host order produced by
    # raw_convert (the converter byte-swaps the disc's big-endian integers).
    return struct.unpack_from("<i", data, offset)[0]


def i16(data, offset):
    return struct.unpack_from("<h", data, offset)[0]


def scan(path):
    data = path.read_bytes()
    if len(data) < GENE_BASE + GENE_SIZE * GENE_COUNT:
        raise ValueError("archivo demasiado corto")
    units, genes = [], []
    for n in range(UNIT_COUNT):
        p = UNIT_BASE + n * UNIT_SIZE
        kind, enabled, species = i32(data, p + 0x20), data[p + 0xBC], i32(data, p + 0xC0)
        if kind and species >= 0:
            units.append({"index": n, "kind": kind, "enabled": bool(enabled),
                          "species": species, "field_111": data[p + 0x111],
                          # ZoidStartPos_vs3 consumes the low signed half.
                          "x": i16(data, p + 0xB0), "z": i16(data, p + 0xB8)})
    for n in range(GENE_COUNT):
        p = GENE_BASE + n * GENE_SIZE
        active, species, frames, count = data[p], i32(data, p + 4), i32(data, p + 0x60), i32(data, p + 0x64)
        if active:
            genes.append({"species": species, "frames": frames, "count": count})
    kind, condition = i32(data, 0x2AA4), i32(data, 0x2AA8)
    return units, genes, kind, condition


def battle_catalog_row(path, version):
    """Classify one B record using the ZoidInitAll materialization rules.

    kind=3 is a positional record for an already-created static CPU, so its
    enabled byte is intentionally not used here. Enabled kind=4 is neutralized
    by clearing MapUnit.enabled before online materialization.
    """
    data = path.read_bytes()
    units, genes, kind, condition = scan(path)
    humans = [u for u in units if u["kind"] == 1 and u["enabled"]]
    cpus = [u for u in units if u["kind"] == 3]
    enabled_companions = [u for u in units if u["kind"] == 4 and u["enabled"]]
    reasons = []
    if len(humans) < 2:
        reasons.append("fewer_than_two_enabled_kind1")
    elif len({(u["x"], u["z"]) for u in humans}) < 2:
        reasons.append("allied_spawn_positions_not_distinct")
    if not 1 <= len(cpus) <= 7:
        reasons.append("cpu_kind3_count_out_of_range")
    if genes:
        reasons.append("active_genes_or_waves")
    if condition != 0:
        reasons.append("special_end_condition")
    # A non-zero kind-4 record is not itself a rejection: disabled records
    # are present in BL files but never materialized by this battle preset.
    accepted = not reasons
    return {
        "version": version,
        "record": path.stem,
        "path": str(path),
        "stage": i32(data, 0x2AD4),
        "human_spawns": [
            {"map_unit": u["index"], "field_111": u["field_111"],
             "species": u["species"], "position": [u["x"], u["z"]]}
            for u in humans
        ],
        "cpu_spawns": [
            {"map_unit": u["index"], "species": u["species"],
             "position": [u["x"], u["z"]]}
            for u in cpus
        ],
        "neutralize_kind4": bool(enabled_companions),
        "neutralize_kind4_map_units": [u["index"] for u in enabled_companions],
        "genes": genes,
        "end": {"kind": kind, "condition": condition},
        "accepted": accepted,
        "reasons": reasons,
    }


def battle_catalog(root):
    rows = []
    dirs = [(root / "menu/map_info_dat", "VS III"),
            (root / "menu/map_info_dat_US", "BL")]
    for directory, version in dirs:
        if not directory.is_dir():
            continue
        for path in sorted(directory.glob("B*.mg")):
            try:
                rows.append(battle_catalog_row(path, version))
            except (OSError, ValueError, struct.error) as exc:
                rows.append({"version": version, "record": path.stem,
                             "path": str(path), "accepted": False,
                             "reasons": [f"read_error:{exc}"]})
    return rows


def print_battle_catalog(root):
    rows = battle_catalog(root)
    print("version record  result  humans(MapUnit)  cpu(MapUnit)  neutralize  end kind/condition  rejection")
    print("------- -------  ------  ---------------  ------------  ----------  ------------------  ---------")
    for row in rows:
        humans = ",".join(str(x["map_unit"]) for x in row.get("human_spawns", [])) or "-"
        cpus = ",".join(str(x["map_unit"]) for x in row.get("cpu_spawns", [])) or "-"
        result = "APPROVED" if row["accepted"] else "REJECTED"
        reasons = ",".join(row.get("reasons", [])) or "-"
        companion = ",".join(map(str, row.get("neutralize_kind4_map_units", []))) or "-"
        end = row.get("end", {})
        print(f"{row['version']:<7} {row['record']:<7}  {result:<8} "
              f"{humans:<15}  {cpus:<12}  {companion:<10}  "
              f"{end.get('kind', '?')}/{end.get('condition', '?'):<16}  {reasons}")
    approved = [row for row in rows if row["accepted"]]
    print(f"\nAprobadas: {len(approved)}")
    print(json.dumps({"schema": 1, "approved": approved, "records": rows},
                     indent=2, sort_keys=True))


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--root", type=pathlib.Path, default=pathlib.Path("."),
                    help="raíz que contiene menu/map_info_dat[_US]")
    ap.add_argument("--mission", metavar="M021",
                    help="volcar en detalle una misión por número o nombre (p. ej. M021)")
    ap.add_argument("--battle-catalog", action="store_true",
                    help="clasificar todos los B*.mg y emitir tabla + JSON")
    args = ap.parse_args()
    dirs = [(args.root / "menu/map_info_dat_US", "BL"),
            (args.root / "menu/map_info_dat", "VS III")]
    if args.battle_catalog:
        print_battle_catalog(args.root)
        return
    if args.mission:
        number = args.mission.upper()
        if number.startswith("M"):
            number = number[1:]
        try:
            number = int(number)
        except ValueError:
            ap.error("--mission debe ser un número o M seguido de un número")
        path = dirs[0][0] / f"M{number:03d}.mg"
        try:
            units, genes, kind, condition = scan(path)
        except (OSError, ValueError, struct.error) as exc:
            ap.error(f"{path}: {exc}")
        print(f"BL {path.name} ({path})")
        print("  unidades:")
        for n, u in enumerate(units):
            print(f"    [{n}] tipo={u['kind']} ({TYPE_NAMES.get(u['kind'], 'otro')}) "
                  f"especie={SPECIES.get(u['species'], u['species'])} "
                  f"posicion=({u['x']}, {u['z']}) enabled={u['enabled']}")
        print(f"  genes/oleadas: {genes}")
        print(f"  objetivo: kind={kind}, condition={condition}")
        return
    for directory, version in dirs:
        if not directory.is_dir():
            continue
        for path in sorted(directory.glob("M*.mg")):
            try:
                units, genes, kind, condition = scan(path)
            except (OSError, ValueError, struct.error) as exc:
                print(f"{path.name}: ERROR: {exc}")
                continue
            present = {u["species"] for u in units} | {g["species"] for g in genes}
            if not {6, 34}.issubset(present):
                continue
            counts = collections.Counter(u["species"] for u in units)
            simultaneous = counts[6]
            waves = [g["count"] for g in genes if g["species"] == 6]
            humans = [u for u in units if u["kind"] == 1 and u["enabled"]]
            companions = [u for u in units if u["kind"] == 4]
            # Two spatial sectors are conservatively recognized as two distinct
            # populated x/z clusters only when there are exactly two Molga sites.
            molga_sites = {(u["x"], u["z"]) for u in units if u["species"] == 6}
            candidate = " [CANDIDATA 2 sectores]" if len(molga_sites) == 2 else ""
            print(f"{version} {path.name}{candidate}")
            print("  unidades: " + ", ".join(
                f"kind={u['kind']} {TYPE_NAMES.get(u['kind'], 'otro')} "
                f"{SPECIES.get(u['species'], str(u['species']))}"
                for u in units))
            print(f"  genes/oleadas: {genes}")
            print(f"  cuentas por especie: {dict(sorted(counts.items()))}")
            print(f"  humano={[(u['species']) for u in humans]} "
                  f"companero={[(u['species']) for u in companions]} "
                  f"Molgas simultaneos={simultaneous}, por oleada={waves}; "
                  f"kind={kind}, condition={condition}")


if __name__ == "__main__":
    main()
