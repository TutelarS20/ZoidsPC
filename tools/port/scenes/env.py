#!/usr/bin/env python3
"""Control battle weather / sky / lighting / fog on a RUNNING game (debug port, default 47830).

  python env.py list
  python env.py preset sunset
  python env.py set rain 0.8 / set sun_elev 10 / set sun_azim 200 / set cloud_coverage 0.9
  python env.py reset
  python env.py shot out.png [scale]            # capture (BMP converted with PIL)
  python env.py sweep out_dir [scale]           # one capture per preset

Start a battle first:  python battle.py --keep-open   (see ENV.md for the variable list).
"""
import os, socket, sys, time

HOST, PORT = "127.0.0.1", int(os.environ.get("ZOIDS_DEBUG_PORT", "47830"))


def cmd(line, wait=0.3):
    with socket.create_connection((HOST, PORT), timeout=30) as s:
        s.sendall((line + "\n").encode())
        time.sleep(wait)
        return s.recv(8192).decode().strip()


def shot(path, scale="1"):
    path = os.path.abspath(path).replace("\\", "/")
    r = cmd(f"shot {path} {scale}", 3.0)
    try:
        from PIL import Image
        Image.open(path).convert("RGB").save(path, "PNG")
    except Exception as e:
        r += f" (convert failed: {e})"
    return r


def main(argv):
    if not argv:
        print(__doc__); return 1
    if argv[0] == "shot":
        print(shot(argv[1], argv[2] if len(argv) > 2 else "1")); return 0
    if argv[0] == "sweep":
        out = argv[1]; os.makedirs(out, exist_ok=True)
        for p in ["clear", "sunset", "night", "desert", "volcano", "arctic", "zi", "overcast", "dusk"]:
            cmd(f"env preset {p}"); time.sleep(1.5)
            print(p, shot(os.path.join(out, p + ".png"), argv[2] if len(argv) > 2 else "0.5"))
        return 0
    print(cmd("env " + " ".join(argv))); return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
