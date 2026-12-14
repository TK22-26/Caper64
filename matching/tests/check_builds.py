"""Exercise local build receipts without modifying the ROMs, source or build directories."""
from __future__ import annotations

import copy
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from elf import Elf
from link import verify_elf
from progress import portable_record, summary_svg
from project import HERE, Problem, WORK, cartridge, revisions, sha
from verification import coverage, snapshot, verify_saved


class VerifiedBuilds(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.files = snapshot()
        cls.builds = []
        for version in revisions():
            folder = WORK/('us' + version['revision'])
            if (folder/'verification.json').is_file():
                target = cartridge(folder/'game.z64')
                assert target.rev == version['revision']
                receipt, section = verify_saved(target, cls.files)
                objects = {r['name']: r for r in receipt['functions'] + receipt['fragments']
                           if r['status'] != 'assembly'}
                image = Elf((folder/'game.elf').read_bytes(), 2)
                cls.builds.append((target, receipt, objects, image, section))
        if not cls.builds:
            raise RuntimeError('Run matching/build.py build with your ROM before these tests.')

    def test_readme_map(self):
        records = {target.rev: portable_record(receipt) for target, receipt, *_ in self.builds}
        if len(records) != len(revisions()) or not all(r['audit']['complete'] for r in records.values()):
            self.skipTest('The public map covers both complete US builds')
        self.assertEqual((HERE/'progress.svg').read_text(encoding='utf-8'), summary_svg(records))

    def test_changed_inputs(self):
        changed = {**self.files, 'matching/build.py': sha(b'changed')}
        for target, *_ in self.builds:
            with self.assertRaisesRegex(Problem, 'Sources changed'):
                verify_saved(target, changed)

    def test_incorrect_receipts(self):
        for target, receipt, *_ in self.builds:
            # Inject malformed receipts in memory. Keep the verified files untouched.
            for key, value, message in (
                ('matching_bytes', receipt['matching_bytes'] - 4, 'totals'),
                ('functions', receipt['functions'][1:], 'units'),
                ('artifacts', {**receipt['artifacts'], 'game.elf': sha(b'bad')}, 'game.elf changed'),
                ('gaps', {}, 'gap'),
            ):
                altered = {**receipt, key: value}
                with self.subTest(revision=target.rev, key=key), \
                        patch('verification.read', side_effect=[altered, receipt['compiler']]), \
                        self.assertRaisesRegex(Problem, message):
                    verify_saved(target, self.files)
            for key, value, message in (
                ('status', 'assembly', 'source status'), ('flags', [], 'build flags'),
                ('linked_sha256', 'bad', 'linked bytes'), ('address', '00000000', 'extent'),
            ):
                altered = copy.deepcopy(receipt)
                altered['functions'][0][key] = value
                with self.subTest(revision=target.rev, key=key), \
                        patch('verification.read', side_effect=[altered, receipt['compiler']]), \
                        self.assertRaisesRegex(Problem, message):
                    verify_saved(target, self.files)

    def test_changed_cpu_instruction_and_padding(self):
        for target, receipt, objects, image, section in self.builds:
            text = image.get('.text')
            self.assertEqual(sha(section), receipt['coverage']['cpu_sha256'])
            pad = next(a for a, r in target.gaps.items() if r['kind'] == 'padding')
            for index, error in ((0, 'changed functions'), (pad-target.entry, 'outside')):
                bad = bytearray(image.data)
                bad[text.offset + index] ^= 1
                with self.assertRaisesRegex(Problem, error):
                    verify_elf(target, Elf(bad, 2), objects, receipt['callbacks'])

    def test_changed_constant(self):
        for target, receipt, objects, image, _ in self.builds:
            pool = next(x for x in image.sections if x.name.startswith('.pool_'))
            bad = bytearray(image.data)
            bad[pool.offset] ^= 1
            with self.assertRaisesRegex(Problem, 'changed data'):
                verify_elf(target, Elf(bad, 2), objects, receipt['callbacks'])

    def test_callback_bytes_and_declarations(self):
        for target, receipt, objects, image, _ in self.builds:
            callbacks = receipt['callbacks']
            self.assertEqual(len(callbacks), 5)
            self.assertEqual(sum(len(row['entries']) for row in callbacks.values()), 63)
            self.assertEqual(receipt['coverage']['callback_from_source'], 352)
            self.assertEqual(callbacks['room_spawns']['entries'],
                             ['create_room_prop', 'create_script_actor', 'spawn_snack', 'create_room_prop'])
            for key in callbacks:
                section = image.get('.cb_' + key)
                damaged = bytearray(image.data)
                damaged[section.offset] ^= 1
                with self.subTest(rev=target.rev, table=key), self.assertRaisesRegex(Problem, 'changed data'):
                    verify_elf(target, Elf(damaged, 2), objects, callbacks)

            swapped = copy.deepcopy(callbacks)
            swapped['track_commands']['entries'].reverse()
            with self.assertRaisesRegex(Problem, 'targets differ'):
                coverage(target, objects, callbacks=swapped)
            missing = copy.deepcopy(callbacks)
            del missing['worker_audio']
            with self.assertRaisesRegex(Problem, 'Incomplete callback'):
                coverage(target, objects, callbacks=missing)

    def test_source_accounting(self):
        for target, receipt, objects, image, _ in self.builds:
            audit = receipt['coverage']
            self.assertEqual(audit['direct_calls'], 2950)
            self.assertEqual(audit['branches'], {'1.0': 5342, '1.1': 5346}[target.rev])
            self.assertEqual(audit['direct_jumps'], {'1.0': 1258, '1.1': 1260}[target.rev])
            self.assertEqual(audit['fragment_returns'], 2)
            self.assertEqual(audit['indirect_calls'], 71)
            self.assertEqual(audit['register_jumps'], 36)
            self.assertEqual(audit['jump_tables'], 33)
            self.assertEqual(audit['jump_entries'], 831)
            self.assertEqual(audit['mapped_bytes'], 4364)
            incomplete = dict(objects)
            incomplete.pop('coprocessor_unusable')
            with self.assertRaisesRegex(Problem, 'need source'):
                coverage(target, incomplete, require_complete=True)
            missing = {**objects, 'exception_handler': {'pool': None}}
            with self.assertRaisesRegex(Problem, 'missing'):
                coverage(target, missing)
            if audit['complete']:
                self.assertEqual(coverage(target, objects, True, image, callbacks=receipt['callbacks']), audit)
                self.assertEqual(audit['fallback_bytes'], 0)
                self.assertNotIn('.globl', (target.output/'original.s').read_text(encoding='utf-8'))
            else:
                with self.assertRaisesRegex(Problem, 'need source'):
                    coverage(target, objects, True)


if __name__ == '__main__':
    unittest.main()
