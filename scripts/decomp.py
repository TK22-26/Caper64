"""Bind the two revision maps to the C++ CPU routines in src/decomp."""

import argparse
import json
from pathlib import Path
import re


SOURCE = Path(__file__).resolve().parents[1] / "src/decomp"


def load_maps(source):
    maps = {"1.0": {}, "1.1": {}}
    names = set()
    for path in sorted(source.glob("*/module.json")):
        for entry in json.loads(path.read_text(encoding="utf-8")):
            name = entry["name"]
            if not re.fullmatch(r"[a-z][a-z0-9_]*", name) or name in names:
                raise ValueError(f"Invalid or duplicate function {name} in {path}")
            names.add(name)
            for version, addresses in maps.items():
                address = entry[version]
                if not re.fullmatch(r"[0-9A-F]{8}", address) or address in addresses:
                    raise ValueError(f"Invalid or duplicate USA {version} address {address} in {path}")
                addresses[address] = name
    return maps


def bindings(boot, source=SOURCE):
    config = (boot / "boot_config.h").read_text()
    revision = re.search(r"^#define BOOT_ROM_REVISION ([01])\s*$", config, re.M)
    if not revision:
        raise ValueError("Missing or unknown USA revision in boot_config.h")
    version = "1." + revision[1]
    names = load_maps(source)[version]

    # Use the local ABI declarations and registry. No generated CPU body is
    # needed to build this target. The 14 device entries come from the host.
    registry = (boot / "registry.cpp").read_text()
    rows = re.findall(r"\{0x([0-9A-F]{8})u, (\w+)\}", registry)
    symbols = {symbol for _, symbol in rows}
    header = (boot / "recompiled/hardware_boundaries.h").read_text()
    hardware = set(re.findall(r"void (\w+)\(", header))
    cpu = {address: symbol for address, symbol in rows if symbol not in hardware}
    if (len(rows) != 928 or len(dict(rows)) != len(rows) or len(symbols) != len(rows)
            or len(hardware) != 14 or not hardware <= symbols or names.keys() != cpu.keys()):
        raise ValueError(f"USA {version} registry and decomp maps disagree")

    # A host wrapper owns the visible symbol for text, DMA and thread yield.
    # Preserve the original_* alias for its underlying CPU implementation.
    wrappers = set(re.findall(
        r'extern "C" void (\w+)\(uint8_t\* \w+, recomp_context\* \w+\)\s*\{', registry))
    if not hardware <= wrappers or not wrappers <= symbols or len(wrappers - hardware) != 11:
        raise ValueError(f"Unexpected USA {version} wrapper list")
    lines = ['#include "bridge.hpp"\n']
    for address, symbol in sorted(cpu.items()):
        name = names[address]
        target = "original_" + symbol if symbol in wrappers else symbol
        lines.append(f'namespace recovered {{ void {name}(uint8_t*, recomp_context*); }}\n'
                     f'extern "C" void {target}(uint8_t* ram, recomp_context* cpu) '
                     f'{{ recovered::{name}(ram, cpu); }}\n')
    return "".join(lines)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("boot", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.write_text(bindings(args.boot), encoding="utf-8", newline="\n")
