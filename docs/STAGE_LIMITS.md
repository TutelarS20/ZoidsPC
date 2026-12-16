# VS III stage size audit

Run `python -I port/tools/stage_limits.py <data-vs3> stages.csv` from the release source directory. Inputs are installed little-endian collision files. Width and depth are in game units. The grid includes empty cells. Geometry dimensions are the bounds of collision vertices, which can include walls or inaccessible regions. Neither measures playable area.

| Sample from 97 stages | Grid X by Z | Geometry X by Z |
| --- | --- | --- |
| st60 | 3700 by 3700 | 3700 by 3700 (largest bounding rectangle) |
| st31 | 200 by 7440 | about 200 by 7427 (longest) |
| st97 and st99 | 5000 by 5000 | 2500 by 2500 |

## Constraints

* `include/ground_collision.h` stores 16-bit counts for vertices and polygons, up to 65,535 each per .xb. Polygon index 0xffff ends a list. The largest observed counts are 9,353 vertices (st27) and 15,933 polygons (st18). Visual geometry is separate.
* `src/collision/sColPrologue.c` loads a whole grid. Horizontal extent equals cells times cell spacing on each axis. Budget four bytes per cell plus the lists of 16-bit polygon indices, geometry and runtime assets. At spacing 20, an 8000-square grid alone takes 640,000 bytes. Increasing spacing instead of cell count can increase collision candidates. Check index arithmetic and query cost before scaling.
* `port/game/stage_surface.h` samples a 1024 by 1024 contact-material grid at four units per cell. Outside [-2048, 2048) on either axis, it returns the stage background material. Only st31 has vertices outside that range. Three stages have grid cells beyond it. This is a material fallback, not a wall.
* Terrain culling in `src/stage/grdCamChkR.c` and object culling in `src/stage/s_grd.cpp` depend on view and mode. Test distant geometry, radar scale, minimap, spawns, AI and mission boundaries separately.

## Prototype

Start with 3500 to 4000 units per side centered at the origin. For an 8000 by 8000 experiment, split visual geometry into cullable sections, extend or rescale contact coverage, and test travel across corners, loading time and frame time. No custom map of that size has been validated.

Workshop does not register map packs yet. A loader would need stage metadata, scene and sky data, collision, object placement, spawn points and menu/radar integration. The scanner measures existing stages only.
