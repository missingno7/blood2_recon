"""OURS: census residual-family grouping (synthetic symptoms; no objects or images needed)."""
import os, sys, unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import census
import compiler_kb


def row(i, obj, size=100, cls='CODE_DIFFERS'):
    return {'id': 'Client.exe|%s|f%d' % (obj, i), 'module': 'Client.exe', 'obj': obj, 'class': cls, 'size': size,
            'cached_object': 'x.obj', 'qualified_symbol': 'f%d' % i, 'func': 'f%d' % i, 'comparison_rva': '0x1000'}


class Families(unittest.TestCase):
    def setUp(self):
        self.saved = compiler_kb.symptoms_for

    def tearDown(self):
        compiler_kb.symptoms_for = self.saved

    def test_grouping(self):
        canned = {
            'f0': {'tags': ['reorder_regalloc', 'size_differs'], 'size_delta': 0, 'ours_only_calls': ['a'],
                   'native_only_calls': []},
            'f1': {'tags': ['reorder_regalloc'], 'ours_only_calls': ['a'], 'native_only_calls': []},
            'f2': {'tags': ['size_differs'], 'ours_only_calls': ['a'], 'native_only_calls': ['b']},
            'f3': None,
            'f4': {'identical': True},
        }
        compiler_kb.symptoms_for = lambda m, img, obj, sym, rva, size=None: canned[sym]
        rows = [row(0, 'u.obj'), row(1, 'u.obj'), row(2, 'v.obj'), row(3, 'v.obj'), row(4, 'w.obj'),
                row(5, 'w.obj', cls='OTHER')]
        out = census.families(rows, {'Client.exe': 'img'}, {'Server.dll': {('u.obj', 'f1')}})
        self.assertEqual([r.get('other_image_strict') for r in rows], [False, True, False, False, False, None])
        self.assertEqual(out['other_image_strict'], [{'module': 'Client.exe', 'rows': 1, 'bytes': 100}])
        fam = {r['qualified_symbol']: r.get('family') for r in rows}
        self.assertEqual(fam, {'f0': 'reorder_regalloc', 'f1': 'reorder_regalloc', 'f2': 'size_differs',
                               'f3': 'unmeasured', 'f4': 'identical_instructions', 'f5': None})
        self.assertEqual([(c['object'], c['family'], len(c['rows'])) for c in out['clusters']],
                         [('u.obj', 'reorder_regalloc', 2)])
        self.assertEqual([(c['side'], c['callee'], c['rows']) for c in out['call_deltas']], [('ours', 'a', 3)])
        per = {(f['family']): (f['rows'], f['bytes']) for f in out['per_image']}
        self.assertEqual(per['reorder_regalloc'], (2, 200))

    def test_errors_stay_visible(self):
        def boom(*a, **k):
            raise ValueError('bad object')
        compiler_kb.symptoms_for = boom
        rows = [row(0, 'u.obj')]
        census.families(rows, {'Client.exe': 'img'})
        self.assertEqual(rows[0]['family'], 'unmeasured')
        self.assertIn('bad object', rows[0]['symptoms']['error'])


if __name__ == '__main__':
    unittest.main()
