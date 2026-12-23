"""The list of discarded copies and the link proof (discarded.py). Synthetic data, except for the last test, which reads the real list."""
import tempfile, unittest
from pathlib import Path
from unittest.mock import patch

import agentlib as A
import baseline
import discarded as D
import ledgercheck as L

MAP = ''' Client
 Preferred load address is 00400000
  Address         Publics by Value              Rva+Base     Lib:Object
 0001:00000820       ?f@@YAXXZ                  00401820 f i A.obj
 0001:00000900       ?g@@YAXXZ                  00401900 f   util:b.obj
 0002:00000000       ?data@@3HA                 00402000     A.obj
'''
ROW = dict(zip(D.COLUMNS, ('Client.exe', 'b.obj', 'f', '0x1820', '4', 'EXACT_MATCH', 'a.obj', '1' * 64, 'why')))


def result(obj, status='EXACT_MATCH', rva='0x1820'):
    return dict(obj=obj, func='f', status=status, rva=rva, size=4)


class Image:
    def __init__(self, data):
        self.data = data

    def get_data(self, start, n):
        return self.data[start - 0x1820:start - 0x1820 + n]


class Discarded(unittest.TestCase):
    def test_map_names_the_selected_object(self):
        self.assertEqual(D.map_symbols(MAP), {'?f@@YAXXZ': [(0x1820, 'A.obj')], '?g@@YAXXZ': [(0x1900, 'b.obj')],
                                              '?data@@3HA': [(0x2000, 'A.obj')]})
        with self.assertRaises(RuntimeError):
            D.map_symbols('')

    def test_survey_names_only_a_linked_copy_that_is_worse_than_another(self):
        rows = {('m', 'a.obj', 'f'): result('a.obj', 'UNPROVEN', None), ('m', 'B.obj', 'f'): result('B.obj'),
                ('m', 'a.obj', 'g'): result('a.obj'), ('m', 'a.obj', 'h'): result('a.obj', 'UNPROVEN', None)}
        self.assertEqual(D.inexact(rows, 'm', {n: [(1, 'A.obj')] for n in 'fgh'}), [('f', 'a.obj', 'UNPROVEN', {'b.obj': '0x1820'})])
        self.assertEqual(D.inexact(rows, 'm', {'f': [(1, 'b.obj')]}), [])

    def link(self, image, objects, map_text=MAP):
        def program(module, man, objs, out, path):
            (out / (module + '.map')).write_text(map_text)
            path.write_bytes(b'x')
        built = dict(build_root=A.ROOT, objects={'Client.exe': objects})
        with patch.object(D.build_all, 'link_program', program), patch.object(D.pefile, 'PE', lambda data: Image(image)):
            return D.linked(built, 'Client.exe', {'?f@@YAXXZ'}, lambda b, k: (None, 0, None, b'abcd', [1, 1, 0, 1]))

    def test_linked_bytes_must_be_those_of_the_named_object(self):
        self.assertEqual(self.link(b'abXd', {'a.obj': 'p'}), {'?f@@YAXXZ': dict(object='a.obj', rva='0x1820')})
        for image, objects, text in ((b'aXcd', {'a.obj': 'p'}, MAP), (b'abcd', {'c.obj': 'p'}, MAP), (b'abc', {'a.obj': 'p'}, MAP),
                                     (b'abcd', {'a.obj': 'p'}, MAP.replace('?f@@', '?h@@'))):
            with self.assertRaises(RuntimeError):
                self.link(image, objects, text)

    def test_an_image_that_we_cannot_link_is_refused(self):
        with self.assertRaisesRegex(ValueError, 'Cannot link'):
            D.linked({}, 'unsupported.dll', {'f'}, None)

    def verify(self, *results, pick='a.obj'):
        built = dict(status={'Client.exe': dict(results=list(results))})
        return D.verify(built, [ROW], None, link=lambda b, m, names, s: {n: dict(object=pick, rva='0x1') for n in names})

    def test_every_later_build_checks_the_linked_copy_again(self):
        self.assertEqual(self.verify(result('a.obj'), result('b.obj', 'UNPROVEN', None))[0]['linked_object'], 'a.obj')
        for results, pick in (([result('a.obj')], 'b.obj'), ([result('a.obj', 'UNPROVEN')], 'a.obj'),
                              ([result('a.obj', 'FUNCTION_MATCH_STRICT')], 'a.obj'), ([result('a.obj', rva='0x1830')], 'a.obj')):
            with self.assertRaisesRegex(RuntimeError, 'not an exact copy'):
                self.verify(*results, result('b.obj', 'UNPROVEN', None), pick=pick)

    def test_the_list_names_the_object_that_the_link_proved_last(self):
        both = result('a.obj'), result('c.obj'), result('b.obj', 'UNPROVEN', None)
        moved = D.current([ROW], self.verify(*both, pick='c.obj'))
        self.assertEqual(moved, [dict(ROW, linked_object='c.obj')])
        self.assertEqual(D.current(moved, []), moved)          # an image that was not linked keeps its entry
        self.assertEqual(D.current([ROW], self.verify(*both)), [ROW])

    def test_a_copy_that_matches_again_or_is_gone_stays_listed_and_needs_no_link(self):
        self.assertEqual(self.verify(result('b.obj'), pick='nowhere'), [])
        self.assertEqual(self.verify(result('a.obj'), pick='nowhere'), [])

    def test_table_round_trip_and_damage(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / D.TABLE
            p.parent.mkdir()
            self.assertEqual(D.load(d), [])
            p.write_bytes(D.text([ROW]))
            self.assertEqual(D.load(d), [ROW])
            for bad in (D.text([ROW]).decode().replace('why', ''), D.text([ROW]).decode() + '\t'.join(ROW.values()) + '\n', 'x\n'):
                p.write_text(bad)
                with self.assertRaises(RuntimeError):
                    D.load(d)
        with self.assertRaises(ValueError):
            D.text([dict(ROW, reason='two\twords')])

    def test_baseline_reports_a_listed_copy_and_fails_for_any_other(self):
        def data(second):
            image = dict(rows={'a.obj!f': ['EXACT_MATCH', '0x1820', 4], 'b.obj!f': second}, vtables={}, bindings={}, conflicts={}, objects={})
            return dict(images={'Client.exe': image})
        old, new, log = data(['EXACT_MATCH', '0x1820', 4]), data(['UNPROVEN', None, 4]), []
        self.assertEqual(baseline.compare(old, new, log.append, {}, {('Client.exe', 'b.obj!f'): 'a.obj'}), 0)
        self.assertTrue(any('discarded copy b.obj!f differs now' in x for x in log))
        for dropped in ({}, {('Client.exe', 'b.obj!f'): 'c.obj'}):
            self.assertEqual(baseline.compare(old, new, log.append, {}, dropped), 1)
        new['images']['Client.exe']['rows']['a.obj!f'] = ['UNPROVEN', None, 4]
        self.assertGreater(baseline.compare(old, new, log.append, {}, {('Client.exe', 'b.obj!f'): 'a.obj'}), 0)

    def test_the_status_page_shows_a_listed_copy_without_counting_it(self):
        with tempfile.TemporaryDirectory() as d:
            (Path(d) / 'recon').mkdir()
            (Path(d) / D.TABLE).write_bytes(D.text([ROW]))
            for own in ([], [['b.obj', 'f', '0x1820', 4, 'EXACT_MATCH', 'b.cpp']]):
                state = dict(images={'Client.exe': [['a.obj', 'f', '0x1820', 4, 'EXACT_MATCH', 'a.cpp']] + own})
                with patch.object(L, 'load', return_value=state):
                    counts = L.status_report(d, apply=True)
                self.assertEqual(counts['Client.exe']['strict_functions'], 1 + len(own))
                page = (Path(d) / 'docs/STRICT_STATUS.md').read_text(encoding='utf-8')
                self.assertEqual('| Client.exe | b.obj | `f` | 0x1820 | a.obj |' in page, not own)

    def test_the_real_list_agrees_with_the_accepted_state(self):
        rows = L.rows(L.expand(L.load()))
        for r in D.load():
            kept = rows.get((r['image'], r['linked_object'], r['symbol']))
            self.assertTrue(kept, r)
            self.assertEqual((kept['status'], kept['rva'], str(kept['size'])), ('EXACT_MATCH', r['rva'], r['size']))
            self.assertTrue(list((A.ROOT / 'recon/corrections').rglob(r['correction'] + '.json')), r)


if __name__ == '__main__':
    unittest.main()
