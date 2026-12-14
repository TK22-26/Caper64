# Matching the Nintendo 64 game

[![Both US cartridges match. 868 functions compile from C and 63 assemble from MIPS.](progress.svg)](#how-to-read-the-results)

This directory reconstructs the N64 CPU program for both US revisions of *Scooby-Doo! Classic Creep Capers*. You can verify the CPU code from a source checkout alone. With your own cartridge dump, you can also rebuild the entire image and compare every byte.

**Looking to play on Windows or Linux?** Use [the native Caper64 build](../BUILD.md). It has a separate C++ implementation, launcher, renderer and platform services.

## Quick check without a ROM

Run these commands from the root of the checkout in an **x86-64 Linux** environment, including WSL 2. You need Python 3.10 or newer, big-endian MIPS cross-binutils on your path and a kernel that runs 32-bit x86 executables. The historical compiler is statically linked. The Python scripts use only the standard library.

```sh
python3 matching/build.py setup
python3 matching/build.py cpu
```

The first command downloads [GCC 2.7.2](https://github.com/decompals/mips-gcc-2.7.2/releases/tag/v0.1) and [GNU assembler 2.6](https://github.com/decompals/mips-binutils-2.6/releases/tag/v0.3). It checks the archives and each executable against [the toolchain lock](config/toolchain.json). The build stores these tools locally in `build/matching/tools/`. It uses your `mips-linux-gnu-as`, `mips-linux-gnu-ld` and `mips-linux-gnu-objcopy` for the surrounding build. The disassembly baseline also uses `mips-linux-gnu-objdump`.

`cpu` compiles both revisions, links the code at its original addresses and checks the CPU region, mapped constants and five callback tables against [reference hashes](config/reference.json). Use `--revision 1.1` to check just that version. The result in `build/matching/us1.1/cpu/` is an ELF for inspection. Playing the game still requires your own ROM.

## Rebuild your cartridge

> [!IMPORTANT]
> Supply an unmodified 16 MiB US dump in `.z64`, `.v64` or `.n64` format. Keep the dump, all extracts and all build outputs private. This project supplies no ROM or original game assets.

```sh
python3 matching/build.py build --require-complete --rom "/path/to/your-game.z64"
python3 matching/build.py verify --require-complete
```

For a single run covering both cartridges, give `build` a second `--rom` argument. Both versions must pass before either result replaces a previous verified build. Use `-j 4` to change the number of concurrent compilations.

`verify` rechecks the saved outputs, their source files, compiler settings and linked symbols without recompiling. It runs with Python alone, including on Windows. Rebuild after editing the sources. A saved receipt records a local build. Recompile from a clean checkout to test reproducibility.

Open **`build/matching/Progress.html`** for the offline tracker. Select USA 1.0 or 1.1, search for a function or address, and open a tile to inspect its source, original location, build options and hashes. Each blue tile also explains the assembly routine’s purpose. Search for `callbacks` to show all 57 functions referenced by the five tables. Their detail panels link back to the table source and identify the slot or music command. The page reloads verified results while it is open. `Summary.svg` is a compact snapshot for this README.

| Output under `build/matching/us1.0/` or `us1.1/` | Contents |
| --- | --- |
| `game.z64` | Complete rebuilt image in big-endian cartridge order |
| `game.elf` | Linked program with symbols and data sections |
| `game.ld` and `game.map` | Linker script and resulting layout |
| `original.s` | Generated alignment and local data references, plus any requested fallback disassembly |
| `verification.json` | Source and artifact hashes, per-function matches, flags and coverage checks |

### How to read the results

| USA revision | Functions in C | Functions in MIPS | CPU bytes from C | CPU bytes from MIPS | CPU bytes from disassembly |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1.0 | 868 | 63 | 275,568 | 15,676 | 0 |
| 1.1 | 868 | 63 | 275,656 | 15,676 | 0 |

- **Matched C** means GCC generated the same machine code from a C function after linking. This covers **93.23% of functions** and **94.62% of CPU bytes** in each revision.
- **Matched MIPS** means the assembler generated the same code from a maintained assembly source file. CPU startup, cache operations, exception handling and some optimized math routines are examples. Assembly is a practical final form for code that accesses CPU registers directly. Further recovery in C is possible for other routines.
- **ROM assembly** means a routine still needs source. With `--require-complete`, the build fails if even one CPU instruction or mapped constant requires this fallback.

The CPU program includes **931 functions** and a 52-byte exception path that rejoins the handler after another function. Its bytes count toward MIPS coverage. It has its own comparison object but adds no function to the tracker. The 1,596 bytes of alignment padding in each CPU region are checked separately.

<details>
<summary>What makes up the 63 MIPS functions?</summary>

| Purpose | Functions | Bytes | Example |
| --- | ---: | ---: | --- |
| Startup | 1 | 60 | [Clear BSS and enter the game](asm/clear_bss_and_enter.s) |
| Fixed-point arithmetic and matrices | 16 | 7,664 | [Rotation and transform macros](asm/q12.inc) |
| Heap operations | 6 | 868 | [Allocate from the low end](asm/heap_take_low.s) |
| Spatial queries | 3 | 1,056 | [Sphere tests](asm/spatial.inc) |
| Resource decompression | 1 | 172 | [Yay0 decoder](asm/decode_yay0.s) |
| System services and low-level library routines | 29 | 4,864 | [Exception handler](asm/exception_handler.s) |
| 64-bit integer helpers | 7 | 940 | [Signed division](asm/signed_long_quotient.s) |

These routines total 15,624 bytes. The [exception fragment](asm/coprocessor_unusable.s) supplies the remaining 52. The classification describes the source in this checkout. It does not establish which language the original developers used. For instance, [heap fill](asm/heap_fill.s) has two countdown loops whose exact instruction order has yet to be reproduced in C.

</details>

The PC port maps 914 C++ routines. On the N64 side, 14 more entry points implement operations handled by the host on PC. Three other routines have distinct N64 boundaries for exception dispatch, thread cleanup and signed remainder. The two builds share address metadata. These results measure the original N64 program. Testing the native port is a separate task.

### What the build proves

The build follows the function-by-function matching workflow used by [A Bug’s Life for Nintendo 64](https://github.com/RetroReversing/a-bugs-life-n64-decomp/blob/main/README.md). Each C or assembly routine builds separately. The linker resolves symbols and relocations at the cartridge addresses. The verifier checks each function’s position, size and bytes, the complete CPU region including padding, and every byte of the reconstructed cartridge.

The source also reproduces 4,364 bytes of mapped read-only data. These comprise 33 jump tables with 831 entries, 125 double constants, two single-precision constants and 32 interrupt priority bytes. The verifier checks that each jump table stays within its owning function and that 2,950 direct calls land at known entry points. It also checks the destinations and delay slots of 6,600 direct jumps and branches in USA 1.0 and 6,606 in USA 1.1. The 71 register-based calls in each revision have no encoded destination to check.

The compiler also rebuilds **352 bytes in five callback tables**. The linker resolves 63 function pointers in these tables. The verifier checks the names, destinations and remaining fields separately from CPU instruction coverage. The checksums for constants and callbacks include each table’s address and size in big-endian order followed by its contents, in ascending address order.

The full build gets the header, boot firmware, signal processor programs, remaining game data and assets from your dump. It packs the binary input to the assembler separately, excluding the CPU program, recovered constant pools and callback tables. Byte equality establishes the emitted program for this toolchain. Original variable names, source structure and intent remain reconstructions. Some original paths use a pre-existing register or stack value. Preserve these details when matching and consult the comments in the affected routines.

<details>
<summary>Verified full-image SHA-256 hashes</summary>

| USA revision | Big-endian SHA-256 |
| --- | --- |
| 1.0 | `cd332c229fd4340653c296290d44a2de5c9a9ec951d1fef432ee863e6121a338` |
| 1.1 | `57c78af045f94f222b443359eb47f359b8478c5f4b497510b98c4c75ecc03041` |

</details>

### Follow a callback

| C table | Function pointers | What to look for |
| --- | ---: | --- |
| [Music commands](data/track_commands.c) | 45 | [The note reader](src/sequencer/music_read_note.c) uses the low seven bits of each command as its index. Command `0x80` ends the track. |
| [Room spawns](data/room_spawns.c) | 4 | The first and fourth entries create props with different contact behavior. |
| [Button codes](data/button_codes.c) | 8 | Six entries share a toggle handler. The other two advance the episode or toggle a courage boost. The input sequences stay in the cartridge data. |
| [Game audio](data/game_audio.c) | 3 | The game supplies its own setup, wait and submit hooks. |
| [Audio worker](data/worker_audio.c) | 3 | A pointer after the three default hooks selects the active set. |

## Work on a function

The [source index](config/modules.json) groups all 931 functions by subsystem. Within each group, functions follow their cartridge address order. For example, [episode saves](src/saves/), [Controller Pak menus](src/pak_menu/) and the [Pak file system](src/os_pak/) are separate groups. Use the same groups in the tracker.

[Named symbols](config/aliases.json) connect the source to the address map. For example, `gPlayer` is entry 4 in `gActorGroups`. Its label `D_800BBA80` gives the USA 1.1 address. The [address map](config/globals.json) gives `800BBA20` for USA 1.0. The same names appear in the linked ELF for either revision. A single address can mark the end of one resource and the beginning of the next. The same applies to the top of a downward-growing stack. For example, `gControllerStackTop` and `gInspectionTextDirectory` share an address. The controller thread uses the stack below that address.

For a short example, [packing an episode save](src/saves/pack_episode_save.c) shows how elapsed ticks become seconds. To follow the title screen timeout, see how [run_menu_pages](src/menus/run_menu_pages.c) passes the result through [open_title_menu](src/menus/open_title_menu.c) to [the title loop](src/presentation/run_title_loop.c), which starts a demo. The [scene layouts](include/scene_types.h) describe how scripts, collision and rendering share actors and joints.

C files live in `matching/src/<module>/<name>.c`. [Shared declarations](include/) describe the MIPS ABI and the recovered game structures. [Assembly sources](asm/) include startup, hardware services and hand-scheduled routines. The [layout](config/layout.json), [data symbols](config/globals.json) and [constant assignments](config/tables.json) cover both versions.

```sh
python3 matching/build.py check reset_pursuer --rom "/path/to/your-game.z64" --objects
python3 matching/build.py check heap_fill --candidate "/path/to/draft.c" --rom "/path/to/your-game.z64" --objects
```

A candidate is linked and compared on its own. A mismatch reports the first differing byte, word and sizes. The trial leaves the verified build alone. To move a routine from assembly to C, keep only its accepted source in the tree and run the strict build against both revisions. An existing source that fails to compile or match always stops the build.

`--objects` writes separate original and linked ELF objects with a local [objdiff](https://github.com/encounter/objdiff) configuration. A single trial writes under `us1.1/check/<name>/` for USA 1.1. For the entire program, use the following commands with a verified USA 1.1 build.

```sh
python3 matching/build.py verify --revision 1.1 --require-complete --objects
objdiff-cli report generate -p build/matching/us1.1 -o build/matching/us1.1/report.json
```

The comparison objects contain the resolved instruction bytes on both sides. The report has 932 units, including the exception fragment. It measures CPU instructions only. The separate data and full-ROM checks remain part of `build` and `verify`.

For a linker baseline, `python3 matching/build.py baseline --rom "/path/to/your-game.z64"` disassembles and reassembles the complete CPU program locally. It writes to a separate `assembly/` folder and earns zero source credit. During development, a normal `build` without `--require-complete` permits this fallback only for units with no source.

## Tests

```sh
python3 -m unittest discover -s matching/tests
python3 matching/tests/check_builds.py
```

The first suite runs offline without game files. The second requires a verified local build and checks that changes to code, padding, constants, source identity and receipts are detected. It injects test changes in memory.

With both revisions verified, the second suite also checks the block map in both READMEs. To refresh it after a change, run `python3 matching/build.py verify --require-complete --revision 1.0 --revision 1.1` and copy only `build/matching/Summary.svg` to `matching/progress.svg`. Keep the other build files private.
