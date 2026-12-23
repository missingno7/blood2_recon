"""A function judged only CODEGEN_EQUIVALENT from its object counts as kept only when a full build proves it exact."""
import json, sys, tempfile, unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent))
import restore as R

JOB = ('renderer', None, {'source': 'src/a.cpp'}, 'd3d.ren')


class Confirmed(unittest.TestCase):
    def decide(self, lost, built):
        """confirmed(LOST) with a full build whose rows are BUILT ({function: status}), or None for a build that fails."""
        with tempfile.TemporaryDirectory() as d:
            status = Path(d) / 'analysis' / 'renderer_recon_status.json'
            status.parent.mkdir()
            status.write_text(json.dumps({'d3d.ren': {'results': [{'obj': 'a.obj', 'func': 'f', 'status': 'EXACT_MATCH'}]}}))   # an old result

            def build(cmd, **_):
                self.assertIn('d3d.ren', cmd)
                if built is not None:
                    status.write_text(json.dumps({'d3d.ren': {'results': [{'obj': 'a.obj', 'func': f, 'status': s} for f, s in built.items()]}}))
            with mock.patch.object(R, 'W', Path(d)), mock.patch.object(R, 'jobs_of_manifests', lambda: [JOB]), \
                    mock.patch.object(R.suites, 'object_name', lambda u: 'a.obj'), mock.patch.object(R.subprocess, 'run', side_effect=build) as run:
                return R.confirmed(lost), run.called

    def test_exact_in_the_program_is_kept(self):
        self.assertEqual(self.decide([('d3d.ren', 'src/a.cpp', 'f', R.UNSURE)], {'f': 'EXACT_MATCH'}), ([], True))

    def test_anything_less_stays_lost(self):
        row = ('d3d.ren', 'src/a.cpp', 'f', R.UNSURE)
        for built in ({'f': R.UNSURE}, {'f': 'UNPROVEN'}, {'g': 'EXACT_MATCH'}, None):
            self.assertEqual(self.decide([row], built), ([row], True), built)

    def test_other_losses_need_no_build(self):
        row = ('d3d.ren', 'src/a.cpp', 'f', 'UNPROVEN')
        self.assertEqual(self.decide([row], {'f': 'EXACT_MATCH'}), ([row], False))


class SharedDifferently(unittest.TestCase):
    """Two functions that divide by the same number share one constant; the original can have two."""
    ONE, TWO = {('get', 4): 'x', ('get', 9): 'x', ('set', 4): 'x'}, {('get', 4): 'x', ('get', 9): 'x', ('set', 4): 'y'}

    def test_a_merged_or_split_constant_is_seen(self):
        self.assertEqual(R.shared_differently(self.ONE, self.TWO), {'get', 'set'})
        self.assertEqual(R.shared_differently(self.TWO, self.ONE), {'get', 'set'})

    def test_other_places_with_the_same_sharing_are_equal(self):
        self.assertEqual(R.shared_differently(self.TWO, {k: v + '2' for k, v in self.TWO.items()}), set())

    def test_uses_of_one_side_only_are_ignored(self):
        self.assertEqual(R.shared_differently(self.TWO, {**self.TWO, ('new', 4): 'x'}), set())

if __name__ == '__main__':
    unittest.main()
