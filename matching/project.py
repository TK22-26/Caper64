"""N64 targets. Only hashes, symbol names and boundaries live in the checkout."""
from __future__ import annotations

from dataclasses import dataclass
import hashlib
import json
from pathlib import Path
import re
import os
import tempfile
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
WORK = ROOT / 'build' / 'matching'
INCLUDE = HERE / 'include'
SRC = HERE / 'src'
ASM = HERE / 'asm'
sys.path.insert(0, str(ROOT))
from scripts.decomp import boot_layout, load_maps, revisions
from scripts.generate import normalize


class Problem(Exception):
    """An input or a build failed verification."""


def require(test, message):
    if not test:
        raise Problem(message)


def sha(content: bytes) -> str:
    return hashlib.sha256(content).hexdigest()


def read(path):
    def unique(pairs):
        obj = dict(pairs)
        require(len(obj) == len(pairs), f'Duplicate JSON key in {path}')
        return obj
    return json.loads(path.read_text(encoding='utf-8'), object_pairs_hook=unique)


def output_folder(folder):
    """Build artifacts stay in the ignored tree, including through directory links."""
    require(folder.is_relative_to(WORK) and folder == folder.resolve(),
            f'Unexpected build output path {folder}')
    folder.mkdir(exist_ok=True, parents=True)
    return folder


def publish_file(path, data):
    """Replace only the named artifact. Never follow an existing link or truncate a hard link."""
    output_folder(path.parent)
    require(not path.is_symlink(), f'Unexpected symlink at {path}')
    temp = tempfile.NamedTemporaryFile(dir=path.parent, delete=False)
    try:
        with temp:
            temp.write(data.encode('utf-8') if isinstance(data, str) else data)
        os.replace(temp.name, path)
    finally:
        Path(temp.name).unlink(missing_ok=True)


def write(path, data):
    if isinstance(data, str):
        data = data.encode('utf-8')
    path.parent.mkdir(exist_ok=True, parents=True)
    path.write_bytes(data)


def dump(path, obj):
    write(path, json.dumps(obj, indent=2, ensure_ascii=False) + '\n')


def run(args, cwd=None):
    result = subprocess.run([str(a) for a in args], cwd=cwd, capture_output=True)
    if result.returncode:
        detail = (result.stderr or result.stdout).decode(errors='replace')
        raise Problem(f'{Path(args[0]).name} failed ({result.returncode})\n{detail[:2000]}')
    return result.stdout


def cartridge(path):
    require(path.stat().st_size == 0x1000000, 'Expected a 16 MiB cartridge')
    data, _ = normalize(path.read_bytes())
    digest = sha(data)
    rom = next((r for r in revisions() if r['sha256'] == digest), None)
    require(rom, 'Use an unmodified USA 1.0 or 1.1 cartridge')
    return Target(rom, data)


@dataclass(frozen=True)
class Function:
    name: str
    address: int
    offset: int
    size: int
    module: str

    @property
    def source(self):
        return SRC / self.module / (self.name + '.c')

    @property
    def asm(self):
        return ASM / (self.name + '.s')

    @property
    def end(self):
        return self.address + self.size

    @property
    def section(self):
        return f'.orig.{self.address:08x}'


# These are cartridge routines even though the PC build uses host services here.
DEVICES = {
    'watch': 'set_watchpoint', 'tlb_unmap': 'unmap_user_pages', 'tlb_rdb': 'map_debug_port',
    'cause': 'read_interrupt_cause', 'dispatch': 'dispatch_thread', 'count': 'read_count',
    'compare': 'set_compare', 'tlb_probe': 'probe_virtual_address',
    'exception_entry': 'handle_exception', 'send_event': 'send_event',
}
CACHE = ('invalidate_data_cache', 'write_back_all_data_cache',
         'invalidate_instruction_cache', 'write_back_data_cache')


def module_map(index, names):
    """Keep the cartridge's subsystem index independent of the PC build's file layout."""
    require(isinstance(index, dict), 'Expected an object of N64 modules')
    groups = {}
    known = set(names)
    for module, members in index.items():
        require(re.fullmatch('[a-z][a-z0-9_]*', module) and
                isinstance(members, list) and members, f'Invalid N64 module {module}')
        for name in members:
            require(isinstance(name, str) and name in known, f'Unknown function in {module}: {name}')
            require(name not in groups, f'Multiple modules for {name}')
            groups[name] = module
    missing = sorted(known - groups.keys())
    require(not missing, 'Missing N64 module for ' + ', '.join(missing))
    return groups


class Target:
    def __init__(self, rom, data=None):
        self.rom = rom
        self.data = data
        self.rev = rev = rom['revision']
        self.output = WORK / ('us' + rev)
        self.entry = int(rom['bootstrap']['entry'], 16)
        self.base = self.entry - rom['bootstrap']['rom_start']
        layout = read(HERE / 'config/layout.json')[rev]
        self.end = int(layout['text_end'], 16)
        self.loaded_end = int(rom['bootstrap']['loaded_rom_end'], 16)
        require(self.base < self.entry < self.end < self.base + self.loaded_end and
                (data is None or self.loaded_end <= len(data)), 'Invalid memory layout')
        symbols = load_maps()[rev]
        cache = iter(CACHE)
        for hook in boot_layout(rom)['hooks']:
            addr = int(hook['address'], 16)
            offset = addr - self.base
            if data is not None:
                require(sha(data[offset:offset + hook['size']]) == hook['sha256'],
                        f'Changed device target at {addr:08X}')
            role = hook['role']
            key = f'{addr:08X}'
            if role == 'yield':
                require(symbols.get(key) == 'save_thread_context', 'Changed thread boundary')
                continue
            name = next(cache) if role == 'cache' else DEVICES[role]
            require(key not in symbols, f'Overlapping device at {key}')
            symbols[key] = name
        for key, name in layout['extra'].items():
            require(key not in symbols, f'Duplicate entry at {key}')
            symbols[key] = name
        sizes = layout['sizes']
        require(set(sizes) == set(symbols), f'Incomplete {rev} address map')
        require(len(set(symbols.values())) == len(symbols), 'Duplicate function name')
        groups = module_map(read(HERE / 'config/modules.json'), symbols.values())
        self.functions = {}
        self.by_addr = {}
        cursor = self.entry
        self.gaps = {}
        for key, name in sorted(symbols.items()):
            require(re.fullmatch('[a-z][a-z0-9_]*', name), f'Invalid name {name}')
            addr = int(key, 16)
            size = sizes[key]
            require(self.entry <= cursor <= addr and addr % 4 == 0 and
                    size > 0 and size % 4 == 0 and addr + size <= self.end,
                    f'Invalid bounds for {name} in {rev}')
            self._gap(cursor, addr, layout)
            fn = Function(name, addr, addr - self.base, size, groups[name])
            self.functions[name] = self.by_addr[addr] = fn
            cursor = fn.end
        self._gap(cursor, self.end, layout)
        require(all(int(k, 16) in self.gaps for k in layout['gaps']), 'Orphan gap record')
        # A branch may jump over a different routine before rejoining its
        # parent. Keep these fragments addressable without counting new functions.
        self.fragments = {}
        for addr, gap in self.gaps.items():
            if gap['kind'] != 'assembly':
                continue
            name = gap.get('name', '')
            require(re.fullmatch('[a-z][a-z0-9_]*', name) and name not in self.functions and
                    name not in self.fragments, f'Invalid fragment at {addr:08X}')
            self.fragments[name] = Function(name, addr, addr - self.base, gap['size'], 'fragments')
        self.units = {**self.functions, **self.fragments}
        self.locations = {f.address:f for f in self.units.values()}
        self.globals = {}
        for name, value in read(HERE / 'config/globals.json').items():
            require(re.fullmatch('D_[0-9A-F]{8}', name) and re.fullmatch('[0-9A-F]{8}', value),
                    f'Invalid data symbol {name}')
            self.globals[name] = int(name[2:] if rev == '1.1' else value, 16)

        aliases = HERE / 'config/aliases.json'
        if aliases.exists():
            for name, symbol in read(aliases).items():
                require(re.fullmatch('[a-zA-Z_][a-zA-Z_0-9]*', name)
                        and name not in self.units and name not in self.globals
                        and (symbol in self.globals or symbol in self.functions),
                        f'Invalid alias {name}')
                self.globals[name] = (self.functions[symbol].address if symbol in self.functions
                                      else self.globals[symbol])

        self.tables = {}
        self.constants = {}
        previous_end = self.end
        for key, row in sorted(read(HERE/'config/tables.json')[rev].items()):
            addr, length, owner = int(key, 16), row['size'], row['function']
            require(previous_end <= addr and length > 0 and not (addr | length) & 3
                    and addr + length <= self.base + self.loaded_end
                    and owner in self.functions, f'Bad read-only data assignment at {key}')
            kind = row['kind']
            require((kind == 'jump' and length >= 4) or
                    (kind == 'double' and length == 8 and not addr % 8) or
                    (kind == 'float' and length == 4) or
                    (kind == 'priority' and length == 32 and owner == 'exception_handler'),
                    f'Unknown or misaligned read-only data at {key}')
            self.constants[addr] = (owner, kind, length)
            self.tables.setdefault(owner, []).append((addr, length))
            previous_end = addr + length

    def _gap(self, start, end, layout):
        if start == end:
            return
        row = layout['gaps'].get(f'{start:08X}', {'kind': 'padding', 'size': end-start})
        require(row['size'] == end-start and row['kind'] in ('padding', 'assembly'),
                f'Invalid gap at {start:08X}')
        if row['kind'] == 'padding' and self.data is not None:
            require(not any(self.data[start-self.base:end-self.base]), f'Nonzero padding at {start:08X}')
        self.gaps[start] = row

    def code(self, fn):
        require(self.data is not None, 'This operation requires a cartridge')
        return self.data[fn.offset:fn.offset+fn.size]

    def addresses(self):
        return {**self.globals, **{f.name:f.address for f in self.units.values()}}

    def check_sources(self):
        expected = {f.source for f in self.functions.values()}
        extra = set(SRC.rglob('*.c')) - expected
        extra.update(set(ASM.rglob('*.s')) - {f.asm for f in self.units.values()})
        for fn in self.functions.values():
            require(not (fn.asm.exists() and fn.source.exists()), f'Two sources for {fn.name}')
        require(not extra, 'Source outside function map: ' + ', '.join(map(str, sorted(extra))))
