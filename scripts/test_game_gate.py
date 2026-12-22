"""Release-gate controls, with a native export witness when the assets are available."""
import contextlib
import io
import json
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

import build_ltguimgr
import gate
import game_patch
import pecompare
import transaction

EXACT, STRICT = gate.A.STRICT


def row(owner='a.obj', native=0x1000, size=8, cls=STRICT, linked=0x2000, symbols=None,
        digest='linked', native_digest='native', symbol='f'):
    return {'symbol': symbol, 'owner': owner, 'native_rva': native, 'size': size, 'class': cls,
            'linked_rva': linked, 'aliases': symbols or [(symbol, owner)],
            'linked_sha256': digest, 'native_sha256': native_digest}


def diff(path, before='int a;', after='int b;'):
    return (f'Evidence: released source and native control\n\n--- a/{path}\n+++ b/{path}\n'
            f'@@ -1 +1 @@\n-{before}\n+{after}\n').encode()


class StrictCoverageTests(unittest.TestCase):
    def test_same_name_and_owner_different_native_extents(self):
        a, b = row(), row(native=0x1100, linked=0x2100)
        result = gate.compare_rows([a, b], [a, dict(b, **{'class': 'UNPROVEN'})])
        self.assertEqual(result['lost'], [b])
        self.assertEqual(len(result['duplicates']['baseline']['f']), 2)
        self.assertEqual(result['strict_bytes'], [16, 8])

    def test_changed_native_extent_or_bytes_and_nonstrict_proof_are_losses(self):
        base = row(cls=EXACT)
        for candidate in (row(size=9), row(native=0x1001), row(native_digest='different'), row(cls='UNPROVEN')):
            with self.subTest(candidate=candidate):
                self.assertEqual(gate.compare_rows([base], [candidate])['lost'], [base])

    def test_folded_alias_retains_native_proof_after_owner_rva_and_class_change(self):
        base = row(cls=EXACT, symbols=[('f', 'a.obj'), ('alias', 'a.obj')])
        next_row = row(owner='b.obj', linked=0x3100, digest='different', symbol='alias')
        result = gate.compare_rows([base], [next_row])
        self.assertFalse(result['lost'])
        self.assertFalse(result['gained'])
        self.assertEqual(result['attribution_changes'], [{'before': base, 'after': next_row, 'preserved': True}])
        self.assertEqual(result['class_changes'][0]['after'], STRICT)
        self.assertEqual(gate.compare_rows([base], [row(symbol='unrelated')])['lost'], [base])

    def test_two_linked_copies_of_one_native_extent_count_once(self):
        a, b = row(), row(owner='b.obj', linked=0x3000)
        self.assertFalse(gate.compare_rows([a, b], [a])['lost'])
        result = gate.compare_rows([a], [a, b])
        self.assertFalse(result['gained'])
        self.assertEqual(result['strict_bytes'], [8, 8])

    def test_class_upgrade_does_not_count_existing_native_bytes_again(self):
        result = gate.compare_rows([row()], [row(cls=EXACT)])
        self.assertFalse(result['gained'])
        self.assertEqual(result['class_changes'][0]['after'], EXACT)


class PatchScopeTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.base, self.candidate = [Path(directory.name) / n for n in ('base', 'candidate')]
        proj = 'ClientShellDLL'
        dsp = '''# Microsoft Developer Studio Project File - Name="ClientShellDLL" - Package Owner=<4>
# TARGTYPE "Win32 (x86) Dynamic-Link Library" 0x0102
!IF "$(CFG)" == "ClientShellDLL - Win32 Release"
# ADD CPP /MT
!ENDIF
# Begin Target
# Begin Source File
SOURCE=.\\A.cpp
# End Source File
# End Target
'''
        for tree in (self.base, self.candidate):
            (tree / proj).mkdir(parents=True)
            (tree / proj / 'ClientShellDLL.dsp').write_bytes(dsp.encode())
            (tree / proj / 'A.cpp').write_bytes(b'int a;\n')
            (tree / proj / 'Unused.h').write_bytes(b'int a;\n')
        self.targets = [t for t in gate.measure.TARGETS if t[0] == 'cshell_2.1']

    def check_patch(self, files, **kwargs):
        return game_patch.validate_patch(self.base, self.candidate, files, game_patch.snapshot(self.base),
                                         self.targets, **kwargs)

    def test_rejects_traversal_and_placeholder_evidence(self):
        for path in ('../escape.cpp', 'ClientShellDLL/../escape.cpp', 'x/COM1.cpp', 'x/a.cpp:stream'):
            with self.assertRaises(ValueError):
                game_patch.patch_files(diff(path))
        with self.assertRaisesRegex(ValueError, 'Evidence'):
            game_patch.patch_files(diff('x.cpp').replace(b'Evidence:', b'Notes:'))
        with self.assertRaisesRegex(ValueError, 'Evidence'):
            game_patch.patch_files(diff('x.cpp').replace(b'released source and native control', b'<fill in>'))

    def test_scope_and_shared_syntax_check(self):
        source = 'ClientShellDLL/A.cpp'
        (self.candidate / source).write_bytes(b'int b;\n')
        self.assertFalse(self.check_patch(game_patch.patch_files(diff(source))))
        (self.candidate / source).write_bytes(b'volatile int b;\n')
        with self.assertRaisesRegex(ValueError, 'addition of volatile'):
            self.check_patch({source: False})

    def test_scoped_release_export_uses_the_native_image_witness(self):
        source = 'ClientShellDLL/A.cpp'
        final = 'extern "C" __declspec(dllexport) int GetClientShellVersion();\n'
        (self.base / source).write_bytes(final.replace('__declspec(dllexport) ', '').encode())
        (self.candidate / source).write_bytes(final.encode())
        syntax = gate.A.syntax_gate
        [item] = syntax.inspect(syntax.preprocess(final), set())
        root = self.base.parent
        register = root / syntax.REGISTER
        register.parent.mkdir()
        header_path = 'assets/blood2src/AppHeaders/clientshell_de.h'
        header = gate.suites.oracle_root() / header_path
        native = Path(gate.measure.target_oracle(self.targets[0][4], True))
        if not (header.is_file() and native.is_file()):
            self.skipTest('Released AppHeaders and native CShell.dll are required for this control')
        record = {'path': 'src/game/' + source, 'kind': item.kind, 'owner': item.owner,
                  'images': ['cshell_2.1|Release'], 'construct': json.loads(item.construct),
                  'range_sha256': item.range_sha256, 'multiplicity': 1, 'reviewer': 'integrator test fixture',
                  'negative_control': 'Refuse an absent export or a different ordinal.',
                  'receipt': {'root': 'oracle', 'path': header_path, 'sha256': syntax.sha(header.read_bytes())},
                  'witness': {'kind': 'native', 'detail': 'Released declaration and original export #2.',
                              'bindings': {'cshell_2.1|Release': {'name': item.owner, 'ordinal': 2,
                                                                 'image_sha256': syntax.sha(native.read_bytes())}}}}
        register.write_text(json.dumps({'version': 1, 'records': [record]}), encoding='ascii')
        with patch.object(gate.A, 'ROOT', root):
            self.assertFalse(self.check_patch({source: False}))

    def test_dormant_header_is_diagnostic_only(self):
        rel = 'ClientShellDLL/Unused.h'
        (self.candidate / rel).write_bytes(b'int b;\n')
        with self.assertRaisesRegex(ValueError, 'Dormant header edits.*Unused.h'):
            self.check_patch({rel: False})
        self.assertEqual(self.check_patch({rel: False}, diagnostic=True), [rel])

    def test_previously_reachable_header_becomes_dormant(self):
        source, header = 'ClientShellDLL/A.cpp', 'ClientShellDLL/Unused.h'
        (self.base / source).write_bytes(b'#include "Unused.h"\nint a;\n')
        (self.candidate / header).write_bytes(b'int b;\n')
        with self.assertRaisesRegex(ValueError, 'Dormant header edits.*Unused.h'):
            self.check_patch({source: False, header: False})

    def test_new_reachable_header_and_unlisted_change(self):
        source, header = 'ClientShellDLL/A.cpp', 'ClientShellDLL/New.h'
        (self.candidate / source).write_bytes(b'#include "New.h"\nint a;\n')
        (self.candidate / header).write_bytes(b'int b;\n')
        self.assertFalse(self.check_patch({source: False, header: True}))
        with self.assertRaisesRegex(ValueError, 'declared patch paths'):
            self.check_patch({source: False})

    def test_existing_asm_header_newly_reached_through_commented_include(self):
        source, header = 'ClientShellDLL/A.cpp', 'ClientShellDLL/Unused.h'
        for tree in (self.base, self.candidate):
            (tree / header).write_bytes(b'inline void g() { __asm { nop } }\n')
        (self.candidate / source).write_bytes(b'# /* spanning\ncomment */ include "Unused.h"\nint a;\n')
        with self.assertRaisesRegex(ValueError, 'new configuration use of asm at g'):
            self.check_patch({source: False})

    def test_dsp_rejects_link_or_compiler_flag_changes(self):
        rel = 'ClientShellDLL/ClientShellDLL.dsp'
        p = self.candidate / rel
        p.write_bytes(p.read_bytes().replace(b'/MT', b'/MT /Od'))
        with self.assertRaisesRegex(ValueError, 'only CPP include paths'):
            self.check_patch({rel: False})


class ReproductionAndPublicationTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)

    def test_both_inventory_directions_and_coff_timestamp(self):
        first, second = [self.root / p for p in ('first', 'second')]
        for p in (first, second):
            (p / 'obj').mkdir(parents=True)
        a, b = first / 'obj/core.obj', second / 'obj/core.obj'
        header = b'\x4c\x01\x01\x00'
        a.write_bytes(header + b'1111' + b'body and relocations')
        b.write_bytes(header + b'2222' + b'body and relocations')
        self.assertEqual(gate.reproducible(first, second, []), [])
        extra = second / 'obj/extra.obj'
        extra.write_bytes(a.read_bytes())
        self.assertEqual(gate.reproducible(first, second, []), ['obj/extra.obj'])
        self.assertEqual(gate.reproducible(second, first, []), ['obj/extra.obj'])
        b.write_bytes(b.read_bytes() + b'X')
        self.assertEqual(len(gate.reproducible(first, second, [])), 2)

    def test_normalized_linked_image_differences_refuse(self):
        target = ('example', 'cres', 'Release', 'CRes.dll', 'oracle')
        with patch.object(pecompare, 'Image', side_effect=lambda p: p), patch.object(pecompare, 'normalized',
                                                                                     side_effect=lambda p: p.parent.parent):
            self.assertEqual(gate.reproducible(self.root/'first', self.root/'second', [target]), ['example/CRes.dll'])

    def test_only_ltgui_typeserver_timestamp_is_normalized(self):
        path = self.root / 'file.obj'
        pdb = b'D:\\test\\Release\\vc50.pdb'

        def write(ts, age=1, leaf=0x16):
            record = struct.pack('<IHHIIB', 2, 11 + len(pdb), leaf, ts, age, len(pdb)) + pdb
            header = struct.pack('<HHIIIHH', 0x14c, 1, ts, 0, 0, 0, 0)
            section = struct.pack('<8sIIIIIIHHI', b'.debug$T', 0, 0, len(record), 60, 0, 0, 0, 0, 0x42100040)
            path.write_bytes(header + section + record)
            return gate.object_bytes(path, typeserver=True)

        baseline = write(1)
        self.assertEqual(baseline, write(2))
        self.assertNotEqual(baseline, gate.object_bytes(path))
        self.assertNotEqual(baseline, write(2, age=2))
        self.assertNotEqual(baseline, write(2, leaf=0x17))

    def test_game_source_and_status_roll_back_together(self):
        dest, status = 'src/game/Shared/New.h', gate.STATUS
        journal = self.root / 'journal'
        (self.root / status).parent.mkdir()
        (self.root / status).write_bytes(b'old status')
        changes = [(dest, None, b'new source'), (status, b'old status', b'new status')]
        for fail_at in (dest, status):
            def interrupt(rel):
                if rel == fail_at:
                    self.assertTrue(journal.exists())
                    raise RuntimeError('interrupt')
            with self.assertRaisesRegex(RuntimeError, 'interrupt'):
                transaction.publish(changes, root=self.root, journal=journal, failpoint=interrupt)
            self.assertFalse((self.root / dest).exists())
            self.assertEqual((self.root / status).read_bytes(), b'old status')
            self.assertFalse(journal.exists())
        transaction.publish(changes, root=self.root, journal=journal)
        self.assertEqual((self.root / dest).read_bytes(), b'new source')
        self.assertEqual((self.root / status).read_bytes(), b'new status')
        with self.assertRaisesRegex(RuntimeError, 'changed before commit'):
            transaction.publish(changes, root=self.root, journal=journal)

    def test_promote_rejects_filtered_stale_and_experimental_arguments_before_io(self):
        for extra in (['--only', 'cres_nm'], ['--tc', 'msvc5_rtm'],
                      ['--patch-backend', 'git'], ['--shared-pch'], ['--lane-dir', 'x']):
            with self.subTest(extra=extra), contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit) as exc:
                gate.main(['missing.patch', '--promote', *extra])
            self.assertEqual(exc.exception.code, 2)

    def game_tree(self):
        """A minimal repository: one game file, one shared header, the released libraries."""
        game = self.root / 'src/game'
        game.mkdir(parents=True)
        (game / 'a.cpp').write_bytes(b'int a;\n')
        public = self.root / 'src/engine/public'
        public.mkdir(parents=True)
        (public / 'shared.h').write_bytes(b'int shared;\n')
        released = self.root / 'released'
        (released / 'Misc').mkdir(parents=True)
        for name in gate.mktree.LIBRARIES:
            (released / 'Misc' / name).write_bytes(b'library')
        return released

    def test_assembled_tree_joins_game_shared_headers_and_released_libraries(self):
        released = self.game_tree()
        tree = Path(gate.mktree.make(self.root / 'tree', root=self.root, released=released))
        self.assertEqual(sorted(game_patch.snapshot(tree)),
                         sorted(['a.cpp', 'AppHeaders/shared.h', *('Misc/' + n for n in gate.mktree.LIBRARIES)]))
        (self.root / 'src/game/AppHeaders').mkdir()
        (self.root / 'src/game/AppHeaders/shared.h').write_bytes(b'int copy;\n')
        with self.assertRaisesRegex(ValueError, 'hides the shared header'):
            gate.mktree.make(self.root / 'tree', root=self.root, released=released)

    def test_shared_header_is_not_published_by_the_game_gate(self):
        released = self.game_tree()
        tree = gate.mktree.make(self.root / 'tree', root=self.root, released=released)
        with patch.object(gate, 'ROOT', self.root):
            self.assertEqual(gate.publications({'a.cpp': False}, tree),
                             [('src/game/a.cpp', b'int a;\n', b'int a;\n')])
            with self.assertRaisesRegex(ValueError, 'src/engine/public/shared.h through promote.py'):
                gate.publications({'AppHeaders/shared.h': False}, tree)

    def publication_control(self, change_patch=False):
        released = self.game_tree()
        candidate, work = self.root / 'input.patch', self.root / 'work'
        candidate.write_bytes(diff('a.cpp'))
        work.mkdir()
        source = self.root / 'src/game/a.cpp'
        args = gate.argparse.Namespace(promote=True, only=None,
                                       candidate=str(candidate), tc='msvc5_sp3', link_tc=None, dx='dx6sdk',
                                       compare_link_hosts=False, patch_backend='patch', allow_neutral=None,
                                       shared_pch=False, released_ltguimgr=False)
        seen, builds = [], []

        real_make = gate.mktree.make

        def make(tree, root):
            self.assertEqual(root, self.root)
            seen.append(Path(tree).name)
            return real_make(tree, root=root, released=released)

        def apply(src, tree, **kwargs):
            if Path(src).name == 'candidate.patch':
                self.assertEqual(Path(src).read_bytes(), candidate.read_bytes())
                (Path(tree) / 'a.cpp').write_bytes(b'int b;\n')
            return gate.subprocess.CompletedProcess([], 0)

        def build_round(src, out, targets, *args, **kwargs):
            self.assertEqual([t[0] for t in targets], [t[0] for t in gate.measure.TARGETS])
            self.assertFalse(out.exists())
            out.mkdir()
            builds.append((src / 'a.cpp').read_bytes())
            if change_patch and len(builds) == 2:
                (work / 'candidate.patch').write_bytes(b'altered stored patch')
            proof = row(cls='UNPROVEN', native=None) if len(builds) == 1 else row()
            return {t[0]: {'whole_file_identical': False, 'identical_except_timestamps': False,
                           'functions': {'rows': [proof]}} for t in targets}, {}

        def publish(changes):
            real_publish(changes, root=self.root, journal=self.root / 'journal')

        real_publish = transaction.publish
        with patch.object(gate, 'ROOT', self.root), patch.object(gate, 'source_inputs', return_value={}), \
                patch.object(gate.suites, 'input_path', return_value=str(released)), \
                patch.object(gate.mktree, 'make', make), \
                patch.object(gate.mktree, 'apply_patch', apply), patch.object(game_patch, 'validate_patch', return_value=[]), \
                patch.object(gate.measure, 'target_oracle', side_effect=lambda path, _: path), \
                patch.object(gate.measure, 'toolchain_inputs', return_value={}), \
                patch.object(gate.measure, 'target_status', return_value={}), patch.object(gate, 'build_round', build_round), \
                patch.object(gate, 'reproducible', return_value=[]), patch.object(gate.transaction, 'publish', side_effect=publish), \
                contextlib.redirect_stdout(io.StringIO()):
            if change_patch:
                with self.assertRaisesRegex(ValueError, 'Stored candidate'):
                    gate.run(args, work, work / 'report.json')
                self.assertEqual(source.read_bytes(), b'int a;\n')
                self.assertFalse((self.root / gate.STATUS).exists())
                return
            self.assertFalse(gate.run(args, work, work / 'report.json'))
        self.assertEqual(builds, [b'int a;\n', b'int b;\n', b'int b;\n'])
        self.assertEqual(seen, ['base-src', 'src', 'src', 'src'])
        self.assertEqual(source.read_bytes(), b'int b;\n')
        status = json.loads((self.root / gate.STATUS).read_bytes())
        self.assertEqual(set(status) - {'_meta'}, {t[0] for t in gate.measure.TARGETS})
        self.assertEqual(status['_meta']['source'], 'src/game')
        self.assertEqual(status['_meta']['gate']['files'], ['src/game/a.cpp'])
        self.assertEqual(status['_meta']['ltguimgr_pch'], 'per-tu')
        self.assertTrue(status['_meta']['complete'])
        self.assertEqual(status['cres_nm']['provenance']['source_sha256'], status['_meta']['source_sha256'])

    def test_promotion_writes_the_source_and_publishes_all_target_status(self):
        self.publication_control()

    def test_changed_stored_patch_refused_before_reproduction_and_publication(self):
        self.publication_control(change_patch=True)


class PchModeTests(unittest.TestCase):
    def test_fresh_by_default_and_shared_only_on_request(self):
        for shared, caches in [(False, ('CoolFont.pch', 'LTGUIFont.pch')),
                               (True, ('LTGUIMgr-shared.pch', 'LTGUIMgr-shared.pch'))]:
            with self.subTest(shared=shared), tempfile.TemporaryDirectory() as directory:
                root = Path(directory)
                rel = root / 'build/ltguimgr/test/Release'
                rel.mkdir(parents=True)
                for cache in set(caches):
                    (rel / cache).write_bytes(b'stale')
                compiled = []

                def compile_tu(_, cmd, cwd):
                    cache = next(cache for cache in caches if f'/Fp"Release/{cache}"' in cmd)
                    self.assertIn(' /YX ', cmd)
                    self.assertIn('/Fd"Release/"', cmd)
                    self.assertEqual((rel / cache).read_bytes() if (rel / cache).exists() else b'',
                                     b'current' if shared and compiled else b'')
                    (rel / cache).write_bytes(b'current')
                    compiled.append(cache)
                    return 0, ''

                with patch.object(build_ltguimgr, 'ROOT', directory), \
                        patch.object(build_ltguimgr, 'run', side_effect=compile_tu) as compiler, \
                        contextlib.redirect_stdout(io.StringIO()):
                    kwargs = {'shared_pch': True} if shared else {}
                    self.assertEqual(build_ltguimgr.build(str(root), 'test', 'msvc5_rtm', build_ltguimgr.FLAGS,
                                                         'b2_21', ['CoolFont', 'LTGUIFont'], **kwargs), 0)
                    self.assertEqual(len(compiler.call_args_list), 2)
                    for call, cache in zip(compiler.call_args_list, caches):
                        self.assertIn(f'/Fp"Release/{cache}"', call.args[1])

    def test_measurement_shared_mode_requires_a_private_report(self):
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit) as exc:
            gate.measure.main(['--shared-pch'])
        self.assertEqual(exc.exception.code, 2)


if __name__ == '__main__':
    unittest.main()
