# Caper64 credits and notices

The [MIT license](LICENSE) covers original project contributions. The components below retain their own licenses. Source checkouts include notices under `third_party/`. Packaged builds carry notices under `licenses/` and `ui/`.

## N64 matching tools

The optional [N64 matching build](matching/README.md) downloads [decompals’ MIPS GCC 2.7.2, release v0.1](https://github.com/decompals/mips-gcc-2.7.2/releases/tag/v0.1) and [MIPS binutils 2.6, release v0.3](https://github.com/decompals/mips-binutils-2.6/releases/tag/v0.3) to the local build directory. Their source trees include the GNU General Public License version 2 in [GCC COPYING](https://github.com/decompals/mips-gcc-2.7.2/blob/v0.1/COPYING) and [binutils COPYING](https://github.com/decompals/mips-binutils-2.6/blob/v0.3/COPYING). The [toolchain configuration](matching/config/toolchain.json) records archive and executable hashes.

The build also invokes locally installed GNU MIPS cross-binutils. [objdiff](https://github.com/encounter/objdiff) is an optional external comparison tool. These tools stay outside the PC packages.

## Native code

* [N64Recomp](https://github.com/N64Recomp/N64Recomp/tree/ffb39cdad1da5de07eaaa48bd1db4a89a7986771) provides RSPRecomp for audio microcode and the original guest register layout adapted in `src/game/cpu.hpp`. See `n64recomp/` for the tool and its dependencies.
* The audio runtime adapts selected scalar vector operations from [ares](https://github.com/ares-emulator/ares/tree/9408cb43d4948fc3ea6e152a307a34348df3fe04), under the ISC license. See `ares-rsp/LICENSE`.
* [RT64](https://github.com/rt64/rt64/tree/5473732a822a4423b5696e7cb18fecc425a59875) provides native rendering. The launcher and host use the nlohmann/json header at that revision. See `rt64-candidate/` and `nlohmann-json/`. The renderer build adapts the upload worker lifetime, Linux portal shutdown and SDL2 drawable size handling. It also adapts framebuffer transfer formats, presentation, interpolation, spatial upscaling and optional motion, depth and HUD capture. The notice collection includes upstream dependency and tool notices for the pinned source tree.
* [AMD FidelityFX Super Resolution 1.0.2](https://github.com/GPUOpen-Effects/FidelityFX-FSR/tree/a21ffb8f6c13233ba336352bdff293894c706575) supplies `ffx_a.h` and `ffx_fsr1.h` for the optional EASU spatial shader. Copyright © 2021 Advanced Micro Devices, Inc. The MIT license is in `fsr1/LICENSE`. Caper64 integrates the shader into RT64’s final video output.
* [NVIDIA Streamline 2.14.16](https://github.com/NVIDIA-RTX/Streamline/tree/625db07d4bca5abc67d781c42af7e7fb0761f1b6) provides MIT-licensed headers for the optional Windows DLSS Frame Generation integration. See `streamline/LICENSE`. NVIDIA supplies the runtime DLLs separately under its [own terms](https://github.com/NVIDIA-RTX/Streamline/blob/v2.14.16/external/ngx-sdk/license.txt). Caper64 packages exclude those DLLs.
* Windows includes SDL2 2.26.3 and the x64 shader compiler from RT64's pinned DXC dependency. See `rt64-candidate/src/contrib/mupen64plus-win32-deps/SDL2-2.26.3/COPYING.txt` and `dxc/`. The shader compiler notices come from [DirectXShaderCompiler](https://github.com/microsoft/DirectXShaderCompiler/tree/0dc8d9060df41901dbfa5ad7190da03e33d09518).
* Linux uses system SDL2, OpenGL, Vulkan, D-Bus, librsvg and [GLib](https://docs.gtk.org/glib/) (LGPL-2.1-or-later). The optional AppImage uses the [type 2 runtime](https://github.com/AppImage/type2-runtime/tree/fedfad51acc2860b2916a1eef32ba4a500ff31ef). See `appimage/LICENSE`.

On Windows the RT64 build omits the Direct3D validator preload and corrects the path buffer length for wide characters. The game uses Vulkan on both platforms.

## Launcher

* [JFG Recomp](https://github.com/TK22-26/JetForceGemini-Recomp/tree/aa7ea72948c5b60d464a64bbb71b6b3046a47470) provided a reference for launcher and release infrastructure. Its MIT notice is included in `jfg/LICENSE` and `ui/JFG-LICENSE.txt`.
  The Windows gamepad integration follows its SDL controller discovery and XInput filtering approach in `include/jfg/runtime/sdl_controller_backend.hpp` at that revision.
  The independent window design follows the December 8 preview for [JFG issue 58](https://github.com/TK22-26/JetForceGemini-Recomp/issues/58) in the local working tree based on that revision.
  The high-refresh renderer adapts the [JFG v1.5.2](https://github.com/TK22-26/JetForceGemini-Recomp/tree/680c2d28796ac3b45977cbc2178555153110f2f6) transform upload check, character tracking, frame timing and alternating render targets for Caper64's graphics commands. The same MIT notice applies.
* The compact controller menu uses [Dear ImGui](https://github.com/ocornut/imgui) from the pinned RT64 checkout. See `rt64-candidate/src/contrib/imgui/LICENSE.txt` for its MIT license.
* [RmlUi](https://github.com/mikke89/RmlUi/tree/ba95ffe8bfb6370efb2cdcca927eaad4710c5413) is used under its MIT license. See `ui/RmlUi-LICENSE.txt`.
* Portions of this software are copyright © The FreeType Project (www.freetype.org). All rights reserved. [FreeType](https://github.com/freetype/freetype/tree/526ec5c47b9ebccc4754c85ac0c0cdf7c85a5e9b) is used under the FreeType License. See `ui/FreeType-LICENSE.txt`.
* Creepster, Fredoka and JetBrains Mono come from [Google Fonts](https://github.com/google/fonts/tree/66928797f271fed5ee428544e7229685e2d90127) under the SIL Open Font License 1.1. The original notices are in `launcher/assets/fonts/` in source and `ui/fonts/` in packages. Caper UI Medium is a renamed, static instance of Fredoka at weight 500 and width 100.
* Caper UI Fallback combines renamed subsets of [Noto Sans](https://github.com/notofonts/noto-fonts/tree/ffebf8c1ee449e544955a7e813c54f9b73848eac) and [Noto Sans CJK](https://github.com/notofonts/noto-cjk/tree/523d033d6cb47f4a80c58a35753646f5c3608a78) under the SIL Open Font License 1.1. The notices are in `launcher-fonts/Noto-Sans-LICENSE` and `launcher-fonts/Noto-CJK-LICENSE`. See `third_party/launcher-fonts/provenance.json` in the source tree for the source files, changes and hashes.

## Game text

The fan translations in `languages/` use glyphs rasterized from Noto Sans Bold and Noto Sans CJK Medium (Simplified Chinese, Japanese and Korean) under the SIL Open Font License 1.1. The font revisions, source hashes and notices are the same as for Caper UI Fallback above. The game reads the English text, original lettering, voices and staff names from the player's cartridge.

The MIT license does not grant rights to the original game, its script, characters, artwork, audio or trademarks. Players supply their own game data.
