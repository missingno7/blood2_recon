"""Reconstruction workflow regressions requiring no historical compiler."""
import contextlib
import io
import os
from pathlib import Path
import tempfile
import unittest
from unittest import mock

import agentlib as A
import build_barelist as BL
import evidence as E
import gate as GAME_GATE
import knowledge as K
import measure as GAME_MEASURE
import pecompare as PE
import promote as P
import receipt_index as I
import scratch as S
import search as SE


class LaneTests(unittest.TestCase):
    def test_only_the_handoff_uses_shared_output_and_history_stays_readable(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp).resolve()
            with mock.patch.object(A, 'RESULTS', root / 'results'), \
                    mock.patch.object(A, 'KNOWLEDGE', root / 'knowledge'), \
                    mock.patch.object(A.suites, 'oracle_root', return_value=A.ROOT):
                initial = A.AGENT, A.TMP, A.EXPERIMENTS, E.BASELINES, E.OBJCACHE
                lane = root / 'lane'
                with SE.lane_outputs(lane):
                    key = E.put('patches', b'patch', '.json')
                    receipt = {'kind': 'region-search', 'suite': 'engine', 'lane': 'audit', 'scope': 'test',
                               'source_identity': {}, 'baseline': 'base', 'baseline_artifact': 'bytes',
                               'observations': [{'large': 'original evidence' * 1000}], 'handoff': {}}
                    result, expanded = SE.search_receipt(receipt)
                    self.assertEqual(list(A.RESULTS.rglob('*')), [result])
                    self.assertLess(result.stat().st_size, 8192)
                    self.assertFalse(A.KNOWLEDGE.exists())
                    self.assertEqual(K.read_receipt(expanded), receipt)
                    handoff = K.read_receipt(result)
                    self.assertEqual(handoff['full_receipt_sha256'], A.sha(expanded.read_bytes()))
                    self.assertEqual((A.ROOT / handoff['full_receipt']).resolve(), expanded.resolve())
                    self.assertTrue((A.EXPERIMENTS / 'patches' / (key + '.json')).is_file())
                    for p in (A.AGENT, A.TMP, A.EXPERIMENTS, E.BASELINES, E.OBJCACHE, expanded):
                        self.assertTrue(p.is_relative_to(lane))
                    with mock.patch.object(A, 'build_inputs', return_value={}):
                        idx = K.index()
                    self.assertEqual(idx['_regions']['test'][0][1], receipt)
                    self.assertEqual(idx['claims']['test']['status'], 'working')
                self.assertEqual((A.AGENT, A.TMP, A.EXPERIMENTS, E.BASELINES, E.OBJCACHE), initial)

    def test_shared_baseline_is_read_only_and_refuses_bad_witnesses(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp).resolve()
            shared, lane = root / 'shared' / 'baseline', root / 'lane'
            tools = S.tool_identity()
            modules = sorted({m for s in A.suites.SUITES for m in A.suites.manifest(s)['modules']})
            objects = {}
            for n, mod in enumerate(modules):
                obj = root / ('sample-%d.obj' % n)
                obj.write_bytes(mod.encode())
                objects[mod] = {'f.obj': obj}
            status = {m: {'results': []} for m in modules}
            inputs = {'source': 'before'}
            d = E.baseline_digest(inputs, None)
            folder = shared / d
            with mock.patch.object(E, 'BASELINES', shared):
                E._store(folder, d, dict(rc=0, status=status, objects=objects, tools=tools, log='',
                                        build_root=str(root)), None, 'env')
            before = {p: p.read_bytes() for p in shared.rglob('*') if p.is_file()}
            with mock.patch.object(E, 'BASELINES', lane / 'baseline'), \
                    mock.patch.object(E, 'SHARED_BASELINES', (shared,)), \
                    mock.patch.object(A, 'AGENT', lane), \
                    mock.patch.object(E, 'baseline_context', return_value='env') as context, \
                    mock.patch.object(E, '_ledger_check') as ledger, \
                    mock.patch.object(S, 'build', side_effect=AssertionError('shared read rebuilt the baseline')):
                b = E.baseline(inputs)
                self.assertEqual(b['source'], 'shared')
                self.assertEqual(b['status'], status)
                ledger.assert_called_once_with(status)
                for mod, entries in b['objects'].items():
                    p = Path(entries['f.obj'])
                    self.assertTrue(p.is_relative_to(lane))
                    self.assertEqual(p.read_bytes(), mod.encode())
                self.assertEqual({p: p.read_bytes() for p in before}, before)
                self.assertFalse((shared.parent / 'locks').exists())
                self.assertIsNone(E._shared_baseline(E.baseline_digest({'source': 'after'}, None), None, inputs))
                context.return_value = 'other-env'
                self.assertIsNone(E._shared_baseline(d, None, inputs))
                context.return_value = 'env'
                journal = shared.parent / 'promotion.json'
                journal.touch()
                self.assertIsNone(E._shared_baseline(d, None, inputs))
                journal.unlink()
                ledger.side_effect = RuntimeError('accepted row differs')
                self.assertIsNone(E._shared_baseline(d, None, inputs))
                ledger.side_effect = None
                obj = folder / modules[0] / 'f.obj'
                obj.write_bytes(b'changed')
                self.assertIsNone(E._shared_baseline(d, None, inputs))
                obj.unlink()
                self.assertIsNone(E._shared_baseline(d, None, inputs))


class FactCatalogTests(unittest.TestCase):
    def test_metadata_matches_direct_stat_after_edits_replacement_and_deletion(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            a, b = root / 'a.json', root / 'b.json'
            a.write_bytes(b'old')
            b.write_bytes(b'old')
            paths = [str(a), str(b)]
            expected = I.fact_stamps(paths)
            (root / 'unrelated.json').touch()
            self.assertEqual(I.fact_stamps(paths), expected)
            info = a.stat()
            a.write_bytes(b'new')
            os.utime(a, ns=(info.st_atime_ns, info.st_mtime_ns + 2_000_000_000))
            c = root / 'c.json'
            c.write_bytes(b'replacement')
            c.replace(b)
            self.assertEqual(I.fact_stamps(paths), {p: I._stat_fact(p) for p in paths})
            self.assertNotEqual(I.fact_stamps(paths), expected)
            b.unlink()
            self.assertIsNone(I.fact_stamps(paths)[str(b)])
            try:
                b.symlink_to(c)
            except OSError:
                pass  # Windows may require Developer Mode to create symbolic links.
            self.assertIsNone(I.fact_stamps(paths)[str(b)])

    def test_catalog_rebuild_and_concurrent_writer_marker_are_preserved(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            source = root / 'input.json'
            A.write_json(source, {'test': True})
            with mock.patch.object(A, 'AGENT', root / 'build'):
                with I.inputs([source]) as first, I.inputs([source]) as second:
                    first.scan()
                    second.scan()
                    first.complete()
                    second.complete()
                with I.inputs([source]) as reader:
                    self.assertFalse(reader.scan()[2])
                    self.assertIn(I._REPLAY, reader.deleted)
                    reader.complete()
                with I.inputs([source]) as reader:
                    self.assertTrue(reader.scan()[2])
                    self.assertEqual(reader.stats['hashed_inputs'], 0)
                with I.inputs([source], rebuild=True) as reader:
                    self.assertFalse(reader.scan()[2])
                    self.assertEqual(reader.stats['hashed_inputs'], 1)

    def test_windows_freshness_witness_sees_writes_through_hard_links(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / 'fact.json'
            alias = Path(temp) / 'alias.json'
            path.write_bytes(b'old')
            try:
                os.link(path, alias)
            except OSError as err:
                self.skipTest(str(err))
            before = I.fact_stamps([str(path)])
            stat = path.stat()
            alias.write_bytes(b'new')
            os.utime(alias, ns=(stat.st_atime_ns, stat.st_mtime_ns + 2_000_000_000))
            self.assertNotEqual(I.fact_stamps([str(path)]), before)
            self.assertEqual(I.fact_stamps([str(path)])[str(path)], I._stat_fact(str(alias)))


class RelocationTests(unittest.TestCase):
    def test_index_preserves_range_edges_and_partial_relocation_masking(self):
        image = PE.Image.__new__(PE.Image)
        image.relocs = frozenset((7, 9, 10, 14, 15, 20))
        image.reloc_rvas = tuple(sorted(image.relocs))
        image.base = 0
        image.get = lambda rva, size: b'\x90' * size
        for rva in range(6, 23):
            for size in range(11):
                full = {site - rva for site in image.relocs if rva <= site <= rva + size - 4}
                sites = PE._sites(image, rva, size, PE.Cs(PE.CS_ARCH_X86, PE.CS_MODE_32))
                self.assertEqual({offset for offset, _, kind in sites if kind == 'abs'}, full)
                expected = bytes(0 if any(site <= offset < site + 4 for site in image.relocs) else 0x90
                                 for offset in range(rva, rva + size))
                self.assertEqual(PE.mask_range(image, rva, size, PE.Cs(PE.CS_ARCH_X86, PE.CS_MODE_32)), expected)


class CandidatePreflightTests(unittest.TestCase):
    def test_exact_tu_names_take_precedence_and_ambiguous_stems_list_choices(self):
        red = {'source': 'recon/renderer/red/transform.cpp', 'obj': 'transform.obj'}
        blue = {'source': 'recon/renderer/blue/transform.cpp', 'obj': 'blue_transform.obj'}
        manifest = {'translation_units': [red, blue]}
        self.assertIs(A.find_tu(manifest, 'transform.obj'), red)
        self.assertIs(A.find_tu(manifest, 'blue_transform'), blue)
        with self.assertRaisesRegex(ValueError, 'choose .*transform.obj.*blue_transform.obj'):
            A.find_tu(manifest, 'Transform')

    def test_bad_patches_refuse_before_search_baseline_and_promotion_build(self):
        import shutil
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp).resolve()
            repo = root / 'repo'
            tu = {'source': 'recon/engine/MiniServ/S_Net.cpp', 'modules': ['Server.dll']}
            source = repo / tu['source']
            source.parent.mkdir(parents=True)
            original = b'first\r\nsecond\n'
            source.write_bytes(original)
            man = {'translation_units': [tu], 'modules': {'Server.dll': {}}}
            scope = {'kind': 'TU', 'tus': [tu], 'id': A.tu_key(tu), 'functions': [],
                     'modules': man['modules']}
            empty_index = {'histories': {}, 'outputs': {}}

            @contextlib.contextmanager
            def tree(**kw):
                with tempfile.TemporaryDirectory(dir=root) as scratch:
                    shutil.copytree(repo, scratch, dirs_exist_ok=True)
                    yield Path(scratch)

            with contextlib.ExitStack() as stack:
                for obj, attr, val in (
                    (A, 'ROOT', repo), (A, 'AGENT', root / 'build'), (A, 'LOCK', root / 'promotion.lock'),
                    (A, 'RECOVERY_LOCK', root / 'recover.lock'), (A, 'JOURNAL', root / 'promotion.json'),
                    (A, 'STATUS', root / 'analysis.json'), (A, 'RESULTS', root / 'results'),
                ):
                    stack.enter_context(mock.patch.object(obj, attr, val))
                stack.enter_context(mock.patch.object(A, 'manifest', return_value=man))
                stack.enter_context(mock.patch.object(A, 'resolve_scope', return_value=scope))
                stack.enter_context(mock.patch.object(A, 'canonical_inputs', return_value={}))
                stack.enter_context(mock.patch.object(A, 'private_files_many', return_value={tu['source']}))
                stack.enter_context(mock.patch.object(K, 'index', return_value=empty_index))
                stack.enter_context(mock.patch.object(S, 'tree', side_effect=tree))
                build = stack.enter_context(mock.patch.object(S, 'build', side_effect=AssertionError('unexpected build')))
                base = stack.enter_context(mock.patch.object(E, 'baseline', side_effect=AssertionError('unexpected baseline')))
                for old, new, expected in [('missing', 'new', 'found 0'), ('first\r\n', 'first\n', 'Line-ending churn')]:
                    winner = root / 'winner.json'
                    A.write_json(winner, {'edits': [{'file': tu['source'], 'base_sha256': A.sha(original),
                                                    'old': old, 'new': new}]})
                    _, result = SE.search_region([winner], 'S_Net', patch=True, quiet=True)
                    attempt = result['summaries'][0]
                    self.assertEqual(attempt['stage'], 'preflight')
                    self.assertIn(expected, attempt['error'])
                    self.assertIn('Protected facts not checked', Path(result['review_card']).read_text())
                    with self.assertRaisesRegex(ValueError, expected):
                        P.promote(None, winner, patch=True, tu_hint='S_Net')
                base.assert_not_called()
                build.assert_not_called()
                self.assertEqual(source.read_bytes(), original)

    def test_review_card_counts_content_lines_and_image_deltas(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp).resolve()
            src = root / 'file.cpp'
            src.write_bytes(b'old\r\nsame\nend\r\n')
            with mock.patch.object(A, 'ROOT', root):
                changes = SE.review_changes({'file.cpp': b'new\nsame\r\nplus\nend\r\n'})
            self.assertEqual(changes, {'file.cpp': {'added': 2, 'removed': 1}})
            before = {'Server.dll': {'results': [{'obj': 'f.obj', 'func': 'f', 'status': 'UNPROVEN'}]}}
            after = {'Server.dll': {'results': [{'obj': 'f.obj', 'func': 'f', 'status': 'EXACT_MATCH'}]}}
            card = SE.write_review(root / 'result.json', 'S_Net.cpp',
                                   [{'variant': 'winner', 'changes': changes, 'protected': 'passed',
                                     'images': SE.review_images(before, after, before)}])
            self.assertEqual(card.name, 'result.review.md')
            self.assertIn('Server.dll +1/-0 strict symbol rows', card.read_text())
            self.assertIn('file.cpp` +2/-1 lines', card.read_text())


class GameDiagnosticsTests(unittest.TestCase):
    def test_cli_fresh_private_paths_and_report_containment(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp).resolve()
            with mock.patch.object(A.suites, 'oracle_root', return_value=A.ROOT):
                measure_lane, gate_lane = root / 'measure', root / 'gate'

                def check(args, lane, report):
                    self.assertTrue(lane.is_dir())
                    active_temp = Path(os.environ['TEMP'])
                    self.assertEqual(active_temp, Path(os.environ['TMP']))
                    if lane == gate_lane:
                        self.assertEqual(active_temp.parent, A.ROOT / 'build')
                        self.assertTrue(active_temp.name.startswith('t-') and active_temp.is_dir())
                    else:
                        self.assertEqual(active_temp, lane / 'temp')
                    self.assertTrue(Path(report).is_relative_to(lane))
                    return 0

                with mock.patch.object(GAME_MEASURE, 'run', side_effect=check):
                    GAME_MEASURE.main(['--lane-dir', str(measure_lane), '--candidate', 'candidate.patch'])
                    with self.assertRaises(FileExistsError):
                        GAME_MEASURE.main(['--lane-dir', str(measure_lane)])
                    with self.assertRaisesRegex(ValueError, 'inside the private'):
                        GAME_MEASURE.main(['--lane-dir', str(root / 'fresh'), '--out', str(root / 'escaped.json')])
                with mock.patch.object(GAME_GATE, 'run', side_effect=check):
                    self.assertEqual(GAME_GATE.main(['candidate.patch', '--lane-dir', str(gate_lane)]), 0)
                    with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
                        GAME_GATE.main(['candidate.patch', '--lane-dir', str(root / 'publish'), '--promote'])
                self.assertFalse((root / 'fresh').exists())
                self.assertFalse((root / 'publish').exists())

    def test_barelist_reuse_requires_two_equal_builds_and_matching_inputs(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp).resolve()
            builds = BL.MeasurementBuilds(root, root / 'lib')
            with mock.patch.object(builds, 'inputs', return_value='inputs') as inputs, \
                    mock.patch.object(builds, 'identity', return_value='archive') as identity, \
                    mock.patch.object(BL, 'build') as build:
                for _ in range(4):
                    builds.ensure()
                self.assertEqual((build.call_count, builds.reuses), (2, 2))
                inputs.return_value = 'changed'
                builds.ensure()
                identity.return_value = 'different'
                builds.ensure()
                builds.ensure()
                self.assertEqual(build.call_count, 5)
                self.assertEqual(builds.reuses, 2)


if __name__ == '__main__':
    unittest.main()
