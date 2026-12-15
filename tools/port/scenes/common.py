"""Shared helpers for the scene launchers (menu / garage / battle).

Every run uses throw-away copies of the save, the INI and the paint rules; the
user's real save, zoids_pc.ini and data-vs3 are never written.  The game always
starts muted, headless by default and never on the user's desktop (--visible
uses desktop 2).
"""
import argparse, json, os, shutil, socket, subprocess, sys, time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]          # .../ZoidsVSTwo
GAME_ROOT = ROOT.parent                              # .../Zoids
EXE = ROOT / "build-rel" / "zoids_bl.exe"
DISC = GAME_ROOT / "data-vs3"
SAVE_SRC = GAME_ROOT / "save-vs3" / "card_a"
SCRATCH = GAME_ROOT / "perf-scratch" / "scenes"

INI = """[video]
renderer = vulkan
render_scale = {scale}
aspect = auto
fullscreen = 0
vsync = 1
max_fps = 120
frame_interpolation = 0
post_fx = 1
bloom = 1
emissive_glow = 2
garage_fx = 1
upscaler = {upscaler}
upscale_preset = quality
fsr_frame_generation = 0
menu_scene = {menu_scene}
{extra}
[audio]
mute = 1
[mods]
example-loadout = 0
example-script = 0
"""


class SceneError(RuntimeError):
    pass


def add_common_args(ap):
    ap.add_argument("--work", help="scratch dir (default perf-scratch/scenes/<scene>-<time>)")
    ap.add_argument("--port", type=int, default=47830, help="debug port (default 47830, 0 = auto)")
    ap.add_argument("--kill-existing", action="store_true", help="kill any running zoids_bl.exe before launching")
    ap.add_argument("--visible", action="store_true", help="show the window on desktop 2 instead of --headless")
    ap.add_argument("--render-scale", default="1080p")
    ap.add_argument("--upscaler", default="off", help="off|fxaa|fsr|xess|dlss")
    ap.add_argument("--ini-extra", action="append", default=[], metavar="KEY=VALUE",
                    help="extra [video] INI line (repeatable), e.g. light_glare=high")
    ap.add_argument("--paint-ini", help="paint.ini copied into the scratch paint dir (ZOIDS_PAINT_SAVE_DIR)")
    ap.add_argument("--paint-rule", action="append", default=[], metavar="OWNER MODEL SPEC",
                    help="append [rule] to scratch paint.ini, e.g. 'player1 a08 B;visor=#00ff40'")
    ap.add_argument("--env", action="append", default=[], metavar="NAME=VALUE", help="extra environment variable")
    ap.add_argument("--dbg", action="append", default=[], metavar="NAME=N", help="extra --dbg NAME=N")
    ap.add_argument("--shot", help="final screenshot path (BMP); the game then closes unless --keep-open")
    ap.add_argument("--keep-open", action="store_true", help="leave the game running; print port and pid")
    ap.add_argument("--wait", type=float, default=0.0, help="extra seconds to wait before the final shot")
    ap.add_argument("--timeout", type=float, default=120.0, help="seconds to wait for the debug port")
    return ap


def _pick_port(requested):
    if requested:
        with socket.socket() as s:
            try:
                s.bind(("127.0.0.1", requested))
                return requested
            except OSError:
                pass
    with socket.socket() as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


class Game:
    def __init__(self, scene, a, env_extra=None, game_args=None, menu_scene=0):
        self.scene, self.a = scene, a
        self.port = _pick_port(a.port)
        stamp = time.strftime("%Y%m%d-%H%M%S")
        self.work = Path(a.work) if a.work else SCRATCH / f"{scene}-{stamp}"
        self.proc = None
        self.shots = []
        self.env_extra = env_extra or {}
        self.game_args = game_args or []
        self.menu_scene = menu_scene

    # ---- lifecycle -------------------------------------------------------
    def start(self):
        a = self.a
        if not EXE.exists():
            raise SceneError(f"missing {EXE} (build build-rel first)")
        if a.kill_existing:
            subprocess.run(["taskkill", "/F", "/IM", "zoids_bl.exe"], capture_output=True)
            time.sleep(0.5)
        w = self.work
        shutil.rmtree(w, ignore_errors=True)
        (w / "shots").mkdir(parents=True)
        (w / "paint").mkdir()
        shutil.copytree(SAVE_SRC, w / "save" / "card_a")
        paint_ini_path = w / "paint" / "paint.ini"
        if a.paint_ini:
            shutil.copy(a.paint_ini, paint_ini_path)
        if a.paint_rule:
            blocks = [paint_ini_path.read_text(encoding="utf-8")] if paint_ini_path.exists() else ["version = 1\n"]
            for rule in a.paint_rule:
                parts = rule.split(None, 2)
                if len(parts) != 3:
                    raise SceneError(f"--paint-rule expects 'OWNER MODEL SPEC', got {rule!r}")
                blocks.append(f"[rule]\nowner = {parts[0]}\nmodel = {parts[1]}\nspec = {parts[2]}\n")
            paint_ini_path.write_text("".join(blocks), encoding="utf-8")
        extra = "\n".join(a.ini_extra)
        (w / "config.ini").write_text(INI.format(scale=a.render_scale, upscaler=a.upscaler,
                                                 menu_scene=self.menu_scene, extra=extra))
        env = dict(os.environ)
        env["ZOIDS_PAINT_SAVE_DIR"] = str(w / "paint")
        env["ZOIDS_SHOT_UI"] = "1"          # include the ImGui UI in debug screenshots
        env.update(self.env_extra)
        for kv in a.env:
            k, _, v = kv.partition("=")
            env[k] = v
        args = [str(EXE), "--game", "vs3", "--disc", str(DISC), "--save", str(w / "save"),
                "--config", str(w / "config.ini"), "--mute", "--skip-movies", "--direct",
                "--no-fsr-fg", "--debug-port", str(self.port)]
        args += ["--desktop", "2"] if a.visible else ["--headless"]
        for kv in a.dbg:
            args += ["--dbg", kv]
        args += self.game_args
        self.log = open(w / "game.log", "wb")
        self.proc = subprocess.Popen(args, cwd=str(EXE.parent), env=env, stdout=self.log, stderr=self.log)
        deadline = time.time() + a.timeout
        while time.time() < deadline:
            if self.proc.poll() is not None:
                raise SceneError(f"game exited early (rc={self.proc.returncode}); see {w / 'game.log'}")
            try:
                self.cmd("ping", timeout=3)
                return
            except OSError:
                time.sleep(1)
        raise SceneError("debug port never answered")

    def close(self, force=False):
        if self.proc is None:
            return
        if not force:
            try:
                self.cmd("quit", timeout=5)
            except Exception:
                pass
            time.sleep(1)
        if self.proc.poll() is None:
            self.proc.terminate()
            try:
                self.proc.wait(timeout=10)
            except subprocess.TimeoutExpired:
                self.proc.kill()
        self.log.close()

    # ---- commands --------------------------------------------------------
    def cmd(self, line, timeout=20, wait=0.0):
        s = socket.create_connection(("127.0.0.1", self.port), timeout=timeout)
        try:
            s.sendall((line + "\n").encode())
            r = s.makefile().readline().strip()
        finally:
            s.close()
        if wait:
            time.sleep(wait)
        if r.startswith("err"):
            raise SceneError(f"{line!r} -> {r}")
        return r[3:].strip() if r.startswith("ok") else r

    def press(self, btn, frames=4, wait=1.0):
        return self.cmd(f"press {btn} {frames}", wait=wait)

    def state(self):
        raw = self.cmd("state")
        try:
            return json.loads(raw)
        except ValueError:
            return {"raw": raw}

    def shot(self, path=None, scale=1):
        p = Path(path) if path else self.work / "shots" / f"shot_{len(self.shots):03d}.bmp"
        p.parent.mkdir(parents=True, exist_ok=True)
        for attempt in range(6):          # the first frames after a scene change can time out
            try:
                self.cmd(f"shot {p} {scale}", timeout=30)
                self.shots.append(str(p))
                return str(p)
            except (SceneError, OSError):
                time.sleep(2)
        raise SceneError(f"could not capture {p}")


def finish(game, a, scene, ok=True, error=None):
    """Final shot (if asked), JSON line, and close unless --keep-open."""
    try:
        if ok and a.shot:
            time.sleep(a.wait)
            game.shot(a.shot)
    except Exception as e:                # noqa: BLE001
        ok, error = False, str(e)
    result = {"scene": scene, "port": game.port, "pid": game.proc.pid if game.proc else None,
              "work": str(game.work), "shots": game.shots, "ok": ok, "error": error}
    if a.keep_open and ok:
        result["keep_open"] = True
    else:
        game.close(force=not ok)
    print(json.dumps(result), flush=True)
    return 0 if ok else 1
