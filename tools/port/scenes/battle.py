#!/usr/bin/env python3
"""Launch straight into a BATTLE (the demo battle driven by the ZOIDS_DEMO_* variables).

  python battle.py --shot battle.bmp
  python battle.py --stage 21 --zoid 34 --seed 1 --no-ai --wait 10 --shot battle.bmp
  python battle.py --zoid 34 --zoid2 12 --keep-open

--stage  map index 0..99 (default 21)         --zoid / --zoid2  zoid type ids 0..299 (default 34; zoid2 = opponent)
--seed   HSD random seed (deterministic run)  --no-ai           the AI does nothing (static scene for A/B captures)
Valid ids are the rows of etc/n_Zoid.dat (zoids) and the map-info table of the disc (stages).
"""
import argparse, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import Game, SceneError, add_common_args, finish


def main():
    ap = add_common_args(argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter))
    ap.add_argument("--stage", type=int, default=21)
    ap.add_argument("--zoid", type=int, default=34)
    ap.add_argument("--zoid2", type=int, default=None)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--no-ai", action="store_true")
    ap.add_argument("--settle", type=float, default=14.0, help="seconds to let the battle load and start")
    a = ap.parse_args()
    env = {"ZOIDS_MENU_SCENE": "0", "ZOIDS_DEMO_NOW": "1", "ZOIDS_DEMO_STAGE": str(a.stage),
           "ZOIDS_DEMO_ZOID": str(a.zoid), "ZOIDS_DEMO_SEED": str(a.seed)}
    if a.zoid2 is not None:
        env["ZOIDS_DEMO_ZOID2"] = str(a.zoid2)
    if a.no_ai:
        a.dbg.append("no_ai=1")
    g = Game("battle", a, env_extra=env, menu_scene=0)
    try:
        g.start()
        time.sleep(a.settle)
        return finish(g, a, "battle")
    except SceneError as e:
        return finish(g, a, "battle", ok=False, error=str(e))


if __name__ == "__main__":
    sys.exit(main())
