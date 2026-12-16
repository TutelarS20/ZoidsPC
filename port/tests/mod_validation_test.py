"""Run against a built launcher and extracted VS III data. Only scratch copies are edited."""
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile


def check(launcher, data, scratch):
    source = launcher.parent / "ui/workshop/reinforced_command_wolf"
    mods = scratch / "mods"
    config = scratch / "test.ini"
    output = scratch / "report.txt"

    def validate(expected, *messages, toggles=""):
        config.write_text(f"[files]\ndata_dir = {data}\nmods_dir = {mods}\n[mods]\n{toggles}",
                          encoding="utf-8")
        result = subprocess.run([launcher, "--validate-mods", config, output], timeout=30)
        report = output.read_text(encoding="utf-8")
        assert result.returncode == expected, report
        for message in messages:
            assert message in report, report

    def fixture(folder, transform):
        dst = shutil.copytree(source, mods / folder)
        path = dst / "mod.ini"
        path.write_text(transform(path.read_text(encoding="utf-8")), encoding="utf-8")
        return next((dst / "models").glob("p00*.zmesh"))

    def auto(text):
        return text.replace("id = 160", "id = auto")

    fixture("wolf", lambda s: s)
    fixture("replacement", lambda s: auto(s).replace(" = 0/6", " = replace:0/6/0/0@2:0/6", 1)
            + "\n[dependencies]\nwolf = 1.4\n")
    validate(0, "wolf / 18 meshes / OK", "replacement / 18 meshes / OK")
    validate(1, "dependency / wolf", toggles="wolf = 0\n")
    fixture("duplicate", lambda s: s)
    fixture("missing", auto).unlink()
    fixture("joint", lambda s: auto(s).replace(" = 0/6", " = 255/6", 1))
    fixture("target", lambda s: auto(s).replace(" = 0/6", " = replace:0/6/0/0@255:0/6", 1))
    fixture("future", lambda s: auto(s).replace("min_engine = 1.0.0", "min_engine = 999.0.0"))
    fixture("cycle", lambda s: auto(s) + "\n[dependencies]\ncycle = 1\n")
    texture = fixture("texture", auto)
    texture.write_bytes(texture.read_bytes()[:-1] + b"\x01")
    validate(1, "ID conflict", "missing .zmesh", "joint / embedded path", "joint / replacement",
             "min_engine", "dependency / cycle", "base_01.png")


if __name__ == "__main__":
    exe, data_dir, scratch_dir = map(Path, sys.argv[1:])
    with tempfile.TemporaryDirectory(dir=scratch_dir.resolve()) as directory:
        check(exe.resolve(), data_dir.resolve(), Path(directory))
    print("Workshop validation OK")
