"""Tests of the comparison in type_layouts.py: what counts as the same member declaration and what does not."""
import contextlib, io, json, sys, tempfile, unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import type_layouts as T


def report(units, check=True):
    with tempfile.TemporaryDirectory() as d:
        old, T.UNITS = T.UNITS, Path(d) / 'layouts.json'
        try:
            T.UNITS.write_text(json.dumps(units), encoding='utf-8')
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                try:
                    T.odr(check)
                    return out.getvalue(), None
                except SystemExit as e:
                    return out.getvalue(), str(e)
        finally:
            T.UNITS = old


def view(size, *members):
    return {'S': [size, 'a.h', [list(m) for m in members]]}


class Plain(unittest.TestCase):
    def test_spellings_of_one_type_are_equal(self):
        for a, b in (('BYTE m_x[3]', 'unsigned  char m_x[3]'), ('struct Node_t *m_p', 'Node_t* m_p'), ('DDWORD m_n', 'unsigned long m_n'),
                     ('BOOL m_b', 'int m_b'), ('BYTE *m_p', 'DBYTE * m_p')):
            self.assertEqual(T.plain(a), T.plain(b))

    def test_other_types_stay_different(self):
        for a, b in (('void *m_p', 'Node_t *m_p'), ('int m_n', 'DDWORD m_n'), ('float m_v[3]', 'DVector m_v'), ('BYTE m_x[3]', 'BYTE m_x[4]'),
                     ('char m_c', 'BYTE m_c'), ('Node_t *m_p', 'Node_t **m_p')):
            self.assertNotEqual(T.plain(a), T.plain(b))


class Check(unittest.TestCase):
    ONE = view(8, (0, 4, 'm_a', 'int m_a'), (4, 4, 'm_b', 'BYTE *m_b'))

    def test_equal_copies(self):
        out, err = report({'P a.cpp': self.ONE, 'P b.cpp': view(8, (0, 4, 'm_a', 'BOOL m_a'), (4, 4, 'm_b', 'unsigned char *m_b'))})
        self.assertIsNone(err)
        self.assertNotIn('S\t', out)

    def test_member_type_is_reported_but_allowed(self):
        out, err = report({'P a.cpp': self.ONE, 'P b.cpp': view(8, (0, 4, 'm_a', 'int m_a'), (4, 4, 'm_b', 'void *m_b'))})
        self.assertIsNone(err)
        self.assertIn('S\ttypes', out)

    def test_memory_and_member_names_fail(self):
        for other, kind in ((view(4, (0, 4, 'm_a', 'int m_a')), 'size'), (view(8, (0, 4, 'm_a', 'int m_a')), 'layout'),
                            (view(8, (0, 4, 'm_b', 'BYTE *m_b'), (4, 4, 'm_a', 'int m_a')), 'members')):
            out, err = report({'P a.cpp': self.ONE, 'P b.cpp': other})
            self.assertIn('S\t' + kind, out)
            self.assertTrue(err)

    def test_other_program_is_only_noted(self):
        out, err = report({'P a.cpp': self.ONE, 'Q b.cpp': view(4, (0, 4, 'm_a', 'int m_a'))})
        self.assertIsNone(err)
        self.assertIn('another size', out)


if __name__ == '__main__':
    unittest.main()
