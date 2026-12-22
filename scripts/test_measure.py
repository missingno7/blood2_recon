import argparse
import contextlib
import io
import json
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import measure
import pecompare
import readme_progress


def report(functions=None):
    rep = {'whole_file_identical': False, 'identical_except_timestamps': False,
           'rich_identical': False, 'header_diffs': [], 'sections': {},
           'imports': {'identical': False}, 'resources': {'data_differs': []}, 'relocs': {}}
    if functions is not None:
        rep['functions'] = functions
    return rep


class MeasurementTests(unittest.TestCase):
    def setUp(self):
        self.args = argparse.Namespace(tc='msvc5_sp3', link_tc=None, dx='dx6sdk', shared_pch=False,
                                       released_ltguimgr=False, stock_link_host=False, no_build=False)
        self.inputs = {'source': 'src/game', 'source_sha256': 'first', 'toolchain': 'msvc5_sp3',
                       'link_host_selection': 'configured', 'ltguimgr_pch': 'per-tu'}

    def test_strict_closure_uses_both_exact_totals(self):
        target = measure.TARGETS[2]
        f = {'strict_match_pct': 100, 'bytes': 1_000_000, 'count': 2,
             'strict_bytes': {'EXACT_MATCH': 999_999}, 'strict_count': 2}
        for strict_bytes, count, state in ((999_999, 2, 'NEAR_MATCH'), (1_000_000, 1, 'NEAR_MATCH'),
                                            (1_000_000, 2, 'CODE_CLOSED')):
            with self.subTest(strict_bytes=strict_bytes, count=count):
                f.update(strict_bytes={'EXACT_MATCH': strict_bytes}, strict_count=count)
                row = measure.target_status(target, report(f), self.args, False)
                self.assertEqual(row['state'], state)
                self.assertEqual(row['strict_match_pct'], 100 if state == 'CODE_CLOSED' else 99.99)
        self.assertEqual(pecompare.display_pct(999_999, 1_000_000), 99.99)
        self.assertIn('99.9%', readme_progress.bar(999_999, 1_000_000))

    def test_filtered_runs_preserve_provenance_and_refuse_mixed_totals(self):
        names = [t[0] for t in measure.TARGETS]
        with tempfile.TemporaryDirectory() as tmp, contextlib.redirect_stdout(io.StringIO()), \
                patch.object(measure.mktree, 'make', return_value=tmp), \
                patch.object(measure, 'metadata', side_effect=lambda *_: dict(self.inputs)), \
                patch.object(measure, 'source_identity', side_effect=lambda *_: {'source_sha256': self.inputs['source_sha256']}), \
                patch.object(measure.BuildRound, 'build', return_value=subprocess.CompletedProcess([], 0)), \
                patch.object(measure, 'target_oracle', side_effect=lambda path, _: path), \
                patch.object(measure, 'artifacts', return_value={'image': 'build-1'}), \
                patch.object(measure, 'compare_target', return_value=report()):
            path = Path(tmp) / 'status.json'
            self.args.only = None
            self.assertEqual(measure.run(self.args, None, path), 0)
            before = json.loads(path.read_text())
            self.assertTrue(before['_meta']['complete'])
            self.args.only = names[:1]
            self.inputs['source_sha256'] = 'second'
            self.assertEqual(measure.run(self.args, None, path), 0)
            after = json.loads(path.read_text())
            self.assertFalse(after['_meta']['complete'])
            self.assertNotIn('source_sha256', after['_meta'])
            self.assertEqual(after['_meta']['problem'], 'mixed target inputs')
            self.assertEqual(after[names[1]], before[names[1]])
            self.assertEqual(after[names[0]]['provenance']['source_sha256'], 'second')
            self.assertEqual(measure.status_problem(before, current=self.inputs), 'stale target inputs')
            self.args.no_build = True
            self.assertEqual(measure.run(self.args, None, path), 0)
            self.assertEqual(json.loads(path.read_text())[names[0]]['provenance'], after[names[0]]['provenance'])
            self.args.only = names[1:2]
            self.assertEqual(measure.run(self.args, None, path), 1)
            self.assertEqual(json.loads(path.read_text())[names[1]], before[names[1]])

    def test_build_failure_is_written_and_exits_nonzero(self):
        self.args.only = ['cres_2.1']
        with tempfile.TemporaryDirectory() as tmp, contextlib.redirect_stdout(io.StringIO()), \
                patch.object(measure.mktree, 'make', return_value=tmp), \
                patch.object(measure, 'metadata', return_value=self.inputs), \
                patch.object(measure, 'source_identity', return_value={'source_sha256': 'first'}), \
                patch.object(measure, 'target_oracle', side_effect=lambda path, _: path), \
                patch.object(measure.BuildRound, 'build',
                             return_value=subprocess.CompletedProcess([], 2, 'bad compiler', '')):
            path = Path(tmp) / 'status.json'
            self.assertEqual(measure.run(self.args, None, path), 1)
            status = json.loads(path.read_text())
            self.assertEqual(status['cres_2.1']['state'], 'BUILD_FAILED')
            self.assertIn('generated', status['cres_2.1']['provenance'])

    def test_readme_totals_use_each_editions_first_party_maps(self):
        status = {}
        for edition, targets in enumerate((readme_progress.GAME, readme_progress.EXPANSION), 1):
            for key, _, origins in targets:
                status[key] = {'provenance': measure.stamp(self.inputs),
                               'bytes_by_origin': {**dict.fromkeys(origins, (edition, edition + 1)),
                                                   'LIBCMT': (100, 100)}}
        self.assertEqual(readme_progress.game_totals(status, readme_progress.GAME, self.inputs), ((7, 14), None))
        self.assertEqual(readme_progress.game_totals(status, readme_progress.EXPANSION, self.inputs), ((14, 21), None))
        status['object_nm']['provenance']['toolchain'] = 'another'
        self.assertEqual(readme_progress.game_totals(status, readme_progress.EXPANSION, self.inputs),
                         (None, 'mixed target inputs'))
        for key in status:
            status[key].pop('provenance')
        self.assertEqual(readme_progress.game_totals(status, readme_progress.GAME, self.inputs),
                         (None, 'legacy results lack per-target provenance'))


if __name__ == '__main__':
    unittest.main()
