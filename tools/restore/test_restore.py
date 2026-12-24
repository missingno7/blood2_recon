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

class StringText(unittest.TestCase):
    """The number in the name of a string literal means nothing; its text does."""
    def read(self, name, text):
        class Obj:
            symbols = [dict(name='f', section=1, value=0, type=0x20, **{'class': 2}, index=0),
                       dict(name=name, section=2, value=1, type=0, **{'class': 3}, index=1)]
            sections = [dict(flags=0x20), dict(flags=0x40)]

            def __init__(self, data): pass
            def section_data(self, n): return [b'\x68\0\0\0\0\xc3', b'?' + text + b'\0tail'][n]
            def relocs(self, n): return [(1, 1, 6)] if n == 0 else []
        with tempfile.NamedTemporaryFile(delete=False) as f:
            pass
        try:
            with mock.patch.object(R.coff, 'CoffObj', Obj):
                return R.functions(f.name)
        finally:
            Path(f.name).unlink()

    def test_text_decides(self):
        self.assertEqual(self.read('$SG100', b'CF_COLORINFO'), self.read('$SG231', b'CF_COLORINFO'))
        self.assertNotEqual(self.read('$SG100', b'CF_COLORINFO'), self.read('$SG100', b'CF_RENDERINFO'))


class NewUnits(unittest.TestCase):
    """A unit that the edit adds has no accepted rows, so its open functions and its link position are told here."""
    def test_open_functions_and_link_position(self):
        job = lambda name: ('engine', {}, dict(source='src/%s.cpp' % name), 'Client.exe')
        changed = [('Client.exe', 'src/a.cpp', 'good', 'EXACT_MATCH'), ('Client.exe', 'src/a.cpp', 'copy', 'UNPROVEN'),
                   ('Client.exe', 'src/a.cpp', '.text', '?'), ('Server.dll', 'src/a.cpp', 'other', 'UNPROVEN'), ('Client.exe', 'src/old.cpp', 'f', 'UNPROVEN')]
        with tempfile.TemporaryDirectory() as d:
            (Path(d) / 'scripts/link').mkdir(parents=True)
            (Path(d) / 'scripts/link/Client.exe.order').write_text('# order\nA.obj # 0x1000\n')
            out = R.new_units([job('a'), job('b')], changed, d)
        self.assertEqual([l for l in out if 'NOT EXACT' in l], ['  NOT EXACT copy UNPROVEN'])
        self.assertEqual([l for l in out if 'NO LINK' in l], ['  NO LINK POSITION: add b.obj to scripts/link/Client.exe.order'])


if __name__ == '__main__':
    unittest.main()
