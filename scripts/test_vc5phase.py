"""Unit tests for vc5phase.py's pure helpers (placement, K ranges, bisection anchors) and compiler_kb's --body
reader. No compiler needed: python scripts/test_vc5phase.py"""
import os, sys, tempfile, unittest
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import vc5phase as V
import compiler_kb as KB


class Placement(unittest.TestCase):
    SRC = b'#include "a.h"\r\nint x;\r\nvoid f()\r\n{\r\n}\r\n'

    def test_ranges(self):
        self.assertEqual(V._ks('0:3'), [0, 1, 2, 3])
        self.assertEqual(V._ks('0..3'), [0, 1, 2, 3])
        self.assertEqual(V._ks('0:8:4'), [0, 4, 8])
        with self.assertRaises(SystemExit):
            V._ks('a..b')

    def test_line_anchor_inserts_before_line(self):
        text, fi = V._place(self.SRC, 'line:3', 2)
        self.assertIsNone(fi)
        lines = text.split(b'\n')
        self.assertEqual(lines[2:4], [b'extern int vc5phase_fill_0;', b'extern int vc5phase_fill_1;'])
        self.assertEqual(lines[4], b'void f()\r')
        self.assertEqual(V._place(self.SRC, 'line:1', 0)[0], self.SRC)
        with self.assertRaises(SystemExit):
            V._place(self.SRC, 'line:99', 1)

    def test_missing_text_anchor_is_a_clean_error(self):
        with self.assertRaises(SystemExit) as e:
            V._place(self.SRC, 'before:nosuch', 1)
        self.assertIn('line:N', str(e.exception))
        self.assertEqual(V._place(self.SRC, 'before:int x', 0)[0], self.SRC)

    def test_anchor_lines_are_top_level_declarations(self):
        self.assertEqual([n for n, _ in V._anchor_lines(self.SRC)], [2, 3])

    def test_intervals_and_joint(self):
        ks = [0, 1, 2, 3]
        self.assertEqual(V._intervals(ks, [True, True, False, True]), '0..1 3')
        self.assertEqual(V._intervals(ks, [False] * 4), '-')
        res = {0: {'f': (True, 4), 'g': (False, 4)}, 1: {'f': (False, 4), 'g': (True, 4)}, 2: None,
               3: {'f': (True, 4), 'g': (True, 4)}}
        self.assertEqual(V._joint(ks, res), [0, 3])


class BodyFile(unittest.TestCase):
    def test_braced_body_or_whole_definition(self):
        d = tempfile.mkdtemp()
        for text in ('{\r\n\treturn;\r\n}\r\n', 'void f(int a)\r\n{\r\n\treturn;\r\n}\r\n\r\n// trailer\r\n'):
            p = os.path.join(d, 'b.cpp'); open(p, 'wb').write(text.encode())
            self.assertEqual(KB._body_text(p), '{\r\n\treturn;\r\n}')
        open(p, 'wb').write(b'int x;')
        with self.assertRaises(SystemExit):
            KB._body_text(p)


if __name__ == '__main__':
    unittest.main()
