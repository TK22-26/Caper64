<h1 align="center">
  <img src="art/banner.jpg" alt="Caper64" width="100%">
</h1>

<p align="center">
  <strong>Scooby-Doo! Classic Creep Capers</strong> for Nintendo 64, running natively on Windows and Linux.<br>
  Bring your own USA cartridge dump. Caper64 includes no ROM or original game assets.
</p>

<p align="center">
  <a href="#get-started">Get started</a> ·
  <a href="#controls">Controls</a> ·
  <a href="#saves">Saves</a> ·
  <a href="#recomplauncher">RecompLauncher</a> ·
  <a href="#help">Help</a> ·
  <a href="BUILD.md">Build from source</a>
</p>

<p align="center">
  <a href="#windows"><img src="art/windows.svg" height="46" alt="Windows x64 setup for the ZIP"></a>
  <a href="#linux"><img src="art/linux.svg" height="46" alt="Linux x64 setup for the AppImage or tarball"></a>
</p>

<p align="center">
  <a href="art/launcher.png"><img src="art/launcher.png" width="49%" alt="Caper64 launcher with Select ROM beneath the title"></a>
  <a href="art/settings.png"><img src="art/settings.png" width="49%" alt="Controller menu with Video settings on the left and help for the selected setting on the right"></a><br>
  <sub>Choose a cartridge in the launcher, then try the controller menu before you play.</sub>
</p>

## Get started

**Preview 0.1.3** is in local playtesting. Public downloads are pending. You can [build Caper64 from source](BUILD.md) or use an existing preview package.

### 1. Check your setup

| What you need | Details |
| --- | --- |
| Computer | 64-bit Windows or x86-64 Linux with a Vulkan-capable GPU and current drivers |
| Cartridge | *Scooby-Doo! Classic Creep Capers* for Nintendo 64, USA **1.0** or **1.1** |
| ROM file | An unmodified **16 MiB** dump in `.z64`, `.n64` or `.v64` format. Extract any archive first. |

### 2. Open Caper64

#### Windows

Extract the entire ZIP and open **`Caper64.exe`**. Keep the `bin` and `ui` folders beside it. Install the [Microsoft Visual C++ x64 runtime](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist) if needed.

#### Linux

The Linux build targets Ubuntu 22.04 and uses SDL2, OpenGL 3.3, Vulkan, librsvg, D-Bus and OpenSSL 3.

| Package | Start the launcher |
| --- | --- |
| AppImage | Run `chmod +x Caper64-0.1.3-Linux-x64.AppImage`, then `./Caper64-0.1.3-Linux-x64.AppImage`. |
| `.tar.gz` | Extract the archive, open the extracted folder in a terminal and run `./AppRun`. This also works without FUSE. |

### 3. Solve the mystery

1. Choose **Select ROM**. Caper64 checks the file locally and stores a normalized copy in your profile.
2. Choose **Play**. The launcher minimizes when the game appears in its own window.
3. On the first Controller Pak prompt, choose **Yes** to create a save note. Use **Save** in the game’s pause menu before you leave.

## Controls

**Start** opens the game’s own pause menu. **Back + Start** opens Caper64 settings over the paused game. On a Switch Pro Controller, press **− and +** together.

You can **Alt+Tab** and keep playing with your controller. The keyboard and mouse stay with the active app. Turn on **Video → Pause when inactive** to pause Caper64 when you switch away.

| In the game | Keyboard |
| --- | --- |
| Move | <kbd>W</kbd> <kbd>A</kbd> <kbd>S</kbd> <kbd>D</kbd> |
| A / B | <kbd>J</kbd> / <kbd>K</kbd> |
| Start / Z | <kbd>Enter</kbd> / <kbd>Space</kbd> |
| L / R | <kbd>Q</kbd> / <kbd>E</kbd> |
| C buttons | Arrow keys |
| D-pad up / down / left / right | <kbd>I</kbd> / <kbd>M</kbd> / <kbd>U</kbd> / <kbd>O</kbd> |
| Fullscreen | <kbd>F11</kbd> |

### Two ways to change settings

**In the launcher**, open **Video**, **Audio** or **Controllers** for detailed options and input mapping. Choose **Controllers → Controller menu** to practice the compact layout.

**While playing**, open the compact menu to adjust resolution, filtering, volume or controls. The panel on the right explains the highlighted setting.

| Caper64 menu | Controller | Keyboard |
| --- | --- | --- |
| Open | Back + Start | <kbd>Esc</kbd> or <kbd>F10</kbd> |
| Change tab | LB / RB, or L / R on Switch Pro | <kbd>Page Up</kbd> / <kbd>Page Down</kbd> |
| Select a row | D-pad or left stick up / down | ↑ / ↓ |
| Adjust a value | D-pad or left stick left / right | ← / → |
| Confirm | A | <kbd>Enter</kbd> |
| Go back or resume | B | <kbd>Esc</kbd> |

If the button marked **B** confirms a menu choice, open **Controls → Reverse A/B labels** with the keyboard and change it with **← / →**. In the launcher, use **Controllers → Controller mapping → A/B labels**. This changes button names and menu navigation while keeping your gameplay bindings. Older profiles with A and B exchanged start with reversed labels.

### Reconnect a controller

1. Press **Esc** and go to **Controls** with **Page Down** twice.
2. In the first row, use **← / →** to choose **First available**. The row shows whether a controller is connected. Numbered slots may be empty.
3. Press **Enter** on that row to reconnect. If a Bluetooth pad still won’t respond, turn it off and back on with **First available** selected. Press **Esc** to resume.

## Saves

Each ROM revision has its own virtual Controller Pak. Close the game normally before backing up the **`saves`** folder in your profile. Keep the **`roms`** folder private.

- **Windows** uses `%LOCALAPPDATA%\Caper64`.
- **Linux** uses `$XDG_DATA_HOME/Caper64` or `~/.local/share/Caper64`.
- **RecompLauncher** supplies a profile through `RECOMPLAUNCHER_DATA`.

## RecompLauncher

To try a local build in [RecompLauncher](https://recomplauncher.com/), enable **Settings → Developers → Developer tools**, choose **Add a build** and select the extracted folder containing `recomplauncher.json`. Choose your ROM in **Easy Setup**. Caper64’s [manifest](recomplauncher.json) lists both Controller Paks, settings and the text language preference for backup. See the [RecompLauncher guide](https://recomplauncher.com/sdk) for local build checks.

## Help

A Windows playthrough reached **100% completion** on USA 1.0 with the C++ build. Intermittent audio pops were most noticeable in the volcano. We’ve updated Windows playback and still need to check that area by ear.

| Question | What to try |
| --- | --- |
| Why was my ROM rejected? | Check the region, file size and [supported formats](#1-check-your-setup). A patched dump can have a different checksum. |
| Where did my save go? | Check the active ROM revision and [profile folder](#saves). Choose **Change ROM** between sessions to switch revisions. |
| Where’s my controller? | In the launcher, open **Controllers → Controller mapping**. Use **First connected** for one pad or select the device by name. During play, [reconnect from the Controls tab](#reconnect-a-controller). |
| Can I change the text language? | A standard build uses English. With a compatible `.c64lang` pack in `languages` beside the launcher, use **Game → Text language** before pressing Play. Voices stay in English. |
| Can I close the launcher? | Yes. The game keeps running. Reopen Caper64 with the same profile to reconnect. |

## How it works

Caper64 has two CPU builds. The default recompilation uses **N64Recomp**. The decompilation uses **914 recovered C++ routines** across 14 modules. Both share the launcher, 14 hardware services, audio code and **RT64** renderer. See [BUILD.md](BUILD.md) to choose a build.

## Credits and license

| Project | Contribution |
| --- | --- |
| [N64Recomp](https://github.com/N64Recomp/N64Recomp) and [ares](https://github.com/ares-emulator/ares) | Recompilation tools and audio vector operations |
| [RT64](https://github.com/rt64/rt64) | Vulkan rendering |
| [RmlUi](https://github.com/mikke89/RmlUi) and [Dear ImGui](https://github.com/ocornut/imgui) | Desktop launcher and in-game settings |
| [Jet Force Gemini Recomp](https://github.com/TK22-26/JetForceGemini-Recomp) | Launcher and distribution design |
| [FrightWorks](https://github.com/FrightWorks/FrightWorks-no100f) | README inspiration |

Original project contributions use the [MIT license](LICENSE). Dependencies retain their [own licenses and notices](THIRD_PARTY_NOTICES.md).

Caper64 is an independent fan project. It is unaffiliated with the original developers, publishers and rights holders. All game content and trademarks belong to their respective owners.
