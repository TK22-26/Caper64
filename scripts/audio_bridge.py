"""Build a checked, private audio ABI using a pinned ISC ares vector subset.

No N64ModernRuntime headers are used. Upstream source and generated game code
remain private; this adapter and the dependency notice are public.
"""
from __future__ import annotations
import hashlib
from pathlib import Path
import re
import urllib.request

REVISION = '9408cb43d4948fc3ea6e152a307a34348df3fe04'
PINS = {
    'LICENSE': 'a1053dec5f15ee7c851abf7716634344b9d5740b414bf5893802f9910fdc7a97',
    'ares/n64/rsp/interpreter-vpu.cpp': '563e7d8a65fe2e4fc2312ee9e439ba0507ac92608f65af08bb4fa0bcc2ba82cf',
}
OPERATIONS = ('LDV LQV LRV LSV MFC2 MTC2 SDV SQV SSV VADD VADDC VAND VGE VLT '
              'VMACF VMADH VMADM VMADN VMUDH VMUDL VMUDM VMUDN VMULF VSAR VSUB VXOR').split()


def function(source, name):
    pattern = r'(?:template<[^\n]+>\n)?auto RSP::' + re.escape(name) + r'\([^\n]+\{'
    matches = list(re.finditer(pattern, source))
    if len(matches) != 1:
        raise ValueError(f'expected one pinned vector function: {name}')
    start = matches[0].start()
    end = matches[0].end()
    depth = 1
    while depth:
        if source[end] == '{': depth += 1
        if source[end] == '}': depth -= 1
        end += 1
    return source[start:end]


def prepare(root: Path, output: Path):
    upstream = root / 'external/ares-rsp' / REVISION
    for name, expected in PINS.items():
        path = upstream / name
        if not path.exists():
            url = f'https://raw.githubusercontent.com/ares-emulator/ares/{REVISION}/{name}'
            data = urllib.request.urlopen(url, timeout=30).read()
            if hashlib.sha256(data).hexdigest() != expected:
                raise ValueError('ares download identity differs')
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
        if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
            raise ValueError('ares source identity differs')
    source = (upstream / 'ares/n64/rsp/interpreter-vpu.cpp').read_text()
    names = ['r128::operator()', 'accumulatorGet', 'accumulatorSet', 'accumulatorSaturate', *OPERATIONS]
    bodies, declarations = [], []
    for name in names:
        body = function(source, name)
        # Generated scalar registers are uint32_t, and zero-register reads are
        # emitted as literal zero. No MFC2 in this microcode targets register zero.
        body = body.replace('rs.u32', 'rs').replace('rt.u32', 'rt')
        body = body.replace('  if(&rt == &ipu.r[0]) return;\n', '')
        if name in ('VMULF', 'VMACF'):
            body = body.replace('template<bool U, u8 e>', 'template<u8 e>')
            body = body.replace('-> void {', '-> void {\n  constexpr bool U = false;', 1)
        if name != 'r128::operator()':
            declarations.append(body[:body.index('{')].replace('RSP::', '').strip() + ';')
        if not body.startswith('template'):
            body = 'inline ' + body
        bodies.append(body)
    defines = '\n'.join(f'#define {short} vpu.{short.lower()}' for short in
                        ('ACCH','ACCM','ACCL','VCOH','VCOL','VCCH','VCCL','VCE'))
    header = (root / 'src/game/audio_vectors.h.in').read_text()
    header = header.replace('/* DECLARATIONS */', '\n'.join(declarations))
    header += '\n' + defines + '\n' + '\n\n'.join(bodies)
    header += '\n' + '\n'.join(f'#undef {s}' for s in ('ACCH','ACCM','ACCL','VCOH','VCOL','VCCH','VCCL','VCE')) + '\n'
    notice = (root / 'third_party/ares-rsp/LICENSE').read_text()
    header = '/*\n' + notice + '*/\n' + header
    (output / 'audio_vectors.h').write_text(header, encoding='utf-8', newline='\n')
    data = (output / "audio.cpp").read_bytes()
    text = data.decode().replace('\r\n', '\n')
    if text.count('#include "librecomp/rsp.hpp"') != 1 or text.count('#include "librecomp/rsp_vu_impl.hpp"') != 1:
        raise ValueError('unexpected generated audio header contract')
    text = text.replace('#include "librecomp/rsp.hpp"\n#include "librecomp/rsp_vu_impl.hpp"',
                        '#define SCOOBY_AUDIO_GENERATED\n#include "audio_bridge.h"\n#include "audio_vectors.h"')
    if set(re.findall(r'rsp\.([A-Z0-9]+)<', text)) != set(OPERATIONS):
        raise ValueError('generated vector instruction set changed')
    # Preserve the observed status/semaphore writes omitted by RSPRecomp.
    text, status_count = re.subn(r'(    // mtc0\s+\$1, SP_STATUS\n)', r'\1    audio_status(r1);\n', text)
    text, sem_count = re.subn(r'(    // mtc0\s+\$zero, SP_SEMAPHORE\n)', r'\1    audio_semaphore();\n', text)
    if status_count != 1 or sem_count != 17:
        raise ValueError(f'audio control-register contract changed: status={status_count}, semaphore={sem_count}')
    if re.search(r'rsp\.MFC2<[^>]+>\(0,', text):
        raise ValueError('zero-register MFC2 needs explicit adaptation')
    # Count every translated instruction label, including indirect/backward
    # dispatch. This bounds malformed command lists independently of a process timeout.
    text = re.sub(r'^(L_[0-9A-F]+:)', r'\1 audio_step();', text, flags=re.M)
    # A tool-generated __FILE__ would embed the local build directory.
    text = text.replace('debug_file = __FILE__;', 'debug_file = "audio.cpp";')
    (output / 'audio.cpp').write_text(text, encoding='utf-8', newline='\n')
