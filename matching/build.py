#!/usr/bin/env python3
"""Compile, link and measure the original N64 programs, separate from the native port."""
from __future__ import annotations

import argparse
from concurrent.futures import ThreadPoolExecutor
from contextlib import ExitStack
from datetime import datetime, timezone
import os
from pathlib import Path
import shutil
import sys
import tempfile

from assembly import assemble_unit
from callbacks import compile_tables
from compiler import Compiler, tools
from link import difference, link_all, link_unit
from objects import comparison
from progress import refresh
from project import (HERE, ROOT, WORK, Problem, Target, cartridge, dump, output_folder, publish_file,
                     require, revisions, run, sha)
from verification import ARTIFACTS, SCHEMA, coverage, snapshot, source_id, verify_saved


def ensure_tools(disassemble=False, cartridge_output=True):
    names = ['as', 'ld']
    if cartridge_output:
        names.append('objcopy')
    if disassemble:
        names.append('objdump')
    for name in names:
        require(shutil.which('mips-linux-gnu-' + name), 'Install big-endian MIPS cross-binutils first')
    return {n: run(['mips-linux-gnu-' + n, '--version']).decode().splitlines()[0] for n in names}


def summarize(report):
    functions = report['functions']
    c_count = sum(r['status'] == 'matched' for r in functions)
    asm_count = sum(r['status'] == 'mips' for r in functions)
    size = report['matching_bytes']
    asm = report['assembly_bytes']
    total = report['code_bytes']
    audit = report['coverage']
    print(f"USA {report['revision']}   C {c_count}/{len(functions)} functions   "
          f"{size:,}/{total:,} CPU bytes ({size/total:.2%})")
    print(f"Authored MIPS   {asm_count} functions   {asm:,} bytes including fragments")
    print(f"CPU from source   {size+asm:,}/{total:,} bytes ({(size+asm)/total:.2%})   "
          f"disassembly {audit['fallback_bytes']:,} bytes")
    print(f"Mapped read-only data from source   "
          f"{audit['mapped_from_source']:,}/{audit['mapped_bytes']:,} bytes")
    print(f"Callback data from C   {audit['callback_from_source']}/{audit['callback_bytes']} bytes   "
          f"{audit['callback_entries']} pointers in {audit['callback_tables']} tables")
    print(f"Identical ROM   SHA-256 {report['rebuilt_sha256']}")


def describe(target, fn, records, section):
    row = dict(name=fn.name, module=fn.module, address=f'{fn.address:08X}',
               rom_offset=fn.offset, size=fn.size, target_sha256=sha(target.code(fn)),
               status='assembly')
    if fn.name in records:
        record = records[fn.name]
        offset = fn.address - target.entry
        code = section[offset:offset+fn.size]
        require(code == target.code(fn), f'Changed {fn.name}')
        manual = 'assembler_object_sha256' in record
        source = fn.asm if manual else fn.source
        row.update(status='mips' if manual else 'matched', source=source.relative_to(ROOT).as_posix(),
                   linked_sha256=sha(code), **record)
    return row


def select_sources(target, baseline=False, require_complete=False):
    target.check_sources()
    if baseline:
        return [], []
    selected = [f for f in target.functions.values() if f.source.is_file()]
    authored = [f for f in target.units.values() if f.asm.is_file()]
    if require_complete:
        missing = sorted(target.units.keys() - {f.name for f in selected + authored})
        require(not missing, f'{len(missing)} CPU units need source: ' + ', '.join(missing[:10]))
    return selected, authored


def build_objects(target, jobs, work, selected, authored):
    cc = None
    records = {}
    if selected:
        cc = Compiler(work, target)
        with ThreadPoolExecutor(max_workers=jobs) as pool:
            for fn, result in zip(selected, pool.map(cc.compile, selected)):
                require(result['size'] == fn.size,
                        f"{fn.name}: compiled {result['size']} bytes, expected {fn.size}")
                records[fn.name] = result
    for fn in authored:
        result = assemble_unit(work, fn, fn.asm.read_bytes(), target.tables.get(fn.name))
        require(result['size'] == fn.size,
                f"{fn.name}: assembled {result['size']} bytes, expected {fn.size}")
        records[fn.name] = result

    return cc, records, compile_tables(cc) if cc else {}


def rebuild(target, options, work, digest, selected, authored):
    bins = ensure_tools(len(selected) + len(authored) < len(target.units))
    cc, records, callbacks = build_objects(target, options.jobs, work, selected, authored)
    # Neither a failed compilation nor a mismatch can retry with ROM instructions.
    audit = coverage(target, records, options.require_complete, callbacks=callbacks)
    elf = link_all(target, work, records, callbacks)
    section = elf.contents(elf.get('.text'))
    artifacts = {name: sha((work/name).read_bytes()) for name in ARTIFACTS}
    proof = dict(schema=SCHEMA, revision=target.rev, input_sha256=target.rom['sha256'],
                 checked_utc=datetime.now(timezone.utc).strftime('%Y-%m-%d %H:%M UTC'),
                 rebuilt_sha256=artifacts['game.z64'], inputs_sha256=digest,
                 artifacts=artifacts, text_sha256=sha(section), coverage=audit,
                 callbacks=callbacks, compiler=cc.config if selected else None,
                 headers=cc.headers if selected else {}, binutils=bins,
                 code_bytes=sum(fn.size for fn in target.units.values()),
                 matching_bytes=sum(fn.size for fn in selected),
                 assembly_bytes=sum(fn.size for fn in authored),
                 fragments=[describe(target, fn, records, section) for fn in target.fragments.values()],
                 gaps={f'{a:08X}': r for a, r in target.gaps.items() if r['kind'] != 'padding'},
                 functions=[describe(target, fn, records, section) for fn in target.functions.values()])
    dump(work/'verification.json', proof)
    return proof, section


def export_objects(target, folder, report, section):
    resolved = {}
    for row in report['functions'] + report['fragments']:
        if row['status'] != 'assembly':
            fn = target.units[row['name']]
            resolved[fn.name] = section[fn.address-target.entry:fn.end-target.entry]
    comparison(folder, target, resolved, target.units.values())


def build(targets, options):
    require(options.jobs > 0, 'Set --jobs to a positive value')
    baseline = options.action == 'baseline'
    digest = source_id(snapshot())
    with ExitStack() as stack:
        verified = []
        for target in targets:
            folder = target.output/'assembly' if baseline else target.output
            selected, authored = select_sources(target, baseline, options.require_complete)
            work = Path(stack.enter_context(tempfile.TemporaryDirectory(prefix='caper64-link-')))
            report, section = rebuild(target, options, work, digest, selected, authored)
            verified.append((target, folder, work, report, section))
        require(source_id(snapshot()) == digest, 'Sources changed during verification. Rebuild again.')
        # Finish every requested revision before replacing any previous result.
        for target, folder, work, report, section in verified:
            output_folder(folder)
            for name in (*ARTIFACTS, 'verification.json'):
                publish_file(folder/name, (work/name).read_bytes())
            if options.objects:
                export_objects(target, folder, report, section)
            summarize(report)
    if not baseline:
        refresh(digest)
        print('Wrote build/matching/Progress.html')


def cpu(options):
    """Build the CPU code, padding and mapped tables without opening a cartridge."""
    require(options.jobs > 0, 'Set --jobs to a positive value')
    digest = source_id(snapshot())
    with ExitStack() as stack:
        verified = []
        for rom in revisions():
            if options.revision and rom['revision'] not in options.revision:
                continue
            target = Target(rom)
            selected, authored = select_sources(target, require_complete=True)
            ensure_tools(cartridge_output=False)
            work = Path(stack.enter_context(tempfile.TemporaryDirectory(prefix='caper64-cpu-')))
            _, records, callbacks = build_objects(target, options.jobs, work, selected, authored)
            elf = link_all(target, work, records, callbacks)
            audit = coverage(target, records, require_complete=True, elf=elf, callbacks=callbacks)
            verified.append((target, work, audit))
        require(digest == source_id(snapshot()), 'Sources changed during CPU build')
        for target, work, audit in verified:
            folder = target.output/'cpu'
            for ext in ('elf', 'map', 'ld'):
                publish_file(folder/('cpu.' + ext), (work/('game.' + ext)).read_bytes())
            print(f"USA {target.rev}   verified from source without a ROM")
            print(f"CPU region SHA-256    {audit['cpu_sha256']}")
            print(f"Mapped data SHA-256   {audit['mapped_sha256']}")
            print(f"Callbacks SHA-256     {audit['callbacks_sha256']}")


def verify(options):
    files = snapshot()
    results = []
    for version in revisions():
        rev = version['revision']
        folder = WORK/('us' + rev)
        if options.revision and rev not in options.revision:
            continue
        if not options.revision and not (folder/'verification.json').is_file():
            continue
        target = cartridge(folder/'game.z64')
        require(target.rev == rev, 'Mismatched cartridge in ' + str(folder))
        report, text = verify_saved(target, files, options.require_complete)
        results.append((target, report, text))
    require(results, 'No verified builds found. Run build first.')
    require(files == snapshot(), 'Source tree changed during verification')
    for target, report, text in results:
        if options.objects:
            export_objects(target, target.output, report, text)
        summarize(report)
    refresh(source_id(files))


def check(target, options):
    key = options.function
    require(key in target.units, f'Unknown function {key}')
    fn = target.units[key]
    source = options.candidate or (fn.asm if fn.asm.is_file() else fn.source)
    require(source.suffix in ('.c', '.s'), f'Expected a .c or .s candidate, got {source}')
    with tempfile.TemporaryDirectory(prefix='caper64-check-') as tmp:
        work = Path(tmp)
        if source.suffix == '.s':
            obj = assemble_unit(work, fn, source.read_bytes(), target.tables.get(fn.name))
        else:
            require(key in target.functions, 'A fragment cannot count as a separate C routine')
            obj = Compiler(work, target).compile(fn, source.read_bytes())
        raw = link_unit(target, fn, work, obj['pool'])
        if options.objects:
            comparison(target.output/'check'/fn.name, target, {key: raw}, [fn], {key: source})
        if raw != target.code(fn):
            raise Problem(f'{key}: ' + difference(target.code(fn), raw, fn.offset))
        print(f'USA {target.rev}  {key} at 0x{fn.address:08X}  exact {len(raw)} bytes')
        print('Candidate only. Run build for the complete cartridge check.')


def protect_inputs(paths, targets, action, objects):
    """Reject paths that could overwrite any supplied cartridge, even across revisions."""
    if action == 'check' and not objects:
        return
    outputs = []
    for target in targets:
        suffix = {'check': 'check', 'baseline': 'assembly', 'build': ''}[action]
        outputs.append((target.output/suffix).resolve())
    if action == 'build':
        outputs.extend((WORK/name).resolve() for name in ('Progress.html', 'verified.js', 'Summary.svg'))
    for path in paths:
        require(not any(path.resolve().is_relative_to(dest) for dest in outputs),
                f'Keep the input ROM outside the generated output paths: {path}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    actions = parser.add_subparsers(dest='action', required=True)
    actions.add_parser('setup', help='Install the pinned GCC and assembler into the ignored build area')
    for action, help_text in (
        ('build', 'Rebuild all functions and verify the entire cartridge'),
        ('cpu', 'Compile and check the complete CPU program without a ROM'),
        ('baseline', 'Check the disassembly and linker without any recovered source'),
        ('check', 'Compare a single C or MIPS candidate without changing the verified build'),
        ('verify', 'Recheck existing builds and their receipts without recompiling'),
    ):
        p = actions.add_parser(action, help=help_text)
        if action != 'cpu':
            p.add_argument('--objects', action='store_true', help='Export resolved objdiff comparisons')
        if action in ('cpu', 'verify'):
            p.add_argument('--revision', choices=[v['revision'] for v in revisions()], action='append',
                           help='Check one USA revision. Defaults to all available revisions.')
        else:
            p.add_argument('--rom', type=Path, required=True, action='append',
                           help='Your cartridge image. Repeat for the other revision.')
        if action == 'check':
            p.add_argument('function')
            p.add_argument('--candidate', type=Path, help='Try a draft outside the accepted source tree')
        if action in ('build', 'baseline', 'cpu'):
            p.add_argument('-j', '--jobs', type=int, default=min(os.cpu_count() or 2, 8))
        if action in ('build', 'verify'):
            p.add_argument('--require-complete', action='store_true',
                           help='Require source for every CPU instruction and mapped constant')
    opts = parser.parse_args()
    if opts.action == 'setup':
        ensure_tools()
        tools(download=True)
        print('Verified GCC 2.7.2 and GNU assembler 2.6')
        return
    if opts.action == 'cpu':
        cpu(opts)
        return
    if opts.action == 'verify':
        verify(opts)
        return
    targets = [cartridge(path) for path in opts.rom]
    require(len({t.rev for t in targets}) == len(targets), 'Repeated cartridge revision')
    protect_inputs(opts.rom, targets, opts.action, opts.objects)
    if opts.action == 'check':
        ensure_tools(cartridge_output=False)
        for target in targets:
            check(target, opts)
    else:
        if opts.action == 'baseline':
            opts.require_complete = False
        build(targets, opts)


if __name__ == '__main__':
    try:
        main()
    except (Problem, OSError, ValueError, KeyError, TypeError) as exc:
        sys.exit('Matching build stopped: ' + str(exc))
