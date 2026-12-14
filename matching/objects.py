"""Make relocation-resolved objdiff inputs directly from cartridge and linked ELF bytes."""
import json
import os
from pathlib import Path
import struct

from elf import Elf
from project import output_folder, publish_file, require


def unit_object(name, code):
    # Minimal ELF32 REL with one globally bound function. objdiff sees the real
    # relocated instructions on both sides, with no wildcards for relocations.
    require(code and len(code) % 4 == 0, 'Invalid unit length')
    strings = b'\0.text\0.symtab\0.strtab\0' + name.encode('ascii') + b'\0'
    symbols = bytes(16) + struct.pack('>IIIBBH', strings.index(name.encode('ascii')+b'\0'),
                                      0, len(code), 0x12, 0, 1)
    contents = code + symbols + strings
    contents += bytes(-len(contents) % 4)
    header = struct.pack('>16sHHIIIIIHHHHHH', b'\x7fELF\x01\x02\x01', 1, 8, 1, 0,
                         0, 52+len(contents), 0x20001101, 52, 0, 0, 40, 4, 3)
    table = bytes(40)
    table += struct.pack('>10I', 1, 1, 6, 0, 52, len(code), 0, 0, 4, 0)
    table += struct.pack('>10I', 7, 2, 0, 0, 52+len(code), len(symbols), 3, 1, 4, 16)
    table += struct.pack('>10I', 15, 3, 0, 0, 52+len(code)+len(symbols), len(strings), 0, 0, 1, 0)
    result = header + contents + table
    view = Elf(result, 1)
    require(view.contents(view.get('.text')) == code and view.symbols[1].name == name,
            'Failed to preserve comparison unit')
    return result


def comparison(folder, target, candidates, functions=None, sources=None):
    """Export resolved MIPS objects and objdiff metadata. Keep the two inputs separate."""
    output_folder(folder)
    sources = sources or {}
    units = []
    categories = {'c': 'C', 'mips': 'Authored MIPS', 'fragment': 'Assembly fragments',
                  'original': 'Unmatched ROM assembly'}
    for fn in functions or target.functions.values():
        path = f'{fn.module}/{fn.name}'
        original = target.code(fn)
        meta = {'complete': False}
        obj = {'name': path, 'target_path': f'target/{path}.o', 'metadata': meta}
        publish_file(folder/obj['target_path'], unit_object(fn.name, original))
        category = 'original'
        if fn.name in candidates:
            code = candidates[fn.name]
            obj['base_path'] = f'base/{path}.o'
            meta['complete'] = code == original
            source = sources.get(fn.name, fn.asm if fn.asm.is_file() else fn.source)
            category = 'fragment' if fn.name in target.fragments else 'mips' if source.suffix == '.s' else 'c'
            if source in (fn.source, fn.asm):
                meta['source_path'] = Path(os.path.relpath(source, folder)).as_posix()
            publish_file(folder/obj['base_path'], unit_object(fn.name, code))
        meta['progress_categories'] = [category]
        units.append(obj)
    config = {'build_target': False, 'build_base': False, 'units': units,
              'progress_categories': [{'id': k, 'name': v} for k, v in categories.items()
                                      if any(k in u['metadata']['progress_categories'] for u in units)]}
    publish_file(folder/'objdiff.json', json.dumps(config, indent=2) + '\n')
