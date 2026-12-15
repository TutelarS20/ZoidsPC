#!/usr/bin/env python3
"""Reproducible B2 catalog check against the extracted .mg files."""
import argparse
import importlib.util
import pathlib


def load_scanner():
    here = pathlib.Path(__file__).resolve().parents[1]
    spec = importlib.util.spec_from_file_location(
        "mg_scan", here / "tools/port/mg_scan.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", type=pathlib.Path,
                    default=pathlib.Path("../data-vs3"),
                    help="raíz de datos extraídos (data-vs3)")
    args = ap.parse_args()
    scanner = load_scanner()
    rows = scanner.battle_catalog(args.root)
    vs = {r["record"]: r for r in rows if r["version"] == "VS III"}
    bl = {r["record"]: r for r in rows if r["version"] == "BL"}

    assert vs, "no se encontraron B*.mg VS III"
    expected_vs = {
        f"B{i:03d}" for i in range(40)
    } - {"B013", "B018", "B033", "B034", "B037", "B038"}
    assert {name for name, row in vs.items() if row["accepted"]} == expected_vs
    for name in expected_vs:
        row = vs[name]
        assert row["neutralize_kind4"]
        assert row["neutralize_kind4_map_units"] == [4]
        assert [x["map_unit"] for x in row["human_spawns"]] == [1, 2]
        assert [x["map_unit"] for x in row["cpu_spawns"]] == [3]

    expected_bl = {
        "B000", "B001", "B002", "B003", "B004", "B005", "B006", "B008",
        "B009", "B010", "B011", "B012", "B013", "B014", "B015",
        "B017", "B018", "B019", "B020", "B021", "B022", "B023",
        "B024", "B025", "B026", "B027", "B030", "B033",
    }
    assert {name for name, row in bl.items() if row["accepted"]} == expected_bl
    for row in rows:
        if row["accepted"]:
            assert len(row["human_spawns"]) >= 2
            assert len({tuple(x["position"]) for x in row["human_spawns"]}) >= 2
            assert 1 <= len(row["cpu_spawns"]) <= 7
            assert not row["genes"]
            assert row["end"]["condition"] == 0
            assert isinstance(row["end"]["kind"], int)
    print(f"B2 catalog OK: VS III approved={len(expected_vs)}; "
          "BL scanner-only approved=27")


if __name__ == "__main__":
    main()
