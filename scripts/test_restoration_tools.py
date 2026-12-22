"""Tests of the source restoration tools (correspondence.py, type_layouts.py, tools/restore)."""
import sys, unittest
from pathlib import Path

sys.path[:0] = [str(Path(__file__).resolve().parent), str(Path(__file__).resolve().parents[1] / 'tools' / 'restore')]
import correspondence as C
import type_layouts as T
import funcorder, restore, words


class Names(unittest.TestCase):
    def test_method_name_has_no_return_type(self):
        u = C.undecorate(['?StartQuery@LTClientDE@@UAEKPAD@Z', '_plain', '?f@@YAXXZ'])
        self.assertEqual(u['?StartQuery@LTClientDE@@UAEKPAD@Z'], ('LTClientDE::StartQuery', ['char *']))
        self.assertEqual(u['_plain'], ('plain', None))
        self.assertEqual(u['?f@@YAXXZ'], ('f', []))

    def test_arguments_with_nested_commas(self):
        self.assertEqual(C.split_args('Map<int, char>, void (*)(int, int)'), ['Map<int, char>', 'void (*)(int, int)'])

    def test_low_confidence_needs_only_the_name(self):
        a = {'calls': {'memcpy', 'a', 'b', 'c'}, 'strings': set(), 'globals': set(), 'args': ['int']}
        b = {'calls': {'x', 'y', 'z'}, 'strings': set(), 'args': ['int', 'int']}
        ev, bad = C.compare(a, b, a['calls'] | b['calls'])
        self.assertEqual((ev, bad), ([], ['no common call', 'args 1/2']))


class Structures(unittest.TestCase):
    TEXT = '''
template <class T> class List { T *m_pHead; };
struct Base { virtual void f(); int m_A; };      // int m_Comment;
class Thing : public Base
{
public:
    float m_X, *m_pY, m_Z[3];
    struct Inner { char m_C; } m_Inner;
    static int s_Count;
    void Method(int a);
    unsigned long m_Flags;
};
'''

    def test_members(self):
        found = {name: ([member for member, _ in members], reason)
                 for name, members, _, _, reason, _ in T.structures(self.TEXT)}
        self.assertEqual(found['Base'], (['m_A'], ''))
        self.assertEqual(found['List'][1], 'class template requires an instantiation')
        self.assertEqual(found['Thing'][0], ['m_X', 'm_pY', 'm_Z', 'm_Inner', 'm_Flags'])
        self.assertEqual(found['Thing::Inner'][0], ['m_C'])

    def test_unknown_names(self):
        for n in ('m_Unknown04', 'ours_pad18', 'unknown2c', 'm_Unk_1C', 'padb0'):
            self.assertTrue(T.UNKNOWN.match(n), n)
        for n in ('m_BlockSize', 'm_Flags'):
            self.assertFalse(T.UNKNOWN.match(n), n)


class Words(unittest.TestCase):
    def test_comment_lines(self):
        self.assertEqual(list(words.comments('int a; // Get the goods..\n/* one\n * Two words here\n */\n// -----\n')), ['get the goods..', 'two words here'])


class FunctionOrder(unittest.TestCase):
    def test_only_undocumented_ordinary_inversions_count(self):
        symbols = ['first', 'folded', '_$E12', 'moved', 'last']
        addresses = dict(zip(symbols, [20, 1, 2, 10, 30]))
        self.assertEqual(funcorder.differences(symbols, addresses, {1}), [('first', 20)])
        reasons = {('moved', 10): 'Measured declaration-order regression.'}
        self.assertEqual(funcorder.differences(symbols, addresses, {1}, reasons), [])


if __name__ == '__main__':
    unittest.main()
