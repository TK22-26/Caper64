"""Independent checks for the function map, recovered constants and saved build outputs."""
from __future__ import annotations

from collections import Counter
import json
import struct

from assembly import AS_FLAGS
from callbacks import DATA_FLAGS, TABLES, table_coverage
from compiler import LOCK, compile_options
from elf import Elf, pools
from link import verify_elf
from project import HERE, ROOT, read, require, sha


ARTIFACTS = ('game.z64', 'game.elf', 'game.map', 'game.ld', 'original.s')
SCHEMA = 5


def snapshot():
    inputs = [ROOT/'config/boot.json', ROOT/'config/roms.json',
              ROOT/'scripts/decomp.py', ROOT/'scripts/generate.py', ROOT/'scripts/audio_bridge.py']
    inputs += list((ROOT/'src/decomp').glob('*/module.json'))
    for pattern in ('*.py', 'config/*.json', 'include/**/*.h', 'src/**/*.c',
                    'data/**/*.c', 'asm/*.s', 'asm/*.inc'):
        inputs.extend(HERE.glob(pattern))
    return {p.relative_to(ROOT).as_posix(): sha(p.read_bytes()) for p in sorted(inputs)}


def source_id(files):
    return sha(json.dumps(files, sort_keys=True).encode())


def program_reader(target, elf=None):
    """Read addresses from a cartridge, or exclusively from the linked CPU sections."""
    if elf is None:
        require(target.data is not None, 'Expected a cartridge or a linked CPU image')

        def from_cartridge(address, size):
            offset = address - target.base
            return target.data[offset:offset+size]

        return from_cartridge

    sections = [(s.address, elf.contents(s)) for s in elf.sections
                if s.name == '.text' or s.name.startswith(('.pool_', '.cb_'))]

    def from_sections(address, size):
        for start, content in sections:
            offset = address - start
            if 0 <= offset and offset + size <= len(content):
                return content[offset:offset+size]
        require(False, f'No linked source for {size} bytes at {address:08X}')

    return from_sections


def program_identity(target, region):
    """Cover placement and order as well as the contents of every recovered table."""
    mapped = bytearray()
    for address, (_, _, size) in sorted(target.constants.items()):
        mapped.extend(struct.pack('>II', address, size))
        mapped.extend(region(address, size))
    return {'cpu_sha256': sha(region(target.entry, target.end - target.entry)),
            'mapped_sha256': sha(mapped)}


def control_flow(target, region):
    """Check statically encoded destinations independently of function lengths in the ELF."""
    owners = {addr: fn for fn in target.units.values() for addr in range(fn.address, fn.end, 4)}
    counts = Counter()
    for fn in target.units.values():
        instructions = struct.iter_unpack('>I', region(fn.address, fn.size))
        for index, (word,) in enumerate(instructions):
            pc = fn.address + 4 * index
            op = word >> 26
            rs, rt = (word >> 21) & 31, (word >> 16) & 31
            target_pc = None
            if op in (2, 3):  # J and JAL use the high bits of the following address.
                target_pc = ((pc + 4) & 0xf0000000) | ((word & 0x03ffffff) << 2)
                if op == 3:
                    require(target_pc in target.by_addr,
                            f'{fn.name}: no function at JAL target {target_pc:08X}')
                    counts['direct_calls'] += 1
                else:
                    counts['direct_jumps'] += 1
            elif (op in (4, 5, 6, 7, 20, 21, 22, 23)
                  or (op == 1 and rt in (0, 1, 2, 3, 16, 17, 18, 19))
                  or (op in (16, 17, 18, 19) and rs == 8)):
                displacement = (word & 0x7fff) - (word & 0x8000)
                target_pc = pc + 4 + 4 * displacement
                counts['branches'] += 1
            elif op == 0 and (word & 63) in (8, 9):
                # A register transfer has a delay slot but no encoded destination.
                if (word & 63) == 9:
                    counts['indirect_calls'] += 1
                elif rs != 31:
                    counts['register_jumps'] += 1
            else:
                continue

            require(pc + 4 < fn.end, f'{fn.name}: delay slot outside unit at {pc:08X}')
            if target_pc is None:
                continue
            dest = owners.get(target_pc)
            require(dest is not None, f'{fn.name}: transfer into unmapped code at {target_pc:08X}')
            if dest is not fn and target_pc != dest.address:
                # The out-of-line exception path rejoins either the thread
                # requeue or the fault path in the middle of the dispatcher.
                require(fn.name == 'coprocessor_unusable' and dest.name == 'exception_handler'
                        and target_pc - dest.address in (0x534, 0x54c),
                        f'{fn.name}: transfer into the middle of {dest.name} at {target_pc:08X}')
                counts['fragment_returns'] += 1
    return dict(counts)


def coverage(target, records, require_complete=False, elf=None, *, callbacks=None):
    """Inventory what the compiler and assembler actually supplied to the linker."""
    missing = sorted(target.units.keys() - records.keys())
    require(records.keys() <= target.units.keys(), 'Object outside the reviewed CPU map')
    if require_complete:
        require(not missing, f'{len(missing)} CPU units need source: ' + ', '.join(missing[:10]))

    region = program_reader(target, elf)
    # An assigned table may include a word of inter-table alignment. Report
    # only the table itself as data and never include either in the CPU total.
    emitted = set()
    for name, obj in records.items():
        previous = 0
        for part in pools(obj['pool']):
            first = part['address']
            end = first + part['size']
            require(first >= previous and first < end and part['section'] in ('.rodata', '.rdata'),
                    f'{name}: invalid pool location')
            cursor = first
            for address, size in target.tables.get(name, ()):
                if first <= address < end:
                    pad = address - cursor
                    require(not pad or (pad == 4 and not address % 8 and
                                        not any(region(cursor, pad))),
                            f'{name}: unexpected table gap')
                    emitted.add(address)
                    cursor = address + size
            require(cursor == end, f'{name}: unassigned bytes in read-only data')
            previous = end

    types = Counter()
    slots = 0
    for address, (name, kind, size) in target.constants.items():
        if name in records:
            require(address in emitted, f'{name}: missing {kind} at {address:08X}')
        types[kind] += 1
        if kind == 'jump':
            fn = target.units[name]
            for (dest,) in struct.iter_unpack('>I', region(address, size)):
                require(fn.address <= dest < fn.end and dest % 4 == 0,
                        f'{name}: jump table points outside the function')
                slots += 1

    transfers = control_flow(target, region)
    if require_complete:
        require(callbacks, 'Strict verification requires source for the callback tables')
    identity = program_identity(target, region)
    identity.update(table_coverage(target, region, callbacks))
    reference = read(HERE/'config/reference.json')[target.rev]
    for key in ('cpu_sha256', 'mapped_sha256', 'callbacks_sha256'):
        require(identity[key] == reference[key], f'USA {target.rev} {key} differs from reference')
    return {
        **identity,
        **transfers,
        'jump_tables': types['jump'],
        'jump_entries': slots,
        'doubles': types['double'],
        'floats': types['float'],
        'mapped_bytes': sum(n for _, _, n in target.constants.values()),
        'mapped_from_source': sum(target.constants[a][2] for a in sorted(emitted)),
        'fallback_functions': sum(n in target.functions for n in missing),
        'fallback_bytes': sum(target.units[n].size for n in missing),
        'padding_bytes': sum(g['size'] for g in target.gaps.values() if g['kind'] == 'padding'),
        'complete': not missing and len(emitted) == len(target.constants) and bool(callbacks),
    }


def verify_saved(target, files, require_complete=False):
    """Check existing outputs against their sources without invoking the compiler."""
    directory = target.output
    report = read(directory/'verification.json')
    require(report['schema'] == SCHEMA and report['revision'] == target.rev,
            'Expected a current receipt for USA ' + target.rev)
    require(report['inputs_sha256'] == source_id(files), 'Sources changed. Run a full build again.')
    require(report['input_sha256'] == report['rebuilt_sha256'] == target.rom['sha256'],
            'Wrong cartridge hash in receipt')
    for name in ARTIFACTS:
        digest = sha((directory/name).read_bytes())
        require(digest == report['artifacts'][name], f'{name} changed since verification')
    require(report['artifacts']['game.z64'] == target.rom['sha256'], 'Changed rebuilt cartridge')
    target.check_sources()
    gaps = {f'{a:08X}': g for a, g in target.gaps.items() if g['kind'] != 'padding'}
    require(report['gaps'] == gaps, 'Changed fragment or gap information')
    compiler = read(LOCK)
    require(set(compiler['overrides']) <= target.functions.keys(), 'Unmapped compiler override')
    headers = {key.removeprefix('matching/include/'): val for key, val in files.items()
               if key.startswith('matching/include/')}
    records = {}
    counts = Counter()
    for rows, units in ((report['functions'], target.functions), (report['fragments'], target.fragments)):
        require([r['name'] for r in rows] == list(units), 'Missing, reordered or extra units')
        for row in rows:
            fn = units[row['name']]
            digest = sha(target.code(fn))
            require((row['address'], row['rom_offset'], row['size'], row['module'], row['target_sha256']) ==
                    (f'{fn.address:08X}', fn.offset, fn.size, fn.module, digest),
                    f'{fn.name}: wrong extent or checksum')
            c_file = fn.source.relative_to(ROOT).as_posix()
            asm_file = fn.asm.relative_to(ROOT).as_posix()
            status = 'matched' if c_file in files else 'mips' if asm_file in files else 'assembly'
            require(row['status'] == status, f'{fn.name}: incorrect source status')
            counts[status] += fn.size
            if status == 'assembly':
                continue
            path = c_file if status == 'matched' else asm_file
            require(row['source'] == path and row['source_sha256'] == files[path] and
                    row['linked_sha256'] == digest, f'{fn.name}: source or linked bytes changed')
            flags = (compile_options(compiler, fn.name, target.rev) if status == 'matched'
                     else [*AS_FLAGS, '--fatal-warnings'])
            require(row['flags'] == flags, f'{fn.name}: unexpected build flags')
            kind = 'compiler' if status == 'matched' else 'assembler'
            for field in (kind + '_object_sha256', 'link_object_sha256'):
                require(len(bytes.fromhex(row[field])) == 32, f'{fn.name}: missing object digest')
            records[fn.name] = row

    require(report['compiler'] == (compiler if counts['matched'] else None) and
            report['headers'] == (headers if counts['matched'] else {}), 'Changed compiler or headers')
    require(report['matching_bytes'] == counts['matched'] and report['assembly_bytes'] == counts['mips']
            and report['code_bytes'] == sum(counts.values()), 'Inconsistent coverage totals')
    callbacks = report['callbacks']
    require(set(callbacks) == (set(TABLES) if counts['matched'] else set()),
            'Incomplete callback table inventory')
    for name, row in callbacks.items():
        path = 'matching/data/' + name + '.c'
        require(row['source'] == path and row['source_sha256'] == files[path],
                f'{name}: callback source changed')
        flags = compile_options(compiler, 'data_' + name, target.rev) + DATA_FLAGS
        require(row['flags'] == flags, f'{name}: unexpected callback build flags')
        for field in ('compiler_object_sha256', 'link_object_sha256'):
            require(len(bytes.fromhex(row[field])) == 32, f'{name}: missing callback object digest')
    audit = coverage(target, records, require_complete, callbacks=callbacks)
    require(report['coverage'] == audit, 'Inconsistent map audit')
    elf = Elf((directory/'game.elf').read_bytes(), 2)
    text = verify_elf(target, elf, records, callbacks)
    require(sha(text) == report['text_sha256'], 'CPU region checksum differs')
    return report, text
