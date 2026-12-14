"""Offline checks for the N64 build, with no game data or cross compiler required."""
from __future__ import annotations

from pathlib import Path
import re
import struct
import sys
import tempfile
import unittest
from types import SimpleNamespace
from unittest.mock import patch
from xml.etree import ElementTree

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from assembly import assemble_unit, assembly_source, binary_sections
from build import protect_inputs, select_sources
from callbacks import TABLES, table_coverage
from compiler import check_c, compile_options
from elf import Elf, isolate, pool_extent
from link import difference, verify_cartridge
from objects import unit_object
from progress import portable_record, summary_svg
import project
from project import Function, Problem, Target, cartridge, normalize, publish_file, read, revisions
from verification import control_flow, coverage, program_identity, program_reader, source_id


class TestInputs(unittest.TestCase):
    def test_normalization(self):
        original = bytes.fromhex('80371240') + bytes(range(256)) * 16
        for step, name in ((1, 'big-endian'), (2, 'byte-swapped'), (4, 'word-swapped')):
            raw = b''.join(original[i:i+step][::-1] for i in range(0, len(original), step))
            self.assertEqual(normalize(raw), (original, name))
        for invalid in (original[:4], original[:-1], bytes(4096)):
            with self.assertRaises(ValueError):
                normalize(invalid)

    def test_unknown_image(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)/'bad.z64'
            path.write_bytes(bytes.fromhex('80371240'))
            with self.assertRaisesRegex(Problem, '16 MiB'):
                cartridge(path)
            with path.open('ab') as stream:
                stream.truncate(0x1000000)
            with self.assertRaisesRegex(Problem, 'unmodified'):
                cartridge(path)

    def test_duplicate_layout_keys(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)/'bad.json'
            path.write_text('{"addresses":{"80000000":1,"80000000":2}}')
            with self.assertRaisesRegex(Problem, 'Duplicate'):
                read(path)

    def test_c_source_policy(self):
        check_c(b'#include "types/common.h"\nint answer(void) { return 42; }', 'a.c')
        for body in (b'__asm__("nop");', b'asm ("nop");', b'#include "x.s"',
                     b'#include "../external.h"', b'#include "/external.h"', b'#pragma asm',
                     b'#include <stdio.h>', b'INCLUDE_ASM("routine");', b'GLOBAL_ASM("a.s")'):
            with self.subTest(source=body), self.assertRaises(Problem):
                check_c(body, 'bad.c')

    def test_assembly_policy(self):
        fn = Function('example', 0, 0, 4, 'sample')
        for line in (b'.word 0', b'.byte 1,2', b'.section .text', b'.space 4', b'.align 4',
                     b'.include "file.inc"', b'.incbin "file"', b'nop; .word 0', b'.insn'):
            with self.subTest(source=line), self.assertRaises(Problem):
                assemble_unit(None, fn, line)

    def test_outputs_cannot_be_inputs(self):
        targets = [Target(rom) for rom in revisions()]
        for name in ('game.z64', 'game.map', 'verification.json', 'base/a.o'):
            with self.assertRaises(Problem):
                protect_inputs([targets[-1].output/name], targets, 'build', False)
        protect_inputs([targets[0].output/'game.z64'], targets, 'check', True)
        with self.assertRaises(Problem):
            protect_inputs([project.WORK/'verified.js'], targets, 'build', False)

    def test_replace_only_named_file(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory).resolve()
            work = root/'work'
            work.mkdir()
            outside = root/'original'
            outside.write_bytes(b'keep')
            with patch.object(project, 'WORK', work):
                with self.assertRaises(Problem):
                    publish_file(outside, b'bad')
                existing = work/'output'
                existing.hardlink_to(outside)
                publish_file(existing, b'new')
                self.assertEqual(existing.read_bytes(), b'new')
                self.assertEqual(outside.read_bytes(), b'keep')
                try:
                    (work/'link').symlink_to(outside)
                    (work/'redirect').symlink_to(root, target_is_directory=True)
                except OSError:
                    self.skipTest('Creating symlinks is unavailable on this system')
                for path in (work/'link', work/'redirect'/'original'):
                    with self.assertRaises(Problem):
                        publish_file(path, b'bad')
                self.assertEqual(outside.read_bytes(), b'keep')


class TestObjects(unittest.TestCase):
    # Arbitrary test words, unrelated to any cartridge.
    code = bytes.fromhex('1122334455667788')

    def setUp(self):
        self.raw = unit_object('example', self.code)
        self.view = Elf(self.raw, 1)

    def test_object_round_trip(self):
        obj, extent, data = isolate(self.raw, 'example')
        self.assertEqual((obj, extent, data), (self.raw, len(self.code), None))
        self.assertEqual(self.view.contents(self.view.get('.text')), self.code)
        self.assertEqual(self.view.symbols[1].name, 'example')
        with self.assertRaisesRegex(Problem, 'named function'):
            isolate(self.raw, 'other')
        with self.assertRaises(Problem):
            unit_object('example', b'abc')
        with self.assertRaisesRegex(Problem, 'omits a mapped constant'):
            isolate(self.raw, 'example', [(0x80001000, 4)])

    def test_reject_bad_header(self):
        for offset in (0, 4, 5, 17, 19, 32, 47, 50):
            bad = bytearray(self.raw)
            bad[offset] ^= 0xff
            with self.subTest(offset=offset), self.assertRaises(Problem):
                Elf(bad, 1)
        with self.assertRaises(Problem):
            Elf(self.raw, 2)
        with self.assertRaises(Problem):
            Elf(self.raw[:-1], 1)

    def test_only_zero_alignment_may_follow_the_function(self):
        head = self.view.get('.text').header
        size = self.view.get('.symtab').offset + 16 + 8
        bad = bytearray(self.raw)
        struct.pack_into('>I', bad, size, 4)
        struct.pack_into('>I', bad, head + 32, 16)
        with self.assertRaisesRegex(Problem, 'non-padding'):
            isolate(bad, 'example')
        bad[56:60] = bytes(4)
        reduced, extent, _ = isolate(bad, 'example')
        self.assertEqual(extent, 4)
        linked = Elf(reduced, 1)
        self.assertEqual(linked.contents(linked.get('.text')), self.code[:4])

    def test_constant_pool_alignment(self):
        layout = [(0x1000, 4), (0x1008, 8)]
        self.assertEqual(pool_extent(layout, bytes(16)), (0x1000, 16))
        self.assertEqual(pool_extent(layout, bytes(4) + b'X' + bytes(11)), (0x1000, 4))
        self.assertEqual(pool_extent(layout, bytes(8)), (0x1000, 4))
        self.assertEqual(pool_extent([(0x1000, 4), (0x1010, 4)], bytes(20)), (0x1000, 4))

    def test_single_byte_mismatch(self):
        before = self.code
        after = before[:7] + b'\x89'
        self.assertIn('0x001007', difference(before, after, 0x1000))
        reference = type('Example', (), {'data': before})
        with self.assertRaisesRegex(Problem, '55667788 got 55667789'):
            verify_cartridge(reference, after)
        with self.assertRaises(Problem):
            verify_cartridge(reference, before[:-1])


class TestMap(unittest.TestCase):
    def test_module_index(self):
        for rom in revisions():
            functions = Target(rom).functions
            self.assertEqual(functions['configure_sample_decoder'].module, 'synthesizer')
            self.assertEqual(functions['select_mixer_voice'].module, 'mixer')
            self.assertEqual(functions['exception_handler'].module, 'os_cpu')
            self.assertEqual(functions['pack_episode_save'].module, 'saves')
        for invalid in ({'../outside': ['first']}, {'empty': []}, {'a': 'first'},
                        {'one': ['first'], 'two': ['first']}, {'one': ['unknown']}, {}):
            with self.subTest(index=invalid), self.assertRaises(Problem):
                project.module_map(invalid, ['first'])

    def test_shared_symbol_layout(self):
        """Some code indexes a table, other code names an entry directly."""
        groups = {
            'gPlayer': 4, 'gFallingPropHead': 10, 'gScriptActorHead': 12,
            'gCutsceneActorHead': 15, 'gRiderGroupHead': 17,
        }
        boundaries = [
            ('gDefaultBankRomEnd', 'gDefaultSamplesRomStart'),
            ('gEffectBankRomEnd', 'gEffectTableRomStart'),
            ('gSharedTextRomEnd', 'gInspectionTextRomStart'),
            ('gInspectionTextRomEnd', 'gItemTextRomStart'),
            ('gCatalogRomEnd', 'gSecondaryRomStart'),
            # Stacks grow downward. Each upper bound also names the next object.
            ('gGameStackTop', 'gDemoCutscene'),
            ('gInitialStackTop', 'gInitialPadCount'),
            ('gControllerStackTop', 'gInspectionTextDirectory'),
            ('gVideoStackTop', 'gActiveMesh'),
            ('gAudioStackTop', 'gDialogueAlpha'),
            ('gGraphicsStackTop', 'gTransferPakDelayMessages'),
            ('gBssStart', 'gSoundSourceList'),
        ]
        for rom in revisions():
            target = Target(rom)
            symbols = target.addresses()
            for entry, slot in groups.items():
                with self.subTest(rev=target.rev, symbol=entry):
                    self.assertEqual(symbols[entry], symbols['gActorGroups'] + 4 * slot)
            for font in ('gGameFont', 'gPakFont'):
                with self.subTest(rev=target.rev, symbol=font):
                    self.assertEqual(symbols[font + 'Texture'], symbols[font] + 0x10)
            for end, start in boundaries:
                with self.subTest(rev=target.rev, boundary=end):
                    self.assertEqual(symbols[end], symbols[start])

    def test_reviewed_layout(self):
        for rom in revisions():
            target = Target(rom)
            self.assertEqual(len(target.functions), 931)
            self.assertEqual(list(target.fragments), ['coprocessor_unusable'])
            self.assertEqual(sum(x[2] for x in target.constants.values()), 4364)
            size = sum(fn.size for fn in target.units.values())
            self.assertEqual(size, {'1.0': 291244, '1.1': 291332}[target.rev])
            pad = sum(row['size'] for row in target.gaps.values() if row['kind'] == 'padding')
            self.assertEqual(size + pad, target.end - target.entry)
            for fn in target.units.values():
                self.assertEqual(fn.offset, fn.address - target.base)
            for fn in target.functions.values():
                self.assertIs(target.by_addr[fn.address], fn)
            target.check_sources()

    def test_gap_validation(self):
        target = Target(revisions()[0])
        target.data = b'X' + bytes(15)
        with self.assertRaisesRegex(Problem, 'Nonzero padding'):
            target._gap(target.base, target.base + 4, {'gaps': {}})
        with self.assertRaisesRegex(Problem, 'Invalid gap'):
            target._gap(target.base, target.base + 4,
                        {'gaps': {f'{target.base:08X}': {'size': 4, 'kind': 'data'}}})

    def test_data_assignments(self):
        target = Target(revisions()[0])
        unit = next(iter(target.functions))
        with self.assertRaisesRegex(Problem, 'outside'):
            coverage(target, {'unknown': {}})
        with self.assertRaisesRegex(Problem, 'need source'):
            coverage(target, {}, require_complete=True)
        with self.assertRaisesRegex(Problem, 'source-only'):
            binary_sections(target, {})
        with self.assertRaisesRegex(Problem, 'disassembly'):
            assembly_source(target, {}, None)
        with self.assertRaisesRegex(Problem, 'unassigned bytes'):
            coverage(target, {unit: {'pool': {'section': '.rodata', 'address': target.entry,
                                              'size': 4}}}, elf=type('Empty', (), {'sections': []}))

    def test_control_flow_boundaries(self):
        # Synthetic CPU map with four bytes of unused space between two units.
        first = Function('first', 0x80000000, 0, 8, 'demo')
        other = Function('other', 0x8000000c, 12, 8, 'demo')
        target = SimpleNamespace(units={'first': first, 'other': other},
                                 by_addr={first.address: first, other.address: other})

        def audit(word, delay=0, last=0):
            raw = struct.pack('>5I', word, delay, 0, last, 0)
            return control_flow(target, lambda addr, size: raw[addr-first.address:addr-first.address+size])

        self.assertEqual(audit(0x0c000003), {'direct_calls': 1})
        self.assertEqual(audit(0x08000003), {'direct_jumps': 1})
        self.assertEqual(audit(0x10000002, last=0x1000fffc), {'branches': 2})
        self.assertEqual(audit(0x0320f809), {'indirect_calls': 1})
        with self.assertRaisesRegex(Problem, 'no function at JAL'):
            audit(0x0c000004)
        with self.assertRaisesRegex(Problem, 'unmapped code'):
            audit(0x10000001)
        with self.assertRaisesRegex(Problem, 'middle of other'):
            audit(0x08000004)
        with self.assertRaisesRegex(Problem, 'delay slot outside'):
            audit(0, 0x03e00008)

    def test_source_assignment(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            target = Target(revisions()[0])
            with patch.object(project, 'ASM', root/'asm'), patch.object(project, 'SRC', root/'src'):
                fn = next(iter(target.functions.values()))
                self.assertEqual(select_sources(target), ([], []))
                with self.assertRaisesRegex(Problem, 'need source'):
                    select_sources(target, require_complete=True)
                fn.source.parent.mkdir(parents=True)
                fn.source.touch()
                self.assertEqual(select_sources(target), ([fn], []))
                fn.asm.parent.mkdir()
                fn.asm.touch()
                with self.assertRaisesRegex(Problem, 'Two sources'):
                    target.check_sources()
                fn.source.unlink()
                (fn.asm.parent/'extra.s').touch()
                with self.assertRaisesRegex(Problem, 'outside'):
                    target.check_sources()

    def test_no_cpu_bytes_in_data_input(self):
        for rom in revisions():
            target = Target(rom)
            target.data = bytes(0x1000000)
            records = {name: {'pool': None} for name in target.units}
            with patch('assembly.decode', side_effect=AssertionError('Unexpected disassembly')):
                code, payload = assembly_source(target, records, None)
            self.assertEqual(len(payload), len(target.data) - (target.end-target.entry))
            self.assertNotIn('.globl', code)
            self.assertIn('.incbin "data.bin"', code)
            target.data = None
            with patch('assembly.decode', side_effect=AssertionError('Unexpected disassembly')):
                code, payload = assembly_source(target, records, None)
            self.assertFalse(payload)
            self.assertNotIn('.incbin', code)
            self.assertIn('.space', code)

    def test_callback_data_is_compiled_separately(self):
        for rom in revisions():
            target = Target(rom)
            records = {name: {'pool': None} for name in target.units}
            named = binary_sections(target, records, TABLES)
            self.assertEqual(len(named), 5)
            self.assertEqual(sum(size for _, _, size, _ in named), 352)
            self.assertEqual(sum(table.count for table in TABLES.values()), 63)
            target.data = bytearray(0x1000000)
            for name, offset, size, source in named:
                self.assertTrue(name.startswith('.cb_'))
                self.assertTrue(source.endswith('(.data)'))
                target.data[offset:offset+size] = bytes([0xED]) * size
            _, payload = assembly_source(target, records, None, TABLES)
            self.assertEqual(len(payload), len(target.data) - (target.end-target.entry) - 352)
            self.assertNotIn(0xED, payload)
            target.globals['gRoomSpawnHandlers'] = target.globals['gGameAudioHooks']
            with self.assertRaisesRegex(Problem, 'Overlapping data'):
                binary_sections(target, records, TABLES)

    def test_callback_destinations(self):
        target = Target(revisions()[0])
        fn = target.functions['track_instrument']
        records = {key: {'entries': [fn.name] * table.count} for key, table in TABLES.items()}
        tables = {}
        for key, table in TABLES.items():
            base = target.globals[table.symbol]
            data = bytearray(table.size)
            for slot in table.slots():
                struct.pack_into('>I', data, slot, fn.address)
            if table.active:
                struct.pack_into('>I', data, table.size - 4, base)
            if key == 'button_codes':
                pos = target.globals['gButtonSequences']
                for i, count in enumerate([10, 10, 12, 11, 12, 12, 14, 14]):
                    struct.pack_into('>III', data, i * 16, count, 0, pos)
                    pos += count * 4
            tables[base] = data

        def read_table(address, size):
            return tables[address][:size]

        self.assertEqual(table_coverage(target, read_table, {})['callback_from_source'], 0)
        self.assertEqual(table_coverage(target, read_table, records)['callback_from_source'], 352)
        commands = tables[target.globals['gTrackCommandHandlers']]
        struct.pack_into('>I', commands, 0, target.entry)
        with self.assertRaisesRegex(Problem, 'targets differ'):
            table_coverage(target, read_table, records)
        struct.pack_into('>I', commands, 0, fn.address + 4)
        with self.assertRaisesRegex(Problem, 'outside function map'):
            table_coverage(target, read_table, records)

    def test_hash_commits_to_placement_and_values(self):
        target = Target(revisions()[0])
        target.data = bytes(target.loaded_end)
        reader = program_reader(target)
        initial = program_identity(target, reader)
        addr = min(target.constants)
        target.constants[addr - 4] = target.constants.pop(addr)
        moved = program_identity(target, reader)
        self.assertNotEqual(initial['mapped_sha256'], moved['mapped_sha256'])
        self.assertEqual(initial['cpu_sha256'], moved['cpu_sha256'])
        program = bytearray(target.data)
        program[target.entry - target.base] ^= 1
        target.data = program
        self.assertNotEqual(initial['cpu_sha256'], program_identity(target, reader)['cpu_sha256'])


class TestReceipts(unittest.TestCase):
    def test_content_identity(self):
        self.assertEqual(source_id({'foo': 'x', 'bar': 'y'}), source_id({'bar': 'y', 'foo': 'x'}))
        self.assertNotEqual(source_id({'foo': 'x'}), source_id({'bar': 'x'}))
        self.assertNotEqual(source_id({'foo': 'x'}), source_id({'foo': 'y'}))
        options = {'overrides': {'test': ['-O1']}, 'flags': ['-O2']}
        self.assertEqual(compile_options(options, 'test', '1.1')[0], '-O1')
        self.assertEqual(compile_options(options, 'main', '1.0')[0], '-O2')
        self.assertIn('-DREVISION=10', compile_options(options, 'main', '1.0'))

    def test_summary_is_one_tile_per_function(self):
        def sample(name, assigned, assembly):
            return [name, '', 0, 4, 'sample', assigned, '', '', [], None, assembly]
        data = {'rows': [sample('private_function', True, False)] * 133 +
                        [sample('second', False, True), sample('third', False, False)],
                'matched': 532, 'assembly': 4, 'size': 540}
        svg = summary_svg({'1.0': data, '1.1': data})
        root = ElementTree.fromstring(svg)
        self.assertEqual(len(root.findall('{*}g')), 1)
        tiles = sum(int(width) // 8 for path in root.findall('.//{*}path')
                    for width in re.findall(r'h(\d+)', path.attrib['d']))
        self.assertEqual(tiles, 135)
        self.assertNotIn('private_function', svg)
        self.assertNotIn('100%', svg)
        other = {**data, 'rows': list(reversed(data['rows']))}
        root = ElementTree.fromstring(summary_svg({'1.0': data, '1.1': other}))
        self.assertEqual(len(root.findall('{*}g')), 2)

    def test_tracker_rejects_inconsistent_totals(self):
        row = dict(name='unit', address='80000000', rom_offset=0, size=4, module='one',
                   status='matched', target_sha256='x', linked_sha256='x', source_sha256='y')
        fragment = dict(row, status='mips', name='fragment', address='80000004', rom_offset=4)
        proof = dict(input_sha256='z', rebuilt_sha256='z', inputs_sha256='x', functions=[row],
                     matching_bytes=4, code_bytes=8, assembly_bytes=4, fragments=[fragment],
                     text_sha256='t', gaps={'80000004': dict(size=4, kind='assembly')},
                     coverage=dict(fallback_bytes=0, fallback_functions=0))
        self.assertEqual(portable_record(proof)['assembly'], 4)
        for key in ('matching_bytes', 'assembly_bytes', 'code_bytes'):
            with self.subTest(key=key), self.assertRaises(Problem):
                portable_record(dict(proof, **{key: 0}))
        with self.assertRaises(Problem):
            portable_record(dict(proof, rebuilt_sha256='modified'))
        duplicate = dict(proof, callbacks={'game_audio': {'entries': ['unit'] * 3}})
        with self.assertRaisesRegex(Problem, 'callback totals'):
            portable_record(duplicate)
        duplicate['coverage'] = dict(proof['coverage'], callback_from_source=12)
        self.assertEqual(portable_record(duplicate)['callbacks']['game_audio'], ['unit'] * 3)
        duplicate['callbacks']['game_audio']['entries'][1] = 'missing'
        with self.assertRaisesRegex(Problem, 'Unknown callback'):
            portable_record(duplicate)
        row['linked_sha256'] = 'modified'
        with self.assertRaises(Problem):
            portable_record(proof)


if __name__ == '__main__':
    unittest.main()
