"""Build and verify a debug or signed release APK on Windows. Requires CMake, Ninja, JDK 21 and Android SDK."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[2]
NDK = "28.2.13676358"
SDL_SHA = "f3bb06f55bed9557227a700af2ea62e49497ebdf58037732a731a5fb3ef8581f"
GRADLE_SHA = "20f1b1176237254a6fc204d8434196fa11a4cfb387567519c61556e8710aed78"


def run(*args, **kwargs):
    subprocess.run(args, check=True, **kwargs)


def download(deps, url, digest):
    path = deps / url.rsplit("/", 1)[1]
    if not path.exists():
        part = path.with_suffix(".part")
        run("curl.exe", "-fsSL", url, "-o", part)
        if hashlib.sha256(part.read_bytes()).hexdigest() != digest:
            raise SystemExit(f"SHA-256 mismatch: {part}")
        part.replace(path)
    if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
        raise SystemExit(f"SHA-256 mismatch: {path}")
    return path


def verify(apk, sdk, ndk, tools, paint_files, spanish):
    bt = sdk / "build-tools/36.0.0"
    run(bt / "apksigner.bat", "verify", "--verbose", apk)
    run(bt / "zipalign.exe", "-c", "-P", "16", "-v", "4", apk)
    public = json.loads((ndk / "meta/system_libs.json").read_text())
    libs = {"libzoids_import.so", "libmain.so", "libSDL3.so", "libc++_shared.so"}
    assets = ROOT / "port/assets"
    expected = {"assets/" + p.relative_to(assets).as_posix()
                for name in ("ui", "scene") for p in (assets / name).rglob("*") if p.is_file() and p.name != ".gitattributes"}
    expected.update("assets/" + p.relative_to(ROOT / "port/tools").as_posix()
                    for p in (ROOT / "port/tools/uv_channels/v8").rglob("*") if p.is_file())
    expected.add("assets/SDL3-LICENSE.txt")
    expected.update("assets/" + name for name in ("LICENSE", "NOTICE", "CREDITS.md", "LICENSE.upstream-mit"))
    if spanish:
        expected.add("assets/translations/es.ini")
    expected.update("assets/paint/" + f for f in paint_files)
    with zipfile.ZipFile(apk) as z, tempfile.TemporaryDirectory() as tmp:
        entries = z.namelist()
        if {p for p in entries if p.startswith("assets/")} != expected:
            raise SystemExit("APK asset inventory mismatch")
        if {p for p in entries if p.endswith(".so")} != {"lib/arm64-v8a/" + lib for lib in libs}:
            raise SystemExit("Unexpected ABI or shared library")
        for lib in sorted(libs):
            path = z.extract("lib/arm64-v8a/" + lib, tmp)
            elf = subprocess.check_output([tools / "llvm-readelf.exe", "-Whld", path], text=True)
            loads = [int(line.split()[-1], 16) for line in elf.splitlines() if line.strip().startswith("LOAD ")]
            needed = re.findall(r"NEEDED.*\[(.*?)\]", elf)
            print(lib, "LOAD", loads, "NEEDED", needed)
            if not re.search(r"Machine:\s+AArch64", elf) or not loads or min(loads) < 16384:
                raise SystemExit(f"Wrong ABI or alignment: {lib}")
            for dep in needed:
                if dep not in libs and int(public.get(dep, 999)) > 33:
                    raise SystemExit(f"{lib}: unavailable dependency {dep}")
            if lib == "libmain.so":
                exports = subprocess.check_output(
                    [tools / "llvm-nm.exe", "-D", "--defined-only", "-j", path], text=True)
                if exports.split() != ["SDL_main"]:
                    raise SystemExit(f"Unexpected exports: {exports}")
    print(apk, apk.stat().st_size, "bytes")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--deps", type=Path, default=os.getenv("ZOIDS_DEPS_DIR", ROOT.parent.parent / "deps"))
    parser.add_argument("--sdk", type=Path, default=os.getenv("ANDROID_HOME"))
    parser.add_argument("--jdk", type=Path, default=os.getenv("JAVA_HOME"))
    parser.add_argument("--build", type=Path, default=ROOT.parent / "build-android-arm64")
    parser.add_argument("--paint-dir", type=Path, help="Include a personal PC paint cache in the debug APK")
    parser.add_argument("--release", action="store_true", help="Sign a public APK without personal paint data")
    parser.add_argument("--spanish", type=Path, help="Optional Spanish campaign catalog es.ini")
    parser.add_argument("--install", action="store_true")
    parser.add_argument("--serial")
    args = parser.parse_args()
    if args.release and args.paint_dir:
        parser.error("Release builds cannot contain a personal paint cache")
    if args.release and (not os.environ.get("ZOIDS_KEYSTORE") or not os.environ.get("ZOIDS_STORE_PASS")):
        parser.error("Set ZOIDS_KEYSTORE and ZOIDS_STORE_PASS for release signing")
    if args.spanish and (args.spanish.name != "es.ini" or not args.spanish.is_file()):
        parser.error("--spanish expects an existing es.ini")
    deps, build = args.deps.resolve(), args.build.resolve()
    sdk = (args.sdk or deps / "android-sdk").resolve()
    jdk = (args.jdk or deps / "jdk-21.0.13.1+2").resolve()
    ndk = sdk / "ndk" / NDK
    tools = ndk / "toolchains/llvm/prebuilt/windows-x86_64/bin"
    os.environ.update(JAVA_HOME=str(jdk), ANDROID_HOME=str(sdk),
                      GRADLE_USER_HOME=str(deps / "gradle-home"), ANDROID_USER_HOME=str(deps / "android-user"))
    flags = ["-G", "Ninja", f"-DCMAKE_TOOLCHAIN_FILE={ndk}/build/cmake/android.toolchain.cmake",
             "-DANDROID_ABI=arm64-v8a", "-DANDROID_PLATFORM=android-33",
             "-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON", "-DANDROID_STL=c++_shared", "-DCMAKE_BUILD_TYPE=Release"]
    sdl = deps / "sdl-android-arm64"
    if not all((sdl / p).exists() for p in ("lib/libSDL3.so", "lib/cmake/SDL3/SDL3Config.cmake",
                                            "share/java/SDL3/SDL3-3.4.20.jar", "share/licenses/SDL3/LICENSE.txt")):
        archive = download(deps, "https://github.com/libsdl-org/SDL/releases/download/release-3.4.20/SDL3-3.4.20.tar.gz", SDL_SHA)
        src = deps / "sdl-android-src"
        if not (src / "CMakeLists.txt").exists():
            src.mkdir(exist_ok=True)
            run("tar", "-xf", archive, "-C", src, "--strip-components=1")
        out = deps / "build-sdl-arm64"
        run("cmake", "-S", src, "-B", out, *flags, "-DSDL_SHARED=ON", "-DSDL_STATIC=OFF",
            "-DSDL_TEST_LIBRARY=OFF", f"-DCMAKE_INSTALL_PREFIX={sdl}")
        run("cmake", "--build", out, "--target", "install", "-j", "8")
    run("cmake", "-S", ROOT / "port", "-B", build, *flags, "-DENABLE_DEBUG_MENU=" + ("OFF" if args.release else "ON"),
        f"-DZOIDS_DEPS_DIR={deps}", f"-DSDL3_DIR={sdl}/lib/cmake/SDL3",
        f"-DZOIDS_GLSLANG={deps}/glslang-16.6.0/bin/glslang.exe")
    run("cmake", "--build", build, "-j", "8")
    shutil.copy2(tools.parent / "sysroot/usr/lib/aarch64-linux-android/libc++_shared.so", build)
    gradle = deps / "gradle-8.13/bin/gradle.bat"
    if not gradle.exists():
        archive = download(deps, "https://services.gradle.org/distributions/gradle-8.13-bin.zip", GRADLE_SHA)
        run("tar", "-xf", archive, "-C", deps)
    paint_files = []
    options = []
    # Build the personal debug APK with its workshop ready on first launch.
    if args.spanish:
        options.append(f"-PspanishFile={args.spanish.resolve()}")
    if not args.release and not args.paint_dir:
        args.paint_dir = build / "workshop" / "paint"
        args.paint_dir.parent.mkdir(parents=True, exist_ok=True)
        if not (args.paint_dir / ".ready-v6").is_file():
            run(sys.executable, ROOT / "port/tools/prepare_paint.py", "--quiet",
                "--root", args.paint_dir.parent, "--data", deps.parent / "data-vs3")
    if args.paint_dir:
        source = args.paint_dir.resolve()
        target = build / "local-paint/paint"
        models = sorted(source.glob("*/runtime.txt"))
        if not (source / ".ready-v6").is_file() or len(models) != 83:
            raise SystemExit("Expected a complete v6 paint cache")
        if source == target or target in source.parents:
            raise SystemExit("Use the original cache, not the staging directory")
        if target.exists():
            shutil.rmtree(target)
        for model in models:
            for layer in ("base", "fixed", "logo", "mask0", "mask1"):
                if not (model.parent / (layer + ".png")).is_file():
                    raise SystemExit(f"Incomplete paint cache: {model.parent} / {layer}")
            for f in model.parent.iterdir():
                if f == model or f.suffix == ".png":
                    rel = f.relative_to(source)
                    (target / rel.parent).mkdir(parents=True, exist_ok=True)
                    shutil.copy2(f, target / rel)
                    paint_files.append(rel.as_posix())
        options.append("-PpaintDir=true")
    run(gradle, "-p", ROOT / "android", *options, f"-PdepsDir={deps}", f"-PnativeDir={build}", "--console", "plain",
        "assembleRelease" if args.release else "assembleDebug")
    out = ROOT / "android/build/outputs/apk"
    if args.release:
        apk = out / "release/ZoidsPC-release.apk"
        run(sdk / "build-tools/36.0.0/apksigner.bat", "sign", "--ks", os.environ["ZOIDS_KEYSTORE"],
            "--ks-pass", "env:ZOIDS_STORE_PASS", "--out", apk, out / "release/ZoidsPC-release-unsigned.apk")
    else:
        apk = out / "debug/ZoidsPC-debug.apk"
    verify(apk, sdk, ndk, tools, paint_files, args.spanish)
    if args.install:
        device = ["-s", args.serial] if args.serial else []
        run(sdk / "platform-tools/adb.exe", *device, "install", "-r", apk)


if __name__ == "__main__":
    main()
