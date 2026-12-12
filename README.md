<h1 align="center"><img src="art/launcher.png" alt="Caper64. A moonlit mansion, glowing windows and the Select ROM button." width="100%"></h1>

<p align="center">
  <strong>Scooby-Doo! Classic Creep Capers</strong> for Nintendo 64, running natively on Windows and Linux.<br>
  An unofficial fan project. Bring your own USA cartridge dump.
</p>

<p align="center">
  <a href="#start-playing"><img alt="Windows x64 · ZIP" height="46" src="art/windows.svg"></a>
  &nbsp;
  <a href="#start-playing"><img alt="Linux x64 · AppImage or tar.gz" height="46" src="art/linux.svg"></a>
</p>

<p align="center">
  <a href="#controls">Controls</a> &nbsp; · &nbsp; <a href="#saves-and-settings">Saves</a> &nbsp; · &nbsp;
  <a href="#recomplauncher">RecompLauncher</a> &nbsp; · &nbsp; <a href="#build-from-source">Build</a> &nbsp; · &nbsp;
  <a href="THIRD_PARTY_NOTICES.md">Credits</a>
</p>

## Start playing

**Local preview 0.1.3** · Windows x64 and Linux x86-64. The complete campaign is awaiting playtesting.

1. Pick the build for your system and keep the entire package together.
2. Open **Caper64** and choose **Select ROM**. Use an unmodified 16 MiB USA 1.0 or 1.1 dump in `.z64`, `.v64` or `.n64` format. Extract zipped ROMs first.
3. Choose **Play**. The game opens in its own window. The launcher minimizes on the first frame. Use **Game → Select ROM** in the launcher to switch revisions between sessions.

| System | Open the game |
| --- | --- |
| Windows | Extract the ZIP and open `Caper64.exe`. Keep the `bin` and `ui` folders beside it. |
| Linux | Make the AppImage executable and run it. Or extract the tarball and run `./AppRun` from its folder. |

Use a Vulkan-capable GPU with a current driver. Windows also needs the [Microsoft Visual C++ x64 runtime](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist). The Linux preview targets Ubuntu 22.04 or later on x86-64. It uses SDL2, OpenGL 3.3, librsvg, DBus and OpenSSL 3. Linux opens gameplay in a separate window. Apply video and audio changes before starting a session. Windows keeps gameplay in the launcher window and supports live settings.

### Text language

English is the default. With compatible `.c64lang` files installed in a `languages` folder beside Caper64, choose **Game → Text language** before pressing Play. The standard package contains no translation files.

The latest pack format supports dialogue, pickups, inventory names, Controller Pak prompts, save and options menus, credit headings and selected signs. Episode cards keep their original lettering with a translated subtitle. Earlier packs cover dialogue, pickups and inventory names only. Voices and the launcher interface remain in English.

## Controls

| Action | Keyboard |
| --- | --- |
| Move | W A S D |
| A / B | J / K |
| Start / Z | Enter / Space |
| L / R | Q / E |
| C buttons | Arrow keys |
| D-pad up / down / left / right | I / M / U / O |

### Two ways to change settings

**While playing**, press **Back + Start** together or **Esc** to pause and open the controller menu over the game. **LB / RB** or **Page Up / Page Down** switch between Video, Audio, Controls and About. The panel on the right explains the highlighted setting.

| Action | Controller | Keyboard |
| --- | --- | --- |
| Move through the list | D-pad or left stick up / down | Up / Down |
| Adjust a setting or choose a binding column | D-pad or left stick left / right | Left / Right |
| Select or edit a binding | A | Enter |
| Back or resume | B | Esc |

Press **F11** to toggle fullscreen. Save through the original pause menu before choosing **Return to launcher**.

**In the launcher**, use the top bar to open detailed Video, Audio and Controllers windows. Choose **Controllers → Controller menu** or press **Back + Start** to try the in-game layout before playing. Windows supports XInput and SDL game controllers. Linux uses SDL.

**Nintendo Switch Pro Controller** — Open **Controllers → Controller mapping** to see the connected device. Leave **First connected** selected with one pad or choose the Pro Controller by name if you have several. Press **− and +** together for the menu, use **L / R** to switch tabs, **A** to select and **B** to go back.

Closing the launcher while playing leaves the game running. Reopen Caper64 with the same profile to reconnect. While a game is running, make changes in the game window.

## Saves and settings

The game uses a separate Controller Pak for each cartridge revision. Save from the original pause menu and close the game normally before copying your saves. Back up the `saves` folder before changing installations.

| System | Data folder |
| --- | --- |
| Windows | `%LOCALAPPDATA%\Caper64` |
| Linux | `$XDG_DATA_HOME/Caper64` or `~/.local/share/Caper64` |
| RecompLauncher | The directory it provides through `RECOMPLAUNCHER_DATA` |

ROM import verifies the cartridge locally by SHA-256 and keeps a normalized copy in `roms`. Game data stays on your computer. Keep that folder private. If a cartridge is rejected, check the region, revision and size. Send only the small local support report when reporting a problem.

## RecompLauncher

For local integration testing, enable Developer tools in [RecompLauncher](https://recomplauncher.com/) and use **Add a build** on the extracted folder containing `recomplauncher.json`. Choose your cartridge for Easy Setup. The manifest declares the two Pak files, settings and language preference for backup. You can also start Caper64 directly.

## Build from source

See [BUILD.md](BUILD.md) for pinned tools, local generation, packaging and checks. No compiler or Python installation is needed to use a prebuilt package.

## Credits

Caper64 uses [N64Recomp](https://github.com/N64Recomp/N64Recomp), [RT64](https://github.com/rt64/rt64) and [RmlUi](https://github.com/mikke89/RmlUi). The distribution design follows [Jet Force Gemini Recomp](https://github.com/TK22-26/JetForceGemini-Recomp). [FrightWorks](https://github.com/FrightWorks/FrightWorks-no100f) inspired the cross-platform presentation.

Original contributions are available under the [MIT license](LICENSE). See [third-party notices](THIRD_PARTY_NOTICES.md) for other components. This project is independent of the original developers, publishers and rights holders. All game content and trademarks belong to their respective owners. No ROM or original game assets are included.
