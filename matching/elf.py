"""Read the few ELF32 fields needed to check MIPS objects before and after linking."""
from __future__ import annotations

from dataclasses import dataclass
import struct

from project import Problem, require


@dataclass(frozen=True)
class Section:
    index: int
    header: int
    name: str
    kind: int
    flags: int
    address: int
    offset: int
    size: int
    link: int
    info: int
    alignment: int
    entry_size: int


@dataclass(frozen=True)
class Symbol:
    name: str
    value: int
    size: int
    info: int
    section: int


def string(table, offset):
    end = table.find(b'\0', offset)
    require(0 <= offset <= end, 'Bad string offset')
    return table[offset:end].decode('ascii')


class Elf:
    def __init__(self, data, kind):
        require(len(data) >= 52 and data[:7] == b'\x7fELF\x01\x02\x01' and
                struct.unpack_from('>HH', data, 16) == (kind, 8), 'Expected big-endian MIPS ELF32')
        self.data = data
        start = struct.unpack_from('>I', data, 32)[0]
        stride, count, names = struct.unpack_from('>HHH', data, 46)
        require(stride == 40 and 0 < names < count and start+count*40 <= len(data), 'Bad section table')
        records = [struct.unpack_from('>10I', data, start+i*stride) for i in range(count)]
        base, length = records[names][4:6]
        require(records[names][1] == 3 and base + length <= len(data), 'Invalid section name table')
        strings = data[base:base+length]
        self.sections = [Section(i, start+i*stride, string(strings, r[0]), *r[1:])
                         for i,r in enumerate(records)]
        self.symbols = []
        for sec in self.sections:
            if sec.kind != 2:
                continue
            require(sec.link < count and self.sections[sec.link].kind == 3 and
                    sec.entry_size == 16 and not sec.size % 16, 'Invalid symbol table')
            strings = self.contents(self.sections[sec.link])
            for name, addr, size, info, _, index in struct.iter_unpack('>IIIBBH', self.contents(sec)):
                self.symbols.append(Symbol(string(strings, name), addr, size, info, index))

    def get(self, name):
        found = [s for s in self.sections if s.name == name]
        require(len(found) == 1, f'Expected exactly one {name} section')
        return found[0]

    def contents(self, sec):
        end = sec.offset + sec.size
        require(sec.kind != 8 and end <= len(self.data), f'No bytes for {sec.name}')
        return self.data[sec.offset:end]


def pool_extent(tables, contents):
    """Keep consecutive owner data, including a zero word before an aligned table."""
    start, total = tables[0]
    for addr, length in tables[1:]:
        gap = addr - (start + total)
        if gap:
            # GCC 2.7.2 can align each switch table to eight bytes. Include
            # this padding in the linked comparison, never bridge other data.
            if (gap != 4 or addr % 8 or total + gap + length > len(contents)
                    or any(contents[total:total+gap])):
                break
        total += gap + length
    return start, total


def pools(primary):
    """A routine can have more than one noncontiguous read-only section."""
    if primary:
        yield primary
        yield from primary.get('additional', ())


def isolate(data, name, tables=()):
    """Keep only the compiler's function extent. Never modify instructions or relocations."""
    obj = Elf(data, 1)
    text = obj.get('.text')
    functions = [s for s in obj.symbols if s.info & 15 == 2 and s.section]
    require(len(functions) == 1 and functions[0].name == name, f'{name}: require one named function')
    function = functions[0]
    require(function.section == text.index and function.value == 0 and function.info >> 4 == 1,
            f'{name}: expected an exported definition at the start of .text')
    size = function.size
    require(0 < size <= text.size and not size % 4, f'{name}: invalid procedure size')
    trailing = obj.contents(text)[size:]
    require(len(trailing) < max(1,text.alignment) and not any(trailing),
            f'{name}: non-padding content beyond the compiler size')
    raw = bytearray(data)
    placement = None
    remaining = list(tables or ())
    assigned = set()
    for section in obj.sections:
        if section.name in ('.rodata', '.rdata') and section.size:
            require(section.name not in assigned and remaining, f'{name}: unassigned constant pool')
            assigned.add(section.name)
            start, total = pool_extent(remaining, obj.contents(section))
            remaining = [(a, n) for a, n in remaining if a >= start + total]
            require(total <= section.size and section.size-total < section.alignment and
                    not any(obj.contents(section)[total:]), f'{name}: check constant pool extent')
            # Binutils 2.6 sometimes marks .rodata writable and non-allocated.
            # Make it an allocated, read-only section for the current linker.
            struct.pack_into('>I', raw, section.header+8, 2)
            struct.pack_into('>I', raw, section.header+20, total)
            region = dict(address=start, size=total, section=section.name)
            if placement is None:
                placement = region
            else:
                placement.setdefault('additional', []).append(region)
            continue
        if section.flags & 2 and section.size and section.name not in (
                '.text', '.reginfo', '.MIPS.abiflags', '.MIPS.options', '.note'):
            raise Problem(f'{name}: {section.name} needs a reviewed data placement')
        if section.kind in (4, 9):
            stride = 12 if section.kind == 4 else 8
            require(section.entry_size == stride and not section.size % stride and
                    section.info < len(obj.sections), f'{name}: invalid relocation section')
            relocs = obj.contents(section)
            for off in range(0, len(relocs), stride):
                site = struct.unpack_from('>I', relocs, off)[0]
                if section.info == text.index:
                    require(site % 4 == 0 and site+4 <= size, f'{name}: relocation in padding')
    require(not remaining, f'{name}: object omits a mapped constant or jump table')
    # Old gas aligns the section to 16 bytes even if the function itself is
    # only word-aligned. Leave st_size and all executable bytes untouched.
    struct.pack_into('>I', raw, text.header + 20, size)
    return bytes(raw), size, placement
