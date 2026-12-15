#!/usr/bin/env python3
"""Launch straight to the GARAGE (FARM, ENTRY, SETTING, or PAINT WORKSHOP).

Route (verified): main menu -> A (ZOIDS BATTLE) -> A (LOAD) -> A (save slot) -> garage.
The cursor then sits on SETTING; A enters SETTING (cursor starts on EXIT);
PAINT WORKSHOP is LEFT, DOWN x4, A from there (the 5th row of the left list).

  python garage.py --shot garage.bmp
  python garage.py --view setting --shot setting.bmp
  python garage.py --view paint --paint-ini my_paint.ini --keep-open
"""
import argparse, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import Game, SceneError, add_common_args, finish


def main():
    ap = add_common_args(argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter))
    ap.add_argument("--view", choices=["farm", "entry", "setting", "paint"], default="farm")
    ap.add_argument("--slot", type=int, default=0, help="save slot: extra DOWN presses before choosing")
    ap.add_argument("--step-wait", type=float, default=2.5, help="seconds after each menu press")
    ap.add_argument("--settle", type=float, default=6.0, help="seconds after launch before pressing")
    a = ap.parse_args()
    g = Game("garage", a, env_extra={"ZOIDS_MENU_SCENE": "1"}, menu_scene=1)
    try:
        g.start()
        time.sleep(a.settle)
        w = a.step_wait
        g.press("A", 4, w)                      # ZOIDS BATTLE
        g.press("A", 4, w)                      # local LOAD
        for _ in range(a.slot):
            g.press("DOWN", 4, 0.6)
        g.press("A", 4, 6.0)                    # save slot -> garage
        if a.view == "entry":
            g.press("LEFT", 4, 1.0)
            g.press("A", 4, 3.0)
        elif a.view in ("setting", "paint"):
            g.press("A", 4, 4.0)                # SETTING
        if a.view == "paint":
            g.press("LEFT", 4, 1.0)             # cursor from RESET/EXIT back to the left list (ZOIDS)
            for _ in range(4):
                g.press("DOWN", 4, 1.0)         # ZOIDS, WEAPON, OPTION, SUB PARTS -> hidden PAINT WORKSHOP row
            g.press("A", 4, 3.0)                # opens the paint workshop
        return finish(g, a, "garage:" + a.view)
    except SceneError as e:
        return finish(g, a, "garage:" + a.view, ok=False, error=str(e))


if __name__ == "__main__":
    sys.exit(main())
