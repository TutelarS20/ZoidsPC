**Thank you, [Jumar Macato](https://github.com/jmacato/ZoidsVSTwo), for the Zoids VS. II decompilation that made this port possible.**

# Zoids PC

![A blue Zoid drifting through the rain at night, sparks flying across the wet pavement](docs/night-drift.jpg)

[**Download for Windows x64**](https://github.com/TutelarS20/ZoidsPC/releases/download/v0.1.23-alpha/ZoidsPC-v0.1.23-alpha-win64.zip) · [**Download for Android ARM64**](https://github.com/TutelarS20/ZoidsPC/releases/download/v0.1.23-alpha/ZoidsPC-v0.1.23-alpha-android-arm64.apk) · [Release notes](https://github.com/TutelarS20/ZoidsPC/releases/latest)

**Android alpha** requires Android 13 or later, ARM64 and Vulkan 1.3. Open the launcher and import your own VS III ISO, GCM or CISO. The public APK excludes personal Paint Workshop layers. See [Android setup](docs/ANDROID.md).

Play **Zoids VS III** on PC. Add **Battle Legends** to unlock its story in Mission Mode. Both stories support single-player play and experimental two-player online co-op in this build.

## VS III cheats

Open **Options > Game > Cheats** for pilot and Zoid rewards. Unlock All grants access to rewards without completing stages. Enable Weapons by Mount separately to choose weapons by attachment type in the local garage. Leave Options to save the settings.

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

**Built-in VS III English text** · Load the original Japanese disc in the PC or Android port. Auto uses the English catalog for story dialogue, choices, briefings and other supported text. Select Japanese for original text. Translations set in Spanish take priority over English. Some labels are part of images and can still appear in Japanese.

**Optional disc patch for PC** · [Download Traceytrace’s patch](https://www.romhacking.net/translations/6799/). In Setup or Reinstall, select your clean Japanese disc, then choose the downloaded RAR, ZIP or extracted .xdelta. The original disc image stays unchanged.

ISO, GCM and unpatched CISO work directly. RVZ, NKit and CISO with an English patch require [DolphinTool](https://dolphin-emu.org/download/). If automatic detection fails, select DolphinTool.exe or Dolphin.exe from the same installation to enable Next.

## Updates

The launcher checks GitHub on startup. Select **Update** beside the version to download, verify and restart. Close the game first. Saves, game data, mods and settings stay in place.

## Bug reports

Choose **Report a bug** in the launcher or **Start → Report a bug** in the game. After a crash, the launcher offers the same form. Review the GitHub draft before posting. Logs, screenshots and saves stay in the local ZIP until you share it.

## Mission Mode · Online co-op

Update both PCs to the same build and game data. Mission Mode now uses story protocol 3. Older co-op builds cannot join. Start the game normally on a LAN or ZeroTier network and open **Mission Mode**.

1. Both players choose **VS III** or **Battle Legends** first. The host selects **Host**, then starts a new story or loads a save. The room opens after the final selection.
2. The guest selects **Join**, enters the host's IPv4 address and selects **Connect** (UDP 29452). The campaign starts automatically when the two players connect. Press Back to cancel while connecting.

The optional scripts still use `save-lan`. The equivalent command-line options are `--coop-story --host` and `--coop-story --join HOST_IP` with `--direct --game vs3`. For Battle Legends both players also pass `--campaign bl`.

Both players need Battle Legends data for that story. When hosting from the menu, the host controls dialogue and saves in the active profile. Both players use the native Farm. Mission lets the guest borrow a Zoid and parts without consuming the host’s inventory. The host can use **System → Close Room** in Farm to continue solo. Use **Entry** and **Setting** to prepare independently. The Battle shop is unavailable. Select **Ready** on both PCs to deploy. Press A or B while waiting to edit again. The guest keeps their last selection during the session if the next mission allows it. The original lead pilot and escort survival conditions still apply.

## Zoids Battle · Online co-op

**2–4 players · Normal difficulty · Experimental**

Use the same build on a shared LAN or private VPN. Everyone needs VS III. Battle Legends is optional.

1. The host selects **Zoids Battle → Load** or **New** and enters Farm.
2. Select **System → Host Room** and share the host’s LAN or VPN IPv4 address. Press B to cancel while waiting.
3. Guests select **Zoids Battle → Join** at the title, enter the address and connect. The default port is UDP 29452.
4. The host presses A to start with the connected players. A full room starts automatically. Each seat requires a different Zoid owned by the host. The room holds up to four players.
5. Prepare in Farm and select **Ready** on each PC. BP, purchases, installed equipment and campaign progress belong to the host’s active game.

In combat, the lower left shows one health bar per teammate. Ping is the round-trip time to the host in milliseconds. A guest sees their own round-trip time on the host's row.

**System → Close Room** returns to solo play. **Close & Save** opens the native save screen. Select the same slot and confirm to keep your changes on disk. This path uses the ordinary card and leaves older separate Squad files untouched. Update all PCs to Squad protocol 35.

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

Based on the Zoids VS. III decompilation by Jumar Macato: https://github.com/jmacato/ZoidsVSThree

[AGPL-3.0-only](LICENSE) · [Notices](NOTICE) · [Credits](CREDITS.md). The license excludes the original game assets.
