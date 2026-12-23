"""The include search edits only what it is told to, and never hides a function that it cannot decide."""
import sys, unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import headerfit as F
from restore import UNSURE


class Edits(unittest.TestCase):
    TEXT = b'// "b.h"\r\n#include <math.h>\r\n#include "a.h"\r\n#include "b.h"  // why\n#include "c.h"'

    def test_drop_and_add_keep_the_line_ends_of_their_place(self):
        self.assertEqual(F.edited(self.TEXT, ['b.h'], [('x.h', 'a.h')]),
                         b'// "b.h"\r\n#include <math.h>\r\n#include "a.h"\r\n#include "x.h"\r\n#include "c.h"')

    def test_add_after_the_last_line(self):
        self.assertTrue(F.edited(self.TEXT, add=[('x.h', 'c.h')]).endswith(b'#include "c.h"\n#include "x.h"\n'))

    def test_a_name_that_only_ends_alike_is_not_the_header(self):
        for call in (lambda: F.edited(b'#include "ab.h"\n', drop=['b.h']), lambda: F.edited(b'#include "ab.h"\n', add=[('x.h', 'b.h')])):
            self.assertRaises(SystemExit, call)


class Verdict(unittest.TestCase):
    BASE = {'f': (b'1', []), 'g': (b'2', []), 'h': (b'3', [])}

    def settle(self, made, status, accepted=('f', 'g', 'h')):
        return F.settle(self.BASE, made, lambda k: k in accepted, lambda: status)

    def test_equal_objects_need_no_judge(self):
        self.assertEqual(F.settle(self.BASE, dict(self.BASE), lambda k: True, lambda: self.fail('asked')), ([], []))

    def test_changed_code_is_lost_unless_proven(self):
        made = {**self.BASE, 'f': (b'x', []), 'g': (b'y', [])}
        self.assertEqual(self.settle(made, {'f': 'EXACT_MATCH', 'g': 'UNPROVEN'}), (['g'], []))

    def test_a_function_without_a_verdict_is_lost(self):
        """A baseline made only of functions provable alone once reported no loss here."""
        self.assertEqual(self.settle({**self.BASE, 'f': (b'x', [])}, {}), (['f'], []))
        self.assertEqual(self.settle({k: v for k, v in self.BASE.items() if k != 'f'}, {}), (['f'], []))

    def test_undecided_is_shown(self):
        self.assertEqual(self.settle({**self.BASE, 'f': (b'x', [])}, {'f': UNSURE}), ([], ['f']))

    def test_functions_that_were_never_exact_do_not_count(self):
        self.assertEqual(self.settle({**self.BASE, 'f': (b'x', [])}, {}, accepted=('g',)), ([], []))


class Text(unittest.TestCase):
    def test_runs(self):
        self.assertEqual(F.runs([0, 1, 2, 5, 7, 8]), '0-2 5 7-8')


if __name__ == '__main__':
    unittest.main()
