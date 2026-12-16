**Thank you, [Jumar Macato](https://github.com/jmacato/ZoidsVSTwo), for the Zoids VS. II decompilation that made this port possible.**

# Zoids PC

![A blue Zoid drifting through the rain at night, sparks flying across the wet pavement](docs/night-drift.jpg)

[**Download for Windows x64**](https://github.com/krisis111/ZoidsPC/releases/download/v0.1.16-alpha/ZoidsPC-v0.1.16-alpha-win64.zip) · [Release notes](https://github.com/krisis111/ZoidsPC/releases/latest)

Play **Zoids VS III** on PC. Add **Battle Legends** to unlock its story in Mission Mode. Both stories are single-player.

## Paint Workshop and local mods

In VS III SETTING (local or online co-op), press X to cycle the selected Zoid's palettes. Open Paint Workshop to edit the eight colors and customize mounted parts. Choose Apply to save to this unit, or enter a preset name to reuse your design. The catalog includes 483 palettes across 83 models. Online play shares the selected palette, finish, body colors and individual mounted colors. All players need the same build and matching paint assets.

Open Mod Workshop in the launcher to install Reinforced Command Wolf 1.4 for local play. Read [the mod guide](docs/MODDING.txt) before loading a save with a variant.

## Import a GameCube save

With VS III installed, choose **Import save (.gci)** next to **Play**. Select your Japanese VS III Dolphin file, review the occupied slots and destination, then choose **Replace save**. This replaces system settings and all eight VS III slots, including empty ones. Battle Legends and the original GCI stay unchanged.

## Quick start

You'll need Windows 10 or 11 (64-bit), Vulkan or Direct3D 12, and about 2 GB per game. Game data isn't included.

1. Extract the **win64 ZIP** and run `zoids_launcher.exe`.
2. Choose your language. Spanish campaign text is included.
3. Select your Japanese **VS III** disc image or **Use existing data-vs3** if you've already extracted it.
4. Finish setup and press **Play**. On first launch, the game waits for missing Paint Workshop assets and shows progress. You can turn off **Prepare missing paint on the game loading screen** in launcher settings.

**Optional English translation** · [Download Traceytrace’s patch](https://www.romhacking.net/translations/6799/). In Setup or Reinstall, select your clean Japanese disc, then choose the downloaded RAR, ZIP or extracted .xdelta. The original disc image stays unchanged.

ISO, GCM and unpatched CISO work directly. RVZ, NKit and CISO with an English patch require [DolphinTool](https://dolphin-emu.org/download/). If automatic detection fails, select DolphinTool.exe or Dolphin.exe from the same installation to enable Next.

## Updates

The launcher checks GitHub on startup. Select **Update** beside the version to download, verify and restart. Close the game first. Saves, game data, mods and settings stay in place.

## Bug reports

Choose **Report a bug** in the launcher or **Start → Report a bug** in the game. After a crash, the launcher offers the same form. Review the GitHub draft before posting. Logs, screenshots and saves stay in the local ZIP until you share it.

## Zoids Battle · Online co-op

**2–4 players · Normal difficulty · Experimental**

Use the same build on a shared LAN or private VPN. Everyone needs VS III. Battle Legends is optional.

1. Open **Zoids Battle → Online**.
2. **Host** — Select **Host → Load Game** or **New Game**, choose a save slot and share your PC's LAN or VPN IPv4 address.
3. **Guests** — Select **Join** and enter the host's IPv4 address.
4. **Host** — Select **Start Co-op**. A full team starts automatically.

The host keeps the shared save. Choose **Load** to continue. The default port is UDP 29452.

<details>
<summary>Graphics and startup options</summary>

- **Setup wizard** — Download optional FSR, XeSS or DLSS components.
- **Settings → Launch options** — Change language, fullscreen, opening movies or renderer. Vulkan is the default.
- **Config → Rendering** — Select an upscaler in-game.

</details>

<details>
<summary>Build from source</summary>

Install CMake, Ninja and LLVM-MinGW. Put the [dependencies](port/CMakeLists.txt) in a `deps` folder beside the repository.

```powershell
cmake -S port -B build-rel -G Ninja -DCMAKE_BUILD_TYPE=Release -DENABLE_DEBUG_MENU=ON -DCMAKE_C_COMPILER=x86_64-w64-mingw32-clang -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-clang++
cmake --build build-rel
.\build-rel\zoids_launcher.exe
```

[Modding guide](docs/MODDING.txt)

</details>

---

Based on the Zoids VS. II decompilation by Jumar Macato: https://github.com/jmacato/ZoidsVSTwo

[AGPL-3.0-only](LICENSE) · [Notices](NOTICE) · [Credits](CREDITS.md). The license excludes the original game assets.
