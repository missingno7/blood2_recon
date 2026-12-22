import copy, os, sys, unittest
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import baseline as B

OLD = {'version': 1, 'images': {'a.dll': {
    'rows': {'x.obj!f': ['EXACT_MATCH', '0x100', 32], 'x.obj!g': ['UNPROVEN', None, 8], 'x.obj!h': ['NOT_LINKED', None, 4]},
    'vtables': {'v': ['0x900', [[0, '0x100', True]]]}, 'bindings': {}, 'conflicts': {}, 'objects': {'x.obj': 'aa'}}}}


class Compare(unittest.TestCase):
    def check(self, edit):
        new = copy.deepcopy(OLD)
        edit(new['images']['a.dll'])
        lines = []
        return B.compare(OLD, new, lines.append), '\n'.join(lines)

    def test_same(self):
        self.assertEqual(self.check(lambda d: None)[0], 0)

    def test_gain_is_not_a_failure(self):
        self.assertEqual(self.check(lambda d: d['rows'].update({'x.obj!g': ['EXACT_MATCH', '0x200', 8]}))[0], 0)

    def test_lost_row_and_bytes(self):
        n, text = self.check(lambda d: d['rows'].update({'x.obj!f': ['CODEGEN_EQUIVALENT', '0x100', 32]}))
        self.assertGreater(n, 0); self.assertIn('BYTES NOT COVERED', text)

    def test_replacement_count_does_not_hide_a_loss(self):          # the totals stay equal, the function does not
        def edit(d):
            d['rows']['x.obj!f'] = ['UNPROVEN', None, 32]
            d['rows']['x.obj!g'] = ['EXACT_MATCH', '0x200', 32]
        self.assertGreater(self.check(edit)[0], 0)

    def test_moved_identity_is_reported(self):
        n, text = self.check(lambda d: d['rows'].update({'y.obj!f': d['rows'].pop('x.obj!f')}))
        self.assertEqual(n, 1); self.assertIn('needs a reviewed migration', text)

    def test_reviewed_move(self):
        new = copy.deepcopy(OLD); rows = new['images']['a.dll']['rows']
        rows['y.obj!f'] = rows.pop('x.obj!f')
        self.assertEqual(B.compare(OLD, new, lambda t: None, {('a.dll', 'x.obj!f'): 'y.obj!f'}), 0)
        rows['y.obj!f'] = ['EXACT_MATCH', '0x140', 32]              # a review never covers another address
        self.assertGreater(B.compare(OLD, new, lambda t: None, {('a.dll', 'x.obj!f'): 'y.obj!f'}), 0)

    def test_renamed_vtable(self):
        rename = lambda rva, addr: lambda d: d.update(vtables={'w': [rva, [[0, addr, True]]]})
        self.assertEqual(self.check(rename('0x900', '0x100'))[0], 0)
        self.assertGreater(self.check(rename('0x904', '0x100'))[0], 0)
        self.assertGreater(self.check(rename('0x900', '0x104'))[0], 0)

    def test_vtable_conflict_and_image(self):
        self.assertGreater(self.check(lambda d: d['vtables'].clear())[0], 0)
        self.assertGreater(self.check(lambda d: d['conflicts'].update({'s': ['0x1', '0x2']}))[0], 0)
        self.assertEqual(B.compare(OLD, {'version': 1, 'images': {}}, lambda t: None), 1)


if __name__ == '__main__':
    unittest.main()
