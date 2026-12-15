# Build Caper64

Use a short working path and run the commands from the checkout root. USA 1.0 and 1.1 share a launcher and renderer. Each cartridge revision requires its own game executable.

## Prerequisites

Use Git with submodules, Python 3.10 or later, CMake 3.22.1 or later and a C++20 toolchain. The build scripts use only the Python standard library. Internet access is needed to fetch dependency sources. The generator reads cartridge files locally.

* **Windows x64** uses Visual Studio 2022 with Desktop development with C++ and a Windows SDK. Enable long paths in Git if needed. Run the commands below in a developer shell with CMake on the path.
* **Linux x86-64** uses Ninja, GCC, Clang, LLD and pkg-config. Install the development packages for SDL2, Vulkan, OpenGL, D-Bus, librsvg, GLib, FreeType, X11, Xrandr, Xi, Xext and zlib from your distribution. AppImage creation also requires `squashfs-tools`.

## Build

```sh
python -m scripts.build --fetch --ui-only
python -m scripts.build --rom "/path/to/USA-1.0.z64" --rom "/path/to/USA-1.1.z64"
```

The first command checks out the revisions in `config/*lock.json` under `external/` and builds the launcher and cartridge service. The second verifies the cartridge hashes, prepares the audio microcode locally with RSPRecomp, then builds the game from its C++ sources. The first run downloads the ares audio source and license and verifies their hashes.

The renderer also uses AMD FidelityFX FSR 1.0.2. CMake fetches two MIT-licensed shader headers, verifies both SHA-256 hashes and compiles the spatial upscaler with RT64’s DXC. To provide them offline, place [ffx_a.h and ffx_fsr1.h](https://github.com/GPUOpen-Effects/FidelityFX-FSR/tree/a21ffb8f6c13233ba336352bdff293894c706575/ffx-fsr) in `external/fsr1/`. FSR 1 needs no separate vendor runtime.

RT64’s Vulkan shaders use typed framebuffer transfers. CMake checks the pinned RT64 sources and generates variants for the actual color, depth and texel-buffer formats in the build directory. Leave the external checkout unchanged.

One `--rom` works for development. Packaging requires both revisions. Subsequent builds can omit the ROM arguments to reuse the generated files.

When upgrading from an earlier version, repeat the command with `--rom` once for each revision. For later changes to the C++ code, run `python -m scripts.build`.

Keep `generated/`, `external/`, ROMs, save files and local profiles out of version control. Do not distribute cartridge extracts or generated sources.

### Native game code

Caper64 builds the decompilation in `src/decomp/`. Each module maps its C++ functions to the original addresses in both US revisions. The build validates these maps and creates the dispatch table for the selected revision. The host under `src/game/` handles device access, interrupts, audio and text hooks.

The only program translated from the cartridge during the build is the audio processor’s microcode. RSPRecomp comes from the pinned N64Recomp source tree. The main CPU code comes entirely from this repository.

### Verify the original N64 program

The [matching build](matching/README.md) is an independent check of the two cartridge revisions. It uses a pinned MIPS compiler and assembler and runs separately from the PC build. On x86-64 Linux or WSL 2 with MIPS cross-binutils installed, run the following from the checkout root.

```sh
python3 matching/build.py setup
python3 matching/build.py cpu
python3 matching/build.py build --require-complete --rom "/path/to/your-game.z64"
```

The first two commands check the CPU program without a ROM. The third checks a full image and writes the local tracker to `build/matching/Progress.html`. Only the [summary graphic](matching/README.md#tests) is intended for the READMEs. Keep all other matching outputs private.

### Check the built-in refresh rate

Choose **Enhancements → High refresh rate** and move around a 3D room for at least five seconds. In the active profile’s `operations/game-*.log`, look for `Native high refresh`. It reports the target and the rate of successful presentations over four seconds. This measures what Caper64 sends to the display. The game still updates at 30 Hz.

Camera cuts and pauses clear motion history. If rendering falls behind, Caper64 skips late images. Under sustained load it spaces fewer images evenly across each update and returns to your chosen rate when the GPU catches up.

### NVIDIA DLSS Frame Generation on Windows

This experimental Vulkan path requests one generated frame per rendered frame. It uses the original game timing and pauses on menus, camera cuts and frames without valid scene data. It replaces RT64 interpolation for this mode. FSR 1 controls spatial upscaling separately.

Add `--dlssg` to the Windows build command. This fetches the MIT-licensed [Streamline 2.14.16 headers](https://github.com/NVIDIA-RTX/Streamline/tree/625db07d4bca5abc67d781c42af7e7fb0761f1b6/include) and verifies the SHA-256 hashes in `config/streamline.lock.json`. For offline builds, use `--streamline-sdk "C:\SDKs\Streamline"` instead and point at the folder containing `include\sl_dlss_g.h`. Include the option on subsequent builds to keep the integration enabled.

```powershell
python -m scripts.build --dlssg --rom "C:\ROMs\USA-1.0.z64" --rom "C:\ROMs\USA-1.1.z64"
```

The project builds the integration. NVIDIA supplies the runtime separately. Caper64 does not download or package the runtime.

1. Use a compatible NVIDIA GPU and driver with Vulkan 1.3. Enable **Hardware-accelerated GPU scheduling** in Windows graphics settings and restart Windows after changing it.
2. Obtain the [Streamline 2.14.16 SDK](https://github.com/NVIDIA-RTX/Streamline/releases/tag/v2.14.16) from NVIDIA and review its [runtime terms](https://github.com/NVIDIA-RTX/Streamline/blob/v2.14.16/external/ngx-sdk/license.txt). Use the signed production x64 files from one SDK release.
3. Create `bin\streamline\` under the extracted Windows application. Place only these six DLLs there. For an unpackaged build, create `streamline\` beside `caper64_renderer.dll`.

```text
bin/
  caper64_renderer.dll
  streamline/
    sl.interposer.dll
    sl.common.dll
    sl.dlss_g.dll
    sl.reflex.dll
    sl.pcl.dll
    nvngx_dlssg.dll
```

Restart the launcher and select **Enhancements → High refresh rate → DLSS Frame Generation**. When changing it during play, restart the game to activate it. If the files, signatures or hardware checks fail, Caper64 can still run at the original game rate. Choose a built-in refresh target to use built-in interpolation.

For a hardware check, keep the game window focused and move through a 3D room for a few seconds. Open and close the menu, then cross a camera transition. Check that movement and audio stay smooth.

In the active profile’s `operations/game-*.log`, look for `DLSS Frame Generation over 120 game frames`. It compares the rendered rate with the output rate reported by the driver during a continuous sample. After exit, `driver reports with extra frames` counts how often NVIDIA reported additional frames while the game supplied valid scene data. Switching away from the game can suspend frame generation.

## Interface text and language packs

The two native launchers and the compact settings menu share the ordered UTF-8 catalogs in `include/scooby/ui/`. Keep the English keys and each translated row aligned, including the numbered placeholders. Both UI fonts are bundled so building requires no system font downloads. Their sources and licenses are recorded in `third_party/launcher-fonts/provenance.json`.

The nine `.c64lang` files in `languages/` contain fan translations and glyphs rendered from Noto fonts. The launcher build and release packages use only the files listed in `config/languages.lock.json` and verify their SHA-256 hashes. Keep working files and cartridge extracts out of this folder.

English comes from the player's cartridge. The launcher checks each pack at startup and the game checks it against the selected revision. In the C6L3 format, an empty record keeps the player's original text or lettering. The game lays out translated dialogue before drawing it and updates image labels on a copy in memory. Older C6L1 and C6L2 packs still load.

## Profile locations

For a single run, use `--profile <folder>` to select an existing profile or `--portable` to use `userdata/`. An external `RECOMPLAUNCHER_DATA` path takes precedence. These overrides do not copy files. Without an override, Caper64 reads its saved location, checks for a neighboring `portable.txt`, then falls back to the platform default. On Linux, the location record and portable folder live next to the AppImage or in the extracted application directory. The launcher needs write access there to remember changes.

## Package and check

Run the commands for your host platform. The packaging step checks all archived files against the staging list and writes checksums and a file inventory in `dist/`. Use an empty output location for each release. Never keep user data under `dist/`.

The repository root holds `.recomp.json` for [recomp.fyi](https://recomp.fyi/spec). It describes the N64 decompilation and PC source port together. Each package includes [`recomplauncher.json`](recomplauncher.json) beside the Windows executable or Linux `AppRun`, including inside the AppImage. When changing `VERSION`, update the AppImage name in the launcher manifest and the filenames in both guides.

**Windows**

```powershell
python -m scripts.package windows
python -m scripts.check_package dist/Caper64-1.0-Windows-x64 "C:\ROMs\USA-1.0.z64" "C:\ROMs\USA-1.1.z64"
```

**Linux**

```sh
python -m scripts.package linux
python -m scripts.check_package dist/Caper64-1.0-Linux-x64 /path/to/USA-1.0.z64 /path/to/USA-1.1.z64
```

For the AppImage, download the [x86-64 type 2 runtime](https://github.com/AppImage/type2-runtime/releases) to `build/runtime-x86_64` and run `python -m scripts.package appimage`. The required SHA-256 is `617aa77314d57c8b8e4fae9c3f0b35af7b30d5529cb69e98f64f92510ed98a46`. A newer runtime needs a separate review. The AppImage expects the same system libraries as the tarball. Use the tarball if FUSE is unavailable.

The package test checks the manifest, imports, rejection of invalid files, all three cartridge byte orders and a local support report. It runs with a disposable profile and never starts gameplay. Check controller input, saves, sound, scene transitions and completion separately before release.

On a machine with a display and Vulkan, add `--renderer` to either package check to verify that the renderer reads the saved language, volume, backup setting and aspect ratio at startup. This check uses a hidden window and needs no ROM.
