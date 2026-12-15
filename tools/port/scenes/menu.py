#!/usr/bin/env python3
"""Launch straight to the MAIN MENU.

  python menu.py --shot out.bmp                 # menu over the 3D scene (menu_scene=1, default)
  python menu.py --plain --shot out.bmp         # classic title -> press START -> menu
  python menu.py --cursor 2 --shot out.bmp      # move the cursor down 2 entries first
  python menu.py --keep-open                    # leave it running for other tools
"""
import argparse, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import Game, SceneError, add_common_args, finish


def main():
    ap = add_common_args(argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter))
    ap.add_argument("--plain", action="store_true", help="menu_scene=0: title screen, then press START")
    ap.add_argument("--cursor", type=int, default=0, help="press DOWN this many times (negative = UP)")
    ap.add_argument("--settle", type=float, default=8.0, help="seconds to let the menu scene settle")
    a = ap.parse_args()
    env = {} if a.plain else {"ZOIDS_MENU_SCENE": "1"}
    if a.plain:
        env["ZOIDS_MENU_SCENE"] = "0"
    g = Game("menu", a, env_extra=env, menu_scene=0 if a.plain else 1)
    try:
        g.start()
        time.sleep(a.settle)
        if a.plain:
            g.press("START", 4, 3.0)
        btn = "DOWN" if a.cursor >= 0 else "UP"
        for _ in range(abs(a.cursor)):
            g.press(btn, 4, 0.6)
        return finish(g, a, "menu")
    except SceneError as e:
        return finish(g, a, "menu", ok=False, error=str(e))


if __name__ == "__main__":
    sys.exit(main())
