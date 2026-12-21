"""Synthetic PE and COFF fixtures. No historical tools, game bytes or canonical writes."""
from copy import deepcopy
import json
import os
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch
from types import SimpleNamespace

import agentlib as A
import correction as C
import coff_alias
import discarded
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

    def test_alias_proposal_cannot_edit_or_relocate_a_row(self):
        self.op['alias'] = dict(object=O, section=3, offset=0, names=['.data1', 'eh'], size=32,
                                rva='0x2000', sha256='a'*64)
        with self.assertRaisesRegex(ValueError, 'binding alone'):
            self.apply()
        self.op['evidence']['caller'] = None
        self.op['old'] = dict(self.op['new'], row=['CODEGEN_EQUIVALENT', '0x1008', 8])
        self.man['translation_units'][0]['functions'][M][S] = '0x1008'
        man, _ = self.apply()
        self.assertEqual(man['modules'][M]['coff_aliases'], [self.op['alias']])
        for change in (dict(object='v.obj'), dict(offset=1), dict(names=['eh', 'eh']), dict(section=0)):
            with patch.dict(self.op['alias'], change), self.assertRaisesRegex(ValueError, 'alias identity'):
                self.apply()
        self.man['modules'][M]['coff_aliases'] = [dict(self.op['alias'], object='v.obj', rva='0x2010')]
        with self.assertRaisesRegex(ValueError, 'overlapping'):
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

    def fixed_fixture(self):
        self.image.FILE_HEADER = SimpleNamespace(Characteristics=1)
        self.image.OPTIONAL_HEADER = SimpleNamespace(ImageBase=0x400000, DATA_DIRECTORY=
            [None]*5 + [SimpleNamespace(VirtualAddress=0, Size=0)])
        self.caller.data = b'\x68' + bytes(4) + b'xyz'
        self.caller.refs = [(1, 1, 6)]
        self.image.sections[0].data = b'prefix__' + DATA + b'\x68' + struct.pack('<I', 0x401008) + b'xyz'
        self.path.write_bytes(self.image.sections[0].data)
        self.op['evidence']['native'] = C.Native(self.path).span(0x1008, 8, [0x1009])

    def test_fixed_dir32_requires_original_operand_and_exact_fixup(self):
        self.fixed_fixture()
        proof = self.review().check(self.build(self.new))[0]
        self.assertEqual(proof['caller_reference'], ['FIXED_DIR32', '0x1011', '08104000', S])
        for refs in ([], [(1, 1, 6)]*2, [(2, 1, 6)], [(1, 1, 20)]):
            with patch.object(self.caller, 'refs', refs), self.assertRaises(ValueError):
                self.review().check(self.build(self.new))
        with patch.object(self.caller, 'data', b'\x68\x01\0\0\0xyz'), self.assertRaises(ValueError):
            self.review().check(self.build(self.new))
        self.image.sections[0].data = self.image.sections[0].data.replace(b'\x08\x10', b'\x09\x10')
        with self.assertRaisesRegex(ValueError, 'fixed DIR32'):
            self.review().check(self.build(self.new))

    def test_fixed_dir32_cannot_replace_highlow_or_change_caller(self):
        self.fixed_fixture()
        candidate = self.build(self.new)
        candidate['status'][M]['results'][0]['checks'].append(['extra', '0x1234', 'bind'])
        with self.assertRaisesRegex(ValueError, 'changed fixed'):
            self.review().check(candidate)
        self.image.FILE_HEADER.Characteristics = 0
        with self.assertRaisesRegex(ValueError, 'native operand'):
            self.review().check(self.build(self.new))
        self.image.FILE_HEADER.Characteristics = 1
        self.image.OPTIONAL_HEADER.DATA_DIRECTORY[5].VirtualAddress = 0x2000
        with self.assertRaisesRegex(ValueError, 'relocation directory'):
            self.review()

    def test_dir32_swapped_or_unqualified_local_refused(self):
        self.fixed_fixture()
        self.body.symbols[0]['class'] = 3
        with self.assertRaisesRegex(ValueError, 'caller identity'):
            self.review().check(self.build(self.new))
        self.caller.symbols[1].update({'class': 3, 'section': 2, 'name': 'other'})
        with self.assertRaisesRegex(ValueError, 'caller identity'):
            self.review().check(self.build(self.new))

    def comdat(self, name):
        body = Section(name, DATA)
        body.sections[0]['flags'] |= 0x1000
        body.symbols.append(dict(name='.text', section=1, value=0, index=1,
                                 naux=1, type=0, **{'class': 3}))
        obj, i, fs, data, mask = body.fixture()
        # A section-definition auxiliary record at table + 2 entries.
        obj.data = bytes(8) + struct.pack('<I', 20) + bytes(44) + struct.pack('<IH8xB3x', 8, 0, 2)
        return obj, i, fs, data, mask

    def retirement_fixture(self):
        self.strict_old()
        del self.man['translation_units'][0]['functions'][M][S]
        self.op['old']['fact'] = None
        self.op['new'].update(row=None, fact=None)
        self.ledger['images'][M].append(['v.obj', S, '0x1008', 8, EXACT, V])
        self.op['evidence']['cases'] = self.controls()
        sec = self.comdat(S)
        self.copy = deepcopy(sec)
        base, cand = self.build(self.old), self.build(None)
        for b in (base, cand):
            b['status'][M]['results'].append(row(S, 0x1008, 8, 'v.obj'))
        self.enterContext(patch.object(C, 'section', side_effect=lambda b, k: sec if k == K else self.copy))
        return base, cand

    def test_retirement_reports_strict_loss_and_exact_survivors(self):
        base, cand = self.retirement_fixture()
        review = self.review(base)
        proof, = review.check(cand)
        self.assertEqual(proof['status'], 'RETIRED_COMDAT')
        self.assertEqual(proof['retained'], [[M, 'v.obj', S]])
        self.assertEqual(proof['physical_loss'], 0)
        self.assertEqual(review.transitions(cand), [dict(key=list(K), accepted=C.fact(self.old),
                                                         baseline=C.fact(self.old), candidate=None)])

    def test_retirement_cannot_lose_or_shift_last_cover(self):
        base, cand = self.retirement_fixture()
        for change in (dict(size=7), dict(rva='0x1007'), dict(status='UNPROVEN'), dict(qfunc='v.obj!f')):
            with patch.dict(cand['status'][M]['results'][-1], change), self.assertRaises(ValueError):
                self.review(base).check(cand)
        cand['status'][M]['results'].pop()
        with self.assertRaisesRegex(ValueError, 'retained external COMDAT'):
            self.review(base).check(cand)

    def test_retirement_cannot_substitute_linkage_selection_or_graph(self):
        base, cand = self.retirement_fixture()
        obj = self.copy[0]
        for mut in (patch.dict(obj.symbols[0], {'class': 3}), patch.dict(obj.sections[0], flags=32),
                    patch.object(obj, 'data', obj.data[:-4]+b'\x01\0\0\0'),
                    patch.dict(cand['status'][M]['bindings'], {S: '0x1007'}),
                    patch.dict(cand['status'][M]['results'][0], checks=[]),
                    patch.dict(cand['status'][M]['results'][-1], checks=[['other', '0x1008', 'bind']])):
            with mut, self.assertRaises(ValueError):
                self.review(base).check(cand)
        self.copy = (*self.copy[:3], b'abcdefgX', self.copy[-1])
        with self.assertRaisesRegex(ValueError, 'bytes differ'):
            self.review(base).check(cand)

    WITNESS = dict(file=TU, change='shared header instead of a local copy', witness='Shogo Mac 0x1234')

    def discarded_fixture(self):
        """f in u.obj was strict and differs in the candidate; v.obj keeps the exact copy. g is the new match."""
        self.strict_old()
        del self.man['translation_units'][0]['functions'][M][S]
        self.new = dict(obj=O, func=S, status='UNPROVEN', size=8, expected=None, problems=[])
        self.op['old']['fact'] = None
        self.op['new'].update(row=C.fact(self.new), fact=None)
        self.op['discarded'] = dict(source=[dict(self.WITNESS)])
        self.ledger['images'][M].append(['v.obj', S, '0x1008', 8, EXACT, V])
        self.op['evidence']['cases'] = self.controls()
        exact, differing, gain = self.comdat(S), self.comdat(S), Section('g', b'prefix__').fixture()
        self.sections = {'exact': exact, 'differing': (*differing[:3], b'abcdefgX', differing[4]), 'g': gain}
        base, cand = self.build(self.old), self.build(self.new)
        for b in (base, cand):
            b['status'][M]['results'].append(row(S, 0x1008, 8, 'v.obj'))
        cand['status'][M]['results'].append(row('g', 0x1000, 8))
        self.enterContext(patch.object(C, 'section', side_effect=lambda b, k: self.sections[
            'g' if k[2] == 'g' else 'differing' if b is cand and k == K else 'exact']))
        self.pick = dict(object='v.obj', rva='0x2000')
        return base, cand

    def discarded_review(self, base):
        man, report = self.apply()
        return C.Review(dict(report, value=self.value, manifest=man), SOURCE, self.ledger, base, self.man,
                        link=lambda built, module, symbols, section: {n: self.pick for n in symbols})

    def test_discarded_copy_may_differ_when_the_linker_keeps_an_exact_one(self):
        base, cand = self.discarded_fixture()
        review = self.discarded_review(base)
        proof = review.check(cand)[0]
        self.assertEqual((proof['status'], proof['linked_object'], proof['retained'], proof['physical_loss']),
                         ('DIVERGENT_DISCARDED_COPY', 'v.obj', [[M, 'v.obj', S]], 0))
        self.assertNotEqual(proof['differing_code_sha256'], proof['code_sha256'])
        self.assertIn(dict(key=list(K), accepted=C.fact(self.old), baseline=C.fact(self.old), candidate=['UNPROVEN', None, 8]),
                      review.transitions(cand))

    def test_discarded_copy_needs_the_linker_to_select_an_exact_copy(self):
        base, cand = self.discarded_fixture()
        for obj in (O, 'other.obj'):
            self.pick = dict(object=obj, rva='0x2000')
            with self.assertRaisesRegex(ValueError, 'linker selects'):
                self.discarded_review(base).check(cand)

    def test_discarded_copy_needs_an_unchanged_exact_survivor(self):
        base, cand = self.discarded_fixture()
        kept = cand['status'][M]['results'][2]
        self.assertEqual(kept['obj'], 'v.obj')
        for change in (dict(status='UNPROVEN'), dict(status='FUNCTION_MATCH_STRICT'), dict(size=7), dict(rva='0x1007'),
                       dict(checks=[['other', '0x1008', 'bind']])):
            with patch.dict(kept, change), self.assertRaises(ValueError):
                self.discarded_review(base).check(cand)

    def test_discarded_copy_may_not_lose_the_survivor_but_may_gain_another(self):
        base, cand = self.discarded_fixture()
        results = cand['status'][M]['results']
        results.append(row(S, 0x1008, 8, 'w.obj'))
        self.discarded_review(base).check(cand)
        del results[-1], results[2]
        with self.assertRaisesRegex(ValueError, 'exact copies in other objects'):
            self.discarded_review(base).check(cand)

    def test_discarded_copy_must_stay_the_same_definition(self):
        base, cand = self.discarded_fixture()
        for part in ('exact', 'differing'):         # both copies call x: one REL32 at offset 0, recorded in the COMDAT header
            sec = self.sections[part]
            obj = sec[0]
            obj.symbols.append(dict(name='x', section=0, value=0, type=32, index=3, **{'class': 2}))
            obj.refs, obj.data = [(0, 3, 20)], obj.data[:-18] + struct.pack('<IH8xB3x', 8, 1, 2)
            self.sections[part] = (*sec[:4], [0, 0, 0, 0, 1, 1, 1, 1])
        self.discarded_review(base).check(cand)
        obj = self.sections['differing'][0]
        for mut in (patch.dict(obj.symbols[-1], name='y'), patch.dict(obj.sections[0], flags=obj.sections[0]['flags'] | 0x400000)):
            with mut, self.assertRaisesRegex(ValueError, 'same definition'):
                self.discarded_review(base).check(cand)

    def test_the_only_copy_of_a_function_may_not_differ(self):
        base, cand = self.discarded_fixture()
        self.ledger['images'][M].pop()
        self.op['evidence']['cases'] = self.controls()
        for b in (base, cand):
            del b['status'][M]['results'][2]
        with self.assertRaisesRegex(ValueError, 'exact copies in other objects'):
            self.discarded_review(base).check(cand)

    def test_a_static_or_different_function_is_no_discarded_copy(self):
        base, cand = self.discarded_fixture()
        for part in ('exact', 'differing'):
            obj = self.sections[part][0]
            for mut in (patch.dict(obj.symbols[0], {'class': 3}), patch.dict(obj.sections[0], flags=32),
                        patch.object(obj, 'data', obj.data[:-4] + b'\x01\0\0\0')):
                with mut, self.assertRaises(ValueError):
                    self.discarded_review(base).check(cand)
        with patch.object(self.sections['differing'][0], 'refs', [(0, 0, 20)]), self.assertRaises(ValueError):
            self.discarded_review(base).check(cand)

    def test_discarded_copy_keeps_bindings_callers_and_all_other_functions(self):
        base, cand = self.discarded_fixture()
        st = cand['status'][M]
        for mut in (patch.dict(st['bindings'], {S: '0x1007'}), patch.dict(st['conflicts'], {S: ['0x1007', '0x1008']}),
                    patch.dict(st['results'][0], checks=[]), patch.dict(st['results'][0], status='UNPROVEN')):
            with mut, self.assertRaises(ValueError):
                self.discarded_review(base).check(cand)

    def test_discarded_copy_needs_more_matching_original_bytes(self):
        base, cand = self.discarded_fixture()
        cand['status'][M]['results'].pop()
        with self.assertRaisesRegex(ValueError, 'more original bytes'):
            self.discarded_review(base).check(cand)

    def test_discarded_copy_needs_a_source_witness_for_every_edited_file(self):
        self.discarded_fixture()
        for spec in ({}, dict(source=[]), dict(source=[dict(self.WITNESS, witness=' ')]), dict(source=[dict(file=TU)]),
                     dict(source=[self.WITNESS], note='x')):
            self.op['discarded'] = spec
            with self.assertRaises(ValueError):
                self.apply()
        self.op['discarded'] = dict(source=[self.WITNESS])
        patch_ = json.dumps(dict(edits=[dict(file=TU), dict(file=V)])).encode()
        unit = dict(value=dict(candidate_sha256=A.sha(patch_)), corrections=[self.op])
        with self.assertRaisesRegex(ValueError, 'every edited file'):
            C.check_submission(unit, patch_, dict(tus=[]), True)
        self.op['discarded']['source'].append(dict(self.WITNESS, file=V))
        C.check_submission(unit, patch_, dict(tus=[]), True)

    def test_discarded_copy_cannot_hide_another_change(self):
        self.discarded_fixture()
        for new in (['CODEGEN_EQUIVALENT', '0x1008', 8], ['CONTENT_EQUIVALENT_AMBIGUOUS', '0x1008', 8], ['IGNORED', None, 8], None):
            self.op['new']['row'] = new
            with self.assertRaisesRegex(ValueError, 'strict to UNPROVEN'):
                self.apply()

    def test_without_the_record_a_differing_copy_is_still_refused(self):
        base, cand = self.discarded_fixture()
        del self.op['discarded']
        with self.assertRaises(ValueError):
            self.discarded_review(base).check(cand)
        self.assertTrue(L.compare(L.expand(self.ledger), cand['status']))

    def fold_fixture(self):
        unit, peer = self.man['translation_units']
        del unit['functions'][M][S]
        unit['ignore'] = {M: [S]}
        peer['functions'][M]['g'] = '0x1008'
        self.old = dict(obj=O, func=S, status='IGNORED', size=8)
        self.op['old'].update(fact=['ignore', S, None], row=C.fact(self.old))
        self.ledger['images'][M].append(['v.obj', 'g', '0x1008', 8, EXACT, V])
        self.op['evidence'].update(cases=self.controls(), native=self.native.span(0x1008, 8, []))
        base, cand = self.build(self.old), self.build(self.new)
        for b in (base, cand):
            b['status'][M]['results'].append(row('g', 0x1008, 8, 'v.obj'))
        cand['status'][M]['bindings'].update(g='0x1008', _folded={'0x1008': [S, 'g']})
        self.bodies = {S: self.comdat(S), 'g': self.comdat('g')}
        self.enterContext(patch.object(C, 'section', side_effect=lambda b, k:
                                     self.caller.fixture() if k[2] == 'call' else self.bodies[k[2]]))
        return base, cand

    def test_exact_fold_adds_a_name_without_claiming_physical_bytes(self):
        base, cand = self.fold_fixture()
        man, info = self.apply()
        self.assertEqual(info['folded'][0]['shared'][S], ['g ('+V+')'])
        self.assertEqual(man['translation_units'][1]['functions'][M], {'g': '0x1008'})
        audit = self.review(base)
        proof, = audit.check(cand)
        self.assertEqual(proof['fold']['retained'], [[M, 'v.obj', 'g']])
        self.assertEqual(proof['fold']['physical_gain'], 0)
        self.assertEqual(audit.transitions(cand), [dict(key=list(K), accepted=None,
                          baseline=['IGNORED', None, 8], candidate=[EXACT, '0x1008', 8])])

    def test_fold_requires_named_strict_caller_and_no_extra_binding(self):
        base, cand = self.fold_fixture()
        for mut in (patch.dict(self.op['evidence'], caller=None),
                    patch.dict(self.caller.symbols[1], name='g'),
                    patch.dict(cand['status'][M]['bindings'], extra='0x1008'),
                    patch.dict(cand['status'][M]['bindings'], _folded_empty_unreconstructed={'0x1008': ['g']}),
                    patch.dict(base['status'][M]['results'][0], status='CODEGEN_EQUIVALENT')):
            with mut, self.assertRaises(ValueError):
                self.review(base).check(cand)

    def test_fold_refuses_different_comdat_and_unproved_locator(self):
        base, cand = self.fold_fixture()
        for mut in (patch.dict(self.bodies['g'][0].symbols[0], {'class': 3}),
                    patch.dict(self.bodies[S][0].sections[0], flags=32),
                    patch.dict(self.bodies, g=(*self.bodies['g'][:3], b'abcdefgX', self.bodies['g'][-1])),
                    patch.dict(cand['status'][M]['results'][-1], checks=[['other', '0x1008', 'bind']]),
                    patch.dict(self.man['translation_units'][1]['functions'][M], other='0x1008')):
            with mut, self.assertRaises(ValueError):
                self.review(base).check(cand)

    def test_fold_refuses_partial_overlap_missing_or_changed_peer(self):
        base, cand = self.fold_fixture()
        for change in (dict(size=7), dict(rva='0x1007'), dict(status='UNPROVEN')):
            with patch.dict(cand['status'][M]['results'][-1], change), self.assertRaises(ValueError):
                self.review(base).check(cand)
        cand['status'][M]['results'].append(row('overlap', 0x1009, 7))
        with self.assertRaisesRegex(ValueError, 'exact-span'):
            self.review(base).check(cand)
        cand['status'][M]['results'].pop()
        cand['status'][M]['results'].pop()
        with self.assertRaisesRegex(ValueError, 'exact-span'):
            self.review(base).check(cand)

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

    def paired_rename(self):
        self.strict_old()
        self.op['new'].update(symbol='g', fact=['functions', 'g', '0x1008'])
        self.man['translation_units'][1]['ignore'] = {M: [S]}
        ignored = dict(row(S, 0x1008, 8, 'v.obj'), status='IGNORED')
        copy_op = deepcopy(self.op)
        copy_op['accepted'] = None
        for side_name, name in [('old', S), ('new', 'g')]:
            copy_op[side_name].update(tu=V, object='v.obj', symbol=name,
                                      fact=['ignore', name, None], row=C.fact(ignored))
        self.value['ops'].insert(0, copy_op)
        base, cand = self.build(self.old), self.build(row('g', 0x1008, 8))
        base['status'][M]['results'].append(ignored)
        cand['status'][M]['results'].append(dict(ignored, func='g', qfunc='g'))
        self.enterContext(patch.object(C, 'section', side_effect=lambda _, k: Section(k[2], DATA).fixture()))
        return base, cand

    def test_ignored_copy_and_strict_definition_can_be_renamed_together(self):
        base, cand = self.paired_rename()
        self.assertEqual(len(self.review(base).check(cand)), 2)

    def test_ignored_rename_requires_same_strict_definition(self):
        base, cand = self.paired_rename()
        peer = cand['status'][M]['results'][1]
        for change in (dict(func='h', qfunc='h'), dict(status='UNPROVEN'),
                       dict(status='FUNCTION_MATCH_STRICT'), dict(rva='0x1009'), dict(size=7)):
            with self.subTest(change=change):
                candidate = deepcopy(cand)
                changed = dict(peer, **change)
                candidate['status'][M]['results'][1] = changed
                self.op['new'].update(symbol=changed['func'], row=C.fact(changed),
                                      fact=['functions', changed['func'], changed['rva']])
                with self.assertRaisesRegex(ValueError, 'retained strict external'):
                    self.review(base).check(candidate)

    def test_ignored_rename_refuses_dropped_definition(self):
        base, cand = self.paired_rename()
        self.op['new'] = dict(self.op['old'], row=None, fact=None)
        del cand['status'][M]['results'][1]
        with self.assertRaisesRegex(ValueError, 'retained strict external'):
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
        with self.assertRaisesRegex(ValueError, 'stale old manifest fact'):
            run()

    def test_discarded_copy_is_published_with_the_list_and_checked_again_later(self):
        base, cand = self.discarded_fixture()
        self.op['discarded']['source'][0]['file'] = A.tu_text_path(self.man['translation_units'][0])
        run = self.fake_gate()
        copies = {'accept-base': base}
        self.enterContext(patch.object(P.S, 'build', side_effect=lambda folder, pin_rev=None: deepcopy(
            copies.get((folder / '.label').read_text(), cand))))
        self.enterContext(patch.object(C, 'section', side_effect=lambda b, k: self.sections[
            'g' if k[2] == 'g' else 'differing' if k == K and L.rows(b['status'])[K]['status'] == 'UNPROVEN' else 'exact']))
        self.enterContext(patch.object(P, 'correction_section', C.section))
        self.enterContext(patch.object(P, 'reproducibility_status', lambda s: {m: v['results'] for m, v in s.items()}))
        self.enterContext(patch.object(discarded, 'linked', side_effect=lambda b, m, names, s: {n: self.pick for n in names}))
        result = run(verify_only=True)
        self.assertFalse((self.root / discarded.TABLE).exists())
        result = run()
        listed, = discarded.load(self.root)
        self.assertEqual([listed[c] for c in discarded.COLUMNS[:7]], [M, O, S, '0x1008', '8', EXACT, 'v.obj'])
        self.assertTrue((self.root / A.suites.correction_path('renderer', listed['correction'] + '.json', self.root)).exists())
        self.assertNotIn('\t'.join((O, S)), (self.root / 'recon/state/toy.ren.tsv').read_text())
        self.assertIn('no longer counted as strict', Path(result['review_card']).read_text())
        # An unrelated later promotion: the copy still differs, and the linker now selects it.
        self.pick = dict(object=O, rva='0x2000')
        with self.assertRaisesRegex(RuntimeError, 'not an exact copy'):
            discarded.verify(cand, discarded.load(self.root), None)

    def change_parent(self, relevant=False):
        man = json.loads(A.MANIFEST.read_bytes())
        if relevant:
            man['translation_units'][0]['functions'][M][S] = '0x1007'
        else:
            man['translation_units'][1]['functions'][M]['unrelated'] = '0x1020'
        A.MANIFEST.write_text(json.dumps(man))
        return A.manifest_identity()

    def test_refresh_preserves_unrelated_parent_fact_and_records_both_identities(self):
        run = self.fake_gate()
        path = self.root/'proposal.json'
        submitted = path.read_bytes()
        previous = A.load_delta(path, self.root, correction=True)
        current = self.change_parent()
        result = run()
        self.assertEqual(self.calls, ['accept-base', 'accept-cand', 'accept-repro'])
        self.assertEqual(path.read_bytes(), submitted)
        self.assertIn('unrelated', A.MANIFEST.read_text())
        delta = json.loads((self.root/result['correction']['record']).read_bytes())['manifest_delta']
        self.assertEqual(delta['content'], dict(self.value, base=current))
        self.assertEqual(delta['sha256'], A.sha(submitted))
        self.assertNotEqual(delta['identity'], previous['identity'])
        self.assertEqual(delta['revalidation'], dict(submitted_base=self.value['base'], current_base=current,
                                                    submitted_identity=previous['identity']))

    def test_refresh_refuses_changed_disputed_fact_before_build(self):
        run = self.fake_gate()
        self.change_parent(relevant=True)
        with self.assertRaisesRegex(ValueError, 'stale old manifest fact'):
            run()
        self.assertFalse(self.calls)

    def test_refresh_refuses_changed_accepted_triple_baseline_controls_and_evidence(self):
        run = self.fake_gate()
        current = self.change_parent()
        for field in ('claim', 'baseline', 'controls', 'native'):
            old = deepcopy(self.ledger['images'][M])
            if field == 'claim':
                old.append([O, S, '0x1008', 8, EXACT, TU])
            if field == 'controls':
                old.append(['v.obj', 'g', '0x1000', 8, EXACT, V])
            with self.subTest(field=field), patch.dict(self.ledger['images'], {M: old}), \
                    patch.dict(self.old, size=7 if field == 'baseline' else 8), \
                    patch.object(self.image.sections[0], 'data', b'X'*24 if field == 'native' else self.path.read_bytes()):
                self.calls.clear()
                with self.assertRaises(ValueError):
                    run()
                self.assertEqual(self.calls, ['accept-base'])
                self.assertEqual(A.manifest_identity(), current)

    def test_refresh_refuses_candidate_drift_and_stale_whole_file(self):
        run = self.fake_gate()
        self.change_parent()
        (self.root/'win.cpp').write_bytes(b'void changed() {}\n')
        with self.assertRaisesRegex(ValueError, 'candidate bytes'):
            run()
        (self.root/'win.cpp').write_bytes(SOURCE)
        (self.root/TU).write_bytes(b'void f() { /* later owner */ }\n')
        with self.assertRaisesRegex(ValueError, 'source preimage'):
            run()
        self.assertFalse(self.calls)

    def test_refresh_whole_file_with_explicit_preimage_and_wrong_pin(self):
        run = self.fake_gate()
        self.change_parent()
        original = b'void f() { /* original */ }\n'
        (self.root/TU).write_bytes(original)
        proposal = self.root/'proposal.json'
        proposal.write_text(json.dumps(dict(self.value, source_sha256=A.sha(SOURCE))))
        with self.assertRaisesRegex(ValueError, 'source preimage'):
            run()
        proposal.write_text(json.dumps(dict(self.value, source_sha256=A.sha(original))))
        result = run(verify_only=True)
        self.assertIn('revalidation', result['manifest_delta'])
        self.assertEqual((self.root/TU).read_bytes(), original)

    def test_refresh_refuses_malformed_base_and_never_relaxes_normal_delta(self):
        self.fake_gate()
        path = self.root/'proposal.json'
        for base in ({}, {'recon/engine/manifest.json': '1'*64},
                     {'recon/renderer/manifest.json': 'bad'}, {'recon/renderer/manifest.json': '0'*64}):
            path.write_text(json.dumps(dict(self.value, base=base)))
            with self.assertRaisesRegex(ValueError, 'Stale manifest delta'):
                A.load_delta(path, self.root, correction=True)
        self.change_parent()
        path.write_text(json.dumps(self.value))
        with self.assertRaisesRegex(ValueError, 'Stale manifest delta'):
            A.load_delta(path, self.root)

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


class TestInventoryCorrection(unittest.TestCase):
    MODULE = 'Server.dll'

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.addCleanup(A.configure, A.SUITE)
        self.root = root = Path(tmp.name)
        agent = root / 'build/agent'
        self.enterContext(patch.multiple(A, ROOT=root, LOCK=agent/'promotion.lock',
            JOURNAL=agent/'promotion.json', RECOVERY_LOCK=agent/'recovery.lock',
            RESULTS=root/'recon/results', KNOWLEDGE=root/'recon/knowledge'))
        self.enterContext(patch.object(A.suites, 'oracle_root', return_value=root))
        self.enterContext(patch.object(A, 'canonical_inputs', return_value={}))
        self.enterContext(patch.object(P.S, 'build', side_effect=AssertionError('inventory ran a source build')))
        self.enterContext(patch.object(C.pefile, 'PE', side_effect=Image))
        self.enterContext(patch.dict(os.environ, {'B2_TOOLS': str(root)}))
        A.configure('engine')
        self.manifest = dict(modules={self.MODULE: {'image': self.MODULE}}, translation_units=[
            dict(source='peer.cpp', functions={self.MODULE: {'peer': '0x2ecc0'}},
                 not_linked={self.MODULE: ['missing']}, ignore={self.MODULE: ['ignored']})])
        A.MANIFEST.parent.mkdir(parents=True)
        A.MANIFEST.write_text(json.dumps(self.manifest))
        self.ledger = {'images': {self.MODULE: [['peer.obj', 'peer', '0x2ecc0', 188, EXACT, 'peer.cpp']]}}
        for rel, data in L.state_files(self.ledger).items():
            self.state_path = root / rel
            self.state_path.parent.mkdir(parents=True)
            self.state_path.write_bytes(data)
        A.STATUS.parent.mkdir()
        A.STATUS.write_text(json.dumps({self.MODULE: {'vtables': {'peer': '0x40000'}, 'results': []}}))

        # eng17 geometry over synthetic section contents. The peer begins just after the two strchr fragments.
        spans = [(0x2e070, 821, 'memmove.obj', 0x2e070, 821), (0x2e760, 14, 'atox.obj', 0x2e760, 16),
                 (0x2e7b0, 10, '87ctran.obj', 0x2e7b0, 20), (0x2e7ba, 10, '87ctran.obj', 0x2e7b0, 20),
                 (0x2ecb0, 5, 'strchr.obj', 0x2ecb0, 204), (0x2ecb5, 11, 'strchr.obj', 0x2ecb0, 204),
                 (0x2efd0, 7, 'trnsctrl.obj', 0x2efd0, 7), (0x3c2f0, 113, 'wcstombs.obj', 0x3c2f0, 128),
                 (0x2c940, 14, 'delete.obj', 0x2c940, 16), (0x2c9d0, 16, 'new.obj', 0x2c9d0, 16)]
        members, text = {}, bytearray(0x3c370 - 0x1000)
        for start, size, member, base, length in spans:
            if member in members:
                continue
            body = bytes([len(members) + 1]) * length
            reloc = b''
            linked = body
            if member == 'new.obj':
                body = b'\xe8' + bytes(4) + body[5:]
                linked = b'\xe8' + struct.pack('<i', -0x245) + body[5:]
                reloc = struct.pack('<IIH', 1, 0, 20)
            symbol = struct.pack('<8sIhHBB', b'target', 0, 0, 0, 2, 0) if reloc else b''
            header = struct.pack('<HHIIIHH', 0x14c, 1, 0, 60 + length + len(reloc), bool(symbol), 0, 0)
            flags = 0x500020 if member == 'delete.obj' else 0x20
            section = struct.pack('<8sIIIIIIHHI', b'.text', 0, 0, length, 60, 60 + length, 0,
                                  bool(reloc), 0, flags)
            members[member] = header + section + body + reloc + symbol
            text[base - 0x1000:base - 0x1000 + length] = linked
        archive = b'!<arch>\n' + b''.join(
            f'{member + "/":16}{"":32}{len(body):<10}`\n'.encode() + body + b'\n' * (len(body) % 2)
            for member, body in members.items())
        lib = root / 'msvc5_sp3/VC/LIB/LIBCMT.LIB'
        lib.parent.mkdir(parents=True)
        lib.write_bytes(archive)
        self.enterContext(patch.object(C, 'VC5_LIBCMT_SHA', A.sha(archive)))
        self.image = root / self.MODULE
        self.image.write_bytes(text)
        self.ops = [dict(op='classify', module=self.MODULE, reason='eng17 fixture',
                         classification=dict(rva=hex(start), size=size, old='UNKNOWN', new='THIRD_PARTY_EXTERNAL'),
                         evidence=dict(archive='LIBCMT.LIB', member=member, section=1,
                                       section_rva=hex(base), image_sha256=A.sha(text)))
                    for start, size, member, base, _ in spans]
        inv = [dict(module=self.MODULE, rva=hex(start), size=size, state='UNKNOWN') for start, size, *_ in spans]
        (root/'analysis/engine_functions.json').write_text(json.dumps(dict(functions=inv)))
        self.path = root / 'eng17.json'

    def run_inventory(self, verify_only=True):
        self.path.write_text(json.dumps(dict(version=1, suite='engine', base=A.manifest_identity(), ops=self.ops)))
        return P.promote(None, None, correction=self.path, verify_only=verify_only, allow_neutral=True)

    def test_eng17_check_and_journal(self):
        paths = (A.MANIFEST, self.state_path, A.STATUS)
        before = [p.read_bytes() for p in paths]
        check = self.run_inventory()
        proof = check['correction']['proofs']
        self.assertEqual(len(proof), 10)
        self.assertEqual(sum(p['classification']['size'] for p in proof), 1021)
        self.assertEqual(proof[-1]['fixups'], 1)
        record = self.root/check['correction']['record']
        self.assertFalse(record.exists())
        self.assertEqual([p.read_bytes() for p in paths], before)
        self.run_inventory(verify_only=False)
        self.assertEqual(json.loads(record.read_bytes())['row_changes'], [])
        new = json.loads(A.MANIFEST.read_bytes())
        self.assertEqual(len(new['modules'][self.MODULE].pop('classifications')), 10)
        self.assertEqual(new, self.manifest)
        self.assertEqual([p.read_bytes() for p in paths[1:]], before[1:])
        self.assertFalse(A.JOURNAL.exists())

    def test_missing_member_refuses(self):
        self.ops[-1]['evidence']['member'] = 'absent.obj'
        with self.assertRaisesRegex(ValueError, 'no matching archive member'):
            self.run_inventory()

    def dinput_fixture(self):
        path = self.root / 'dx5sdk/LIB/dinput.lib'
        path.parent.mkdir(parents=True)
        base, length, off = 0x683e0, 728, 724
        data = b'\x11' * off + bytes(4)
        reloc = struct.pack('<IIH', off, 0, 6)
        symbol = struct.pack('<8sIhHBB', b'array', 0, 1, 0, 3, 0)
        header = struct.pack('<HHIIIHH', 0x14c, 1, 0, 60 + length + len(reloc), 1, 0, 0)
        section = struct.pack('<8sIIIIIIHHI', b'.text', 0, 0, length, 60, 60 + length, 0, 1, 0, 0x20)
        body = header + section + data + reloc + symbol + struct.pack('<I', 4)
        path.write_bytes(b'!<arch>\n' + f'{"dilib3.obj/":16}{"":32}{len(body):<10}`\n'.encode() +
                         body + b'\n' * (len(body) % 2))
        self.enterContext(patch.object(C, 'DX5_DINPUT_SHA', A.sha(path.read_bytes())))
        end, following = base + length, 0x686c0
        image = bytearray(following + 16 - 0x1000)
        image[base-0x1000:end-0x1000] = data[:off] + struct.pack('<I', 0x400000 + base)
        image[end-0x1000:following-0x1000] = b'\xcc' * (following-end)
        image[following-0x1000:] = self.image.read_bytes()[0x2c940-0x1000:0x2c950-0x1000]
        self.image.write_bytes(image)

        class FixedImage(Image):
            OPTIONAL_HEADER = SimpleNamespace(ImageBase=0x400000, DATA_DIRECTORY=[
                SimpleNamespace(VirtualAddress=0, Size=0)] * 6)
            FILE_HEADER = SimpleNamespace(Characteristics=1)

        self.enterContext(patch.object(C.pefile, 'PE', side_effect=FixedImage))
        spans = [(base, 281), (0x68500, 121), (0x68580, 288), (0x686a0, 26)]
        self.ops = [dict(op='classify', module=self.MODULE, reason='DINPUT fixture',
                         classification=dict(rva=hex(start), size=size, old='UNKNOWN', new='THIRD_PARTY_EXTERNAL'),
                         evidence=dict(archive='DINPUT.LIB', member='dilib3.obj', section=1,
                                       section_rva=hex(base), image_sha256=A.sha(image))) for start, size in spans]
        self.ops[-1]['evidence']['next'] = dict(state='THIRD_PARTY_EXTERNAL', archive='LIBCMT.LIB',
                                               member='delete.obj', section=1, section_rva=hex(following))
        inv_path = self.root/'analysis/engine_functions.json'
        inv = [dict(module=self.MODULE, rva=hex(start), size=size, state='UNKNOWN') for start, size in spans]
        inv.append(dict(module=self.MODULE, rva=hex(following), size=16, state='THIRD_PARTY_EXTERNAL'))
        inv_path.write_text(json.dumps(dict(functions=inv)))
        return path, end

    def test_pinned_dinput_accepts_bounded_padding(self):
        self.dinput_fixture()
        proofs = self.run_inventory()['correction']['proofs']
        proof = proofs[-1]
        self.assertEqual(proof['archive'], 'DINPUT.LIB')
        self.assertEqual(sum(p['native']['size'] for p in proofs), 714)
        self.assertEqual(proof['padding']['native']['size'], 2)
        self.assertEqual(proof['padding']['fill'], 'cc')
        self.assertEqual(proof['next']['member'], 'delete.obj')
        self.assertEqual(proof['fixed_dir32'], {'0x686b4': {'symbol':'array','target':'0x683e0'}})

    def test_unpinned_dinput_refuses(self):
        path, _ = self.dinput_fixture()
        path.write_bytes(path.read_bytes() + b'altered')
        with self.assertRaisesRegex(ValueError, 'archive hash differs from repository pin'):
            self.run_inventory()

    def test_non_fill_padding_refuses(self):
        _, end = self.dinput_fixture()
        image = bytearray(self.image.read_bytes())
        image[end-0x1000+2] = 0x90  # Outside the classified row, inside the claimed gap.
        self.image.write_bytes(image)
        for op in self.ops:
            op['evidence']['image_sha256'] = A.sha(image)
        with self.assertRaisesRegex(ValueError, 'not documented CC fill'):
            self.run_inventory()

    def test_padding_without_following_witness_refuses(self):
        self.dinput_fixture()
        del self.ops[-1]['evidence']['next']
        with self.assertRaisesRegex(ValueError, 'needs a verified following member'):
            self.run_inventory()

    def test_member_literal_mismatch_refuses(self):
        data = bytearray(self.image.read_bytes())
        data[0x2ecc0 - 0x1000] ^= 1  # Outside the fragment, still inside its containing section.
        self.image.write_bytes(data)
        for op in self.ops:
            op['evidence']['image_sha256'] = A.sha(data)
        with self.assertRaisesRegex(ValueError, 'COFF bytes differ'):
            self.run_inventory()

    def test_strict_overlap_refuses(self):
        self.ledger['images'][self.MODULE][0][2] = '0x2ecbf'
        self.state_path.write_bytes(next(iter(L.state_files(self.ledger).values())))
        with self.assertRaisesRegex(ValueError, 'overlaps a strict row'):
            self.run_inventory()

    def test_mixed_record_refuses(self):
        self.ops.append({'op': 'correct', 'module': self.MODULE})
        with self.assertRaisesRegex(ValueError, 'requires only classify ops'):
            self.run_inventory()


LIBCMT = Path(r'C:\tools\msvc5_sp3/VC/LIB/LIBCMT.LIB')
CLIENT = Path(A.suites.input_path('assets/b2.1/Client.exe'))


@unittest.skipUnless(LIBCMT.exists() and CLIENT.exists(), 'needs the pinned archive and the original image')
class TestFixedLibcmt(unittest.TestCase):
    """Client.exe has no relocations: absolute operands decide between sections with equal literal bytes."""
    @classmethod
    def setUpClass(cls):
        cls.native = C.Native(CLIENT)
        cls.archive = C.inventory_archive('LIBCMT.LIB', 'THIRD_PARTY_EXTERNAL')

    def prove(self, member, section, rva):
        return C.inventory_member(self.native, dict(archive='LIBCMT.LIB', member='build\\intel\\mt_obj\\' + member,
                                                    section=section, section_rva=hex(rva)), self.archive)[0]

    def test_import_and_data_operands_resolve(self):
        sites = self.prove('mlock.obj', 11, 0x704b0)['fixed_dir32'].values()
        self.assertEqual({(s['symbol'], s['kind']) for s in sites},
                         {('__iob', 'data'), ('__imp__LeaveCriticalSection@4', 'import')})

    def test_other_import_refuses(self):
        with self.assertRaisesRegex(ValueError, 'fixed-base import differs'):
            self.prove('mlock.obj', 9, 0x704b0)     # _lock_file: same bytes, EnterCriticalSection

    def test_other_data_refuses(self):
        archive = self.archive
        name = '..\\build\\intel\\mt_obj\\intrncvt.obj'
        for section, ok in ((20, True), (18, False)):   # float and double format tables
            ev = dict(archive='LIBCMT.LIB', member=name, section=section, section_rva='0x78c30')
            if ok:
                self.assertIn('fixed_dir32', C.inventory_member(self.native, ev, archive)[0])
            else:
                with self.assertRaisesRegex(ValueError, 'fixed-base data differs'):
                    C.inventory_member(self.native, ev, archive)


class TestAlias(unittest.TestCase):
    """Run the actual verifier using synthetic COFF sections and raw PE HIGHLOW blocks."""
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.paths = [Path(tmp.name)/n for n in (O, 'other.obj')]
        for path in self.paths:
            path.write_bytes(path.name.encode())
        self.labels = ['.data1', 'eh']
        self.raw = bytearray(struct.pack('<5I', 0x1234, 12, 5, 0, 0x3f800000) + bytes(12))
        self.data = [b'\xb8'+bytes(4)+b'\xc3', b'\xd9\x05\x10\0\0\0\xc3', self.raw]
        self.relocs = [[(1, 3, 6)], [(2, 2, 6)], [(4, 2, 6), (8, 4, 6)]]
        self.obj = SimpleNamespace(
            sections=[dict(name='.text', flags=0x20, size=len(x)) for x in self.data[:2]] +
                     [dict(name='.data1', flags=0x500040, size=32)],
            symbols=[dict(index=j, name=n, section=s, type=32 if j < 2 else 0, naux=int(j == 2),
                          value=0, **{'class': 2 if j < 2 else 3})
                     for j, (n, s) in enumerate([(S, 1), ('reader', 2), ('.data1', 3), ('eh', 3), ('.text', 1)])],
            section_data=lambda i: self.data[i], relocs=lambda i: self.relocs[i])
        self.other = SimpleNamespace(sections=[self.obj.sections[2]],
                       symbols=[dict(self.obj.symbols[2], section=1)])
        self.enterContext(patch.object(engverify.coff, 'CoffObj', side_effect=lambda d:
                                      self.obj if d == O.encode() else self.other))
        self.enterContext(patch.object(engverify, 'load_atlas_names', return_value={}))
        self.text = Text(b'\xb8' + struct.pack('<I', 0x402000) + b'\xc3' + bytes(10) +
                         b'\xd9\x05' + struct.pack('<I', 0x402010) + b'\xc3')
        self.pool = Text(self.placed(0x2000))
        self.pool.VirtualAddress, self.pool.Characteristics = 0x2000, 0x40
        self.sites = [0x1001, 0x1012, 0x2004, 0x2008]
        self.expected = {(O, S): 0x1000, (O, 'reader'): 0x1010}
        self.spec = dict(object=O, section=3, names=self.labels, offset=0, rva='0x2000', size=32,
                         sha256=A.sha(self.pool.data))

    def placed(self, start):
        raw = bytearray(self.raw)
        struct.pack_into('<II', raw, 4, 0x400000+start+12, 0x401005)
        return bytes(raw)

    def verify(self, enabled=True):
        blocks = b''
        for page in (0x1000, 0x2000):
            entries = [0x3000 + site-page for site in self.sites if page <= site < page+4096]
            entries += [0]*(len(entries) % 2)
            blocks += struct.pack('<II', page, 8+2*len(entries)) + b''.join(struct.pack('<H', n) for n in entries)
        def image(rv, count):
            if rv == 0x3000:
                return blocks[:count]
            sec = self.pool if rv >= 0x2000 else self.text
            i = rv-sec.VirtualAddress
            return sec.data[i:i+count]
        directory = SimpleNamespace(VirtualAddress=0x3000, Size=len(blocks))
        pe = SimpleNamespace(sections=[self.text, self.pool], get_data=image,
             get_dword_at_rva=lambda r: int.from_bytes(image(r, 4), 'little'),
             OPTIONAL_HEADER=SimpleNamespace(ImageBase=0x400000, DATA_DIRECTORY=[None]*5+[directory]))
        with patch.object(engverify.pefile, 'PE', return_value=pe):
            return engverify.verify('fake', M, self.paths, self.expected, aliases=[self.spec] if enabled else [])

    def test_requires_proof_and_preserves_both_names(self):
        rows, _, conflicts = self.verify(False)
        self.assertEqual({r['status'] for r in rows}, {'CODEGEN_EQUIVALENT'})
        self.assertEqual(set(conflicts), {O+'!'+n for n in self.labels})
        rows, bindings, conflicts = self.verify()
        self.assertFalse(conflicts)
        self.assertEqual({r['status'] for r in rows}, {EXACT})
        self.assertEqual({bindings[O+'!'+n] for n in self.labels}, {'0x2000'})
        self.assertEqual(len(bindings['_coff_aliases']['0x2000']['readers']), 2)

    def test_refuse_shift_and_second_complete_placement(self):
        with patch.dict(self.spec, rva='0x2010'), self.assertRaisesRegex(ValueError, 'shifted'):
            self.verify()
        self.pool.data += self.placed(0x2020)
        self.pool.Misc_VirtualSize = 64
        self.sites.extend([0x2024, 0x2028])
        with self.assertRaisesRegex(ValueError, 'got 2'):
            self.verify()

    def test_refuse_second_owner_even_starting_outside(self):
        for start in (0x1ff0, 0x2000, 0x2010):
            with self.assertRaisesRegex(ValueError, 'overlapping data owner'):
                coff_alias.check_owners([('other.obj', self.other)], {'other.obj!.data1': {start}}, O, 2, 0x2000, 32)
        with patch.dict(self.obj.symbols[3], value=4), self.assertRaises(ValueError):
            self.verify()
        with patch.dict(self.obj.symbols[3], section=2), self.assertRaises(ValueError):
            self.verify()

    def test_wrong_unwind_self_pointer_or_unread_fill(self):
        for off in (4, 8, 31):
            self.raw[off] ^= 1
            with self.subTest(offset=off), self.assertRaises(ValueError):
                self.verify()
            self.raw[off] ^= 1
        self.raw[8] = 0  # valid instruction, wrong landing point
        with self.assertRaisesRegex(ValueError, 'placement'):
            self.verify()

    def test_missing_extra_or_duplicate_fixups(self):
        for site in list(self.sites):
            for sites in ([r for r in self.sites if r != site], self.sites+[site], self.sites+[0x201c]):
                with patch.object(self, 'sites', sites), self.assertRaises(ValueError):
                    self.verify()
        for bad in ([(4, 2, 6)], self.relocs[2]*2, [(4, 2, 6), (6, 4, 6)], [(4, 2, 6), (8, 4, 20)]):
            with patch.object(self, 'relocs', self.relocs[:2]+[bad]), self.assertRaises(ValueError):
                self.verify()

    def test_inbound_owner_and_every_addend(self):
        self.sites.append(0x1008)
        with patch.object(self.text, 'data', self.text.data[:8] + struct.pack('<I', 0x402018) + self.text.data[12:]), \
                self.assertRaisesRegex(ValueError, 'unowned native reference'):
            self.verify()
        self.sites.pop()
        self.data[1] = self.data[1].replace(b'\x10', b'\x14')
        with self.assertRaises(ValueError):
            self.verify()

    def test_unmatched_reader_keeps_status_and_requires_all_native_widths_and_offsets(self):
        def fld(address):
            return b'\xd9\x05' + struct.pack('<I', address)
        body = b'\x90' + fld(16) + fld(24) + b'\xc3'
        self.data.append(body)
        self.relocs.append([(3, 2, 6), (9, 2, 6)])
        self.obj.sections.append(dict(name='.text', flags=0x20, size=len(body)))
        self.obj.symbols.append(dict(name='init', index=5, section=4, type=32, value=0, **{'class': 2}))
        self.text.data = self.text.data.ljust(32, b'\x90') + fld(0x402018) + fld(0x402010) + b'\xc3\x90'
        self.text.Misc_VirtualSize = len(self.text.data)
        self.expected.update({(O, 'init'): 0x1020, (O, 'end'): 0x102e})
        self.sites += [0x1022, 0x1028]
        rows, bindings, _ = self.verify()
        self.assertEqual(next(r['status'] for r in rows if r['func'] == 'init'), 'UNPROVEN')
        self.assertEqual(len(bindings['_coff_aliases']['0x2000']['unmatched_native_reads']), 2)
        for altered in (b'\xdd\x05', b'\xd8\x0d'):
            changed = self.text.data[:32] + altered + self.text.data[34:]
            if altered[0] == 0xd8:
                changed = changed[:34] + b'\x10' + changed[35:]
            with patch.object(self.text, 'data', changed), self.assertRaises(ValueError):
                self.verify()
        with patch.dict(self.expected, {('other.obj', 'second'): 0x1020}), self.assertRaises(ValueError):
            self.verify()

    def test_absolute_equate_requires_real_fs_zero_mov(self):
        code = b'\x64\xa1'+bytes(4)
        obj = Section('call', code, [(2, 1, 6)])
        obj.symbols.append(dict(name='__except_list', index=1, section=0, value=0, **{'class': 2}))
        self.assertEqual(coff_alias.exception_offsets(obj, 0, code, code), {2})
        for other in (b'\x90'+code[1:], code[:-1]+b'\x01'):
            self.assertFalse(coff_alias.exception_offsets(obj, 0, other, other))


if __name__ == '__main__':
    unittest.main(verbosity=2, warnings='ignore')
