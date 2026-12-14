"""Reassemble unmatched code as real VR4300 instructions, generated only in the build area."""
import re
import tempfile

from callbacks import TABLES
from elf import isolate, pools
from project import ASM, require, run, write, sha

PREAMBLE = '''.set noreorder
.set noat
.set nomacro
.set mips3
.set gp=64
'''
LINE = re.compile(r'^\s*([0-9a-f]{8}):\s+([0-9a-f]{8})\s+(\S+)(?:\s+(.*))?$')


AS_FLAGS = ['-EB', '-march=vr4300', '-32', '-G0']


def assemble_unit(work, fn, raw, tables=()):
    """Assemble an authored leaf or privileged routine, counted separately from C."""
    body = raw.decode('utf-8').replace('\r\n', '\n')
    # The exception dispatcher has a nibble lookup and a label table.
    # Validate them separately, outside the function's instruction extent.
    body, delimiter, lookup = body.partition('\n.section .rodata\n')
    if delimiter:
        require(fn.name == 'exception_handler', f'{fn.name}: unexpected table')
        for line in re.sub(r'/\*.*?\*/', '', lookup, flags=re.S).splitlines():
            line = line.strip()
            if not line or re.fullmatch(r'\.L\w+:|\.word\s+\.L\w+', line):
                continue
            require(re.fullmatch(r'\.byte\s+[0-8]\*4(?:,\s*[0-8]\*4)*', line),
                    f'{fn.name}: invalid interrupt table entry {line!r}')
    # Resolve only shared local macros, then validate all statements.
    for name in ('q12.inc', 'spatial.inc'):
        header = f'.include "{name}"\n'
        if body.startswith(header):
            body = (ASM / name).read_text(encoding='utf-8') + '\n' + body[len(header):]
            break
    # Neither raw data nor a change of section may hide part of the body.
    for line in re.sub(r'/\*.*?\*/', '', body, flags=re.S).splitlines():
        line = line.strip()
        if not line or re.fullmatch(r'\.L[a-zA-Z_0-9]+(?:\\@)?:', line):
            continue
        if re.fullmatch(r'\.(?:macro +[a-z]\w*[, \w]*|endm|if +\\?\w+|else|endif)', line):
            continue
        require(re.fullmatch(r'[a-z][a-z0-9._]*([ \t]+[\w.$,() \t+%\\@\-]+)?', line, re.ASCII),
                f'{fn.name}: expected a MIPS instruction or local label, got {line!r}')
    source = (PREAMBLE + f'.text\n.globl {fn.name}\n.type {fn.name}, @function\n{fn.name}:\n'
              + body + f'\n.size {fn.name}, .-{fn.name}\n' + delimiter + lookup)
    path = work / (fn.name + '.s')
    output = work / (fn.name + '.o')
    write(path, source)
    args = [*AS_FLAGS, '--fatal-warnings']
    run(['mips-linux-gnu-as', *args, '-o', output.name, path.name], cwd=work)
    original = output.read_bytes()
    obj, size, pool = isolate(original, fn.name, tables)
    write(output, obj)
    return {'source_sha256': sha(raw), 'assembler_object_sha256': sha(original),
            'link_object_sha256': sha(obj), 'flags': args, 'size': size, 'pool': pool}


def decode(target, romfile, needed):
    raw = run(['mips-linux-gnu-objdump', '-Dz', '-b', 'binary', '-m', 'mips:4300', '-EB',
               '-M', 'no-aliases,gpr-names=numeric,cp0-names=numeric',
               f'--adjust-vma={target.base}', f'--start-address={target.entry}',
               f'--stop-address={target.end}', romfile])
    instructions = {}
    targets = set()
    for row in raw.decode().splitlines():
        match = LINE.fullmatch(row)
        if not match:
            continue
        loc, binary, op, args = match.groups()
        addr, word = int(loc,16), int(binary,16)
        offset = addr - target.base
        require(addr not in instructions and bytes.fromhex(binary) == target.data[offset:offset+4],
                f'Inconsistent disassembly at {loc}')
        if addr not in needed:
            continue
        args = (args or '').replace('c1_fcsr', '$31')
        if op == 'dli' and word >> 26 == 13:
            reg, imm = args.split(',')
            op, args = 'ori', f'{reg},$0,{imm}'
        if op == 'sll' and word == 0:
            op, args = 'nop', ''
        if op in ('j','jal') or (op.startswith('b') and op != 'break'):
            left, _, dest = args.rpartition('0x')
            require(dest, f'Unresolved control transfer at {loc}')
            address = int(dest, 16)
            require(target.entry <= address < target.end and address % 4 == 0,
                    f'Invalid code reference at {loc}')
            if address in target.locations:
                name = target.locations[address].name
            else:
                name = f'.L_{address:08X}'
                targets.add(address)
            args = left + name
        require(not op.startswith('.') and '#' not in args and '<' not in args,
                f'Unrecognized instruction at {loc}: {op} {args}')
        instructions[addr] = (op + ' ' + args).rstrip()
    require(instructions.keys() == needed, 'Missing instructions in disassembly')
    return instructions, targets


def original(target, romfile, replacements):
    # With complete source there is deliberately no invocation of objdump
    # and no read of cartridge instructions in this assembly step.
    missing = [unit for name, unit in target.units.items() if name not in replacements]
    needed = {addr for fn in missing for addr in range(fn.address, fn.end, 4)}
    instructions, targets = decode(target, romfile, needed) if missing else ({}, set())
    lines = [PREAMBLE]
    # The out-of-line coprocessor path also jumps into the exception handler.
    # Point such branches at the corresponding symbol and byte displacement
    # when the containing routine comes from a separately assembled object.
    for name in replacements:
        unit = target.units[name]
        for address in sorted(targets):
            if unit.address < address < unit.end:
                lines.append(f'.L_{address:08X} = {name} + {address-unit.address}')
    for start in sorted(target.by_addr.keys() | target.gaps.keys()):
        fn = target.locations.get(start)
        if fn and fn.name in replacements:
            continue
        lines.append(f'\n.section .orig.{start:08x},"ax",@progbits')
        if fn:
            lines += [f'.globl {fn.name}', f'.type {fn.name}, @function', f'{fn.name}:']
            end = fn.end
        else:
            gap = target.gaps[start]
            require(gap['kind'] == 'padding', f'Unmapped CPU bytes at {start:08X}')
            lines.append(f'.space {gap["size"]},0')
            continue
        for addr in range(start, end, 4):
            if addr in targets:
                lines.append(f'.L_{addr:08X}:')
            lines.append('    ' + instructions[addr])
        if fn:
            lines.append(f'.size {fn.name}, .-{fn.name}')
    return '\n'.join(lines) + '\n'


def binary_sections(target, objects, callbacks=()):
    """Split the input around every source-supplied constant and callback table."""
    regions = []
    for name, row in objects.items():
        for pool in pools(row['pool']):
            offset = pool['address'] - target.base
            regions.append((f'.pool_{offset:x}', offset, pool['size'], f'{name}.o({pool["section"]})'))
    for key in callbacks:
        table = TABLES[key]
        offset = target.globals[table.symbol] - target.base
        regions.append(('.cb_' + key, offset, table.size, f'data_{key}.o(.data)'))
    regions.sort(key=lambda r: r[1])
    if target.data is None:
        require(objects.keys() == target.units.keys(), 'A source-only link requires all CPU units')
        return regions

    audio = target.rom['audio']
    audio_start = int(audio['rom_start'], 16)
    shift = 0x60 if target.rev == '1.0' else 0
    offsets = [0, 64, target.entry-target.base, target.end-target.base,
               0x48910-shift, 0x49CA0-shift, 0x4B060-shift, audio_start,
               audio_start+audio['text_size_bytes'], 0x5A5F0-shift, 0x5AA10-shift, 0x5AE40-shift,
               0x5B230-shift, 0x5B4E0-shift, int(target.rom['bootstrap']['loaded_rom_end'],16),
               len(target.data)]
    require(offsets == sorted(set(offsets)), 'Unexpected overlapping cartridge sections')
    names = ['header', 'ipl3', 'text', 'rsp_boot', 'gfx0', 'gfx1', 'gfx2', 'audio', 'static',
             'gfxdata0', 'gfxdata1', 'gfxdata2', 'audiodata', 'rodata', 'resources']
    chunks = []
    assigned = 0
    for name, start, stop in zip(names, offsets, offsets[1:]):
        if name == 'text':
            continue
        if name not in ('static', 'rodata'):
            chunks.append(('.'+name, start, stop-start, None))
            continue
        cursor = start
        for region in regions:
            label, offset, size, source = region
            if not start <= offset < stop:
                continue
            require(cursor <= offset and offset+size <= stop, f'Overlapping data at {label}')
            if cursor < offset:
                chunks.append((f'.data_{cursor:x}', cursor, offset-cursor, None))
            chunks.append(region)
            assigned += 1
            cursor = offset + size
        if cursor < stop:
            chunks.append((f'.data_{cursor:x}', cursor, stop-cursor, None))
    require(assigned == len(regions), 'Recovered data falls outside the data segments')
    return chunks


def assembly_source(target, replacements, work, callbacks=()):
    """Keep executable bytes out of the assembler's binary input.

    Give objdump a temporary image only when units are missing. The assembler
    sees a packed file of non-CPU ranges with all linked constants and callbacks removed.
    The full cartridge is still needed as a separate byte-for-byte reference.
    """
    if len(replacements) == len(target.units):
        code = original(target, None, replacements)
    else:
        require(target.data is not None, 'A source-only link cannot use disassembly')
        with tempfile.NamedTemporaryFile(dir=work, suffix='.z64') as reference:
            reference.write(target.data)
            reference.flush()
            code = original(target, reference.name, replacements)
    payload = bytearray()
    for name, offset, size, source in binary_sections(target, replacements, callbacks):
        if source:
            continue
        require(offset + size <= target.entry - target.base or offset >= target.end - target.base,
                f'{name}: binary data overlaps the CPU program')
        code += (f'\n.section .cart{name},"a",@progbits\n'
                 f'.incbin "data.bin",{len(payload)},{size}\n')
        payload.extend(target.data[offset:offset+size])
    return code, payload


def assemble(target, work, replacements, callbacks=()):
    code, payload = assembly_source(target, replacements, work, callbacks)
    if payload:
        write(work/'data.bin', payload)
    write(work/'original.s', code)
    run(['mips-linux-gnu-as', *AS_FLAGS, '-o', 'original.o', 'original.s'], cwd=work)
