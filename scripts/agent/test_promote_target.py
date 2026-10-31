"""OURS: promote.py refuses a plain manifest key that stands for a decorated status symbol, before any build."""
import json, os, sys, tempfile, unittest
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agentlib as A
import promote as P


class EmittedTarget(unittest.TestCase):
    def setUp(self):
        self.saved = A.STATUS
        d = Path(tempfile.mkdtemp())
        A.STATUS = d / 'status.json'
        A.STATUS.write_text(json.dumps({'m.ren': {'results': [
            {'func': '?f@@YAHXZ', 'qfunc': 'u.obj!?f@@YAHXZ'}, {'func': '?g@@YAXXZ', 'qfunc': None}]}}))

    def tearDown(self):
        A.STATUS = self.saved

    def test_cases(self):
        fn = {'modules': ['m.ren']}
        P.emitted_target('?f@@YAHXZ', fn)                     # decorated: allowed
        P.emitted_target('u.obj!?f@@YAHXZ', fn)               # object-qualified: allowed
        P.emitted_target('new_function', fn)                  # nothing similar: a new function, allowed
        with self.assertRaises(ValueError) as e:
            P.emitted_target('f', fn)                         # plain key of a decorated row: refused
        self.assertIn('?f@@YAHXZ', str(e.exception))


if __name__ == '__main__':
    unittest.main()
