"""Create a private, hash-pinned N64Recomp ABI header with checked memory access.

Upstream remains unchanged. Its MIT notice is retained under third_party/n64recomp.
Only memory addressing is adapted; arithmetic and register ABI remain upstream.
"""
from __future__ import annotations

import hashlib
import re

UPSTREAM_SHA256 = '190dd64184df17e3f24a78b761cda8bbfe639f9106d0d98ecc760ee84fe0616a'


def checked_header(source: bytes) -> str:
    if hashlib.sha256(source).hexdigest() != UPSTREAM_SHA256:
        raise ValueError('checked-memory adaptation requires the reviewed pinned recomp.h')
    text = source.decode('utf-8')
    text = text.replace('typedef uint64_t gpr;', 'typedef uint64_t gpr;\n#include "checked_memory.h"')
    for name, kind, size, swap in [('MEM_W', 'int32_t', 4, 0), ('MEM_H', 'int16_t', 2, 2),
                                   ('MEM_B', 'int8_t', 1, 3), ('MEM_HU', 'uint16_t', 2, 2),
                                   ('MEM_BU', 'uint8_t', 1, 3)]:
        replacement = (f'#define {name}(offset, reg) '
                       f'(*({kind}*)scooby_checked_address(rdram, (reg) + (offset), {size}, {swap}, __func__))')
        text, count = re.subn(r'#define ' + name + r'\(offset, reg\) \\\n[^\n]+', replacement, text)
        if count != 1:
            raise ValueError(f'expected one upstream {name} definition')
    replacement = ('#define SD(val, offset, reg) do { '
                   'uint32_t* scooby_words = (uint32_t*)scooby_checked_address('
                   'rdram, (reg) + (offset), 8, 0, __func__); '
                   'scooby_words[1] = (uint32_t)(val); scooby_words[0] = (uint32_t)((gpr)(val) >> 32); '
                   '} while (0)')
    text, count = re.subn(r'#define SD\(val, offset, reg\) \{ \\\n.*?\n\}', replacement, text, flags=re.S)
    if count != 1:
        raise ValueError('expected one upstream SD definition')
    signature = 'static inline uint64_t load_doubleword(uint8_t* rdram, gpr reg, gpr offset) {'
    if text.count(signature) != 1:
        raise ValueError('upstream doubleword helper changed')
    text = text.replace(signature, signature + '\n    scooby_checked_address(rdram, reg + offset, 8, 0, __func__);')
    if re.search(r'rdram\s*\+', text):
        raise ValueError('unchecked memory pointer arithmetic remains in adapted ABI header')
    return text
