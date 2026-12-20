# Credits

This project stands on other people's work. Below is everything the PC port uses that others made, what it is licensed under, and where it lives in the repository.

## Zoids VS. II decompilation

- **Author:** Jumar Macato
- **Licence:** The port, like upstream `main` by Jumar Macato, uses AGPL-3.0-only. See [`LICENSE`](LICENSE) and [`NOTICE`](NOTICE) for this distribution.
- **Source:** https://github.com/jmacato/ZoidsVSTwo
- **Used for:** the base of this project — the decompiled game code, the build tool and the findings the PC port is built on.

## Ground-Truth Ambient Occlusion

- **Reference:** Jorge Jimenez, Xian-Chun Wu, Angelo Pesce and Adrian Jarabo, *Practical Real-Time Strategies for Accurate Indirect Occlusion* (2016).
- **Used for:** the horizon-based visibility integral in `port/shaders/gtao.frag`; no external shader code is included.

## The Real-time Volumetric Cloudscapes of Horizon Zero Dawn

- **Reference:** Andrew Schneider and Nathan Vos (Guerrilla Games), *The Real-time Volumetric Cloudscapes of Horizon Zero Dawn*, Advances in Real-Time Rendering in Games, SIGGRAPH 2015 — https://advances.realtimerendering.com/s2015/index.html
- **Used for:** the cloud model in `port/shaders/sky_impl.glsl`: a weather map, base shape plus erosion noise, a sun light march with Beer–Powder lighting, and a Henyey–Greenstein phase. No code or assets were copied; the port's shaders are its own implementation of the published technique.

## Nubis: Evolved

- **Reference:** Andrew Schneider (Guerrilla Games), *Nubis, Evolved: Real-Time Volumetric Clouds for Skies, Environments, and VFX*, Advances in Real-Time Rendering in Games, SIGGRAPH 2022.
- **Used for:** the cloud cost work in `port/shaders/sky_cache_map.glsl`, `sky_cache_resolve.frag`, `sky_cached.frag` and `port/src/gfx.c`: a cached sky with progressive phases, wind and camera reprojection, and an adaptive bake rate. It is our own implementation; no code was copied.

## Volumetric Fog (froxels)

- **Reference:** Bartłomiej Wroński (Ubisoft), *Volumetric Fog: Unified Compute Shader-Based Solution to Atmospheric Scattering*, Advances in Real-Time Rendering in Games, SIGGRAPH 2014.
- **Used for:** the froxel fog in `port/shaders/post.frag` and `port/shaders/froxel_scan.frag`: an exponential-slice volume, inject / integrate / apply, and temporal jitter with history reprojection. The integration is a prefix scan run in fragment shaders. It is our own implementation; no code was copied.

## Dual-Kawase bloom

- **Reference:** Marius Bjørge (ARM), *Bandwidth-Efficient Rendering*, SIGGRAPH 2015.
- **Used for:** the down/up filter chain in `port/shaders/bloom.frag`. The soft-knee threshold is the common quadratic knee used in Unity's post-processing, and the firefly weight is Brian Karis's 1/(1+luma) average. Our own implementation; no code was copied.

## Interactive dust wakes

- **Inspiration:** the "Godot Volumetric Floor" ground-fog demo (`cheap_ground_fog_or_not`), shared with the project as a zip. Its author is not named and it has no licence file, so none of its code or assets are used.
- **Used for:** the idea behind `port/shaders/dust_sim.frag`: a small shallow-water style simulation around the camera, where moving bodies stir the medium. The port's version is its own implementation of standard techniques (semi-Lagrangian advection, continuity and vorticity confinement), and it drives dust density inside the froxel volume instead of a fog mesh.

## Wet Floor Overlay with Puddles

- **Author:** gennai (https://gennai.itch.io)
- **Licence:** MIT
- **Used for:** the terrain's wet film in `port/shaders/geom.frag`, including the early wetness response, procedural film normal and grazing reflection.

Copyright (c) 2026 gennai (https://gennai.itch.io)

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.

## Kenney “Input Prompts” 1.0

- **Author:** Kenney (www.kenney.nl)
- **Licence:** CC0 1.0 (public domain) — http://creativecommons.org/publicdomain/zero/1.0/
- **Source of the files:** taken as SVG from Ryan C. Gordon's ControllerImage repository, https://github.com/icculus/ControllerImage (`art/kenney/gamepad`: xboxseries/xboxone/xbox360, ps5/ps3, switchpro/joyconpair, gamecube, generic), and rasterised to 96 px PNG.
- **Used for:** the button icons for the controls and the on-screen button guides.
- **In the repo:** `port/assets/ui/glyphs` (see `port/assets/ui/glyphs/LICENSE-Kenney.txt`).
- **Note:** Kenney asks — but does not require — to be credited. If you find these useful, you can support the work at www.kenney.nl/donate.

## Orbitron

- **Author:** The Orbitron Project Authors (Matt McInerney)
- **Licence:** SIL Open Font License 1.1
- **Source:** https://github.com/theleagueof/orbitron
- **Used for:** the interface font.
- **In the repo:** `port/assets/ui/fonts/Orbitron-Variable.ttf`; the licence text is in `port/assets/ui/fonts/OFL-Orbitron.txt`.

## Noto Sans

- **Author:** The Noto Project Authors
- **Licence:** SIL Open Font License 1.1
- **Source:** https://github.com/notofonts/latin-greek-cyrillic
- **Used for:** the interface text font.
- **In the repo:** `port/assets/ui/fonts/NotoSans-Variable.ttf`; the licence text is in `port/assets/ui/fonts/OFL.txt`.

## WDXL Lubrifont TC

- **Author:** The WDXL Lubrifont Project Authors
- **Licence:** SIL OFL 1.1 — see `port/assets/ui/fonts/OFL-WDXLLubrifontTC.txt`
- **Source:** https://github.com/NightFurySL2001/WD-XL-font
- **Used for:** body text in the interface, with Noto Sans as fallback.
- **In the repo:** `port/assets/ui/fonts/WDXLLubrifontTC-Regular.ttf`; obtained from Google Fonts.

## Zen Dots

- **Author:** The Dots Project Authors
- **Licence:** SIL OFL 1.1 — see `port/assets/ui/fonts/OFL-ZenDots.txt`
- **Source:** https://github.com/googlefonts/zen-dots
- **Used for:** small stat values in DU / MB / DF fields.
- **In the repo:** `port/assets/ui/fonts/ZenDots-Regular.ttf`; obtained from Google Fonts.

## Droid Sans (`font_western.bin`)

- **Author:** Google
- **Licence:** Apache License 2.0
- **Used for:** the GameCube IPL font replacement, built with Dolphin's `gc-font-tool`.
- **In the repo:** the licence text is in `port/assets/font_western-LICENSE.txt`.

## Dear ImGui 1.93.0

- **Author:** Omar Cornut
- **Licence:** MIT
- **Source:** https://github.com/ocornut/imgui (tag `v1.93.0`)
- **Used for:** the PC interface (battle HUD, menus, OPTION screen, and F1 overlay).
- `port/ui/imgui_impl_gfx` is adapted from Dear ImGui's `imgui_impl_sdlgpu3.cpp` (MIT, Copyright (c) 2014-2026 Omar Cornut).

## lunasvg 3.5.0 and plutovg

- **Authors:** Samuel Ugochukwu (lunasvg) and the plutovg contributors
- **Licence:** MIT (notices included in the dependency source)
- **Source:** https://github.com/sammycage/lunasvg
- **Used for:** rasterizing the vector battle HUD from SVG at runtime. lunasvg bundles plutovg.
- **Dependency:** `deps/lunasvg-3.5.0`.

## Lua 5.4.7

- **Authors:** PUC-Rio (R. Ierusalimschy, L. H. de Figueiredo, W. Celes)
- **Licence:** MIT
- **Source:** https://www.lua.org
- **Used for:** the sandboxed mod scripts.
- **Location:** `deps/lua-5.4.7` (not in the repository; downloaded from https://www.lua.org/ftp/lua-5.4.7.tar.gz).

## SDL 3.4

- **Author:** Sam Lantinga and the SDL contributors
- **Licence:** zlib licence
- **Source:** https://libsdl.org
- **Used for:** the window, input, audio and GPU layer of the port.

## Vulkan-Headers vulkan-sdk-1.4.363.0

- **Author:** Khronos Group and contributors
- **Licence:** Apache License 2.0 or MIT
- **Source:** https://github.com/KhronosGroup/Vulkan-Headers
- **Used for:** Vulkan API declarations for the native renderer.

## volk vulkan-sdk-1.4.363.0

- **Author:** Arseny Kapoulkine and contributors
- **Licence:** MIT
- **Source:** https://github.com/zeux/volk
- **Used for:** loading the Vulkan API at runtime.

## Vulkan Memory Allocator 3.5.0

- **Author:** Advanced Micro Devices, Inc. and contributors
- **Licence:** MIT
- **Source:** https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator
- **Used for:** Vulkan memory allocation.

## NVIDIA Streamline 2.14.16 (DLSS Super Resolution)

- **Author:** NVIDIA Corporation
- **Licence:** NVIDIA Streamline SDK and DLSS runtime terms; see [`LICENSE.txt`](port/third_party/streamline/LICENSE.txt) and [`DLSS-runtime-license.txt`](port/third_party/streamline/DLSS-runtime-license.txt).
- **Source:** https://github.com/NVIDIA-RTX/Streamline/releases/tag/v2.14.16
- **Used for:** the Vulkan port loads only DLSS Super Resolution through manual hooking; DLSS Frame Generation and Reflex are not loaded. SDK headers and the applicable licenses are kept in `port/third_party/streamline/`. The build copies the four signed runtime files (`sl.interposer.dll`, `sl.common.dll`, `sl.dlss.dll`, `nvngx_dlss.dll`) beside `zoids_bl.exe` from the local `ZOIDS_STREAMLINE_RUNTIME_DIR` (defaults to ignored `build-rel/`); these binaries are not committed. Keep the license texts with any packaged binaries and distribute the SDK only as incorporated into the game, not as a standalone package.

## Zoids VS III English text

[English translation by Jumar Macato](https://github.com/jmacato/ZoidsVSThree/tree/8d298a8ab47cadee8237c79fcf2890cb624fec77/translation), copyright 2026 Jumar Macato, AGPL-3.0-only. The port converts the English JSON fields to keys for its runtime text renderer. To regenerate from that revision, run `python tools/port/vs3_english.py PATH/TO/ZoidsVSThree/translation`. Add `--verify PATH/TO/data-vs3` to check the source fields against an extracted Japanese disc.

## Zoids VS III English patch v1.00

- **Author:** Traceytrace (2023)
- **Source:** https://gbatemp.net/threads/zoids-vs-iii-translation-project.623971/
- **Donations:** https://ko-fi.com/traceytrace
- **Used for:** reading VS III's English text while studying a VS III content port. The launcher can apply a player's own copy; the patch itself is not redistributed here.

## VCDIFF decoder

- **Authors:** Zoids PC contributors
- **Licence:** MIT — see [`LICENSE-vcdiff.txt`](port/deps/vcdiff/LICENSE-vcdiff.txt).
- **Specification:** [RFC 3284](https://www.rfc-editor.org/rfc/rfc3284), with xdelta3's per-window Adler-32 checksums.
- **Used for:** applying the player-provided VS III `.xdelta` patch without needing a separate patching program. Supports uncompressed VCDIFF with the standard code table.

## HD portrait pack (optional, not in this repository)

- **Made with:** Google Gemini (4x anime-style upscale of the game's own 25 character portraits, dumped with `ZOIDS_TEX_DUMP`; alpha restored by hand on the story busts)
- **Used for:** an optional local texture pack, loaded from `textures/` next to the exe. Turn it off with `hd_textures = 0` in `zoids_pc.ini` or `--no-hd-textures`. Since it is derived from the game's art, it is not redistributed here.

## Zoids: Battle Legends / Zoids VS. II / VS III

The original games are © TOMY / Takara Tomy and their developers. This project needs your own copy of the game and ships none of its data.

The optional local `data-vs1` legacy-color assets are copied from the user's own
Battle Legends and Zoids Vs. I disc extractions. They are not distributed with this repository.

---

That is everyone we know of. If you spot a missing or wrong credit, please open an issue — we will happily fix it.

The background portrait converter uses bc7enc by Richard Geldreich Jr., from https://github.com/richgel999/bc7enc_rdo (b9438627eef73a1157e84201b6fa6eb2ffd6d9f0). See port/third_party/bc7enc/LICENSE.
