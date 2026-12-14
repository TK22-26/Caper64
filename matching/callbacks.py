"""Build typed C tables and verify every stored callback independently of the code."""
from __future__ import annotations

from dataclasses import dataclass
import struct

from elf import Elf
from project import HERE, ROOT, require, sha, write


@dataclass(frozen=True)
class Table:
    symbol: str
    count: int
    stride: int = 4
    field: int = 0
    # The worker's active pointer immediately follows its default callbacks.
    active: str = ''

    @property
    def size(self):
        return self.count * self.stride + (4 if self.active else 0)

    def slots(self):
        return range(self.field, self.stride * self.count, self.stride)

    def symbols(self):
        yield self.symbol, 0, self.stride * self.count
        if self.active:
            yield self.active, self.stride * self.count, 4


TABLES = {
    'game_audio': Table('gGameAudioHooks', 3),
    'room_spawns': Table('gRoomSpawnHandlers', 4),
    'button_codes': Table('gButtonCodes', 8, stride=16, field=12),
    'track_commands': Table('gTrackCommandHandlers', 45),
    'worker_audio': Table('gDefaultAudioHooks', 3, active='gAudioWorkerHooks'),
}
DATA = HERE/'data'
DATA_FLAGS = ['-Wall', '-Werror']


def check_symbols(elf, table, section, base):
    objects = {s.name: (s.value, s.size) for s in elf.symbols
               if s.section == section.index and s.info & 15 == 1 and s.size}
    expected = {name: (base + offset, size) for name, offset, size in table.symbols()}
    require(objects == expected, f'{table.symbol}: data symbols changed size or position')


def isolate_table(target, table, raw):
    """Accept named R_MIPS_32 relocations, never literal function addresses."""
    obj = Elf(raw, 1)
    section = obj.get('.data')
    payload = obj.contents(section)
    check_symbols(obj, table, section, 0)
    require(table.size <= section.size < table.size + 16 and not any(payload[table.size:]),
            f'{table.symbol}: unexpected bytes beyond the table')
    for s in obj.sections:
        if s.flags & 2 and s.size:
            require(s.name in ('.data', '.reginfo', '.MIPS.abiflags', '.MIPS.options'),
                    f'{table.symbol}: unexpected section {s.name}')

    relocs = {}
    for s in obj.sections:
        if s.kind not in (4, 9):
            continue
        require(s.kind == 9 and s.info == section.index and s.entry_size == 8 and s.size % 8 == 0,
                f'{table.symbol}: expected data relocations')
        for offset, info in struct.iter_unpack('>II', obj.contents(s)):
            require(info & 255 == 2 and info >> 8 < len(obj.symbols) and
                    offset not in relocs and offset % 4 == 0 and offset + 4 <= table.size,
                    f'{table.symbol}: invalid data relocation')
            relocs[offset] = obj.symbols[info >> 8]

    names = []
    for offset in table.slots():
        symbol = relocs.pop(offset, None)
        require(symbol and not symbol.section and symbol.name in target.functions and
                payload[offset:offset+4] == bytes(4),
                f'{table.symbol}+{offset}: expected a function symbol without an addend')
        names.append(symbol.name)
    if table.active:
        ptr = relocs.pop(table.size - 4, None)
        require(ptr and ptr.section == section.index and ptr.value == 0 and
                payload[table.size-4:table.size] == bytes(4), 'Invalid initial audio hooks')
    if table.symbol == 'gButtonCodes':
        for offset in table.slots():
            ptr = relocs.pop(offset - 4, None)
            require(ptr and ptr.name == 'gButtonSequences', 'Invalid button sequence reference')
    require(not relocs, f'{table.symbol}: unexpected pointer in table')
    # Only remove the trailing zero alignment added by the period assembler.
    data = bytearray(raw)
    struct.pack_into('>I', data, section.header + 20, table.size)
    return bytes(data), names


def compile_tables(cc):
    require(set(DATA.rglob('*.c')) == {DATA/(key+'.c') for key in TABLES},
            'Callback sources differ from the reviewed data layout')
    records = {}
    for key, table in TABLES.items():
        path = DATA/(key + '.c')
        raw = path.read_bytes()
        stem = 'data_' + key
        original, flags = cc.compile_file(stem, raw, DATA_FLAGS)
        obj, names = isolate_table(cc.target, table, original)
        write(cc.work/(stem+'.o'), obj)
        records[key] = dict(source=path.relative_to(ROOT).as_posix(), source_sha256=sha(raw),
                            flags=flags, compiler_object_sha256=sha(original),
                            link_object_sha256=sha(obj), entries=names)
    return records


def table_coverage(target, region, records):
    """Cross-check placements, the linked destinations and the non-code fields."""
    require(not records or records.keys() == TABLES.keys(), 'Incomplete callback table inventory')
    digest = bytearray()
    entries = 0
    total = 0
    for key, table in TABLES.items():
        start = target.globals[table.symbol]
        data = region(start, table.size)
        require(len(data) == table.size, f'{key}: missing table bytes')
        digest.extend(struct.pack('>II', start, table.size))
        digest.extend(data)
        total += table.size
        names = []
        for offset in table.slots():
            address = struct.unpack_from('>I', data, offset)[0]
            require(address in target.by_addr, f'{key}+{offset}: callback outside function map')
            names.append(target.by_addr[address].name)
        if records:
            require(names == records[key]['entries'], f'{key}: callback targets differ')
        entries += len(names)
        if table.active:
            require(start + table.size - 4 == target.globals[table.active] and
                    int.from_bytes(data[-4:], 'big') == start, 'Unexpected default worker hooks')
        if key == 'button_codes':
            cursor = target.globals['gButtonSequences']
            for count, index, sequence, _ in struct.iter_unpack('>IIII', data):
                require(count and not index and sequence == cursor, 'Invalid button code layout')
                cursor += count * 4
            require(cursor == target.globals['gButtonCodeFlags'], 'Button sequences changed size')
    return dict(callbacks_sha256=sha(digest), callback_tables=len(TABLES),
                callback_entries=entries, callback_bytes=total, callback_from_source=total if records else 0)
