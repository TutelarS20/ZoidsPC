"""Cross-compile the Windows Ninja object list for Android arm64, without linking."""
import argparse
import concurrent.futures
import json
from pathlib import Path
import re
import shlex
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("ndk", type=Path)
    args = parser.parse_args()
    bindir = args.ndk.resolve() / "toolchains/llvm/prebuilt/windows-x86_64/bin"
    db = json.loads(subprocess.check_output(["ninja", "-t", "compdb"], cwd=args.build))
    counts = {"zoids_game": [0, 0], "port": [0, 0], "port_ui": [0, 0]}
    jobs = []
    for row in db:
        match = re.search(r"CMakeFiles/(zoids_game|port|port_ui)\.dir/.*\.obj$", row["output"].replace("\\", "/"))
        # All three targets share their source lists, including the SDK fallbacks.
        if match:
            jobs.append((match[1], row))

    def compile_one(job):
        index, (target, row) = job
        # Ninja's MinGW commands use forward slashes except in dependency paths.
        flags = iter(shlex.split(row["command"].replace("\\", "/"))[1:])
        compiler = "clang.exe" if row["file"].endswith(".c") else "clang++.exe"
        cmd = [bindir / compiler, "--target=aarch64-linux-android33"]
        for flag in flags:
            if flag == "-isystem":
                include = next(flags)
                if not include.endswith("/third_party/streamline/include"):
                    cmd.extend([flag, include])
            elif flag in ("-MT", "-MF", "-o"):
                next(flags)
            elif flag != "-MD" and flag.split("=")[0] not in (
                "-DWIN32", "-D_WIN32", "-D_WIN64", "-DWIN64", "-DVK_USE_PLATFORM_WIN32_KHR",
                "-DWIN32_LEAN_AND_MEAN", "-DNOMINMAX", "-D_CRT_SECURE_NO_WARNINGS",
            ):
                cmd.append(flag)
        result = subprocess.run(cmd + ["-o", tmp / f"{index}.o"], cwd=row["directory"],
                                capture_output=True, text=True, errors="replace")
        if result.returncode:
            lines = result.stderr.splitlines()
            error = next((line for line in lines if "error:" in line), result.stderr.strip() or result.returncode)
            print(error if row["file"] in str(error) else f'{row["file"]}: {error}', flush=True)
        return target, result.returncode == 0

    def check_symbols(index):
        symbols = subprocess.check_output(
            [bindir / "llvm-nm.exe", "--undefined-only", "--just-symbol-name", tmp / f"{index}.o"],
            text=True, errors="replace",
        )
        return [s for s in symbols.splitlines() if s.startswith(("__builtin_", "_mm_"))]

    objects = []
    unresolved = 0
    with tempfile.TemporaryDirectory(prefix="zoids-arm64-") as folder:
        tmp = Path(folder)
        with concurrent.futures.ThreadPoolExecutor(max_workers=8) as pool:
            for index, (target, ok) in enumerate(pool.map(compile_one, enumerate(jobs))):
                if ok:
                    objects.append(index)
                counts[target][0] += ok
                counts[target][1] += 1
            for index, symbols in zip(objects, pool.map(check_symbols, objects)):
                for symbol in symbols:
                    print(f'{jobs[index][1]["file"]}: undefined symbol {symbol}')
                    unresolved += 1
    for target, (passed, total) in counts.items():
        print(f"{target}: {passed}/{total}")
    print(f"Undefined __builtin_ or _mm_ symbols: {unresolved}")
    return int(unresolved != 0 or any(not total or passed != total for passed, total in counts.values()))


if __name__ == "__main__":
    raise SystemExit(main())
