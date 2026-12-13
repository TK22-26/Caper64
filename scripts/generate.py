"""Generate revision-specific CPU and audio code from an owner's local ROM."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile

from scripts.device_recomp import adapt_stores, device_header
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


def translate_cpu(directory, selected, canonical, rom_path, executable):
    layout = selected['bootstrap']
    entry = int(layout['entry'], 16)
    start = layout['rom_start']
    cpu_end = int(selected['resident_candidates']['cpu_rom_end_exclusive'], 16)
    loaded_end = int(selected['resident_candidates']['loaded_rom_end_assumption'], 16)
    csv_path = directory / 'functions.csv'
    subprocess.run([sys.executable, '-m', 'spimdisasm', 'singleFileDisasm', str(rom_path),
                    str(directory / 'disassembly'), '--start', hex(start), '--end', hex(cpu_end),
                    '--vram', hex(entry), '--data-start', hex(cpu_end), '--data-end', hex(loaded_end),
                    '--function-info', str(csv_path)], check=True)
    with csv_path.open(newline='') as stream:
        functions = [{'vram': int(row['address'], 16), 'rom': int(row['vrom'], 16),
                      'size': int(row['length'], 16), 'name': row['name']}
                     for row in csv.DictReader(stream)]
    # spimdisasm combines the non-returning bootstrap with the first thread
    # function. Its address is passed to osCreateThread in game main. Split it
    # using the observed transfer+delay slot and subsequent stack prologue.
    functions = [f for f in functions if f['vram'] != 0x80038800]
    functions.extend([
        {'vram': 0x80038800, 'rom': 0x1000, 'size': 0x3C, 'name': 'scooby_boot'},
        {'vram': 0x80038860, 'rom': 0x1060, 'size': 0x80, 'name': 'scooby_initial_thread'},
    ])
    reviewed_splits = json.loads((root / 'config/function-boundaries.json').read_text())[selected['id']]
    for split in reviewed_splits:
        parent, address = int(split['parent'], 16), int(split['split'], 16)
        candidate = next(f for f in functions if f['vram'] == parent)
        prefix_size = address - parent
        if not 0 < prefix_size < candidate['size'] or prefix_size % 4:
            raise RuntimeError('reviewed split does not lie inside its automatic candidate')
        if hashlib.sha256(canonical[candidate['rom']:candidate['rom'] + prefix_size]).hexdigest() != split['prefix_sha256']:
            raise RuntimeError('reviewed function prefix differs')
        functions.append({'vram': address, 'rom': candidate['rom'] + prefix_size,
                          'size': candidate['size'] - prefix_size, 'name': f'func_{address:08X}'})
        candidate['size'] = prefix_size
    functions.sort(key=lambda f: f['vram'])
    for i, func in enumerate(functions):
        if not (start <= func['rom'] < func['rom'] + func['size'] <= cpu_end):
            raise RuntimeError(f'function extent outside reviewed CPU span: {func}')
        if i and functions[i - 1]['vram'] + functions[i - 1]['size'] > func['vram']:
            raise RuntimeError('overlapping candidate functions')
    boundaries = []
    for func in functions:
        operations = []
        for at in range(func['rom'], func['rom'] + func['size'], 4):
            word = struct.unpack_from('>I', canonical, at)[0]
            op, rs, rd = word >> 26, (word >> 21) & 31, (word >> 11) & 31
            reason = ('cache' if op == 47 else
                      'unsupported-cop0' if op == 16 and not (rs in (0, 4) and rd == 12) else None)
            if reason:
                operations.append({'vram': hex(entry + at - start), 'kind': reason})
        if operations:
            boundaries.append({'name': func['name'], 'vram': hex(func['vram']), 'operations': operations})
    # The handwritten exception handler has interior labels following a
    # separate helper return. Automatic function splitting puts those labels
    # in another candidate. Such branches cannot be ordinary native calls.
    # Keep these fragments together with the host's exception implementation.
    privileged_names = {b['name'] for b in boundaries
                        if any(op['kind'] == 'unsupported-cop0' for op in b['operations'])}
    privileged_ranges = [(f['vram'], f['vram'] + f['size']) for f in functions
                         if f['name'] in privileged_names]
    excluded_names = {b['name'] for b in boundaries}
    for func in functions:
        if func['name'] in excluded_names:
            continue
        operations = []
        for at in range(func['rom'], func['rom'] + func['size'], 4):
            word = struct.unpack_from('>I', canonical, at)[0]
            op = word >> 26
            pc = entry + at - start
            target = None
            if op in (1, 4, 5, 6, 7, 20, 21, 22, 23):
                imm = word & 0xFFFF
                target = pc + 4 + (imm if imm < 0x8000 else imm - 0x10000) * 4
            elif op == 2:
                target = ((pc + 4) & 0xF0000000) | ((word & 0x3FFFFFF) << 2)
            if target is not None and any(lo < target < hi for lo, hi in privileged_ranges):
                operations.append({'vram': hex(pc), 'kind': 'branch-into-privileged-handler-interior',
                                   'target': hex(target)})
        if operations:
            boundaries.append({'name': func['name'], 'vram': hex(func['vram']), 'operations': operations})
    symbols = ['[[section]]', 'name = ".resident"', f'rom = {hex(start)}', f'vram = {hex(entry)}',
               f'size = {hex(loaded_end - start)}', 'functions = [']
    symbols.extend(f'  {{ name = "{f["name"]}", vram = 0x{f["vram"]:08X}, size = 0x{f["size"]:X} }},'
                   for f in functions)
    symbols.append(']')
    (directory / 'symbols.toml').write_text('\n'.join(symbols) + '\n')
    config = directory / 'recomp.toml'
    config_text = (f'[input]\nentrypoint = {hex(entry)}\n'
                   f'rom_file_path = {json.dumps(rom_path.as_posix())}\n'
                   'symbols_file_path = "symbols.toml"\noutput_func_path = "recompiled"\n')
    includes = '#include "recomp.h"\n#include "hardware_boundaries.h"'
    config_text += f'recomp_include = {json.dumps(includes)}\n'
    config_text += '\n[patches]\nignored = ' + json.dumps([f['name'] for f in boundaries]) + '\n'
    config.write_text(config_text)
    subprocess.run([str(executable), str(config)], check=True)
    generated = directory / 'recompiled'
    generated.mkdir(exist_ok=True)
    header = ['#pragma once', '#include "recomp.h"',
              '/* Hardware entry points supplied by the native host. */']
    header.extend(f'void {f["name"]}(uint8_t* rdram, recomp_context* ctx);' for f in boundaries)
    (generated / 'hardware_boundaries.h').write_text('\n'.join(header) + '\n')
    return generated, functions, boundaries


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
    config.unlink()  # Only the temporary translation job needs the ROM path.
    prepare_audio(root, directory)


def bridge(directory, selected, data, generated, candidates, boundaries):
    names = {f['vram']: 'recomp_entrypoint' if f['vram'] == 0x80038800 else f['name'] for f in candidates}
    layout = json.loads((root / 'config/boot.json').read_text())[selected['id']]
    for hook in layout['hooks']:
        address = int(hook['address'], 16)
        at = address - 0x80038800 + 0x1000
        if hashlib.sha256(data[at:at + hook['size']]).hexdigest() != hook['sha256']:
            raise ValueError('reviewed boot hook identity changed')
    private_generated = directory / "recompiled"
    private_generated.mkdir(parents=True)
    (directory / 'recomp.h').write_text(device_header((root / 'external/N64Recomp/include/recomp.h').read_bytes()))
    hooks = {int(h['address'], 16): h for h in layout['hooks']}
    pi_start = int(selected['pi_start_dma'], 16)
    excluded = {int(h['vram'], 16) for h in boundaries}
    if len(hooks) != len(layout['hooks']) or not set(hooks) <= names.keys():
        raise ValueError('Unknown or duplicate host hook')
    missing = sorted(excluded - hooks.keys())
    if missing:
        raise ValueError('Unreviewed hardware boundaries: ' + ', '.join(f'{pc:08X}' for pc in missing))
    # These three handlers replace complete privileged regions. Refuse a
    # changed disassembler split even when the hook's original bytes match.
    sizes = {f['vram']: f['size'] for f in candidates}
    services = {}
    for kind, role in ((10, 'tlb_probe'), (11, 'exception_entry'), (12, 'send_event')):
        matches = [a for a, h in hooks.items() if h['kind'] == kind and h['role'] == role]
        if len(matches) != 1 or matches[0] not in excluded or sizes[matches[0]] != hooks[matches[0]]['size']:
            raise ValueError(f'Unexpected boundary for {role}')
        services[role] = matches[0]
    renamed = {a: 0 for a in hooks if a not in excluded}
    renamed[pi_start] = 0
    # Normalize the font routines to their USA 1.1 identifiers. The earlier
    # dialogue and inventory routines stayed in place in both revisions.
    text_hooks = {a: a for a in [0x80042608, 0x8003BE30, 0x8003E620, 0x8003E76C, 0x8003EAF8, 0x8003EBBC]}
    font_shift = 0 if selected["header_revision_byte"] else 0x50
    for entry in (0x8005FB2C, 0x80067818, 0x80067F20):
        text_hooks[entry - font_shift] = entry
    renamed.update({address: 0 for address in text_hooks})
    for source in sorted(generated.iterdir()):
        target = private_generated / source.name
        if source.suffix == '.c':
            content, _ = adapt_stores(source.read_text())
            for address in renamed:
                content, count = re.subn(r'(RECOMP_FUNC void )' + names[address] + r'\(',
                                        r'\1original_' + names[address] + '(', content)
                renamed[address] += count
            target.write_text(content)
        else:
            shutil.copy2(source, target)
    if any(count != 1 for count in renamed.values()):
        raise ValueError('boot hook replacement must match exactly one function definition')
    registry = ['#include "boot_host.h"', 'extern "C" {', '#include "funcs.h"',
                '#include "hardware_boundaries.h"', '}']
    registry.append('#include "language.hpp"')
    for address, entry in text_hooks.items():
        name = names[address]
        registry.extend([
            f'extern "C" void original_{name}(uint8_t*, recomp_context*);',
            f'extern "C" void {name}(uint8_t* ram, recomp_context* ctx) {{',
            f'    caper::text_call(0x{entry:08X}u, ram, ctx, original_{name});',
            '}'])
    registry.extend([
        f'extern "C" void original_{names[pi_start]}(uint8_t*, recomp_context*);',
        'extern "C" void scooby_pi_submission(uint32_t, uint32_t, int32_t);',
        f'extern "C" void {names[pi_start]}(uint8_t* rdram, recomp_context* ctx) {{',
        '    const uint32_t descriptor=uint32_t(ctx->r4), caller=uint32_t(ctx->r31);',
        f'    original_{names[pi_start]}(rdram,ctx);',
        '    scooby_pi_submission(descriptor,caller,int32_t(ctx->r2));',
        '}'])
    for address in sorted(hooks):
        body = f'scooby_boot_hook(rdram, ctx, {hooks[address]["kind"]}, 0x{address:08X}u);'
        registry.append(f'extern "C" void {names[address]}(uint8_t* rdram, recomp_context* ctx) {{ {body} }}')
    registry.append('const ScoobyFunction scooby_functions[] = {')
    registry.extend(f'    {{0x{a:08X}u, {name}}},' for a, name in sorted(names.items()))
    registry.extend(['};', 'const unsigned scooby_function_count = sizeof(scooby_functions) / sizeof(scooby_functions[0]);'])
    (directory / 'registry.cpp').write_text('\n'.join(registry) + '\n')
    config = ['#pragma once']
    config.extend(f'#define BOOT_{k.upper()} {v}u' for k, v in layout['entries'].items())
    config.extend(f"#define BOOT_{k.upper()} {v}u" for k,v in layout["threads"].items())
    config.extend(f'#define BOOT_{role.upper()} 0x{pc:08X}u' for role, pc in services.items())
    config.append(f"#define BOOT_ROM_REVISION {selected['header_revision_byte']}")
    config.append(f'#define BOOT_LOADED_END {selected["resident_candidates"]["loaded_rom_end_assumption"]}u')
    config.append('const uint32_t boot_words[][2] = {' + ','.join(f'{{{a}u,{v}u}}' for a, v in layout['boot_words'].items()) + '};')
    config.append('const uint32_t boot_pi_domains[] = {' + ','.join(str(v) for v in layout['pi_domains']) + '};')
    (directory / 'boot_config.h').write_text('\n'.join(config) + '\n')
    audio_start = int(selected['audio']['rom_start'], 16)
    audio_size = selected['audio']['text_size_bytes']
    with (directory / 'boot_config.h').open('a') as header:
        header.write(f'#define BOOT_AUDIO_ROM_START {audio_start}u\n#define BOOT_AUDIO_TEXT_SIZE {audio_size}u\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("--tools", type=Path, required=True, help="Directory with N64Recomp and RSPRecomp")
    args = parser.parse_args()
    if args.rom.stat().st_size != 16777216:
        parser.error("Expected a 16 MiB USA cartridge image")
    data, _ = normalize(args.rom.read_bytes())
    digest = hashlib.sha256(data).hexdigest()
    supported = json.loads((root / "config/roms.json").read_text())["roms"]
    selected = next((x for x in supported if x["sha256"] == digest), None)
    if not selected:
        parser.error("Expected the USA 1.0 or 1.1 cartridge")
    tools = args.tools.resolve()
    suffix = ".exe" if sys.platform == "win32" else ""
    base = root / "generated"
    base.mkdir(exist_ok=True)
    out = base / selected["revision"]
    with tempfile.TemporaryDirectory(dir=base) as work:
        work = Path(work)
        rom = work / "cartridge.z64"
        rom.write_bytes(data)
        cpu, functions, boundaries = translate_cpu(work, selected, data, rom, tools / ("N64Recomp"+suffix))
        dest = work / "program"
        dest.mkdir()
        translate_audio(dest, selected, rom, tools / ("RSPRecomp"+suffix))
        bridge(dest, selected, data, cpu, functions, boundaries)
        if out.exists():
            if out.is_symlink() or not (out / "boot_config.h").is_file():
                raise ValueError("Refusing to replace an unexpected directory")
            out.rename(work / "previous")
        dest.rename(out)
    print(f"Prepared USA {selected['revision']} in {out}")


if __name__ == "__main__":
    main()
