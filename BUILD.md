# Build Caper64

Use a short working path and run the commands from the checkout root. USA 1.0 and 1.1 share a launcher and renderer. Each cartridge revision requires its own game executable.

## Prerequisites

Use Git with submodules, Python 3.10 or later, CMake 3.22.1 or later and a C++20 toolchain. Use a Python virtual environment with `python -m pip install -r requirements.txt`. Internet access is needed to fetch dependency sources. The generator reads cartridge files locally.

* **Windows x64** uses Visual Studio 2022 with Desktop development with C++ and a Windows SDK. Enable long paths in Git if needed. Run the commands below in a developer shell with CMake on the path.
* **Linux x86-64** uses Ninja, GCC and Clang. On Ubuntu 22.04 the build packages include `build-essential cmake ninja-build clang lld pkg-config libsdl2-dev libvulkan-dev libdbus-1-dev libgl-dev librsvg2-dev libssl-dev libfreetype-dev libx11-dev libxrandr-dev libxi-dev libxext-dev zlib1g-dev`. Use a Vulkan driver for your GPU. AppImage creation also requires `squashfs-tools`.

## Build

```sh
python -m scripts.build --fetch --ui-only
python -m scripts.build --rom "/path/to/USA-1.0.z64" --rom "/path/to/USA-1.1.z64"
```

The first command checks out the revisions in `config/*lock.json` under `external/` and builds the launcher and cartridge service. The second builds N64Recomp, checks the cartridge hashes, generates the local CPU and audio files and builds the native binaries. The first run downloads the ares audio source and license and verifies their hashes.

One `--rom` works for development. Packaging requires both revisions. Subsequent builds can omit the ROM arguments to reuse the generated files.

If you generated files before the interrupt handler update, repeat the build command with `--rom` for each installed revision. This refreshes the registry and boot definitions together.

Keep `generated/`, `external/`, ROMs, save files and local profiles out of version control. Do not distribute cartridge extracts or generated sources.

### Choose the CPU implementation

| Build | Command after generation |
| --- | --- |
| Recompilation (default) | `python -m scripts.build` |
| C++ decompilation | `python -m scripts.build --cpu decomp` |

For a first build of the decompilation, append `--cpu decomp` to the command with the ROM paths. Each CPU implementation has a separate build folder per platform and revision, such as `build/game-win-1.1` and `build/game-decomp-win-1.1`.

Both builds use the same local revision headers, registry, audio and device support. Only the recompilation compiles the generated CPU function bodies.

The C++ routines are grouped by subsystem under `src/decomp/`. Each `module.json` pairs function names with their USA 1.0 and 1.1 addresses. The build checks these maps against the local registry and writes the bindings into the build directory. Hardware entries belong to the shared host in `src/game/`.

## Package and check

Run the commands for your host platform. The packaging step checks all archived files against the staging list and writes checksums and a file inventory in `dist/`. Use an empty output location for each release. Never keep user data under `dist/`.

**Windows**

```powershell
python -m scripts.package windows
python -m scripts.check_package dist/Caper64-0.1.3-Windows-x64 "C:\ROMs\USA-1.0.z64" "C:\ROMs\USA-1.1.z64"
```

**Linux**

```sh
python -m scripts.package linux
python -m scripts.check_package dist/Caper64-0.1.3-Linux-x64 /path/to/USA-1.0.z64 /path/to/USA-1.1.z64
```

For the AppImage, download the [x86-64 type 2 runtime](https://github.com/AppImage/type2-runtime/releases) to `build/runtime-x86_64` and run `python -m scripts.package appimage`. The required SHA-256 is `617aa77314d57c8b8e4fae9c3f0b35af7b30d5529cb69e98f64f92510ed98a46`. A newer runtime needs a separate review. The AppImage expects the same system libraries as the tarball. Use the tarball if FUSE is unavailable.

To package the decompilation, add `--cpu decomp` to each `scripts.package` invocation, including the AppImage step. Use `dist/decomp/` in the `scripts.check_package` paths. Both variants keep the same filenames for RecompLauncher, so keep their output directories separate.

The package test checks the manifest, imports, rejection of invalid files, all three cartridge byte orders and a local support report. It runs with a disposable profile and never starts gameplay. Check controller input, saves, sound, scene transitions and completion separately before release.
