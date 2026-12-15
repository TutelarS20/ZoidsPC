#!/usr/bin/env python3
"""zoids_mcp.py -- MCP server (stdio) for the Zoids VS. II PC port.

Speaks JSON-RPC 2.0, one JSON message per line on stdin/stdout (UTF-8, no
Content-Length framing). stdout carries only protocol messages; logs go to
stderr. Drives the game through its TCP debug server (127.0.0.1:47800 by
default): request = one line ending '\\n', reply = one line "ok[ <payload>]"
or "err <message>".

Python 3 standard library only. Registered via .mcp.json at the repo root:
    python -I tools/port/zoids_mcp.py

Usage: zoids_launch({"game":"vs3"}) -> zoids_wait_for({"path":"title_menu"})
-> zoids_menu_select({"label":"MISSION MODE"}) -> zoids_shot({}). UI paths may
omit the "ui." prefix. Use zoids_sequence to batch steps and collect images.
"""

import atexit
import base64
import json
import os
import re
import shutil
import socket
import struct
import subprocess
import sys
import tempfile
import time
import zlib
from pathlib import Path

# --------------------------------------------------------------------------
# Paths / constants
# --------------------------------------------------------------------------

REPO = Path(__file__).resolve().parents[2]          # tools/port/../..
EXE = REPO / "build-rel" / "zoids_bl.exe"
INI = REPO / "build-rel" / "zoids_pc.ini"
BAK = Path(str(INI) + ".mcpbak")
LOG = Path(tempfile.gettempdir()) / "zoids_mcp_game.txt"

HOST = "127.0.0.1"
PORT = int(os.environ.get("ZOIDS_DEBUG_PORT") or 47800)
SOCK_TIMEOUT = 10.0          # seconds, persistent debug socket
LAUNCH_TIMEOUT = 40.0        # seconds, wait for the game to answer ping
BUTTONS = {"A", "B", "X", "Y", "Z", "L", "R",
           "START", "UP", "DOWN", "LEFT", "RIGHT"}


class GameError(Exception):
    """A tool-level failure (reported as isError, not a JSON-RPC error)."""


def log(msg):
    print(f"[zoids_mcp] {msg}", file=sys.stderr, flush=True)


# --------------------------------------------------------------------------
# Game debug connection: one persistent socket, reconnect once on failure
# --------------------------------------------------------------------------

_sock = None
_rfile = None
_proc = None                 # subprocess.Popen of the game we started
_logfh = None                # open handle to LOG (game stderr)
_owns_backup = False


def _connect(timeout=SOCK_TIMEOUT):
    global _sock, _rfile
    s = socket.create_connection((HOST, PORT), timeout=timeout)
    s.settimeout(timeout)
    _sock = s
    _rfile = s.makefile("rb")


def _close_sock():
    global _sock, _rfile
    for obj in (_rfile, _sock):
        if obj is not None:
            try:
                obj.close()
            except OSError:
                pass
    _sock = None
    _rfile = None


def game_command(cmd, timeout=SOCK_TIMEOUT, deadline=None):
    """Send one command line, return the 'ok' payload ('' if bare ok).

    Raises GameError on an 'err' reply or after one failed reconnect.
    """
    last = None
    for _attempt in range(2):
        try:
            if deadline is not None:
                timeout = min(timeout, max(.001, deadline - time.monotonic()))
            if _sock is None:
                _connect(timeout)
            _sock.settimeout(timeout)
            _sock.sendall((cmd + "\n").encode("utf-8"))
            line = _rfile.readline()
            if not line:
                raise ConnectionError("game closed the connection")
            text = line.decode("utf-8", "replace").rstrip("\r\n")
            if text == "ok":
                return ""
            if text.startswith("ok "):
                return text[3:]
            if text.startswith("err "):
                raise GameError(text[4:])
            raise GameError(f"unexpected reply: {text!r}")
        except OSError as e:
            last = e
            _close_sock()
            if deadline is not None and time.monotonic() >= deadline:
                break
    raise GameError(f"cannot talk to game on {HOST}:{PORT}: {last}")


# --------------------------------------------------------------------------
# Process / INI lifecycle
# --------------------------------------------------------------------------

def _cleanup():
    """Quit the game we started, restore the INI backup. Idempotent."""
    global _proc, _logfh, _owns_backup
    if _proc is not None and _proc.poll() is None:
        _proc.kill()  # the process handle is ours; a reconnected socket might not be
        _proc.wait(timeout=5)
    _proc = None
    _close_sock()
    if _logfh is not None:
        try:
            _logfh.close()
        except OSError:
            pass
        _logfh = None
    if _owns_backup:
        try:
            os.replace(BAK, INI)      # restore original INI, drop backup
            _owns_backup = False
        except OSError as e:
            log(f"cannot restore INI backup: {e}")


def _buttons(value):
    """Validate/normalize 'A+B+START' style button lists."""
    if not isinstance(value, str) or not value.strip():
        raise ValueError("buttons required, e.g. 'A' or 'START+A'")
    parts = [p.strip().upper() for p in value.split("+") if p.strip()]
    if not parts:
        raise ValueError("buttons required, e.g. 'A' or 'START+A'")
    for p in parts:
        if p not in BUTTONS:
            raise ValueError(f"unknown button {p!r}; use A B X Y Z L R "
                             "START UP DOWN LEFT RIGHT joined with '+'")
    return "+".join(parts)


def _name(value):
    if not isinstance(value, str) or not value or any(c.isspace() for c in value):
        raise ValueError("name must be a non-empty string without whitespace")
    return value


def _text(s):
    return {"type": "text", "text": s}


# --------------------------------------------------------------------------
# Tool implementations
# --------------------------------------------------------------------------

def tool_launch(a):
    global _proc, _logfh, _owns_backup
    game = a.get("game")
    if game is not None and game not in ("bl", "vs3"):
        raise ValueError("game must be bl or vs3")
    window = a.get("window", "960x720")
    if not re.fullmatch(r"[1-9][0-9]*x[1-9][0-9]*", window):
        raise ValueError("window must be WxH, e.g. 960x720")
    restart = a.get("restart", True)
    if _proc is not None and _proc.poll() is None:
        if not restart:
            raise GameError(f"game already running (pid {_proc.pid}); "
                            "pass restart=true to restart it")
    _cleanup()
    if not EXE.exists():
        raise GameError(f"exe not found: {EXE} (build the port first)")
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as probe:
        try:
            probe.bind((HOST, PORT))
        except OSError as e:
            raise GameError(f"debug port {HOST}:{PORT} is busy or unavailable: {e}") from e
    # Recover from a previous crashed run, then back up the current INI.
    if BAK.exists():
        os.replace(BAK, INI)
    if INI.exists():
        shutil.copy2(INI, BAK)
        _owns_backup = True
    env = os.environ.copy()
    env.pop("ZOIDS_DEBUG_PORT", None)   # game must use --debug-port
    include_ui = a.get("include_ui", bool(a.get("headless")))
    if include_ui:
        env["ZOIDS_SHOT_UI"] = "1"
    else:
        env.pop("ZOIDS_SHOT_UI", None)
    garage_fx_log = a.get("garage_fx_log")
    if garage_fx_log is True:
        env["ZOIDS_GARAGE_FX_LOG"] = "1"
    elif garage_fx_log is False:
        env.pop("ZOIDS_GARAGE_FX_LOG", None)
    log(f"launch ZOIDS_GARAGE_FX_LOG={env.get('ZOIDS_GARAGE_FX_LOG', '<unset>')}")
    cmd = [str(EXE), "--direct", "--debug-port", str(PORT)]
    if game:
        cmd += ["--game", game]
    if a.get("headless"):
        cmd += ["--headless"]
    else:
        cmd += ["--window", window]
    if a.get("skip_movies", True):
        cmd += ["--skip-movies"]
    if a.get("input"):
        cmd += ["--input", str(a["input"])]
    cmd += [str(x) for x in (a.get("extra_args") or [])]
    logfh = open(LOG, "wb")
    try:
        proc = subprocess.Popen(cmd, cwd=str(REPO),
                                stdout=logfh, stderr=logfh,
                                env=env)
    except Exception:
        logfh.close()
        raise
    _logfh, _proc = logfh, proc
    deadline = time.monotonic() + LAUNCH_TIMEOUT
    while time.monotonic() < deadline:
        if proc.poll() is not None:
            raise GameError(f"game exited early (code {proc.returncode}); "
                            "see zoids_log")
        try:
            game_command("ping", timeout=1.0)
            break
        except GameError:
            _close_sock()
            time.sleep(0.25)
    else:
        raise GameError(f"game did not answer ping within {LAUNCH_TIMEOUT:.0f} s; "
                        "see zoids_log")
    if _sock is not None:
        _sock.settimeout(SOCK_TIMEOUT)
    return [_text(f"running, pid {proc.pid}")]


def tool_press(a):
    buttons = _buttons(a.get("buttons"))
    frames = int(a.get("frames", 4))
    wait_ms = int(a.get("wait_ms", 250))
    repeat = int(a.get("repeat", 1))
    gap_ms = int(a.get("gap_ms", 150))
    if frames < 1:
        raise ValueError("frames must be >= 1")
    if repeat < 1:
        raise ValueError("repeat must be >= 1")
    for i in range(repeat):
        game_command(f"press {buttons} {frames}")
        if i + 1 < repeat and gap_ms > 0:
            time.sleep(gap_ms / 1000.0)
    if wait_ms > 0:
        time.sleep(wait_ms / 1000.0)
    return [_text("ok")]


def tool_hold(a):
    buttons = a.get("buttons")
    x, y = a.get("x"), a.get("y")
    did = False
    if buttons:
        game_command(f"hold {_buttons(buttons)}")
        did = True
    if x is not None or y is not None:
        game_command(f"stick {int(x or 0)} {int(y or 0)}")
        did = True
    if not did:
        game_command("release")
    return [_text("ok")]


def tool_wait(a):
    if "ms" not in a:
        raise ValueError("ms is required")
    ms = max(0, min(int(a["ms"]), 120000))
    time.sleep(ms / 1000.0)
    return [_text(f"waited {ms} ms")]


def _bmp_to_png(data, crop=None):
    """Convert a 24-bit uncompressed BMP to an RGB 8-bit PNG (zlib+struct)."""
    if len(data) < 54 or data[:2] != b"BM":
        raise GameError("shot did not produce a valid BMP")
    off = struct.unpack_from("<I", data, 10)[0]
    hdr_size = struct.unpack_from("<I", data, 14)[0]
    if hdr_size < 40:
        raise GameError("unsupported BMP header (expected BITMAPINFOHEADER)")
    w, h = struct.unpack_from("<ii", data, 18)
    bpp, comp = struct.unpack_from("<HI", data, 28)
    if bpp != 24 or comp != 0:
        raise GameError(f"unsupported BMP (bpp={bpp}, compression={comp})")
    top_down = h < 0
    h = abs(h)
    if w <= 0 or h <= 0:
        raise GameError("empty BMP")
    stride = (w * 3 + 3) & ~3           # rows padded to 4 bytes
    if len(data) < off + stride * h:
        raise GameError("truncated BMP")
    left, top, right, bottom = 0, 0, w, h
    if crop is not None:
        if not isinstance(crop, list) or len(crop) != 4 or any(type(n) is not int for n in crop):
            raise ValueError("crop must be [x, y, w, h] in 1440x1080 design pixels")
        x, y, cw, ch = crop
        if not (0 <= x < x + cw <= 1440 and 0 <= y < y + ch <= 1080):
            raise ValueError("crop is outside the 1440x1080 design space or empty")
        factor = h / 1080
        origin = (w - 1440 * factor) / 2
        left, right = max(0, round(origin + x * factor)), min(w, round(origin + (x + cw) * factor))
        top, bottom = round(y * factor), round((y + ch) * factor)
        if right <= left or bottom <= top:
            raise ValueError("crop contains no pixels at this scale")
    raw = bytearray()
    for y in range(top, bottom):
        src = y if top_down else h - 1 - y      # BMP rows are bottom-up
        start = off + src * stride + left * 3
        row = data[start:start + (right - left) * 3]
        rgb = bytearray(len(row))               # BGR -> RGB
        rgb[0::3] = row[2::3]
        rgb[1::3] = row[1::3]
        rgb[2::3] = row[0::3]
        raw += b"\x00"                          # filter type 0 per scanline
        raw += rgb

    def chunk(typ, payload):
        return (struct.pack(">I", len(payload)) + typ + payload
                + struct.pack(">I", zlib.crc32(typ + payload) & 0xFFFFFFFF))

    png = b"\x89PNG\r\n\x1a\n"
    w, h = right - left, bottom - top
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(bytes(raw), 6))
    png += chunk(b"IEND", b"")
    return png, w, h


def tool_shot(a):
    scale = float(a.get("scale", 0.5))
    if not 0 < scale <= 1:
        raise ValueError("scale must be in (0, 1]")
    fd, tmp = tempfile.mkstemp(prefix="zoids_shot_", suffix=".bmp")
    os.close(fd)
    try:
        game_command(f"shot {tmp} {scale:.9g}")
        with open(tmp, "rb") as f:
            bmp = f.read()
    finally:
        try:
            os.unlink(tmp)
        except OSError:
            pass
    png, w, h = _bmp_to_png(bmp, a.get("crop"))
    if a.get("save_as"):
        p = Path(a["save_as"])
        if not p.is_absolute():
            p = REPO / p
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(png)
    return [
        {"type": "image",
         "data": base64.b64encode(png).decode("ascii"),
         "mimeType": "image/png"},
        _text(f"{w}x{h}"),
    ]


def tool_set(a):
    name = _name(a.get("name"))
    value = a.get("value")
    if not isinstance(value, int) or isinstance(value, bool):
        raise ValueError("value must be an integer")
    game_command(f"set {name} {value}")
    return [_text("ok")]


def tool_get(a):
    name = _name(a.get("name"))
    value = game_command(f"get {name}")
    return [_text(f"{name} = {value}")]


def tool_env(a):
    """Battle weather/sky/lighting/fog; mirrors the F3 menu knobs."""
    act = a.get("action")
    if act in ("list", "reset", "frame"):
        cmd = f"env {act}"
    elif act == "get":
        cmd = f"env get {_name(a.get('name'))}"
    elif act == "set":
        v = a.get("value")
        if isinstance(v, bool) or not isinstance(v, (int, float)):
            raise ValueError("value must be a number")
        cmd = f"env set {_name(a.get('name'))} {v}"
    elif act == "preset":
        cmd = f"env preset {_name(a.get('name'))}"
    else:
        raise ValueError("action must be list|get|set|preset|reset|frame")
    return [_text(game_command(cmd))]


MISSING = object()


def _value(state, path):
    if not isinstance(path, str) or not path or "" in path.split("."):
        raise ValueError("path must be a non-empty dot path")
    keys = path.split(".")
    value = state if keys[0] in state else state.get("ui")
    for key in keys:
        if isinstance(value, dict) and key in value:
            value = value[key]
        elif isinstance(value, list) and key.isascii() and key.isdigit() and int(key) < len(value):
            value = value[int(key)]
        else:
            return MISSING
    return value


def tool_state(a):
    state = json.loads(game_command("state"))
    if "path" in a:
        state = _value(state, a["path"])
        if state is MISSING:
            raise GameError(f"path not found: {a['path']}")
    return [_text(json.dumps(state, indent=2, ensure_ascii=False))]


def _poll(path, matches, timeout_ms):
    start = time.monotonic()
    deadline = start + max(0, timeout_ms) / 1000
    state = None
    while True:
        try:
            state = json.loads(game_command("state", deadline=deadline))
        except GameError:
            if time.monotonic() < deadline:
                raise
            break
        value = _value(state, path)
        if value is not MISSING and matches(value):
            return value, round((time.monotonic() - start) * 1000)
        left = deadline - time.monotonic()
        if left <= 0:
            break
        time.sleep(min(.1, left))
        if time.monotonic() >= deadline:
            break
    raise GameError(f"timeout waiting for {path}; last state: {json.dumps(state)}")


def _json_equal(a, b):
    if isinstance(a, bool) != isinstance(b, bool):
        return False
    if isinstance(a, list) and isinstance(b, list):
        return len(a) == len(b) and all(_json_equal(x, y) for x, y in zip(a, b))
    if isinstance(a, dict) and isinstance(b, dict):
        return a.keys() == b.keys() and all(_json_equal(a[k], b[k]) for k in a)
    return a == b


def tool_wait_for(a):
    if "equals" in a and "contains" in a:
        raise ValueError("use either equals or contains")

    def matches(v):
        if "equals" in a:
            return _json_equal(v, a["equals"])
        if "contains" in a:
            return a["contains"] in str(v)
        return v is not None

    value, ms = _poll(a["path"], matches, a.get("timeout_ms", 15000))
    return [_text(json.dumps({"value": value, "elapsed_ms": ms}, ensure_ascii=False))]


def tool_menu_select(a):
    labels = []
    try:
        menu, _ = _poll("title_menu", lambda v: v is not None, 5000)
        labels = menu["labels"]
        target = next((i for i, text in enumerate(labels)
                       if text.casefold() == a["label"].casefold()), None)
        if target is None:
            raise GameError(f"no menu item {a['label']!r}")
        cursor = menu["cursor"]
        count = menu.get("count", len(labels))
        if count != len(labels) or not 0 <= cursor < count:
            raise GameError("inconsistent menu snapshot")
        down = (target - cursor) % count
        up = (cursor - target) % count
        go_down = target > cursor if count < 3 else down <= up
        direction, delta = ("DOWN", 1) if go_down else ("UP", -1)
        for index in range(min(up, down)):
            if index:
                # An immediate cursor publication can precede the next pad read.
                # Give the game a released read before tapping the same direction.
                reads = json.loads(game_command("state"))["reads"]
                _poll("reads", lambda n: n > reads, 1500)
            game_command(f"press {direction} 1")
            updated, _ = _poll("title_menu", lambda m: m and m["cursor"] != cursor, 1500)
            cursor = (cursor + delta) % count
            if updated["labels"] != labels or updated["cursor"] != cursor:
                labels = updated["labels"]
                raise GameError("menu changed unexpectedly")
        if a.get("confirm", True):
            game_command("press A 4")
    except (GameError, KeyError, ValueError) as e:
        raise GameError(f"{e}; available labels: {json.dumps(labels)}") from e
    return [_text(f"selected {labels[target]}")]


class SequenceError(GameError):
    def __init__(self, message, content):
        super().__init__(message)
        self.content = content


def tool_sequence(a):
    content = []
    for i, step in enumerate(a["steps"], 1):
        try:
            actions = {"press", "wait_ms", "shot", "wait_for", "menu_select"}.intersection(step)
            if len(actions) != 1:
                raise ValueError("expected exactly one step action")
            action = actions.pop()
            detail = action
            if action == "press":
                buttons = _buttons(step[action])
                detail += " " + buttons
                if "hold_ms" in step:
                    if "frames" in step or step["hold_ms"] < 0:
                        raise ValueError("specify frames or non-negative hold_ms")
                    game_command(f"hold {buttons}")
                    try:
                        time.sleep(step["hold_ms"] / 1000)
                    finally:
                        game_command("release")
                else:
                    tool_press({"buttons": buttons, "frames": step.get("frames", 4)})
            elif action == "wait_ms":
                tool_wait({"ms": step[action]})
                detail += f" {step[action]}"
            elif action == "shot":
                if step[action] is not True:
                    raise ValueError("shot must be true")
                image, dimensions = tool_shot(step)
                content.append(image)
                detail += " " + dimensions["text"]
            elif action == "wait_for":
                tool_wait_for(step[action])
                detail += " " + step[action]["path"]
            else:
                detail = tool_menu_select(step[action])[0]["text"]
            content.append(_text(f"{i}. {detail}"))
        except Exception as e:
            message = f"step {i} failed: {e}"
            raise SequenceError(message, content + [_text(message)]) from e
    return content


def tool_log(a):
    n = int(a.get("lines", 40))
    grep = a.get("grep")
    if not LOG.exists():
        raise GameError(f"no log file yet at {LOG} (launch the game first)")
    with open(LOG, "r", encoding="utf-8", errors="replace") as f:
        lines = f.read().splitlines()
    if grep:
        g = grep.lower()
        lines = [l for l in lines if g in l.lower()]
    lines = lines[-n:] if n > 0 else []
    return [_text("\n".join(lines) if lines else "(no matching log lines)")]


def tool_quit(a):
    _cleanup()
    return [_text("ok")]


# --------------------------------------------------------------------------
# Tool catalog
# --------------------------------------------------------------------------

def _schema(properties, required=()):
    s = {"type": "object", "properties": properties}
    if required:
        s["required"] = list(required)
    return s


PATH = {"type": "string", "minLength": 1, "description": "Dot path, e.g. title_menu.cursor or hud.timer."}
SCALE = {"type": "number", "exclusiveMinimum": 0, "maximum": 1, "default": 0.5}
WAIT_FOR = _schema({
    "path": PATH, "equals": {}, "contains": {"type": "string"},
    "timeout_ms": {"type": "integer", "minimum": 0, "default": 15000},
}, ["path"])
WAIT_FOR["not"] = {"required": ["equals", "contains"]}
MENU_SELECT = _schema({"label": {"type": "string"}, "confirm": {"type": "boolean", "default": True}},
                      ["label"])
STEP = {"oneOf": [
    {**_schema({"press": {"type": "string"}, "frames": {"type": "integer", "minimum": 1},
                "hold_ms": {"type": "integer", "minimum": 0}}, ["press"]),
     "not": {"required": ["frames", "hold_ms"]}},
    _schema({"wait_ms": {"type": "integer", "minimum": 0, "maximum": 120000}}, ["wait_ms"]),
    _schema({"shot": {"const": True}, "scale": SCALE, "save_as": {"type": "string"}}, ["shot"]),
    _schema({"wait_for": WAIT_FOR}, ["wait_for"]),
    _schema({"menu_select": MENU_SELECT}, ["menu_select"]),
]}
for variant in STEP["oneOf"]:
    variant["additionalProperties"] = False

TOOLS = [
    {"name": "zoids_launch",
     "description": "Start the PC port (build-rel/zoids_bl.exe) with its TCP "
                    "debug server and wait up to 40 s for ping. Only restarts its own game.",
     "inputSchema": _schema({
         "input": {"type": "string",
                   "description": "Passed to the exe as --input <value>."},
         "game": {"type": "string", "enum": ["bl", "vs3"], "description": "Omit for auto-detection."},
         "headless": {"type": "boolean", "default": False},
          "include_ui": {"type": "boolean",
                         "description": "Capture ImGui in headless MCP shots (defaults to true for headless runs)."},
          "garage_fx_log": {"type": "boolean",
                            "description": "Set ZOIDS_GARAGE_FX_LOG=1 for diagnostics in this game process."},
         "skip_movies": {"type": "boolean", "default": True},
         "window": {"type": "string", "pattern": "^[1-9][0-9]*x[1-9][0-9]*$", "default": "960x720"},
         "restart": {"type": "boolean", "default": True,
                     "description": "Set false to fail if our game is already running."},
         "extra_args": {"type": "array", "items": {"type": "string"},
                        "description": "Extra command-line arguments."},
     })},
    {"name": "zoids_press",
     "description": "Tap buttons for a few frames. Buttons: A B X Y Z L R "
                    "START UP DOWN LEFT RIGHT joined with '+'.",
     "inputSchema": _schema({
         "buttons": {"type": "string", "description": "e.g. 'A' or 'START+A'."},
         "frames": {"type": "integer", "default": 4, "minimum": 1},
         "wait_ms": {"type": "integer", "default": 250,
                     "description": "Sleep after the presses."},
         "repeat": {"type": "integer", "default": 1, "minimum": 1},
         "gap_ms": {"type": "integer", "default": 150,
                    "description": "Sleep between repeats."},
     }, required=["buttons"])},
    {"name": "zoids_hold",
     "description": "Hold buttons and/or set the analog stick until changed; "
                    "no arguments releases everything.",
     "inputSchema": _schema({
         "buttons": {"type": "string", "description": "e.g. 'UP+R'."},
         "x": {"type": "integer", "description": "Stick X."},
         "y": {"type": "integer", "description": "Stick Y."},
     })},
    {"name": "zoids_wait",
     "description": "Sleep ms (max 120000) to let animations or loading finish.",
     "inputSchema": _schema({
         "ms": {"type": "integer", "minimum": 0, "maximum": 120000},
     }, required=["ms"])},
    {"name": "zoids_shot",
     "description": "Screenshot as PNG (game writes a BMP, converted here). "
                    "scale defaults to 0.5; save_as also writes the PNG file.",
     "inputSchema": _schema({
         "scale": SCALE,
         "crop": {"type": "array", "items": {"type": "integer"}, "minItems": 4, "maxItems": 4,
                  "description": "[x,y,w,h] within the centred 1440x1080 design area."},
         "save_as": {"type": "string",
                     "description": "Optional output path (relative to repo)."},
     })},
    {"name": "zoids_set",
     "description": "Set a named debug int read by the game/port, e.g. "
                    "ui_off=1 hides the RmlUi interface.",
     "inputSchema": _schema({
         "name": {"type": "string"},
         "value": {"type": "integer"},
     }, required=["name", "value"])},
    {"name": "zoids_get",
     "description": "Read a named debug int from the game/port.",
     "inputSchema": _schema({
         "name": {"type": "string"},
     }, required=["name"])},
    {"name": "zoids_env",
     "description": "Battle weather/sky/lighting/fog. action: list (all vars + presets), "
                    "get/set name [value], preset name (clear, sunset, night, desert, volcano, "
                    "arctic, zi, overcast, dusk, auto), reset, frame (what the sky resolved to). "
                    "Vars: rain/snow 0..1 (-1 auto), sun_elev/sun_azim (deg, force custom sun), "
                    "cloud_coverage 0..1 (-1 auto), cloud_speed, haze, star, fog_blend, light, "
                    "dynamic_weather, weather_period, vfog, fog_density, fog_falloff, shadow_mode.",
     "inputSchema": _schema({
         "action": {"type": "string", "enum": ["list", "get", "set", "preset", "reset", "frame"]},
         "name": {"type": "string"},
         "value": {"type": "number"},
     }, required=["action"])},
    {"name": "zoids_state",
     "description": "Dump the game's debug state as pretty-printed JSON.",
     "inputSchema": _schema({"path": PATH})},
    {"name": "zoids_wait_for", "description": "Wait for a path to match; default: any non-null value.",
     "inputSchema": WAIT_FOR},
    {"name": "zoids_menu_select", "description": "Select a title-menu label (case-insensitive).",
     "inputSchema": MENU_SELECT},
    {"name": "zoids_sequence", "description": "Run steps in order. Return step logs and captured PNGs.",
     "inputSchema": _schema({"steps": {"type": "array", "items": STEP}}, ["steps"])},
    {"name": "zoids_log",
     "description": "Tail the game's stderr log (%TEMP%/zoids_mcp_game.txt); "
                    "grep filters lines case-insensitively.",
     "inputSchema": _schema({
         "lines": {"type": "integer", "default": 40},
         "grep": {"type": "string"},
     })},
    {"name": "zoids_quit",
     "description": "Stop the game we started, restore the INI backup "
                    "and clean up.",
     "inputSchema": _schema({})},
]

HANDLERS = {
    "zoids_launch": tool_launch,
    "zoids_press": tool_press,
    "zoids_hold": tool_hold,
    "zoids_wait": tool_wait,
    "zoids_shot": tool_shot,
    "zoids_set": tool_set,
    "zoids_get": tool_get,
    "zoids_env": tool_env,
    "zoids_state": tool_state,
    "zoids_wait_for": tool_wait_for,
    "zoids_menu_select": tool_menu_select,
    "zoids_sequence": tool_sequence,
    "zoids_log": tool_log,
    "zoids_quit": tool_quit,
}


# --------------------------------------------------------------------------
# JSON-RPC / MCP dispatch
# --------------------------------------------------------------------------

def _send(obj):
    sys.stdout.write(json.dumps(obj, ensure_ascii=False) + "\n")
    sys.stdout.flush()


def _result(rid, result):
    _send({"jsonrpc": "2.0", "id": rid, "result": result})


def _error(rid, code, message):
    _send({"jsonrpc": "2.0", "id": rid,
           "error": {"code": code, "message": message}})


def handle(msg):
    if not isinstance(msg, dict):
        _error(None, -32600, "invalid request")
        return
    rid = msg.get("id")
    if "id" not in msg:
        return                          # notification (initialized, etc.)
    method = msg.get("method")
    params = msg.get("params")
    if not isinstance(params, dict):
        params = {}
    if method == "initialize":
        _result(rid, {
            "protocolVersion": params.get("protocolVersion") or "2025-06-18",
            "capabilities": {"tools": {}},
            "serverInfo": {"name": "zoids", "version": "0.1"},
        })
    elif method == "ping":
        _result(rid, {})
    elif method == "tools/list":
        _result(rid, {"tools": TOOLS})
    elif method == "tools/call":
        name = params.get("name")
        args = params.get("arguments")
        if not isinstance(args, dict):
            args = {}
        handler = HANDLERS.get(name)
        if handler is None:
            _result(rid, {"content": [_text(f"unknown tool: {name}")],
                          "isError": True})
            return
        try:
            content = handler(args)
            _result(rid, {"content": content, "isError": False})
        except SequenceError as e:
            _result(rid, {"content": e.content, "isError": True})
        except Exception as e:
            log(f"tool {name} failed: {e}")
            _result(rid, {"content": [_text(str(e) or type(e).__name__)],
                          "isError": True})
    else:
        _error(rid, -32601, f"method not found: {method}")


def main():
    for stream in (sys.stdin, sys.stdout, sys.stderr):
        try:
            stream.reconfigure(encoding="utf-8")
        except Exception:
            pass
    try:
        sys.stdout.reconfigure(newline="\n")
    except Exception:
        pass
    log(f"repo={REPO} debug={HOST}:{PORT}")
    atexit.register(_cleanup)
    try:
        for line in sys.stdin:          # ends when stdin closes
            line = line.strip()
            if not line:
                continue
            try:
                msg = json.loads(line)
            except json.JSONDecodeError as e:
                _error(None, -32700, f"parse error: {e}")
                continue
            try:
                handle(msg)
            except Exception as e:
                log(f"internal error handling {msg.get('method')!r}: {e}")
                if isinstance(msg, dict) and "id" in msg:
                    _error(msg.get("id"), -32603, f"internal error: {e}")
    except KeyboardInterrupt:
        pass
    finally:
        _cleanup()                      # also runs via atexit; idempotent


if __name__ == "__main__":
    main()
