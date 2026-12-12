"""Synthetic PE and COFF fixtures. No historical tools, game bytes or canonical writes."""
from copy import deepcopy
import json
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch
from types import SimpleNamespace

import agentlib as A
import correction as C
import engverify
import ledgercheck as L
import promote as P


M, O, S = 'toy.ren', 'u.obj', 'f'
TU, V = 'recon/renderer/u.cpp', 'recon/renderer/v.cpp'
K = M, O, S
DATA = b'abcdefgh'
SOURCE = b'void f() {}\n'
EXACT = 'EXACT_MATCH'


def row(symbol, start, size, obj=O):
    return dict(obj=obj, func=symbol, qfunc=symbol, status=EXACT, size=size, rva=hex(start),
                raw_equal=True, problems=[], checks=[])


def side(r, rv):
    return dict(tu=TU, object=O, symbol=S, row=C.fact(r), fact=['functions', S, hex(rv)])


class Text:
    VirtualAddress, Characteristics = 0x1000, 0x20

    def __init__(self, data):
        self.data = data
        self.Misc_VirtualSize = self.SizeOfRawData = len(data)

    def get_data(self):
        return self.data


class Image:
    OPTIONAL_HEADER = SimpleNamespace(ImageBase=0x400000)

    def __init__(self, data):
        self.sections = [Text(data)]

    def get_data(self, start, length):
        return self.sections[0].data[start-0x1000:start-0x1000+length]


class Section:
    def __init__(self, name, data, refs=()):
        self.sections = [dict(name='.text', flags=0x20, size=len(data))]
        self.symbols = [dict(name=name, section=1, value=0, type=32, index=0, **{'class': 2})]
        self.data, self.refs = data, refs

    def section_data(self, i):
        return self.data

    def relocs(self, i):
        return self.refs

    def fixture(self):
        i, _, fs, data, mask = next(C.objmatch.patterns(self))
        return self, i, fs, data, mask


class TestCorrection(unittest.TestCase):
    def setUp(self):
        self.addCleanup(A.configure, A.SUITE)
        A.configure('renderer')
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.path = self.root / 'toy.ren'
        # Native caller at 1010 has a direct E8 to 1008. The corresponding COFF operand is zero.
        self.path.write_bytes(b'prefix__' + DATA + b'\xe8' + struct.pack('<i', -13) + b'xyz')
        self.image = Image(self.path.read_bytes())
        self.enterContext(patch.object(C.pefile, 'PE', return_value=self.image))
        self.native = C.Native(self.path)
        self.caller = Section('call', b'\xe8' + bytes(4) + b'xyz', [(1, 1, 20)])
        self.caller.symbols.append(dict(name=S, section=0, value=0, type=32, index=1, **{'class': 2}))
        self.body = Section(S, DATA)
        self.enterContext(patch.object(C, 'section', side_effect=lambda _, k:
                                     (self.caller if k[2] == 'call' else self.body).fixture()))
        self.man = dict(modules={M: dict(image=str(self.path))}, translation_units=[
            dict(source=TU, modules=[M], functions={M: {S: '0x1009', 'call': '0x1010'}}),
            dict(source=V, modules=[M], functions={M: {}})])
        self.call = row('call', 0x1010, 8)
        self.call['checks'] = [[S, '0x1008', 'bind']]
        self.old = dict(obj=O, func=S, status='UNPROVEN', expected='0x1009', size=8)
        self.new = row(S, 0x1008, 8)
        self.ledger = dict(images={M: [[O, 'call', '0x1010', 8, EXACT, TU]]})
        self.op = dict(op='correct', module=M, reason='strict caller binds the preceding entry',
                       accepted=None, old=side(self.old, 0x1009), new=side(self.new, 0x1008),
                       evidence=dict(idiom='coff-section', caller=[O, 'call', '0x1011'],
                                    native=self.native.span(0x1008, 8, [0x1009]), cases=self.controls()))
        self.value = dict(version=1, suite='renderer', candidate_sha256=A.sha(SOURCE), ops=[self.op])

    def controls(self):
        return C.controls(L.rows(L.expand(self.ledger)), M, S, 0x1008, 0x1010)

    def build(self, r):
        return dict(rc=0, status={M: dict(results=[deepcopy(self.call)] + ([r] if r else []),
                                         bindings={S: '0x1008'}, vtables=[], conflicts={})},
                    objects={M: {O: 'toy'}}, compiled=['u.cpp'], cache=dict(hits=0, misses=1))

    def apply(self):
        return A.apply_delta(self.man, self.value, exists=lambda _: True, correction=True)

    def review(self, base=None):
        man, report = self.apply()
        unit = dict(report, value=self.value, manifest=man)
        return C.Review(unit, SOURCE, self.ledger, base or self.build(self.old), self.man)

    def strict_old(self):
        self.old = deepcopy(self.new)
        self.man['translation_units'][0]['functions'][M][S] = '0x1008'
        self.ledger['images'][M].append([O, S, '0x1008', 8, EXACT, TU])
        self.op.update(accepted=C.fact(self.old), old=side(self.old, 0x1008))
        self.op['evidence'].update(cases=self.controls(), native=self.native.span(0x1008, 8, []), caller=None)

    def test_correct_locator_and_report(self):
        candidate = self.build(self.new)
        audit = self.review()
        self.assertEqual(audit.check(candidate)[0]['at_old_differences'], 8)
        self.assertEqual(audit.transitions(candidate), [dict(key=list(K), accepted=None,
                         baseline=['UNPROVEN', None, 8], candidate=[EXACT, '0x1008', 8])])
        self.assertEqual(self.man['translation_units'][0]['functions'][M][S], '0x1009')

    def test_normal_delta_and_mixed_corrections_refused(self):
        with self.assertRaises(ValueError):
            A.apply_delta(self.man, dict(version=1, ops=[self.op]))
        self.value['ops'].append(dict(op='set_flags', tu=TU, cflags={M: '/O1'}))
        with self.assertRaisesRegex(ValueError, 'mixed'):
            self.apply()
        self.value['ops'][1] = self.op
        with self.assertRaisesRegex(ValueError, 'duplicate'):
            self.apply()

    def test_stale_and_fabricated_evidence(self):
        for obj, key, wrong in [(self.value, 'candidate_sha256', ''), (self.op, 'accepted', [EXACT, '0x1008', 8]),
                (self.op['old'], 'row', None), (self.op['old'], 'fact', None), (self.op, 'reason', ' '),
                (self.op['evidence'], 'cases', []), (self.op['evidence']['native'], 'references', {}),
                (self.op['evidence']['native'], 'highlow', ['0x1008']),
                (self.op['evidence']['native'], 'sha256', '0'*64)]:
            with self.subTest(field=key), patch.dict(obj, {key: wrong}), self.assertRaises(ValueError):
                self.review()

    def test_witness_cannot_be_an_unrelated_operand(self):
        for caller in [None, [O, 'call', '0x1012'], [O, S, '0x1008']]:
            with patch.dict(self.op['evidence'], caller=caller), self.assertRaises(ValueError):
                self.review().check(self.build(self.new))
        self.caller.symbols[1]['name'] = 'another'
        with self.assertRaisesRegex(ValueError, 'caller identity'):
            self.review().check(self.build(self.new))

    def test_false_strict_label_cannot_cover_wrong_bytes_or_trim(self):
        for data in [b'abcdefgX', DATA[:-1], DATA + b'x']:
            self.body.data = data
            self.body.sections[0]['size'] = len(data)
            with self.assertRaises(ValueError):
                self.review().check(self.build(self.new))
        self.body = Section(S, DATA)
        self.native.highlow = {0x1009}
        with self.assertRaisesRegex(ValueError, 'fixups disagree'):
            C.check_section(self.native, 0x1008, 8, self.body.fixture())

    def test_bad_verifier_result_missing_peer_or_cache_refused(self):
        audit = self.review()
        for candidate in [self.build(self.old), self.build(None), self.build(dict(self.new, raw_equal=False)),
                          self.build(dict(self.new, problems=['bad fixup'])), self.build(dict(self.new, size=6)),
                          dict(self.build(self.new), cache={'hits': 1}), dict(self.build(self.new), status={})]:
            with self.assertRaises(ValueError):
                audit.check(candidate)

    def test_boundary_guards(self):
        C.boundaries(10, 10, (10, 8), {(20, 1)}, [], True)
        C.boundaries(10, 10, (10, 12), {(20, 2)}, [], True)
        for previous, kept, names, witnessed in [
                ((10, 12), {(20, 3)}, [], True), (None, set(), [], True),
                (None, {(20, 3)}, [13], True), (None, {(20, 3), (18, 2)}, [], True),
                ((10, 8), {(20, 3)}, [], False)]:
            with self.assertRaises(ValueError):
                C.boundaries(10, 10, previous, kept, names, witnessed)

    def test_strict_extent_repair_requires_whole_emission_and_witness(self):
        self.strict_old()
        self.op['evidence']['caller'] = [O, 'call', '0x1011']
        self.ledger['images'][M][-1][3] = self.old['size'] = 7
        self.op.update(accepted=C.fact(self.old), old=side(self.old, 0x1008))
        self.op['evidence']['cases'] = self.controls()
        self.review().check(self.build(self.new))
        self.op['evidence']['caller'] = None
        with self.assertRaisesRegex(ValueError, 'entry witness'):
            self.review().check(self.build(self.new))

    def test_cannot_smuggle_another_boundary_change(self):
        base, cand = self.build(self.old), self.build(self.new)
        base['status'][M]['results'].append(dict(self.old, func='another', expected='0x1001'))
        cand['status'][M]['results'].append(row('another', 0x1000, 8))
        with self.assertRaisesRegex(ValueError, 'unlisted peer boundary'):
            self.review(base).check(cand)

    def test_ignored_copy_can_be_reinstated_only_with_a_fresh_strict_result(self):
        self.man['translation_units'][0]['functions'][M].pop(S)
        self.man['translation_units'][0]['ignore'] = {M: [S]}
        self.ledger['images'][M].append(['v.obj', S, '0x1008', 8, EXACT, V])
        ignored = dict(self.new, status='IGNORED')
        self.op['old'].update(fact=['ignore', S, None], row=C.fact(ignored))
        self.op['new']['fact'] = None
        self.op['evidence'].update(cases=self.controls(), native=self.native.span(0x1008, 8, []), caller=None)
        base, cand = self.build(ignored), self.build(self.new)
        for b in (base, cand):
            b['status'][M]['results'].append(row(S, 0x1008, 8, 'v.obj'))
        review = self.review(base)
        review.check(cand)
        with self.assertRaises(ValueError):
            review.check(base)

    def test_rename_and_tu_move_reprove_destination(self):
        self.strict_old()
        self.op['new'].update(tu=V, object='v.obj', symbol='g', fact=['functions', 'g', '0x1008'])
        self.body = Section('g', DATA)
        man, report = self.apply()
        with self.assertRaisesRegex(ValueError, 'scope'):
            A.delta_scope(dict(tus=self.man['translation_units'][:1]), dict(report, manifest=man))
        self.assertEqual(man['translation_units'][1]['functions'][M], {'g': '0x1008'})
        audit = self.review()
        result = self.build(row('g', 0x1008, 8, 'v.obj'))
        audit.check(result)
        self.assertEqual(len(audit.transitions(result)), 2)
        result['status'][M]['results'].append(self.old)
        with self.assertRaisesRegex(ValueError, 'still emitted'):
            audit.check(result)

    def test_stale_claim_retraction_still_requires_clean_failure(self):
        self.ledger['images'][M].append([O, S, '0x1009', 8, EXACT, TU])
        self.op.update(accepted=[EXACT, '0x1009', 8], new=deepcopy(self.op['old']))
        self.op['evidence'].update(native=self.native.span(0x1009, 8, []), caller=None,
             cases=C.controls(L.rows(L.expand(self.ledger)), M, S, 0x1009, 0x1011))
        audit = self.review()
        candidate = self.build(self.old)
        audit.check(candidate)
        self.assertEqual(audit.transitions(candidate)[0]['accepted'], [EXACT, '0x1009', 8])
        with self.assertRaises(ValueError):
            audit.check(self.build(self.new))
        with self.assertRaises(ValueError):
            self.review(self.build(row(S, 0x1009, 8)))

    def test_new_source_failure_does_not_authorize_loss(self):
        self.strict_old()
        changed = dict(self.old, status='UNPROVEN', expected='0x1008', rva=None)
        self.op['new']['row'] = C.fact(changed)
        with self.assertRaisesRegex(ValueError, 'counterevidence'):
            self.review().check(self.build(changed))

    def test_absence_search_includes_tiny_and_masked_sections(self):
        C.check_absent(self.native, Section('tiny', b'!!').fixture())
        for data, refs in [(b'a', []), (b'abcde', []), (b'abcde', [(1, 0, 6)]), (b'1234', [(0, 0, 6)])]:
            with self.assertRaises(ValueError):
                C.check_absent(self.native, Section('tiny', data, refs).fixture())

    def test_ignored_requires_verified_copy(self):
        self.strict_old()
        ignored = dict(self.new, status='IGNORED')
        self.op['new'].update(fact=['ignore', S, None], row=C.fact(ignored))
        with self.assertRaisesRegex(ValueError, 'retained strict external'):
            self.review().check(self.build(ignored))
        other = row(S, 0x1008, 8, 'v.obj')
        self.ledger['images'][M].append(['v.obj', S, '0x1008', 8, EXACT, V])
        self.op['evidence']['cases'] = self.controls()
        base, cand = self.build(self.old), self.build(ignored)
        for b in (base, cand):
            b['status'][M]['results'].append(other)
        self.review(base).check(cand)

    def test_vtables_conflicts_and_unrelated_protected_rows(self):
        for issue in ('conflict', 'vtable', 'size'):
            base, cand = self.build(self.old), self.build(self.new)
            if issue == 'conflict':
                cand['status'][M]['conflicts'] = {S: ['0x1008']}
            elif issue == 'vtable':
                base['status'][M]['vtables'] = [dict(vtable='X', rva='0x80', slots=[[0, S, '0x1008', True]])]
            else:
                for b in (base, cand):
                    b['status'][M]['results'].append(dict(obj=O, func='absent', status='NOT_LINKED',
                                                          size=4 if b is base else 8))
            with self.assertRaises(ValueError):
                self.review(base).check(cand)

    def test_dual_entry_uses_actual_symbols_and_stack_loads(self):
        s = Section('?f@@', C.STUB[:4] + DATA)
        s.symbols.append(dict(name='?f.@@', value=4, type=32, section=1, index=1, **{'class': 3}))
        self.assertEqual(C.dual_entry(*s.fixture()[:4]), (4, 2))
        for field, value in [('class', 2), ('value', 5), ('name', '?other.@@')]:
            with patch.dict(s.symbols[1], {field: value}), self.assertRaises(ValueError):
                C.dual_entry(*s.fixture()[:4])
        s.data = b'xxxx' + DATA
        with self.assertRaises(ValueError):
            C.dual_entry(*s.fixture()[:4])

    def test_false_absence_can_be_retracted_without_strict_credit(self):
        tiny = dict(obj=O, func=S, status='NOT_LINKED', size=1)
        self.body = Section(S, b'a')
        self.man['translation_units'][0]['functions'][M].pop(S)
        self.man['translation_units'][0]['not_linked'] = {M: [S]}
        self.op['old'].update(fact=['not_linked', S, None], row=C.fact(tiny))
        new = dict(tiny, status='UNPROVEN')
        self.op['new'].update(fact=None, row=C.fact(new))
        self.op['evidence'].update(native=self.native.span(0x1008, 1, []), caller=None,
            cases=C.controls(L.rows(L.expand(self.ledger)), M, S, 0x1008, 0x1009))
        review = self.review(self.build(tiny))
        review.check(self.build(new))
        self.body = Section(S, b'z')
        with self.assertRaisesRegex(ValueError, 'counterexample'):
            review.check(self.build(new))

    def test_confirm_new_absence_and_refuse_present_pattern(self):
        self.body = Section(S, b'notfound')
        self.op['new'].update(fact=['not_linked', S, None], row=['NOT_LINKED', None, 8])
        self.op['evidence'].update(native=self.native.span(0x1009, 8, []), caller=None,
            cases=C.controls(L.rows(L.expand(self.ledger)), M, S, 0x1009, 0x1011))
        candidate = self.build(dict(obj=O, func=S, status='NOT_LINKED', size=8))
        self.review().check(candidate)
        self.body = Section(S, DATA)
        with self.assertRaisesRegex(ValueError, 'masked pattern present'):
            self.review().check(candidate)

    def fake_gate(self, repro=None):
        """Temporary checkout. Use the real gate, scratch population, ledger writer and transaction."""
        root = self.root
        agent = root / 'build/agent'
        path = root / 'recon/renderer/manifest.json'
        path.parent.mkdir(parents=True)
        path.write_text(json.dumps(self.man))
        for name in (TU, V):
            (root / name).write_bytes(SOURCE)
        winner = root / 'win.cpp'
        winner.write_bytes(SOURCE)
        for rel, data in L.state_files(self.ledger).items():
            (root / rel).parent.mkdir(exist_ok=True)
            (root / rel).write_bytes(data)
        self.enterContext(patch.multiple(A, ROOT=root, AGENT=agent, TMP=agent/'tmp', LOCK=agent/'promotion.lock',
            JOURNAL=agent/'promotion.json', RECOVERY_LOCK=agent/'recovery.lock', MANIFEST=path,
            STATUS=root/'analysis/renderer_recon_status.json', RESULTS=root/'recon/results',
            KNOWLEDGE=root/'recon/knowledge'))
        self.value['base'] = A.manifest_identity()
        delta = root / 'proposal.json'
        delta.write_text(json.dumps(self.value))
        scope = dict(kind='TU', id=TU, modules={M: {}}, tus=self.man['translation_units'][:1])
        self.enterContext(patch.object(A, 'resolve_scope', return_value=scope))
        self.enterContext(patch.object(A, 'manifest', return_value=A.suites.manifest('renderer', root)))
        self.enterContext(patch.object(A, 'canonical_inputs', return_value={}))
        self.enterContext(patch.object(L, 'load', return_value=self.ledger))
        self.enterContext(patch.object(L, 'status_report'))
        self.enterContext(patch.object(P, 'region_feedback', return_value=({},)))
        self.enterContext(patch.object(P.E, 'seed', return_value='unused'))
        self.enterContext(patch.object(P, 'retain_refusal', return_value='fixture'))
        self.calls = []
        def build(folder, pin_rev=None):
            label = (folder/'.label').read_text()
            self.calls.append(label)
            expected = '0x1009' if label == 'accept-base' else '0x1008'
            self.assertEqual(A.suites.manifest('renderer', folder)['translation_units'][0]['functions'][M][S], expected)
            return self.build(self.old if label == 'accept-base' else
                              repro if label == 'accept-repro' and repro else self.new)
        self.enterContext(patch.object(P.S, 'build', side_effect=build))
        return lambda **kwargs: P.promote(None, winner, tu_hint=TU, correction=delta, **kwargs)

    def test_journal_publishes_all_three_and_prevents_replay(self):
        run = self.fake_gate()
        result = run()
        self.assertEqual(self.calls, ['accept-base', 'accept-cand', 'accept-repro'])
        record = self.root / result['correction']['record']
        self.assertEqual(json.loads(record.read_text())['row_changes'], result['row_changes'])
        self.assertIn('0x1008', (self.root/'recon/state/toy.ren.tsv').read_text())
        self.assertIn('0x1008', A.MANIFEST.read_text())
        with self.assertRaisesRegex(ValueError, 'Stale manifest delta'):
            run()

    def test_rollback_restores_ledger_manifest_and_record(self):
        run = self.fake_gate()
        def fail(rel):
            if rel.startswith('recon/state/'):
                raise RuntimeError('test interruption')
        with self.assertRaisesRegex(RuntimeError, 'test interruption'):
            run(failpoint=fail)
        self.assertFalse(list((A.MANIFEST.parent/'corrections').glob('*.json')))
        self.assertNotIn('0x1008', (self.root/'recon/state/toy.ren.tsv').read_text())
        self.assertNotIn('0x1008', A.MANIFEST.read_text())
        self.assertFalse(A.JOURNAL.exists())

    def test_reproduction_drift_refuses_before_publication(self):
        run = self.fake_gate(repro=self.old)
        with self.assertRaisesRegex(RuntimeError, 'not reproducible'):
            run()
        self.assertEqual(len(self.calls), 3)
        self.assertFalse((A.MANIFEST.parent/'corrections').exists())
        self.assertNotIn('0x1008', A.MANIFEST.read_text())

    def test_classification_has_no_binding_authority(self):
        self.strict_old()
        inv = self.root / 'analysis' / 'engine_functions.json'
        inv.parent.mkdir()
        r = dict(module=M, rva='0x1008', size=8, state='THIRD_PARTY_EXTERNAL',
                 names=[dict(source='library_symbol', name='old')])
        inv.write_text(json.dumps(dict(functions=[r])))
        self.op['classification'] = dict(rva='0x1008', size=8, old=r['state'], new='FIRST_PARTY_LIBRARY')
        self.man['translation_units'][0]['lib'] = 'toy'
        with patch.object(A.suites, 'oracle_root', return_value=self.root), patch.object(engverify, 'ROOT', self.root):
            audit = self.review()
            audit.check(self.build(self.new))
            new_state = A.suites.inventory_state(r, audit.man['modules'][M])
            self.assertEqual(new_state, 'FIRST_PARTY_LIBRARY')
            r['discovered_state'], r['state'] = r['state'], new_state
            inv.write_text(json.dumps(dict(functions=[r])))
            self.assertEqual(engverify.load_atlas_names(M), {0x1008: ['old']})
        with self.assertRaisesRegex(ValueError, 'library member'):
            C.check_inventory(dict(self.op['classification'], new='THIRD_PARTY_EXTERNAL'),
                              self.man, M, K, 0x1008, 8, {}, {})


if __name__ == '__main__':
    unittest.main(verbosity=2, warnings='ignore')
