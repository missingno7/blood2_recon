"""The combination search finds edits that only work together and never reports an unmeasured or conflicting set."""
import sys, unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import combine as C


def piece(name, edits, requires=(), create=None):
    return {'name': name, 'evidence': 'test', 'requires': list(requires), 'edits': edits, 'create': create or {}}


class Fake(C.Search):
    """Units whose verdict is a function of the pieces, in place of the compiler."""
    def __init__(self, pieces, base, units):
        self.p, self.base = {p['name']: p for p in pieces}, base
        self.files, self.rule = sorted(base), [r for _, r in units]
        self.relevant = {i: frozenset(rel) for i, (rel, _) in enumerate(units)}
        self.asked = 0

    def measure(self, wanted):
        self.asked += sum(map(len, wanted.values()))
        fits = {c: C.applied(self.base, [self.p[n] for n in sorted(c)]) is not None for c in wanted}
        return {(i, c): ([] if self.rule[i](c) else ['lost']) if fits[c] else None for c, v in wanted.items() for i in v}


class Combine(unittest.TestCase):
    base = {'a.h': b'one\ntwo\nthree\n'}
    p = [piece('A', [['a.h', 'one\n', 'ONE\n']]), piece('B', [['a.h', 'two\n', 'TWO\n']]), piece('C', [['a.h', 'three\n', 'THREE\n']])]

    def solve(self, pieces, units, must=()):
        return C.solve(Fake(pieces, self.base, units), 7, set(must))[0]

    def test_two_edits_that_cancel_each_other(self):
        self.assertEqual(self.solve(self.p, [('ABC', lambda c: ('A' in c) == ('B' in c)), ('C', lambda c: 'C' not in c)]), {'A', 'B'})

    def test_nothing_fits(self):
        self.assertEqual(self.solve(self.p, [('ABC', lambda c: not c)]), set())
        self.assertIsNone(self.solve(self.p, [('ABC', lambda c: not c)], must='A'))

    def test_every_unit_has_to_agree(self):
        self.assertEqual(self.solve(self.p, [('AB', lambda c: len(c) != 1), ('BC', lambda c: 'B' not in c)]), {'C'})

    def test_alternatives_are_never_taken_together(self):
        other = piece('D', [['a.h', 'one\n', 'uno\n']])
        self.assertEqual(len(self.solve([self.p[0], other], [('AD', lambda c: True)])), 1)

    def test_a_requirement_comes_along(self):
        late = piece('E', [['a.h', 'ONE\n', 'First\n']], requires='A')
        self.assertEqual(self.solve([self.p[0], late], [('AE', lambda c: c != {'E'})]), {'A', 'E'})
        self.assertEqual(self.solve([self.p[0], late], [('AE', lambda c: 'A' not in c)]), set())

    def test_edits_are_placed_uniquely(self):
        old, new = b'x\ny\nx\nz\n', b'x\ny\nX\nz\n'
        edits = C.edits_between(old, new)
        self.assertEqual(C.applied({'f': old}, [piece('p', [['f', *e] for e in edits])]), {'f': new})
        self.assertIsNone(C.applied({'f': b'other\n'}, [piece('p', [['f', *e] for e in edits])]))


if __name__ == '__main__':
    unittest.main()
