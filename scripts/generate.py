"""Prepare revision data and audio microcode from a local cartridge image."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from scripts.decomp import boot_header, boot_layout, registry, revisions
from scripts.audio_bridge import prepare as prepare_audio

root = Path(__file__).resolve().parents[1]
BYTE_ORDERS = {b"\x80\x37\x12\x40": ("big-endian", 1),
               b"\x37\x80\x40\x12": ("byte-swapped", 2),
               b"\x40\x12\x37\x80": ("word-swapped", 4)}


def normalize(data: bytes) -> tuple[bytes, str]:
    if len(data) < 0x1000 or len(data) % 4:
        raise ValueError("N64 input must include header/boot code and have a size divisible by four")
    try:
        order, unit = BYTE_ORDERS[data[:4]]
    except KeyError:
        raise ValueError("unrecognized N64 byte-order signature") from None
    if unit == 1:
        return data, order
    result = bytearray(len(data))
    for offset in range(unit):
        result[offset::unit] = data[unit - 1 - offset::unit]
    return bytes(result), order


def translate_audio(directory, selected, rom, executable):
    layout = selected['audio']
    start = int(layout['rom_start'], 16)
    size = layout['text_size_bytes']
    address = int(layout['imem_address'], 16)
    config = directory / 'rsp.toml'
    config.write_text(f'text_offset = {start}\ntext_size = {size}\ntext_address = {address}\n'
                      f'rom_file_path = {json.dumps(rom.as_posix())}\n'
                      'output_file_path = "audio.cpp"\noutput_function_name = "scooby_audio_probe"\n'
                      '# Permit indirect dispatch only to aligned addresses in the reviewed text.\n'
                      f'extra_indirect_branch_targets = {json.dumps(list(range(address, address + size, 4)))}\n')
    result = subprocess.run([str(executable), str(config)], capture_output=True, text=True)
    diagnostics = result.stdout + result.stderr
    generated = directory / 'audio.cpp'
    # The pinned tool does not propagate all per-instruction failures to its
    # exit code. Reject diagnostic output as well as process errors.
    if result.returncode or diagnostics.strip() or not generated.is_file():
        raise ValueError('RSP translation failed: ' + diagnostics[-1000:])
    source = generated.read_text()
    branches = set(re.findall(r'\bgoto\s+(L_[0-9A-Fa-f]+)', source))
    labels = set(re.findall(r'^\s*(L_[0-9A-Fa-f]+):', source, re.M))
    if branches - labels:
        raise ValueError(f'Undefined RSP branch targets: {sorted(branches - labels)}')
    # The upstream tool iterates an unordered set here. Keep both hosts'
    # private sources identical by sorting only the single-jump cases.
    rows = source.splitlines(keepends=True)
    indirect = [i for i, row in enumerate(rows)
                if re.fullmatch(r"\s+case 0x([0-9A-F]+): goto L_\1;\s*", row)]
    targets = sorted(int(rows[i].split()[1].rstrip(":"), 16) for i in indirect)
    if (targets != list(range(address, address + size, 4))
            or indirect[-1] - indirect[0] + 1 != len(indirect)):
        raise ValueError("Unexpected indirect audio dispatch table")
    rows[indirect[0]:indirect[-1]+1] = sorted(rows[i] for i in indirect)
    generated.write_text("".join(rows), encoding="utf-8", newline="\n")
    config.unlink()  # Only the temporary translation job needs the ROM path.
    prepare_audio(root, directory)


def prepare_revision(rom, data, tool):
    layout = boot_layout(rom)
    start = rom["bootstrap"]["rom_start"]
    entry = int(rom["bootstrap"]["entry"], 16)
    for hook in layout["hooks"]:
        offset = start + int(hook["address"], 16) - entry
        region = data[offset:offset + hook["size"]]
        if offset < start or offset % 4 or hashlib.sha256(region).hexdigest() != hook["sha256"]:
            raise ValueError(f"Cartridge does not match reviewed {hook['role']} at {hook['address']}")

    base = root / "generated"
    output = base / rom["revision"]
    if base.resolve() != base or output.resolve() != output or output.parent != base:
        raise ValueError("Unexpected path for cartridge build inputs")
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=base) as temp:
        work = Path(temp)
        image = work / "cartridge.z64"
        image.write_bytes(data)
        dest = work / rom["revision"]
        dest.mkdir()
        (dest / "boot_config.h").write_text(boot_header(rom, layout), encoding="utf-8", newline="\n")
        registry(dest)  # Check the C++ dispatch table before changing an existing build.
        translate_audio(dest, rom, image, tool)
        # Replace only our three build inputs. Never remove the user's directory.
        files = ("audio.cpp", "audio_vectors.h", "boot_config.h")
        if any((output / name).resolve() != output / name for name in files):
            raise ValueError("Unexpected link in cartridge build inputs")
        for name in files:
            target = output / name
            prepared = dest / name
            if not target.is_file() or prepared.read_bytes() != target.read_bytes():
                prepared.replace(target)
    print(f"Prepared USA {rom['revision']} in {output}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("--tools", type=Path, required=True, help="Directory containing RSPRecomp")
    args = parser.parse_args()
    if args.rom.stat().st_size != 16777216:
        parser.error("Expected a 16 MiB USA cartridge image")
    data, _ = normalize(args.rom.read_bytes())
    digest = hashlib.sha256(data).hexdigest()
    selected = next((x for x in revisions() if x["sha256"] == digest), None)
    if not selected:
        parser.error("Expected the USA 1.0 or 1.1 cartridge")
    tool = "RSPRecomp.exe" if sys.platform == "win32" else "RSPRecomp"
    prepare_revision(selected, data, args.tools.resolve() / tool)


if __name__ == "__main__":
    main()
