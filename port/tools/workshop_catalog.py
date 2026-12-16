"""Rebuild the curated GitHub catalog from the same files bundled for offline use."""
import configparser
import hashlib
from pathlib import Path

root = Path(__file__).resolve().parents[1] / "assets/ui/workshop"
entries = {
    "reinforced_command_wolf": "Urban Grey Command Wolf with 18 custom meshes. Local VS and campaign, variant 160.",
    "example-loadout": "Changes the Liger Zero loadout in VS III and CPU Battle.",
}

def main():
    rows = ["ZoidsWorkshop/1"]
    for slug, description in entries.items():
        folder = root / slug
        cfg = configparser.ConfigParser(interpolation=None)
        cfg.read(folder / "mod.ini", encoding="utf-8-sig")
        mod = cfg["mod"]
        rows.append("|".join(("example" if slug == "example-loadout" else "mod", slug, mod["version"], mod["game"], mod["name"], description)))
        for path in sorted(folder.rglob("*")):
            if path.is_file():
                name = path.relative_to(folder).as_posix()
                rows.append("|".join(("file", name, hashlib.sha256(path.read_bytes()).hexdigest())))
    (root / "catalog.txt").write_bytes(("\n".join(rows) + "\n").encode())

if __name__ == "__main__":
    main()
