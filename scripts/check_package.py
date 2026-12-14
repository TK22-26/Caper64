"""Check a staged directory using temporary user data. Never starts gameplay."""
from pathlib import Path
import argparse
import hashlib
import json
import os
import subprocess
import tempfile
import zlib
from scripts.generate import normalize, root
from scripts.build import VERSION
from scripts.package import LANGUAGE_PACKS, RELEASE_METADATA, digest


def check(package, originals):
    package = package.resolve()
    for name in RELEASE_METADATA:
        if (package / name).read_bytes() != (root / name).read_bytes():
            raise ValueError(f"Packaged {name} differs from this source revision")
    packs = package / 'languages'
    if (packs.is_symlink() or not packs.is_dir()
            or any(not p.is_file() or p.is_symlink() for p in packs.iterdir())
            or {p.relative_to(package).as_posix(): digest(p) for p in packs.iterdir()} != LANGUAGE_PACKS):
        raise ValueError("Expected only the reviewed translation packs under languages/")
    profile = json.loads((package / 'recomplauncher.json').read_bytes())
    program = 'Caper64.exe' if os.name == 'nt' else 'AppRun'
    if program not in profile['start']['program'] or not (package / program).is_file():
        raise ValueError(f"Missing RecompLauncher entry point: {program}")
    board = json.loads((root / '.recomp.json').read_text(encoding='utf-8'))
    locations = {(entry.get('in', 'repo'), entry['path']) for entry in board['launchers']}
    for location in ('repo', 'release'):
        if (location, 'recomplauncher.json') not in locations:
            raise ValueError(f"Missing launcher in .recomp.json for {location}")
    service = package / 'bin' / ('CaperService.exe' if os.name == 'nt' else 'CaperService')
    with tempfile.TemporaryDirectory(prefix='Caper64 profile ') as tmp:
        data = Path(tmp)
        result = data / 'operations' / 'result.json'

        def request(*args, ok=True):
            result.unlink(missing_ok=True)
            run = subprocess.run([service, *args, '--profile', data, '--result-file', result],
                                 cwd=tmp, timeout=20)
            reply = json.loads(result.read_text(encoding='utf-8'))
            if reply['ok'] != ok or run.returncode != (0 if ok else 1):
                raise RuntimeError(f'Unexpected {args[0]} response: {reply}')
            return reply

        assert not any(r['ready'] for r in request('catalog')['roms'])
        wrong = data / 'invalid.z64'
        wrong.write_bytes(b'not a cartridge')
        request('import', '--rom', wrong, ok=False)
        wrong.write_bytes(b'\0' * 16777216)
        request('import', '--rom', wrong, ok=False)
        assert not (data / 'roms').exists()
        expected = {item['sha256']: item for item in json.loads((root / 'config/roms.json').read_text())['roms']}
        for original in originals:
            raw = original.read_bytes()
            canonical, _ = normalize(raw)
            item = expected[hashlib.sha256(canonical).hexdigest()]
            sha1 = hashlib.sha1(canonical, usedforsecurity=False).hexdigest()
            if not any(entry['revision'] == item['revision'] and entry['region'] == 'USA'
                       and entry['sha1'] == sha1
                       for entry in board['original']):
                raise ValueError(f"Incorrect .recomp.json entry for USA {item['revision']}")
            for kind, unit in [('z64', 1), ('v64', 2), ('n64', 4)]:
                candidate = data / ('input with spaces.' + kind)
                swapped = bytearray(len(canonical))
                for offset in range(unit):
                    swapped[offset::unit] = canonical[unit-1-offset::unit]
                candidate.write_bytes(swapped)
                dump = next(d for d in profile['inputs'][0]['dumps']
                            if d['crc32'].lower() == f'{zlib.crc32(swapped):08x}')
                assert dump['size'] == len(swapped) and item['revision'] in dump['name']
                assert canonical[0x3b:0x3f].decode('ascii') in profile['inputs'][0]['check']['ids']
                reply = request('import', '--rom', candidate)
                assert reply['revision'] == item['revision']
                candidate.unlink()
                verified = next(r for r in request('catalog')['roms'] if r['id'] == item['id'])
                assert verified['ready'], verified
                assert (data / 'roms' / (item['id']+'.z64')).read_bytes() == canonical
            assert raw == original.read_bytes()
            print("Imported and rechecked USA", item['revision'], "in all three byte orders")
        assert not (data / 'saves').exists()
        report = Path(request('support')['file']).read_text()
        if json.loads(report)['version'] != VERSION:
            raise ValueError("Support report version differs from the packaged release")
        assert str(data) not in report and len(report) < 4096
        print('Import rejection, isolated profile and local support checks passed')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('package', type=Path)
    parser.add_argument('rom', nargs='*', type=Path)
    args = parser.parse_args()
    check(args.package, args.rom)
