"""Link at cartridge virtual addresses and check each result against the input image."""
from __future__ import annotations

from assembly import assemble, binary_sections
from callbacks import TABLES, check_symbols
from elf import Elf, pools
from project import Problem, require, run, write

DROP = '/DISCARD/ : { *(.reginfo .MIPS.abiflags .MIPS.options .mdebug* .pdr .gnu.attributes .comment .note*) }'


def link(work, script, inputs):
    write(work/'game.ld', script)
    run(['mips-linux-gnu-ld', '-EB', '-m', 'elf32btsmip', '-T', 'game.ld',
         '-Map', 'game.map', '-o', 'game.elf', *inputs], cwd=work)
    return Elf((work/'game.elf').read_bytes(), 2)


def difference(expected, actual, offset):
    first = next((i for i, (a,b) in enumerate(zip(expected,actual)) if a != b),
                 min(len(expected), len(actual)))
    i = first & ~3
    return (f'first difference at ROM 0x{offset+first:06X}, '
            f'word 0x{offset+i:06X} expected {expected[i:i+4].hex()} '
            f'got {actual[i:i+4].hex()}, sizes {len(expected)}/{len(actual)}')


def verify_cartridge(target, image):
    if image != target.data:
        raise Problem(difference(target.data, image, 0))


def definitions(symbols):
    return [f'{name} = 0x{addr:08X};' for name,addr in sorted(symbols.items())]


def link_unit(target, fn, work, pool=None):
    """Resolve a candidate using real linker relocations, independent of all other C files."""
    externals = target.addresses()
    del externals[fn.name]
    rodata = [f'  {p["section"]} 0x{p["address"]:08X} : SUBALIGN(4) {{ *({p["section"]}) }}'
              for p in pools(pool)]
    lines = ['OUTPUT_ARCH(mips)', *definitions(externals), 'SECTIONS', '{', *rodata,
             f'  .text 0x{fn.address:08X} : SUBALIGN(4) {{ *(.text) }}',
             '  ' + DROP, '}', '']
    elf = link(work, '\n'.join(lines), [fn.name + '.o'])
    for region in pools(pool):
        section = elf.get(region['section'])
        pos = region['address'] - target.base
        require(section.address == region['address'] and
                elf.contents(section) == target.data[pos:pos+region['size']],
                f'{fn.name}: changed constants at {region["address"]:08X}')
    text = elf.get('.text')
    require(text.address == fn.address, f'Moved function {fn.name}')
    return elf.contents(text)


def link_all(target, work, objects, callbacks):
    assemble(target, work, objects, callbacks)
    sections = binary_sections(target, objects, callbacks)
    # These definitions now come from .data in the compiled C objects.
    globals_ = dict(target.globals)
    for key in callbacks:
        for symbol, _, _ in TABLES[key].symbols():
            del globals_[symbol]
    script = ['OUTPUT_ARCH(mips)', 'ENTRY(clear_bss_and_enter)', *definitions(globals_),
              'SECTIONS', '{']
    for name, offset, size, source in sections:
        source = source or f'original.o(.cart{name})'
        script.append(f'  {name} 0x{target.base+offset:08X} : SUBALIGN(4) {{ {source} }}')
    script.append(f'  .text 0x{target.entry:08X} : SUBALIGN(4) {{')
    for address in sorted(target.by_addr.keys() | target.gaps.keys()):
        fn = target.locations.get(address)
        if fn and fn.name in objects:
            source = f'{fn.name}.o(.text)'
        else:
            source = f'original.o(.orig.{address:08x})'
        script.append('    ' + source)
    script += ['  }', '  ' + DROP, '}', '']
    inputs = ['original.o'] + [n + '.o' for n in sorted(objects)]
    inputs += ['data_' + key + '.o' for key in sorted(callbacks)]
    elf = link(work, '\n'.join(script), inputs)
    verify_elf(target, elf, objects, callbacks)
    if target.data is not None:
        run(['mips-linux-gnu-objcopy', '-O', 'binary', 'game.elf', 'game.z64'], cwd=work)
        verify_cartridge(target, (work/'game.z64').read_bytes())
    return elf


def verify_elf(target, elf, objects, callbacks):
    """Verify executable symbols, data placement and all linked bytes."""
    sections = binary_sections(target, objects, callbacks)
    for key in callbacks:
        table = TABLES[key]
        check_symbols(elf, table, elf.get('.cb_' + key), target.globals[table.symbol])
    text = elf.get('.text')
    require(text.address == target.entry and text.size == target.end-target.entry,
            'Linked CPU region moved or changed size')
    for name, offset, size, source in sections:
        section = elf.get(name)
        require(section.address == target.base+offset and section.size == size, f'{name} shifted')
        if target.data is not None:
            require(elf.contents(section) == target.data[offset:offset+size],
                    f'{source or name}: changed data')
    symbols = {s.name:s for s in elf.symbols if s.section == text.index and s.info & 15 == 2}
    raw = elf.contents(text)
    errors = []
    for fn in target.units.values():
        sym = symbols.get(fn.name)
        require(sym and sym.value == fn.address and sym.size == fn.size, f'{fn.name}: changed linked extent')
        if target.data is None:
            continue
        pos = fn.address - text.address
        actual = raw[pos:pos+fn.size]
        if actual != target.code(fn):
            errors.append(fn.name + ': ' + difference(target.code(fn), actual, fn.offset))
    if errors:
        raise Problem(f'{len(errors)} changed functions\n' + '\n'.join(errors[:12]))
    if target.data is not None:
        expected = target.data[target.entry-target.base:target.end-target.base]
        require(raw == expected, 'CPU region differs outside the named units')
    return raw
