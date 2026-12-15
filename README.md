<h1 align="center">
  <img src="art/banner.jpg" alt="Caper64" width="100%">
</h1>

<p align="center">
  <strong>Scooby-Doo! Classic Creep Capers</strong> for Nintendo 64, running natively on Windows and Linux.
</p>

> [!IMPORTANT]
> Caper64 does **not** include a ROM or any original game assets. You’ll need a ROM dumped from your own US cartridge.

> [!NOTE]
> We used AI to help write and test code, draft translations and prepare documentation.

<p align="center">
  <a href="#get-started">Get started</a> ·
  <a href="#controls">Controls</a> ·
  <a href="#enhancements">Enhancements</a> ·
  <a href="#languages">Languages</a> ·
  <a href="#saves">Saves</a> ·
  <a href="#help">Help</a> ·
  <a href="#n64-decompilation-100-match">100% N64 match</a> ·
  <a href="BUILD.md">Build from source</a>
</p>

<p align="center">
  <a href="https://github.com/TK22-26/Caper64/releases/download/v1.0/Caper64-1.0-Windows-x64.zip"><img src="art/windows.svg" height="46" alt="Download Caper64 for Windows x64 (ZIP)"></a>
  <a href="#linux"><img src="art/linux.svg" height="46" alt="Linux x64 setup for the AppImage or tarball"></a>
</p>

<p align="center">
  <a href="art/launcher.png"><img src="art/launcher.png" width="49%" alt="Caper64 launcher with Select ROM beneath the title"></a>
  <a href="art/settings.png"><img src="art/settings.png" width="49%" alt="Enhancements menu with the aspect ratio selected and contextual help on the right"></a><br>
  <sub>Select your ROM in the launcher. Open settings at any time during play.</sub>
</p>

## Get started

Download **[Caper64 1.0](https://github.com/TK22-26/Caper64/releases/tag/v1.0)** for [Windows](#windows) or [Linux](#linux), or [build it from source](BUILD.md). The release includes SHA-256 checksums for all three packages.

### 1. Check your setup

| What you need | Details |
| --- | --- |
| Computer | 64-bit Windows or x86-64 Linux with a Vulkan-capable GPU and current drivers |
| Cartridge | *Scooby-Doo! Classic Creep Capers* for Nintendo 64, USA **1.0** or **1.1** |
| ROM file | An unmodified **16 MiB** dump in `.z64`, `.n64` or `.v64` format. Extract any archive first. |

### 2. Open Caper64

#### Windows

Download the [Windows x64 ZIP](https://github.com/TK22-26/Caper64/releases/download/v1.0/Caper64-1.0-Windows-x64.zip), extract it and open **`Caper64.exe`**. Keep the `bin`, `languages` and `ui` folders beside it. Install the [Microsoft Visual C++ x64 runtime](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist) if needed.

#### Linux

| Package | Start the launcher |
| --- | --- |
| [AppImage](https://github.com/TK22-26/Caper64/releases/download/v1.0/Caper64-1.0-Linux-x64.AppImage) | Run `chmod +x Caper64-1.0-Linux-x64.AppImage`, then `./Caper64-1.0-Linux-x64.AppImage`. |
| [Tarball (.tar.gz)](https://github.com/TK22-26/Caper64/releases/download/v1.0/Caper64-1.0-Linux-x64.tar.gz) | Extract the archive, open the extracted folder in a terminal and run `./AppRun`. This also works without FUSE. |

### 3. Solve the mystery

1. Choose **Select ROM**. Caper64 checks the file locally and stores a normalized copy in your profile.
2. Choose **Play**. The launcher minimizes when the game appears in its own window.
3. On the first Controller Pak prompt, choose **Yes** to create a save note. Use **Save** in the game’s pause menu before you leave.

## Controls

Use a controller or move with **WASD**. On the keyboard, **J** and **K** are the N64 A and B buttons. **Start** or **Enter** opens the game’s pause menu.

Open Caper64 settings with **Back + Start** or **Esc**. Use the shoulder buttons or **Page Up / Page Down** to switch tabs. The menu shows the controls for each screen.

- View or change bindings in the launcher under **Controllers**.
- Switch between a window and your last fullscreen mode with **F11** or **Alt + Enter**.
- Your controller stays active when you switch apps. Enable **Video → Pause when inactive** to pause instead.

## Enhancements

Start with the original framing, timing and English text. **Enhancements** in the launcher and the in-game menu use the same profile. Every option starts off in a new profile.

| Option | What changes |
| --- | --- |
| Language | Choose from [10 languages](#languages) for the launcher, settings and game text. |
| Aspect ratio | Widen the 3D view to 16:9, 16:10, 21:9 or 32:9, or match the display. **Widescreen breaks geometry in some scenes.** Choose **Original (4:3)** to avoid this. |
| High refresh rate | Interpolate movement at the display rate or select 60, 90, 120, 144, 165 or 240 FPS. Game logic and sound keep their original timing. |
| Upscaling | Use AMD FSR 1 to reconstruct a higher-resolution picture when the source is smaller than the output. |
| Save backups | Keep up to ten previous Controller Pak images for each cartridge revision. [Restore a backup](#saves) from the launcher. |
| Controller profiles | Remember bindings, button labels, stick tuning and vibration for each controller family. |
| Button icons | Show the connected controller’s symbols in Caper64 menus. The game’s own prompts use N64 buttons. |
| Vibration | Set the strength of a pulse when courage changes. Requires a compatible gamepad. |

**Restore Classic defaults** in either menu returns to English and switches the enhancements off. Your save data, backups and custom bindings are kept.

### Picture and window size

Open **Video → Window mode** in either menu. **Windowed** is resizable. **Borderless** fills the desktop at its current resolution. **Fullscreen** lets you select a supported monitor resolution. Confirm a new custom fullscreen size within 15 seconds to keep it.

**Resolution** sets internal detail independently of the window and aspect ratio. Choose **Window** for automatic scaling or **1x**, **2x** or **4x** for a fixed scale. With FSR 1 on, **Window** chooses a lower internal scale when possible. Fixed scales are respected.

The HUD stays centered in widescreen, and 2D screens keep their original shape. High refresh is limited by the display and GPU. Camera cuts, pauses and some transitions can skip interpolation.

Windows builds with [NVIDIA DLSS Frame Generation](BUILD.md#nvidia-dlss-frame-generation-on-windows) offer an experimental 2× mode under **High refresh rate**. It requires a supported GPU, Windows hardware scheduling and NVIDIA’s separate runtime.

## Languages

All **10 languages** are included. Choose **Enhancements → Language** in the launcher or during play. The launcher and game text switch together. Voices stay in English.

- English (default)
- Simplified Chinese · 简体中文
- Russian · Русский
- Spanish · Español
- Brazilian Portuguese · Português (Brasil)
- German · Deutsch
- Japanese · 日本語
- French · Français
- Polish · Polski
- Korean · 한국어

## Saves

Each ROM revision has its own virtual Controller Pak. Continue to save in the game. **Save backups** keeps a copy of the previous Pak when a changed save reaches disk. All three files share one Pak. The first save on a blank Pak has no earlier save to copy.

To roll back, close the game and open **Enhancements → Restore a save backup** in the launcher. Choose a local date and time, check the USA revision, then confirm. Restoring replaces **all three files** and keeps a copy of the current Pak so you can undo the restore.

For a manual backup, close the game and copy your **`saves`** folder.

### Change the data folder

Open **Game → Settings** in the launcher. Choose **Change directory** to pick a folder or **Portable folder** to keep everything beside Caper64 in `userdata/`. Review the destination and choose **Copy and restart**. Caper64 copies missing ROMs, saves, backups and settings. Your originals and any files already at the destination stay in place.

Keep your data folder private. To move a portable installation, take the entire package, `userdata/` and `Caper64-storage-location.txt` with you.

- **Windows** uses `%LOCALAPPDATA%\Caper64`.
- **Linux** uses `$XDG_DATA_HOME/Caper64` or `~/.local/share/Caper64`.

## Help

| Question | What to try |
| --- | --- |
| Why was my ROM rejected? | Check the region, file size and [supported formats](#1-check-your-setup). A patched dump can have a different checksum. |
| Where did my save go? | Check the active ROM revision and [profile folder](#saves). Choose **Change ROM** between sessions to switch revisions. |
| Where’s my controller? | In the launcher, select your device under **Controllers**. During play, press **Esc**, choose **Controls → First available** and press **Enter** to reconnect. |
| Why is a [language](#languages) missing? | Extract the full ZIP or tarball, including `languages`, and reopen Caper64. |
| Can I close the launcher? | Yes. The game keeps running. Reopen Caper64 with the same profile to reconnect. |

## How it works

Caper64 runs the game’s logic as native C++ recovered through decompilation. It reads the original assets from your local ROM and uses [RT64](https://github.com/rt64/rt64) for graphics. See [BUILD.md](BUILD.md) to build it yourself.

## N64 decompilation (100% match)

All **931 CPU functions** match the original code byte for byte in **USA 1.0** and **USA 1.1**. Each block represents one function. Green marks the **868** compiled from C and blue marks the **63** written in MIPS assembly.

<p align="center">
  <a href="matching/README.md#how-to-read-the-results"><img src="matching/progress.svg" width="100%" alt="N64 function map in address order. All 931 functions match in both revisions."></a>
</p>

[Verify the CPU code without a ROM](matching/README.md#quick-check-without-a-rom) · [Compare a complete cartridge image](matching/README.md#rebuild-your-cartridge)

## Credits and license

| Project | Contribution |
| --- | --- |
| [N64Recomp](https://github.com/N64Recomp/N64Recomp) and [ares](https://github.com/ares-emulator/ares) | Audio microcode translation and vector operations |
| [RT64](https://github.com/rt64/rt64) | Vulkan rendering and frame interpolation |
| [AMD FidelityFX FSR 1](https://github.com/GPUOpen-Effects/FidelityFX-FSR) | Optional spatial upscaling |
| [NVIDIA Streamline](https://github.com/NVIDIA-RTX/Streamline) | Optional DLSS Frame Generation integration on Windows |
| [RmlUi](https://github.com/mikke89/RmlUi) and [Dear ImGui](https://github.com/ocornut/imgui) | Desktop launcher and in-game settings |
| [Jet Force Gemini Recomp](https://github.com/TK22-26/JetForceGemini-Recomp) | Launcher and distribution design |
| [FrightWorks](https://github.com/FrightWorks/FrightWorks-no100f) | README inspiration |

Original project contributions use the [MIT license](LICENSE). Dependencies retain their [own licenses and notices](THIRD_PARTY_NOTICES.md).

Caper64 is an independent fan project. It is unaffiliated with the original developers, publishers and rights holders. All game content and trademarks belong to their respective owners.
