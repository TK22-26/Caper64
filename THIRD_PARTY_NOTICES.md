# Caper64 credits and notices

The [MIT license](LICENSE) covers original project contributions. The components below retain their own licenses. Source checkouts include notices under `third_party/`. Packaged builds carry notices under `licenses/` and `ui/`, with font licenses beside their fonts.

## Native code

* [N64Recomp](https://github.com/N64Recomp/N64Recomp/tree/ffb39cdad1da5de07eaaa48bd1db4a89a7986771) provides the CPU and RSP translators and the basis for the generated ABI header. See `n64recomp/` for the tool and its dependencies.
* The audio runtime adapts selected scalar vector operations from [ares](https://github.com/ares-emulator/ares/tree/9408cb43d4948fc3ea6e152a307a34348df3fe04), under the ISC license. See `ares-rsp/LICENSE`.
* [RT64](https://github.com/rt64/rt64/tree/5473732a822a4423b5696e7cb18fecc425a59875) provides native rendering. The launcher and host use the nlohmann/json header at that revision. See `rt64-candidate/` and `nlohmann-json/`. The renderer build adapts the upload worker lifetime, Linux portal shutdown and SDL2 drawable size handling. The notice collection includes upstream dependency and tool notices for the pinned source tree.
* Windows includes SDL2 2.26.3 and the x64 shader compiler from RT64's pinned DXC dependency. See `rt64-candidate/src/contrib/mupen64plus-win32-deps/SDL2-2.26.3/COPYING.txt` and `dxc/`. The shader compiler notices come from [DirectXShaderCompiler](https://github.com/microsoft/DirectXShaderCompiler/tree/0dc8d9060df41901dbfa5ad7190da03e33d09518).
* Linux uses system SDL2, OpenGL, Vulkan, D-Bus, librsvg and OpenSSL 3. The optional AppImage uses the [type 2 runtime](https://github.com/AppImage/type2-runtime/tree/fedfad51acc2860b2916a1eef32ba4a500ff31ef). See `appimage/LICENSE`.

On Windows the RT64 build omits the Direct3D validator preload and corrects the path buffer length for wide characters. The game uses Vulkan on both platforms.

## Launcher

* [JFG Recomp](https://github.com/TK22-26/JetForceGemini-Recomp/tree/aa7ea72948c5b60d464a64bbb71b6b3046a47470) provided a reference for launcher and release infrastructure. Its MIT notice is included in `jfg/LICENSE` and `ui/JFG-LICENSE.txt`.
  The Windows gamepad integration follows its SDL controller discovery and XInput filtering approach in `include/jfg/runtime/sdl_controller_backend.hpp` at that revision.
  The independent window design follows the December 8 preview for [JFG issue 58](https://github.com/TK22-26/JetForceGemini-Recomp/issues/58) in the local working tree based on that revision.
* The compact controller menu uses [Dear ImGui](https://github.com/ocornut/imgui) from the pinned RT64 checkout. See `rt64-candidate/src/contrib/imgui/LICENSE.txt` for its MIT license.
* [RmlUi](https://github.com/mikke89/RmlUi/tree/ba95ffe8bfb6370efb2cdcca927eaad4710c5413) is used under its MIT license. See `ui/RmlUi-LICENSE.txt`.
* Portions of this software are copyright © The FreeType Project (www.freetype.org). All rights reserved. [FreeType](https://github.com/freetype/freetype/tree/526ec5c47b9ebccc4754c85ac0c0cdf7c85a5e9b) is used under the FreeType License. See `ui/FreeType-LICENSE.txt`.
* Creepster, Fredoka and JetBrains Mono come from [Google Fonts](https://github.com/google/fonts/tree/66928797f271fed5ee428544e7229685e2d90127) under the SIL Open Font License 1.1. The original notices are in `launcher/assets/fonts/` in source and `ui/fonts/` in packages.

The MIT license does not grant rights to the original game, its characters, artwork, audio or trademarks. Players supply their own game data.
