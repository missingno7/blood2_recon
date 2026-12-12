import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time
import unittest
from unittest.mock import patch

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import housekeeping as H


class HousekeepingTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name).resolve()
        self.now = time.time()
        self.git('init', '-q')
        self.git('config', 'user.email', 'synthetic@example.test')
        self.git('config', 'user.name', 'Synthetic')
        self.git('config', 'core.autocrlf', 'false')
        self.git('commit', '-qm', 'initial', '--allow-empty')
        self.quiet = patch.object(H, 'workload', return_value=[])
        self.quiet.start()
        self.addCleanup(self.quiet.stop)
        self.quiet_processes = patch.object(H, 'process_locations', return_value=[])
        self.quiet_processes.start()
        self.addCleanup(self.quiet_processes.stop)

    def git(self, *args):
        return H.git(self.root, *args)

    def file(self, rel, data=b'example'):
        path = self.root / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        return path

    def receipt(self, name, value):
        return self.file(f'recon/results/{name}.json', H.A.json_bytes(value))

    def age(self, days=45):
        old = self.now - days * H.DAY
        for top in ('candidates', 'build'):
            for path in (self.root / top).rglob('*'):
                if not path.is_symlink():
                    os.utime(path, (old, old))

    def commit(self, *paths):
        self.git('add', '--', *paths)
        self.git('commit', '-qm', 'evidence')

    def test_retirement_keeps_active_and_tracked_and_archives_small_evidence(self):
        claimed = self.file('candidates/claimed/copy.cpp')
        recent = self.file('candidates/recent/nested/copy.cpp')
        protected = self.file('candidates/sibling-survey/objects/a.obj')
        keep = self.file('candidates/requested/disposable.obj')
        tracked = self.file('candidates/done/track.obj')
        staged = self.file('candidates/done/staged.obj')
        deleted_in_index = self.file('candidates/done/index-delete.obj')
        build = self.file('candidates/done/build/a.pch')
        empty = build.parent / 'empty'
        empty.mkdir()
        brief = self.file('candidates/done/BRIEF.md')
        meta = self.file('candidates/done/round-01.json')
        report = self.file('candidates/done/nested/diagnosis.md')
        winner = self.file('candidates/done/winner.patch')
        large = self.file('candidates/done/report.md', b'x' * (H.EVIDENCE_LIMIT + 1))
        value = {'kind': 'region-search', 'scope': 'done', 'lane': 'done',
                 'handoff': {'status': 'working'}, 'observations': [{'first_difference': 3}]}
        self.receipt('20260101T000000000001Z-done-search', value)
        expanded = self.file('candidates/done/20260101T000000000001Z-done-search.expanded.json',
                             H.A.json_bytes(value))
        self.receipt('20260101T000000000002Z-done-return',
                     {'kind': 'handoff', 'scope': 'done', 'lane': 'done', 'handoff': {'status': 'returned'}})
        self.receipt('20260101T000000000003Z-claimed',
                     {'kind': 'claim', 'scope': 'X', 'lane': 'claimed', 'handoff': {'status': 'claimed'}})
        self.commit('recon', str(tracked), str(deleted_in_index))
        self.git('add', '--', str(staged))
        self.git('rm', '--cached', '--', str(deleted_in_index))
        self.age()
        os.utime(recent.parent, (self.now, self.now))
        plan = H.make_plan(self.root, {'candidates/requested/disposable.obj'}, self.now)
        self.assertIn('active', plan.refused['claimed'])
        self.assertIn('24 h', plan.refused['recent'])
        self.assertTrue(build.exists(), 'dry run must not mutate')
        self.assertEqual(plan.stats['candidates (lanes)']['archive'], 4)
        H.apply(plan)
        for path in (claimed, recent, protected, keep, tracked, staged, deleted_in_index):
            self.assertTrue(path.is_file(), path)
        for path in (build, expanded, large, brief, meta, report, winner):
            self.assertFalse(path.exists(), path)
        self.assertFalse(empty.exists())
        for path in (brief, meta, report, winner):
            rel = path.relative_to(self.root / 'candidates/done')
            self.assertEqual((self.root / 'candidates/_archive/done' / rel).read_bytes(), b'example')

    def test_refuses_uncommitted_receipt_and_unverified_expanded_copy(self):
        self.receipt('uncommitted', {'kind': 'search', 'lane': 'uncommitted'})
        self.file('candidates/uncommitted/a.obj')
        self.receipt('20260101T000000000001Z-wrong',
                     {'kind': 'search', 'lane': 'wrong', 'observations': [1]})
        self.file('candidates/wrong/20260101T000000000001Z-wrong.expanded.json',
                  b'{"kind":"search","lane":"wrong","observations":[2]}')
        self.commit('recon/results/20260101T000000000001Z-wrong.json')
        self.age()
        plan = H.make_plan(self.root, now=self.now)
        self.assertIn('absent from Git', plan.refused['uncommitted'])
        self.assertIn('unpreserved result', plan.refused['wrong'])
        self.assertFalse(plan.changes)

    def test_committed_receipt_requires_committed_fact_dependencies(self):
        value = {'kind': 'search', 'lane': 'dependent', 'observations': [{'diagnostic': 'x' * 9000}]}
        with patch.object(H.A, 'KNOWLEDGE', self.root / 'recon/knowledge'):
            packed = H.R.pack(value)
        self.receipt('dependent', packed)
        self.commit('recon/results')
        output = self.file('candidates/dependent/probe.obj')
        self.age()
        plan = H.make_plan(self.root, now=self.now)
        self.assertIn('fact is absent from Git', plan.refused['dependent'])
        self.commit('recon/knowledge')
        plan = H.make_plan(self.root, now=self.now)
        H.apply(plan)
        self.assertFalse(output.exists())

    def test_exact_published_winner_allows_archiving_a_local_handoff(self):
        canonical = 'recon/engine/winner.cpp'
        current = self.file(canonical)
        self.receipt('promotion', {'kind': 'promotion', 'report': {'publish': [canonical]}})
        self.file('candidates/retired/handoff.json', b'{"handoff":{"winner":"candidates/retired/submission.cpp"}}')
        self.file('candidates/retired/submission.cpp', current.read_bytes())
        self.file('candidates/retired/build/probe.obj')
        self.commit('recon')
        self.age()
        plan = H.make_plan(self.root, now=self.now)
        self.assertNotIn('retired', plan.refused)
        self.assertEqual(plan.stats['candidates (lanes)']['archive'], 1)
        H.apply(plan)
        self.assertTrue((self.root / 'candidates/_archive/retired/handoff.json').exists())
        self.assertFalse((self.root / 'candidates/retired').exists())

    def test_build_ages_baseline_and_cache_pair(self):
        recent = self.file('build/candidates/fresh/compile.obj')
        obsolete = self.file('build/candidates/old/compile.obj')
        pinned = self.file('build/candidates/old/pinned.obj')
        self.commit(str(pinned))
        tracked_keep = self.file('build/c2trace/session/keep.obj')
        aged = self.file('build/c2trace/session/obsolete.obj')
        abandoned = self.file('build/agent/tmp/interrupted/src.cpp')
        unknown = self.file('build/engine/verification.obj')
        current = self.file('build/agent/baseline/' + 'a' * 64 + '/baseline.json')
        outdated = self.file('build/agent/baseline/' + 'b' * 64 + '/baseline.json')
        older = [self.file('build/agent/objcache/' + 'c' * 64 + ext) for ext in ('.obj', '.json')]
        newer = [self.file('build/agent/objcache/' + 'd' * 64 + ext) for ext in ('.obj', '.json')]
        self.age()
        for path in [recent, *newer]:
            os.utime(path, (self.now, self.now))
        with patch.object(H, 'current_baseline', return_value='a' * 64), patch.object(H, 'CACHE_CAP', 14):
            plan = H.make_plan(self.root, {'build/c2trace/session/keep.obj'}, self.now)
        H.apply(plan)
        for path in (pinned, recent, unknown, current, tracked_keep, *newer):
            self.assertTrue(path.exists(), path)
        for path in (obsolete, outdated, aged, abandoned, *older):
            self.assertFalse(path.exists(), path)

    def test_live_lock_and_running_command_block_apply(self):
        lane = self.file('candidates/old/a.obj')
        self.file('candidates/old/lane.lock', str(os.getpid()).encode())
        output = self.file('build/candidates/old/a.obj')
        lock = self.file('build/agent/locks/search-X.lock', str(os.getpid()).encode())
        self.age()
        plan = H.make_plan(self.root, now=self.now)
        self.assertIn('lane lock', plan.refused['old'])
        self.assertIn('live or unreadable lock', ' '.join(plan.busy))
        H.apply(plan)
        lock.unlink()
        with patch.object(H, 'workload', return_value=['PID 42 (reconstruction command)']):
            plan = H.make_plan(self.root, now=self.now)
            H.apply(plan)
        self.assertTrue(output.exists())
        self.assertTrue(lane.exists())

    def test_busy_lock_allows_inactive_lane_and_leaves_build_untouched(self):
        lane = self.file('candidates/retired/probe.obj')
        build = self.file('build/candidates/old/probe.obj')
        self.file('build/agent/locks/search-X.lock', str(os.getpid()).encode())
        self.age()
        with patch.object(H, 'process_locations', return_value=[]):
            plan = H.make_plan(self.root, now=self.now)
            self.assertTrue(plan.busy)
            H.apply(plan)
        self.assertFalse(lane.exists())
        self.assertTrue(build.exists())

    def test_busy_lock_keeps_lane_referenced_by_process(self):
        lane = self.file('candidates/running/probe.obj')
        self.file('build/agent/locks/search-X.lock', str(os.getpid()).encode())
        self.age()
        with patch.object(H, 'process_locations',
                          return_value=[(42, 'python search.py ' + str(self.root / 'candidates/running'), '/repo')]):
            plan = H.make_plan(self.root, now=self.now)
            self.assertIn('process references lane', plan.refused['running'])
            H.apply(plan)
        self.assertTrue(lane.exists())

    def test_repo_root_cwd_and_lane_name_substring_do_not_reference_lane(self):
        lane = 'worker'
        locations = [
            (11, 'python -m worker', str(self.root)),
            (12, 'python --label candidates/worker-old/result.json', 'D:/other'),
            (13, 'python --label other-candidates/worker/result.json', 'D:/other'),
        ]
        self.assertFalse(H.lane_process_references(self.root, lane, locations))

    def test_lane_path_component_or_descendant_cwd_references_lane(self):
        lane_dir = self.root / 'candidates/worker'
        locations = [
            (21, 'python search.py C:\\repo\\candidates\\worker\\winner.json', 'D:/other'),
            (22, 'python scratch.py', str(lane_dir / 'subdir')),
        ]
        self.assertTrue(H.lane_process_references(self.root, 'worker', locations))

    def test_changed_tree_fails_before_deletion(self):
        obsolete = self.file('candidates/stale/a.obj')
        self.age()
        plan = H.make_plan(self.root, now=self.now)
        self.file('candidates/stale/b.obj')
        with self.assertRaisesRegex(RuntimeError, 'tree changed'):
            H.apply(plan)
        self.assertTrue(obsolete.exists())


if __name__ == '__main__':
    unittest.main()
