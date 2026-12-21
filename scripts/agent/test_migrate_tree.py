"""Path migration refusal, proof, and journal recovery controls."""
import json
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

import migrate_tree as M
import transaction as T


class MigrationTest(unittest.TestCase):
    def setUp(self):
        M.A.TMP.mkdir(parents=True, exist_ok=True)
        tmp = tempfile.TemporaryDirectory(dir=M.A.TMP)
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.map = self.root / 'map.tsv'

    def write_map(self, *pairs):
        self.map.write_text('old\tnew\n' + ''.join(f'{a}\t{b}\n' for a, b in pairs), encoding='utf-8')
        return M.read_map(self.map)

    def test_map_rejects_case_collisions_and_invalid_paths(self):
        for paths, message in [
            ([('recon/engine/X.h', 'src/engine/X.h'), ('recon/libs/x.h', 'src/ENGINE/x.h')], 'duplicate'),
            ([('recon/engine/X.h', 'src/engine/X.h'), ('recon/ENGINE/x.h', 'src/libs/x.h')], 'source roots'),
            ([('recon/engine/X.h', 'src/../other/X.h')], 'Unsafe'),
            ([('recon/engine/X.h', 'src/engine/Y.h')], 'basename'),
            ([('recon/engine/X.h', 'src/engine/X.h'), ('recon/libs/Y.h', 'src/engine/x.h/Y.h')],
             'File/directory clash'),
        ]:
            with self.subTest(paths=paths), self.assertRaisesRegex(ValueError, message):
                self.write_map(*paths)

    def test_dirty_and_unplaced_refusals(self):
        with patch.object(M, 'git', return_value=' M recon/engine/x.cpp\0'):
            with self.assertRaisesRegex(ValueError, 'Dirty canonical tree'):
                M.clean_inventory(self.root)
        with patch.object(M, 'clean_inventory', return_value={'recon/engine/x.cpp': '1' * 40}):
            with self.assertRaisesRegex(ValueError, 'Unplaced files'):
                M.plan(self.root, {})

    def test_map_refresh_accepts_repository_additions_and_retirements(self):
        previous = {'recon/renderer/d3d/a.cpp': 'src/renderer/d3d/a.cpp',
                    'recon/renderer/d3d/retired.cpp': 'src/renderer/d3d/retired.cpp'}
        current = {'recon/renderer/d3d/a.cpp': 'src/renderer/d3d/a.cpp',
                   'recon/renderer/d3d/new.cpp': 'src/renderer/d3d/new.cpp'}
        self.map.with_name('mapping.py').touch()
        with patch.object(M.runpy, 'run_path', return_value={'build': lambda root: (current, [], [], [])}):
            with patch.object(M, 'git', return_value='known Git rev'):
                self.assertEqual(M.refresh_map(self.map, previous, self.root, current), current)
            with patch.object(M, 'git', return_value=''):
                with self.assertRaisesRegex(ValueError, 'unknown entries'):
                    M.refresh_map(self.map, previous, self.root, current)

    def test_historical_directory_recovers_every_mapped_source_directory(self):
        table = self.root / M.suites.PATH_MIGRATIONS
        table.parent.mkdir()
        table.write_text('old\tnew\tdate\n'
                         'recon/libs/common/A.h\tsrc/libraries/a/A.h\t2026-12-21\n'
                         'recon/libs/common/B/B.h\tsrc/engine/core/B.h\t2026-12-21\n'
                         'recon/libs/elsewhere/C.h\tsrc/libraries/c/C.h\t2026-12-21\n',
                         encoding='utf-8')
        self.assertEqual(M.suites.migrated_directories('recon/libs/common', self.root),
                         ('src/engine/core', 'src/libraries/a'))

    def test_pending_journal_refused_before_build(self):
        journal = self.root / 'journal'
        journal.touch()
        with patch.object(M.A, 'JOURNAL', journal), patch.object(M.scratch, 'build') as build:
            with self.assertRaisesRegex(ValueError, 'Pending publication journal'):
                M.migrate(self.map)
            build.assert_not_called()

    def test_scratch_content_change_refused(self):
        (self.root / 'x').write_bytes(b'old\r\n')
        with self.assertRaisesRegex(ValueError, 'differs from migration input'):
            M.stage(self.root, [('x', b'old\n', None)])
        self.assertEqual((self.root / 'x').read_bytes(), b'old\r\n')

    def test_include_proof_checks_image_owner_order_and_binding(self):
        old, new = self.root / 'old', self.root / 'new'
        unit = 'build/engine/Client.exe/x.obj'
        original = {unit: [[1, str(old / 'recon/engine/x.cpp')],
                           [1, str(old / 'recon/engine/a.h')], [2, str(old / 'recon/engine/x.cpp')]]}
        mapping = {'recon/engine/x.cpp': 'src/engine/x.cpp', 'recon/engine/a.h': 'src/engine/a.h'}
        result = [[1, str(new / 'src/engine/x.cpp')], [1, str(new / 'src/engine/a.h')],
                  [2, str(new / 'src/engine/x.cpp')]]
        proof = M.compare_include_traces(original, {unit: result}, old, new, mapping)
        self.assertEqual(proof[unit]['markers'], 3)
        with self.assertRaisesRegex(ValueError, 'coverage changed'):
            M.compare_include_traces(original, {}, old, new, mapping)
        with self.assertRaisesRegex(ValueError, 'resolution changed'):
            M.compare_include_traces(original, {unit: result[::-1]}, old, new, mapping)
        result[1][1] = str(new / 'src/renderer/a.h')
        with self.assertRaisesRegex(ValueError, 'resolution changed'):
            M.compare_include_traces(original, {unit: result}, old, new, mapping)

    def test_project_operand_change_preserves_comments_and_endings_and_detects_shadowing(self):
        source = 'recon/engine/unit/main.cpp'
        old_header = 'recon/engine/wanted/selected.h'
        other_header = 'recon/engine/first/selected.h'
        layout = {source: 'src/engine/unit/main.cpp', old_header: 'src/engine/wanted/selected.h',
                  other_header: 'src/engine/first/selected.h'}
        text = b'/* #include "ignored/path.h" */\r\n# include "../wanted/selected.h"  // keep\r\n'
        for path, body in [(source, text), (old_header, b''), (other_header, b'')]:
            (self.root / path).parent.mkdir(parents=True, exist_ok=True)
            (self.root / path).write_bytes(body)
        empty = dict(modules={}, include_dirs=[], libraries={}, translation_units=[])
        engine = dict(empty, modules={'Client.exe': {}}, include_dirs=['recon/engine/first'],
                      translation_units=[{'source': source, 'modules': ['Client.exe']}])
        before = dict(engine=engine, renderer=empty, drivers=empty)
        after = {suite: M.rewrite_manifest(man, layout) for suite, man in before.items()}

        def command(man, unit, image, *, root, exact):
            return {}, ['cl.exe', *(part for directory in unit.get('include_dirs', man['include_dirs'])
                                    for part in ('/I', str(root / directory)))]

        with patch.object(M.vc5phase, '_cmdline', side_effect=command):
            edits, receipt, mismatches = M.include_edits(self.root, layout, before, after)
        self.assertEqual(edits[source], text.replace(b'../wanted/selected.h', b'engine/wanted/selected.h'))
        self.assertEqual(receipt[0]['line'], 2)
        self.assertEqual(receipt[0]['target'], layout[old_header])
        self.assertTrue(receipt[0]['src_relative'])
        self.assertEqual(after['engine']['translation_units'][0]['include_dirs'],
                         ['src/engine/first', 'src'])
        self.assertFalse(mismatches)

    def test_coff_symbol_order_keeps_bytes_and_relocation_targets(self):
        def object_bytes(names, target, payload=b'abcd'):
            header = struct.pack('<HHIIIHH', 0x14c, 1, 0, 74, 2, 0, 0)
            section = struct.pack('<8sIIIIIIHHI', b'.text', 0, 0, 4, 60, 64, 0, 1, 0, 0x20)
            relocation = struct.pack('<IIH', 0, names.index(target), 0x14)
            symbols = b''.join(struct.pack('<8sIhHBB', symbol, 0, 0, 0, 2, 0) for symbol in names)
            return header + section + payload + relocation + symbols + struct.pack('<I', 4)

        old = object_bytes([b'first', b'second'], b'first')
        reordered = object_bytes([b'second', b'first'], b'first')
        wrong = object_bytes([b'second', b'first'], b'second')
        changed = object_bytes([b'second', b'first'], b'first', b'abcx')
        self.assertNotEqual(old, reordered)
        self.assertEqual(M.coff_order_signature(old), M.coff_order_signature(reordered))
        self.assertNotEqual(M.coff_order_signature(old), M.coff_order_signature(wrong))
        self.assertNotEqual(M.coff_order_signature(old), M.coff_order_signature(changed))

    def test_only_empty_reopen_of_a_known_guard_is_accounted_separately(self):
        prefix = [(1, 'main.cpp', False), (1, 'guard.h', True), (2, 'main.cpp', True)]
        reopen = [(1, 'guard.h', False), (15, 'guard.h', False), (4, 'main.cpp', False)]
        last = [(5, 'main.cpp', True)]
        markers, removed = M.scratch.guarded_trace(prefix + reopen + last, {'guard.h'})
        self.assertEqual(markers, [v[:2] for v in prefix + last])
        self.assertEqual(removed, [{'included': 'guard.h', 'including': 'main.cpp', 'return_line': 4}])
        _, removed = M.scratch.guarded_trace(prefix + [(1, 'guard.h', True)] + reopen[1:] + last, {'guard.h'})
        self.assertEqual(removed, [])

    def test_intel_private_label_variation_needs_a_matching_parent_control(self):
        parent = {'sections': 'same', 'code': 'code', 'symbol_layout': 'labels',
                  'symbols': 'symbol-a', 'private_labels': {'4:12:.0.4': '__2025554.0.4'}}
        witness = dict(parent, symbols='symbol-b', private_labels={'4:12:.0.4': '__2085554.0.4'})
        mapped = dict(parent, symbols='symbol-c', private_labels={'4:12:.0.4': '__2035554.0.4'})
        self.assertFalse(M.parent_variant(mapped, [parent, parent]))
        self.assertTrue(M.parent_variant(mapped, [parent, witness]))
        self.assertFalse(M.parent_variant(dict(mapped, code='changed'), [parent, witness]))
        self.assertFalse(M.parent_variant(dict(mapped, symbol_layout='changed'), [parent, witness]))

    def test_migration_journal_recovery(self):
        old, new = 'recon/ltguimgr/x.cpp', 'src/libraries/ltguimgr/x.cpp'
        src = self.root / old
        src.parent.mkdir(parents=True)
        src.write_bytes(b'\x80old\r\n')
        journal = self.root / 'journal.json'
        touched = []

        def stop(path):
            touched.append(path)
            if path == new:
                raise InterruptedError('simulated interruption')

        # Model interruption before the in-process rollback could execute.
        with patch.object(T, 'rollback', side_effect=InterruptedError):
            with self.assertRaises(InterruptedError):
                T.publish([(old, src.read_bytes(), None), (new, None, src.read_bytes())],
                          root=self.root, journal=journal, failpoint=stop, migration=True)
        self.assertEqual(touched, [old, new])
        self.assertTrue(json.loads(journal.read_text())['migration'])
        self.assertTrue(T.recover(root=self.root, journal=journal, lock=self.root / 'lock',
                                  recovery_lock=self.root / 'recovery.lock'))
        self.assertEqual(src.read_bytes(), b'\x80old\r\n')
        self.assertFalse((self.root / new).exists())
        self.assertFalse(journal.exists())


if __name__ == '__main__':
    unittest.main()
