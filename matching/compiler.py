"""Pinned KMC-compatible compiler for the N64 build. The PC build never uses it."""
from __future__ import annotations

import io
from pathlib import Path
import re
import shutil
import tarfile
from urllib.request import urlopen

from elf import isolate
from project import HERE, INCLUDE, WORK, output_folder, publish_file, read, require, run, sha, write

LOCK = HERE/'config/toolchain.json'
TOOLS = WORK/'tools/gcc272'


def fetch(record):
    with urlopen(record['url'], timeout=90) as source:
        data = source.read(32*1024*1024)
    require(sha(data) == record['sha256'], 'Wrong archive digest: ' + record['url'])
    pending = dict(record['files'])
    with tarfile.open(fileobj=io.BytesIO(data), mode='r:gz') as archive:
        for member in archive:
            name = Path(member.name).name
            if not member.isfile() or name not in pending:
                continue
            binary = archive.extractfile(member).read()
            require(sha(binary) == pending.pop(name), f'Bad {name} binary')
            destination = TOOLS/name
            require(not destination.is_symlink(), f'Unexpected symlink {destination}')
            publish_file(destination, binary)
            destination.chmod(0o755)
    require(not pending, 'Missing tool in archive')


def tools(download=False):
    config = read(LOCK)
    if download:
        output_folder(TOOLS)
    required = {name for record in config['archives'] for name in record['files']}
    require(required == {'gcc', 'cc1', 'cpp', 'as'}, 'Unexpected tool in the lock file')
    for record in config['archives']:
        if download and not all((TOOLS/name).is_file() and
                                sha((TOOLS/name).read_bytes()) == digest
                                for name, digest in record['files'].items()):
            fetch(record)
        for name, digest in record['files'].items():
            path = TOOLS/name
            require(path.is_file() and path.resolve() == path,
                    'Missing or redirected compiler. Run matching/build.py setup first.')
            require(sha(path.read_bytes()) == digest, f'{name} checksum changed')
    return config


def check_c(source, path):
    # Keep assembly in separately measured files, out of matching C and headers.
    require(not re.search(rb'\b(?:_*asm_*|GLOBAL_ASM|INCLUDE_ASM)\b|\.incbin|#\s*pragma\s+asm', source),
            f'{path}: assembly cannot count as matching C')
    for include in re.findall(rb'^\s*#\s*include\s+(.+)$', source, re.M):
        require(re.fullmatch(rb'"[A-Za-z0-9_/]+\.h"\s*', include) and not include.startswith(b'"/'),
                f'{path}: include files must be local headers')


def compile_options(config, name, revision):
    flags = config['overrides'].get(name, config['flags'])
    return [*flags, '-nostdinc', '-Iinclude', '-DREVISION=' + revision.replace('.', '')]


class Compiler:
    def __init__(self, work, target):
        self.work = work
        self.target = target
        self.config = tools()
        self.bin = work/'bin'
        self.bin.mkdir(exist_ok=True)
        for record in self.config['archives']:
            for name, digest in record['files'].items():
                tool = self.bin / name
                shutil.copyfile(TOOLS/name, tool)
                require(sha(tool.read_bytes()) == digest, f'{name} changed during staging')
                tool.chmod(0o755)
        self.headers = {}
        # Native temporary files also work when a 32-bit tool cannot stat
        # a Windows filesystem's large inode numbers under WSL.
        for header in sorted(INCLUDE.rglob('*.h')):
            name = header.relative_to(INCLUDE).as_posix()
            content = header.read_bytes()
            check_c(content, name)
            self.headers[name] = sha(content)
            write(work/'include'/name, content)

    def compile_file(self, name, raw, extra_flags=()):
        check_c(raw, name)
        path = self.work/(name + '.c')
        write(path, raw)
        options = [*compile_options(self.config, name, self.target.rev), *extra_flags]
        out = self.work/(name + '.o')
        run([self.bin/'gcc', '-B'+str(self.bin)+'/', *options, '-c', path.name, '-o', out.name], self.work)
        return out.read_bytes(), options

    def compile(self, fn, source=None):
        raw = fn.source.read_bytes() if source is None else source
        original, options = self.compile_file(fn.name, raw)
        out = self.work/(fn.name + '.o')
        obj, size, pool = isolate(original, fn.name, self.target.tables.get(fn.name))
        write(out, obj)
        return {'source_sha256': sha(raw), 'compiler_object_sha256': sha(original),
                'link_object_sha256': sha(obj), 'flags': options, 'size': size, 'pool': pool}
