"""Adapt verified private N64Recomp output to distinct checked loads/stores.

Generated code and upstream sources stay private and unchanged. Reject unknown
store syntax rather than leaving an MMIO access behind a writable pointer.
"""
from __future__ import annotations

import re

from scripts.checked_recomp_header import checked_header

KINDS = {'W': ('int32_t', 4), 'H': ('int16_t', 2), 'B': ('int8_t', 1),
         'HU': ('uint16_t', 2), 'BU': ('uint8_t', 1)}


def adapt_stores(source: str) -> tuple[str, int]:
    # Pinned generator emits one store statement per line, with scalar offset
    # and register expressions. All unaligned helper stores have this form too.
    pattern = r'(?m)^(\s*)MEM_(W|H|B|HU|BU)\(([^(),\n]+), ([^(),\n]+)\) = ([^;\n]+);$'
    def replace(match):
        indent, kind, offset, base, value = match.groups()
        return (f'{indent}scooby_memory_write(rdram, ({base}) + ({offset}), '
                f'{KINDS[kind][1]}, (uint64_t)({value}), __func__);')
    result, count = re.subn(pattern, replace, source)
    # Calls must now be read expressions. Unsupported assignment forms fail
    # validation here or compilation (load macros are never C lvalues).
    if re.search(r'MEM_(?:W|H|B|HU|BU)\([^;\n]*\)\s*(?:[+*/&|^-]?=(?!=)|\+\+|--)', result):
        raise ValueError('unreviewed generated memory assignment syntax')
    return result, count


def device_header(source: bytes) -> str:
    text = checked_header(source)
    for name, (kind, size) in KINDS.items():
        replacement = (f'#define MEM_{name}(offset, reg) '
                       f'(({kind})scooby_memory_read(rdram, (reg) + (offset), {size}, __func__))')
        text, count = re.subn(r'#define MEM_' + name + r'\(offset, reg\) [^\n]+', replacement, text)
        if count != 1:
            raise ValueError('checked load definition changed')
    text, count = re.subn(r'#define SD\(val, offset, reg\) [^\n]+',
                         '#define SD(val, offset, reg) scooby_memory_write(rdram, (reg) + (offset), 8, (uint64_t)(val), __func__)', text)
    if count != 1:
        raise ValueError('checked doubleword store changed')
    text, count = adapt_stores(text)
    if count != 6:
        raise ValueError('unaligned helper store inventory changed')
    return text
