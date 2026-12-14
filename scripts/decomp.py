"""Build one address table for the recovered C++ game and its host devices."""

import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "src/decomp"
TEXT_ROUTINES = {
    "resolve_text_key", "prepare_dialogue_box", "measure_line_break",
    "measure_wrapped_height", "draw_wrapped_text", "draw_text_line",
    "resource_load_secondary_record", "begin_scene_list", "text_line_width", "draw_font_span",
}
DEVICE_KINDS = (
    "cache", "watch", "tlb_unmap", "tlb_rdb", "cause", "dispatch",
    "yield", "count", "compare", "tlb_probe", "exception_entry", "send_event",
)


def revisions():
    return json.loads((ROOT / "config/roms.json").read_text(encoding="utf-8"))["roms"]


def load_maps(source=SOURCE):
    """Read the reviewed address/name pairs. A swapped name is as bad as a missing one."""
    versions = revisions()
    maps = {v["revision"]: {} for v in versions}
    names = set()
    for path in sorted(source.glob("*/module.json")):
        for entry in json.loads(path.read_text(encoding="utf-8")):
            name = entry["name"]
            if not re.fullmatch(r"[a-z][a-z0-9_]*", name) or name in names:
                raise ValueError(f"Invalid or duplicate function {name} in {path}")
            names.add(name)
            for version, addresses in maps.items():
                address = entry[version]
                if not re.fullmatch(r"80[0-9A-F]{5}[048C]", address) or address in addresses:
                    raise ValueError(f"Invalid or duplicate USA {version} address {address} in {path}")
                addresses[address] = name

    for rom in versions:
        version = rom["revision"]
        table = maps[version]
        pairs = "".join(address + table[address] for address in sorted(table))
        if len(table) != 914 or hashlib.sha256(pairs.encode()).hexdigest() != rom["routines_sha256"]:
            raise ValueError(f"USA {version} C++ routine map differs from the reviewed addresses and names")
    return maps


def boot_layout(rom):
    layout = json.loads((ROOT / "config/boot.json").read_text(encoding="utf-8"))[rom["id"]]
    # Four cache entry points share one operation. All other kinds are unique.
    hooks = layout["hooks"]
    expected = Counter(DEVICE_KINDS)
    expected["cache"] = 4
    if (Counter(h["role"] for h in hooks) != expected
            or any(h["kind"] != DEVICE_KINDS.index(h["role"]) + 1 for h in hooks)
            or len({int(h["address"], 16) for h in hooks}) != len(hooks)):
        raise ValueError(f"Invalid hardware entries for {rom['id']}")
    return layout


def boot_header(rom, layout):
    lines = ["#pragma once"]
    for group in ("entries", "threads"):
        lines.extend(f"#define BOOT_{key.upper()} {value}u" for key, value in layout[group].items())
    for hook in layout["hooks"]:
        if hook["role"] in ("tlb_probe", "exception_entry", "send_event"):
            lines.append(f"#define BOOT_{hook['role'].upper()} {hook['address']}u")
    lines.append(f"#define BOOT_ROM_REVISION {rom['header_revision_byte']}")
    lines.append(f"#define BOOT_LOADED_END {rom['bootstrap']['loaded_rom_end']}u")
    words = ",".join(f"{{{a}u,{v}u}}" for a, v in layout["boot_words"].items())
    domains = ",".join(str(v) for v in layout["pi_domains"])
    lines.append("const uint32_t boot_words[][2] = {" + words + "};")
    lines.append("const uint32_t boot_pi_domains[] = {" + domains + "};")
    lines.append(f"#define BOOT_AUDIO_ROM_START {int(rom['audio']['rom_start'], 16)}u")
    lines.append(f"#define BOOT_AUDIO_TEXT_SIZE {rom['audio']['text_size_bytes']}u")
    # Require a fresh ROM identity check whenever a device entry changes.
    hooks = json.dumps(layout["hooks"], sort_keys=True).encode()
    lines.append("// Verified devices " + hashlib.sha256(hooks).hexdigest())
    return "\n".join(lines) + "\n"


def registry(boot, source=SOURCE):
    header = (boot / "boot_config.h").read_text(encoding="utf-8")
    rom = next((r for r in revisions() if r["revision"] == boot.name), None)
    layout = boot_layout(rom) if rom else None
    if not rom or header != boot_header(rom, layout):
        raise ValueError("Missing or outdated cartridge layout. Run scripts.build --rom for this revision.")
    maps = load_maps(source)
    names = maps[rom["revision"]]
    addresses = {name: address for address, name in names.items()}
    normalized = {name: address for address, name in maps["1.1"].items()}
    if (not TEXT_ROUTINES <= addresses.keys()
            or int(addresses["submit_pi_dma"], 16) != int(rom["pi_start_dma"], 16)
            or int(addresses["clear_bss_and_enter"], 16) != int(rom["bootstrap"]["entry"], 16)):
        raise ValueError("Missing or misplaced game entry point")

    targets = {addr: "recovered::" + name for addr, name in names.items()}
    for name in TEXT_ROUTINES:
        targets[addresses[name]] = f"caper::with_text<0x{normalized[name]}u, recovered::{name}>"
    targets[addresses["submit_pi_dma"]] = "caper::with_dma<recovered::submit_pi_dma>"
    for hook in layout["hooks"]:
        address = f"{int(hook['address'], 16):08X}"
        # Yield must switch host stacks. All other device entries live outside the game map.
        if hook["role"] == "yield":
            if names.get(address) != "save_thread_context":
                raise ValueError("Unexpected thread yield address")
        elif address in names:
            raise ValueError(f"Hardware entry overlaps {names[address]}")
        targets[address] = f"caper::device<{hook['kind']}, 0x{address}u>"
    if len(targets) != 928:
        raise ValueError("Expected 914 C++ routines and 14 device entries")

    lines = ['#include "dispatch.hpp"', "#include <iterator>", "", "namespace recovered {"]
    lines.extend(f"void {name}(uint8_t*, CpuContext*);" for name in sorted(names.values()))
    lines.extend(["}", "", "const ScoobyFunction scooby_functions[] = {"])
    lines.extend(f"    {{0x{addr}u, {target}}}," for addr, target in sorted(targets.items()))
    lines.extend(["};", "const unsigned scooby_function_count = std::size(scooby_functions);"])
    return "\n".join(lines) + "\n"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("boot", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.write_text(registry(args.boot), encoding="utf-8", newline="\n")
