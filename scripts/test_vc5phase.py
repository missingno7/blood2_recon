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


class FrameMap(unittest.TestCase):
    class I:
        def __init__(self, off, text):
            self.off, self.text, self.mn = off, text, text.split()[0]

    def test_slot_table_and_alloc(self):
        I = self.I
        na = [I(0, 'push ebp'), I(1, 'mov ebp, esp'), I(3, 'sub esp, 0x10'), I(6, 'mov dword ptr [ebp - 4], eax'),
              I(9, 'fld dword ptr [ebp + 8]'), I(0xc, 'lea eax, [ebp - 0x10]')]
        nb = [I(0, 'push ebp'), I(1, 'mov ebp, esp'), I(3, 'sub esp, 0x14'), I(6, 'mov dword ptr [ebp - 8], eax'),
              I(9, 'fld dword ptr [ebp + 8]'), I(0xc, 'add dword ptr [ebp - 0x10], 1')]
        f = KB.frame_map(na, nb)
        self.assertEqual((f['native_alloc'], f['ours_alloc']), (0x10, 0x14))
        rows = {r.split()[0]: r for r in f['rows']}
        self.assertEqual(set(rows), {'ebp-0x10', 'ebp-0x8', 'ebp-0x4'})       # ebp+0x8 is the same on both sides
        self.assertIn('native 1 A @c', rows['ebp-0x10']); self.assertIn('ours 1 RW @c', rows['ebp-0x10'])
        self.assertIn('native 1 W @6', rows['ebp-0x4']); self.assertTrue(rows['ebp-0x4'].endswith('ours -'))
        self.assertEqual(len(KB.frame_map(na, nb, all_rows=True)['rows']), 4)


if __name__ == '__main__':
    unittest.main()
