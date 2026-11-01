"""OURS: manifest deltas (reviewed TU split / merge / per-TU flags): validation and application, scoped identity
moves under the reviewed migration rule, scope/tree preparation and the promotion publish set with stubbed builds
(no compiler runs).  python scripts/agent/test_manifest_delta.py [--fast]"""
import json, os, shutil, sys, tempfile, unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agentlib as A
import scratch as S
import promote as P

FAST = '--fast' in sys.argv
L = A.ledgercheck
ONE, TWO, NEW = 'recon/renderer/x/one.cpp', 'recon/renderer/x/two.cpp', 'recon/renderer/x/new.cpp'
PART = ONE + '@one_part.obj'
MAN = {'modules': {'a.ren': {}, 'b.ren': {}}, 'include_dirs': [], 'libraries': {}, 'translation_units': [
    {'source': ONE, 'modules': ['a.ren', 'b.ren'],
     'functions': {'a.ren': {'f': '0x10', 'g': '0x20'}, 'b.ren': {'f': '0x110', 'g': '0x120'}},
     'not_linked': {'b.ren': ['k']}, 'ignore': {'a.ren': ['?dup@@YAXXZ']},
     'cflags': {'a.ren': '-O2 -Qip', 'b.ren': '-O2 -Qip'}},
    {'source': TWO, 'modules': ['a.ren'], 'functions': {'a.ren': {'h': '0x30'}}},
    {'source': ONE, 'object': 'one_part', 'modules': ['a.ren'], 'functions': {'a.ren': {}}}]}
EXISTS = lambda rel: rel in (ONE, TWO)
SPLIT = [{'op': 'add_tu', 'before': ONE, 'tu': {'source': NEW, 'modules': ['a.ren', 'b.ren'], 'functions': {},
                                                'cflags': {'a.ren': '-O2', 'b.ren': '-O2'}}},
         {'op': 'move_functions', 'from': ONE, 'to': NEW, 'functions': ['g', 'k']},
         {'op': 'set_flags', 'tu': ONE, 'cflags': {'a.ren': '-O1 -Qip', 'b.ren': None}}]


def apply(ops, files=None, man=MAN, exists=EXISTS, others=(), **header):
    return A.apply_delta(man, dict({'version': 1, 'ops': ops}, **({'files': files} if files is not None else {}), **header),
                         exists, others)


class ApplyTests(unittest.TestCase):
    def test_split_moves_facts_verbatim_in_link_order(self):
        before = json.dumps(MAN)
        man, report = apply(SPLIT, {NEW: 'candidates/x/new.cpp'})
        self.assertEqual(json.dumps(MAN), before)                       # the input manifest is not mutated
        self.assertEqual([A.tu_key(t) for t in man['translation_units']], [NEW, ONE, TWO, PART])
        new, one = man['translation_units'][:2]
        self.assertEqual(new['functions'], {'a.ren': {'g': '0x20'}, 'b.ren': {'g': '0x120'}})
        self.assertEqual(new['not_linked'], {'b.ren': ['k']})
        self.assertEqual(one['functions'], {'a.ren': {'f': '0x10'}, 'b.ren': {'f': '0x110'}})
        self.assertNotIn('not_linked', one)
        self.assertEqual(one['ignore'], {'a.ren': ['?dup@@YAXXZ']})
        self.assertEqual(one['cflags'], {'a.ren': '-O1 -Qip'})            # null restores the module default
        self.assertEqual((report['created'], report['touched'], report['removed']), ([NEW], [ONE], []))
        self.assertEqual(report['moved'], [{'op': 2, 'from': ONE, 'to': NEW, 'from_obj': 'one.obj', 'to_obj': 'new.obj',
                                            'to_modules': ['a.ren', 'b.ren'], 'functions': ['g', 'k'], 'emitted_only': []}])
        man, _ = apply([{'op': 'add_tu', 'after': TWO, 'tu': {'source': NEW, 'modules': ['a.ren']}}], {NEW: 'n.cpp'})
        self.assertEqual([A.tu_key(t) for t in man['translation_units']], [ONE, TWO, NEW, PART])

    def test_merge_removes_a_tu_whose_facts_all_moved(self):
        man, report = apply([{'op': 'move_functions', 'from': TWO, 'to': ONE, 'functions': ['h']},
                             {'op': 'remove_tu', 'tu': TWO, 'delete_source': True}])
        self.assertEqual([A.tu_key(t) for t in man['translation_units']], [ONE, PART])
        self.assertEqual(man['translation_units'][0]['functions']['a.ren'], {'f': '0x10', 'g': '0x20', 'h': '0x30'})
        self.assertEqual((report['touched'], report['removed'], report['deleted']), ([TWO, ONE], [TWO], [TWO]))
        # A second object of the same source keeps it; an emitted-only listing is left to delta_moves.
        _, report = apply([{'op': 'move_functions', 'from': ONE, 'to': PART, 'functions': ['?m@@YAXXZ']}])
        self.assertEqual(report['moved'][0]['emitted_only'], ['?m@@YAXXZ'])

    def test_refusals(self):
        dup = json.loads(json.dumps(MAN))
        dup['translation_units'][1]['functions']['a.ren']['f'] = '0x10'
        new = lambda **tu: {'op': 'add_tu', 'after': TWO, 'tu': dict({'source': NEW, 'modules': ['a.ren']}, **tu)}
        cases = [
            ('unknown op', [{'op': 'rename_tu', 'tu': ONE}], None, MAN),
            ('matches 0 manifest entries', [{'op': 'set_flags', 'tu': 'recon/renderer/x/none.cpp', 'cflags': {'a.ren': '-O2'}}], None, MAN),
            ('unknown fields', [{'op': 'set_flags', 'tu': ONE, 'cflags': {'a.ren': '-O2'}, 'defines': {}}], None, MAN),
            ('cflags maps modules', [{'op': 'set_flags', 'tu': TWO, 'cflags': {'b.ren': '-O2'}}], None, MAN),
            ('exactly one link position', [dict(new(), before=ONE)], {NEW: 'n.cpp'}, MAN),
            ('may use only', [new(toolchain={'a.ren': 'msvc5_sp3'})], {NEW: 'n.cpp'}, MAN),
            ('already exists', [{'op': 'add_tu', 'after': ONE, 'tu': {'source': TWO, 'modules': ['a.ren']}}], None, MAN),
            ('object names', [new(object='two')], {NEW: 'n.cpp'}, MAN),
            ('.cpp/.c path under', [new(source='scripts/x/new.cpp')], {'scripts/x/new.cpp': 'n.cpp'}, MAN),
            ('.cpp/.c path under', [new(source='recon/state/new.cpp')], {'recon/state/new.cpp': 'n.cpp'}, MAN),
            ('.cpp/.c path under', [new(source='recon/renderer/../engine/new.cpp')], None, MAN),
            ('.cpp/.c path under', [new(source='recon/renderer/x/new.h')], None, MAN),
            ('distinct images', [new(modules=['a.ren', 'z.ren'])], {NEW: 'n.cpp'}, MAN),
            ('generated-name', [new(functions={'a.ren': {'re:^___sti__new_cpp_': '0x50'}})], {NEW: 'n.cpp'}, MAN),
            ('generated-name', [{'op': 'move_functions', 'from': ONE, 'to': PART, 'functions': ['re:^___sti__one_cpp_']}], None, MAN),
            ('external dirs', [new(include_dirs=['C:/elsewhere'])], {NEW: 'n.cpp'}, MAN),
            ('exactly the new TU sources: missing', [new()], {}, MAN),
            ('unexpected', [new()], {NEW: 'n.cpp', TWO: 't.cpp'}, MAN),
            ('unexpected', SPLIT[2:], {'recon/renderer/include/x.h': 'x.h'}, MAN),
            ('would be lost', [{'op': 'move_functions', 'from': ONE, 'to': TWO, 'functions': ['f']}], None, MAN),
            ('still owns', [{'op': 'remove_tu', 'tu': TWO}], None, MAN),
            ('already in', [{'op': 'move_functions', 'from': ONE, 'to': TWO, 'functions': ['f']}], None,
             dict(dup, translation_units=[dict(dup['translation_units'][0], modules=['a.ren'], functions={'a.ren': {'f': '0x10'}},
                                               not_linked={}, cflags={})] + dup['translation_units'][1:])),
            ('duplicates', [new(functions={'a.ren': {'f': '0x50'}})], {NEW: 'n.cpp'}, MAN),
            ('duplicates', [new(functions={'a.ren': {'z': '0x10'}})], {NEW: 'n.cpp'}, MAN),
            ('cannot delete', [{'op': 'remove_tu', 'tu': PART, 'delete_source': True}], None, MAN),
            ('distinct from/to', [{'op': 'move_functions', 'from': ONE, 'to': ONE, 'functions': ['f']}], None, MAN),
            ('second time', [{'op': 'move_functions', 'from': ONE, 'to': PART, 'functions': ['?m@@YAXXZ']},
                             {'op': 'move_functions', 'from': PART, 'to': TWO, 'functions': ['?m@@YAXXZ']}], None, MAN),
        ]
        for message, ops, files, man in cases:
            with self.subTest(message=message, ops=ops):
                with self.assertRaisesRegex(ValueError, message):
                    apply(ops, files, man)
        with self.assertRaisesRegex(ValueError, 'version 1'):
            A.apply_delta(MAN, {'ops': SPLIT}, EXISTS)
        with self.assertRaisesRegex(ValueError, 'unknown fields'):
            apply(SPLIT, {NEW: 'n.cpp'}, extra=1)
        with self.assertRaisesRegex(ValueError, 'cannot delete'):               # source of another suite's TU
            apply([{'op': 'move_functions', 'from': TWO, 'to': ONE, 'functions': ['h']},
                   {'op': 'remove_tu', 'tu': TWO, 'delete_source': True}], others={TWO})


class LoadTests(unittest.TestCase):
    def setUp(self):
        self.suite = A.SUITE
        A.configure('renderer')
        self.root = Path(tempfile.mkdtemp(prefix='delta-load-'))
        (self.root / 'recon/renderer/x').mkdir(parents=True)
        (self.root / 'recon/renderer/manifest.json').write_text(json.dumps(MAN, indent=1) + '\n')
        for rel in (ONE, TWO):
            (self.root / rel).write_text('// %s\n' % rel)
        (self.root / 'cand').mkdir()
        (self.root / 'cand/new.cpp').write_bytes(b'// new unit\n')

    def tearDown(self):
        A.configure(self.suite)
        shutil.rmtree(self.root, ignore_errors=True)

    def delta(self, **changes):
        value = dict({'version': 1, 'suite': 'renderer', 'description': 'split', 'base': A.manifest_identity(self.root),
                      'ops': SPLIT, 'files': {NEW: 'cand/new.cpp'}}, **changes)
        path = self.root / ('delta-%d.json' % len(list(self.root.glob('delta-*.json'))))
        path.write_text(json.dumps(value))
        return path

    def test_base_suite_files_and_identity(self):
        info = A.load_delta(self.delta(), self.root)
        self.assertEqual(info['files'], {NEW: b'// new unit\n'})
        self.assertEqual(info['manifest']['translation_units'][0]['source'], NEW)
        self.assertEqual(set(info['value']['base']), {'recon/renderer/manifest.json'})
        path = self.delta()
        first = A.load_delta(path, self.root)
        (self.root / 'cand/new.cpp').write_bytes(b'// changed unit\n')
        second = A.load_delta(path, self.root)
        self.assertEqual(first['sha256'], second['sha256'])
        self.assertNotEqual(first['identity'], second['identity'])          # candidate contents are part of it
        for changes, message in (({'base': {'recon/renderer/manifest.json': '0' * 64}}, 'Stale manifest delta'),
                                 ({'base': {}}, 'Stale manifest delta'),
                                 ({'suite': 'engine'}, 'names suite'),
                                 ({'files': {NEW: 'cand/missing.cpp'}}, 'not found')):
            with self.subTest(changes=changes):
                with self.assertRaisesRegex(ValueError, message):
                    A.load_delta(self.delta(**changes), self.root)
        (self.root / 'recon/renderer/manifest_extra.json').write_text('{"translation_units": []}\n')
        with self.assertRaisesRegex(ValueError, 'Stale manifest delta'):         # every manifest fragment is part of the base
            A.load_delta(self.delta(base={'recon/renderer/manifest.json': A.sha((self.root / 'recon/renderer/manifest.json').read_bytes())}), self.root)


class MoveTests(unittest.TestCase):
    def info(self, functions, emitted=(), to_modules=('a.ren', 'b.ren')):
        return {'manifest': {'modules': {'a.ren': {}, 'b.ren': {}}},
                'moved': [{'from': ONE, 'to': NEW, 'from_obj': 'one.obj', 'to_obj': 'new.obj', 'to_modules': list(to_modules),
                           'functions': list(functions), 'emitted_only': list(emitted)}]}

    LEDGER = {'images': {'a.ren': [['one.obj', '?g@@YAXXZ', '0x20', 16, 'EXACT_MATCH', ONE],
                                   ['one.obj', '?m@@YAXXZ', '0x60', 8, 'FUNCTION_MATCH_STRICT', ONE],
                                   ['two.obj', '?g@@YAXXZ', '0x90', 16, 'EXACT_MATCH', TWO]],
                         'b.ren': [['one.obj', '?g@@YAXXZ', '0x120', 16, 'EXACT_MATCH', ONE]],
                         'c.ren': [['one.obj', '?g@@YAXXZ', '0x220', 16, 'EXACT_MATCH', ONE]]}}

    def test_moves_follow_the_accepted_rows(self):
        moves = A.delta_moves(self.info(['g', '?m@@YAXXZ'], ['?m@@YAXXZ']), self.LEDGER)
        self.assertEqual(moves, {('a.ren', 'one.obj', '?g@@YAXXZ'): (('a.ren', 'new.obj', '?g@@YAXXZ'), '0x20', 16),
                                 ('a.ren', 'one.obj', '?m@@YAXXZ'): (('a.ren', 'new.obj', '?m@@YAXXZ'), '0x60', 8),
                                 ('b.ren', 'one.obj', '?g@@YAXXZ'): (('b.ren', 'new.obj', '?g@@YAXXZ'), '0x120', 16)})
        self.assertEqual(A.delta_moves(self.info(['h']), self.LEDGER), {})          # a non-strict locator carries no claim
        with self.assertRaisesRegex(ValueError, 'neither a manifest fact'):
            A.delta_moves(self.info(['?q@@YAXXZ'], ['?q@@YAXXZ']), self.LEDGER)
        with self.assertRaisesRegex(ValueError, 'would be lost'):
            A.delta_moves(self.info(['g'], to_modules=['a.ren']), self.LEDGER)
        ledger = json.loads(json.dumps(self.LEDGER))
        ledger['images']['a.ren'].append(['one.obj', '?g@@YAXH@Z', '0x40', 16, 'EXACT_MATCH', ONE])
        with self.assertRaisesRegex(ValueError, 'several rows'):
            A.delta_moves(self.info(['g']), ledger)

    def test_scoped_moves_keep_the_migration_rule(self):
        old, new = ('a.ren', 'one.obj', '?g@@YAXXZ'), ('a.ren', 'new.obj', '?g@@YAXXZ')
        def st(obj='new.obj', rva='0x20', size=16, status='EXACT_MATCH'):
            return {'a.ren': {'results': [dict(obj=obj, func='?g@@YAXXZ', rva=rva, size=size, status=status)]}}
        base, good = st('one.obj'), st()
        scope = {'id': ONE, 'kind': 'TU', 'tus': [{'source': ONE}, {'source': NEW}], 'modules': ['a.ren']}
        moves = {old: (new, '0x20', 16)}
        with mock.patch.object(L, 'recorded_migrations', return_value={}):
            self.assertTrue(L.compare(base, good))                        # unreviewed: the claim is lost
            self.assertTrue(P.protect(base, good, scope))
            with L.reviewed_moves(moves):
                self.assertEqual(L.compare(base, good), [])
                self.assertEqual(P.protect(base, good, scope), [])
                self.assertEqual(L.proof_key(old, L.rows(base)[old], L.rows(good)), new)
                self.assertEqual(P.target_gate(base, good, scope), ([], [], {'a.ren': {'gains': [], 'losses': []}}))
                self.assertEqual(S.peer_delta(base, good, 'a.ren'), ([], []))
                for bad in (st(rva='0x24'), st(size=15), st(status='FUNCTION_MATCH_STRICT'), st(status='UNPROVEN'),
                            st(obj='other.obj'), {'a.ren': {'results': []}}):
                    with self.subTest(candidate=bad):
                        self.assertTrue(L.compare(base, bad))
                        self.assertTrue(P.protect(base, bad, scope))
                        self.assertEqual(P.target_gate(base, bad, scope)[1], ['a.ren'])
                self.assertTrue(L.compare(base, good, exact=True))
                with self.assertRaisesRegex(RuntimeError, 'collide'):
                    with L.reviewed_moves({old: (('a.ren', 'x.obj', '?g@@YAXXZ'), '0x20', 16)}):
                        pass
                self.assertEqual(L.identity_migrations(), moves)            # a refused scope leaves the active one
            self.assertEqual(L.identity_migrations(), {})                   # the scope ends with the run
            self.assertTrue(L.compare(base, good))
        with mock.patch.object(L, 'recorded_migrations', return_value={old: (('a.ren', 'x.obj', '?g@@YAXXZ'), '0x20', 16)}):
            with self.assertRaisesRegex(RuntimeError, 'collide'):
                with L.reviewed_moves(moves):
                    pass
        with mock.patch.object(L, 'recorded_migrations', return_value=dict(moves)):     # the same reviewed fact
            with L.reviewed_moves(moves):
                self.assertEqual(L.compare(base, good), [])


class KeptTests(unittest.TestCase):
    """NOT_LINKED / IGNORED rows of a moved function: no ledger claim, but protected; they may change object only
    with exactly the same status, RVA and size (ledgercheck.kept_key)."""
    INFO = {'manifest': {'modules': {'a.ren': {}, 'b.ren': {}}}, 'renamed': [],
            'moved': [{'op': 1, 'from': ONE, 'to': NEW, 'from_obj': 'one.obj', 'to_obj': 'new.obj',
                       'to_modules': ['a.ren', 'b.ren'], 'functions': ['k'], 'emitted_only': []}]}

    @staticmethod
    def row(obj, status='NOT_LINKED', size=64, func='?k@@YAXXZ', **more):
        return dict(obj=obj, func=func, status=status, size=size, **more)

    def test_kept_rows_follow_the_listed_functions(self):
        base = {'a.ren': {'results': [self.row('one.obj', 'IGNORED', 32, rva='0x40'),
                                      self.row('one.obj', 'UNPROVEN', 8, func='?k2@@YAXXZ')]},
                'b.ren': {'results': [self.row('one.obj'), self.row('two.obj')]},
                'z.ren': {'results': [self.row('one.obj')]}}                   # another suite's image
        self.assertEqual(A.delta_kept(self.INFO, base),
                         {('a.ren', 'one.obj', '?k@@YAXXZ'): (('a.ren', 'new.obj', '?k@@YAXXZ'), 'IGNORED', '0x40', 32),
                          ('b.ren', 'one.obj', '?k@@YAXXZ'): (('b.ren', 'new.obj', '?k@@YAXXZ'), 'NOT_LINKED', None, 64)})
        lost = json.loads(json.dumps(self.INFO))
        lost['moved'][0]['to_modules'] = ['a.ren']
        with self.assertRaisesRegex(ValueError, 'would be lost'):
            A.delta_kept(lost, base)

    def test_protect_target_gate_and_feedback_accept_only_the_same_fact(self):
        import search as SE
        base = {'a.ren': {'results': [self.row('one.obj', 'IGNORED', 32, rva='0x40')]},
                'b.ren': {'results': [self.row('one.obj'), self.row('one.obj', 'UNPROVEN', 8, func='?u@@YAXXZ')]}}
        def cand(a=None, b=None):
            return {'a.ren': {'results': a if a is not None else [self.row('new.obj', 'IGNORED', 32, rva='0x40')]},
                    'b.ren': {'results': (b if b is not None else [self.row('new.obj')]) +
                              [self.row('one.obj', 'UNPROVEN', 8, func='?u@@YAXXZ')]}}
        scope = {'id': ONE, 'kind': 'TU', 'tus': [{'source': ONE}, {'source': NEW}], 'modules': ['a.ren', 'b.ren']}
        kept = A.delta_kept(self.INFO, base)
        self.assertEqual(sorted(P.protect(base, cand(), scope)),                 # unreviewed: both facts lost
                         ['a.ren one.obj!?k@@YAXXZ: IGNORED -> MISSING', 'b.ren one.obj!?k@@YAXXZ: NOT_LINKED -> MISSING'])
        with L.reviewed_moves({}, kept):
            self.assertEqual(P.protect(base, cand(), scope), [])
            self.assertEqual(P.target_gate(base, cand(), scope)[1], [])
            feedback, _ = SE.region_feedback({'status': cand(), 'objects': {}, 'rc': 0}, {'status': base, 'objects': {}}, scope)
            self.assertTrue(feedback['strict_safe_exploratory'])
            self.assertEqual(feedback['images']['b.ren']['identity_corrections'], {'one.obj!?k@@YAXXZ': 'new.obj!?k@@YAXXZ'})
            self.assertFalse(any('[missing]' in x for x in feedback['images']['b.ren']['items']['regressed']))
            for bad in (cand(b=[self.row('new.obj', 'NOT_LINKED_UNCONFIRMED')]), cand(b=[self.row('new.obj', 'UNPROVEN')]),
                        cand(b=[self.row('new.obj', 'EXACT_MATCH', rva='0x90')]), cand(b=[self.row('new.obj', size=65)]),
                        cand(b=[self.row('new.obj', rva='0x90')]), cand(b=[self.row('other.obj')]), cand(b=[]),
                        cand(a=[self.row('new.obj', 'IGNORED', 32, rva='0x44')]),
                        cand(b=[self.row('one.obj', 'NOT_LINKED_UNCONFIRMED'), self.row('new.obj')])):  # old row still there
                with self.subTest(candidate=bad):
                    self.assertTrue(P.protect(base, bad, scope))
                    self.assertTrue(P.target_gate(base, bad, scope)[1])
        self.assertTrue(P.protect(base, cand(), scope))                         # the scope ends with the run


class RenameTests(unittest.TestCase):
    RENAME = {'op': 'rename_functions', 'tu': ONE, 'renames': {'?g@@YAXXZ': '?gg@@YAXXZ', '?dup@@YAXXZ': '?dup2@@YAXXZ'}}
    LEDGER = {'images': {'a.ren': [['one.obj', '?g@@YAXXZ', '0x20', 16, 'EXACT_MATCH', ONE],
                                   ['one.obj', '?dup@@YAXXZ', '0x70', 8, 'EXACT_MATCH', ONE],
                                   ['two.obj', '?g@@YAXXZ', '0x90', 16, 'EXACT_MATCH', TWO]],
                         'b.ren': [['one.obj', '?g@@YAXXZ', '0x120', 16, 'EXACT_MATCH', ONE]]}}

    def test_rename_relabels_facts_and_accepted_rows(self):
        man, report = apply([self.RENAME])
        one = man['translation_units'][0]
        self.assertEqual(one['functions'], {'a.ren': {'f': '0x10', 'gg': '0x20'}, 'b.ren': {'f': '0x110', 'gg': '0x120'}})
        self.assertEqual(list(one['functions']['a.ren']), ['f', 'gg'])          # locator order kept
        self.assertEqual(one['ignore'], {'a.ren': ['?dup2@@YAXXZ']})
        self.assertEqual((report['renamed'], report['touched']),
                         ([{'op': 1, 'tu': ONE, 'obj': 'one.obj', 'renames': self.RENAME['renames']}], [ONE]))
        info = dict(report, manifest=man)
        self.assertEqual(A.delta_moves(info, self.LEDGER),
                         {('a.ren', 'one.obj', '?g@@YAXXZ'): (('a.ren', 'one.obj', '?gg@@YAXXZ'), '0x20', 16),
                          ('a.ren', 'one.obj', '?dup@@YAXXZ'): (('a.ren', 'one.obj', '?dup2@@YAXXZ'), '0x70', 8),
                          ('b.ren', 'one.obj', '?g@@YAXXZ'): (('b.ren', 'one.obj', '?gg@@YAXXZ'), '0x120', 16)})
        # A move then a rename in the receiving TU compose; a rename in the wrong TU names no accepted row.
        ops = SPLIT[:2] + [{'op': 'rename_functions', 'tu': NEW, 'renames': {'?g@@YAXXZ': '?gg@@YAXXZ'}}]
        man, report = apply(ops, {NEW: 'n.cpp'})
        self.assertEqual(man['translation_units'][0]['functions'], {'a.ren': {'gg': '0x20'}, 'b.ren': {'gg': '0x120'}})
        moves = A.delta_moves(dict(report, manifest=man), self.LEDGER)
        self.assertEqual(moves[('a.ren', 'one.obj', '?g@@YAXXZ')], (('a.ren', 'new.obj', '?gg@@YAXXZ'), '0x20', 16))
        ops = SPLIT[:2] + [{'op': 'rename_functions', 'tu': ONE, 'renames': {'?g@@YAXXZ': '?gg@@YAXXZ'}}]
        man, report = apply(ops, {NEW: 'n.cpp'})
        with self.assertRaisesRegex(ValueError, 'names no accepted row'):
            A.delta_moves(dict(report, manifest=man), self.LEDGER)
        status = {'b.ren': {'results': [dict(obj='one.obj', func='?k@@YAXXZ', status='NOT_LINKED', size=64)]}}
        man, report = apply([{'op': 'rename_functions', 'tu': ONE, 'renames': {'?k@@YAXXZ': '?kk@@YAXXZ'}}])
        self.assertEqual(man['translation_units'][0]['not_linked'], {'b.ren': ['kk']})
        self.assertEqual(A.delta_kept(dict(report, manifest=man), status),
                         {('b.ren', 'one.obj', '?k@@YAXXZ'): (('b.ren', 'one.obj', '?kk@@YAXXZ'), 'NOT_LINKED', None, 64)})

    def test_signature_only_rename_keeps_the_plain_key(self):
        # A plain-keyed locator (renderer manifests) whose decorated symbol only changes its signature keeps its key;
        # the rename is still recorded, so the accepted row moves to the new decorated identity.
        man, report = apply([{'op': 'rename_functions', 'tu': ONE, 'renames': {'?g@@YAXXZ': '?g@@YAXH@Z'}}])
        self.assertEqual(man['translation_units'][0]['functions'], {'a.ren': {'f': '0x10', 'g': '0x20'},
                                                                    'b.ren': {'f': '0x110', 'g': '0x120'}})
        self.assertEqual(report['renamed'], [{'op': 1, 'tu': ONE, 'obj': 'one.obj', 'renames': {'?g@@YAXXZ': '?g@@YAXH@Z'}}])
        moves = A.delta_moves(dict(report, manifest=man), self.LEDGER)
        self.assertEqual(moves[('a.ren', 'one.obj', '?g@@YAXXZ')], (('a.ren', 'one.obj', '?g@@YAXH@Z'), '0x20', 16))

    def test_rename_refusals(self):
        r = lambda renames, tu=ONE: {'op': 'rename_functions', 'tu': tu, 'renames': renames}
        for message, ops in (('no chains', [r({'?g@@YAXXZ': '?x@@YAXXZ', '?x@@YAXXZ': '?y@@YAXXZ'})]),
                             ('distinct', [r({'?g@@YAXXZ': '?x@@YAXXZ', '?f@@YAXXZ': '?x@@YAXXZ'})]),
                             ('no re:', [r({'re:^___sti__one_cpp_': '?x@@YAXXZ'})]),
                             ('distinct', [r({})]),
                             ('already in', [r({'?g@@YAXXZ': '?f@@YAXXZ'})]),
                             ('duplicates', [r({'?g@@YAXXZ': '?h@@YAXXZ'})]),          # TWO locates h in a.ren
                             ('second time', [r({'?g@@YAXXZ': '?x@@YAXXZ'}), r({'?g@@YAXXZ': '?y@@YAXXZ'})]),
                             ('matches 0', [r({'?g@@YAXXZ': '?x@@YAXXZ'}, 'recon/renderer/x/none.cpp')]),
                             ('unknown fields', [dict(r({'?g@@YAXXZ': '?x@@YAXXZ'}), functions=['g'])])):
            with self.subTest(message=message):
                with self.assertRaisesRegex(ValueError, message):
                    apply(ops)

    def test_scoped_rename_keeps_the_migration_rule(self):
        old, new = ('a.ren', 'one.obj', '?g@@YAXXZ'), ('a.ren', 'one.obj', '?gg@@YAXXZ')
        def st(func='?gg@@YAXXZ', rva='0x20', size=16, status='EXACT_MATCH'):
            return {'a.ren': {'results': [dict(obj='one.obj', func=func, rva=rva, size=size, status=status)]}}
        base, scope = st('?g@@YAXXZ'), {'id': ONE, 'kind': 'TU', 'tus': [{'source': ONE}], 'modules': ['a.ren']}
        with mock.patch.object(L, 'recorded_migrations', return_value={}):
            self.assertTrue(L.compare(base, st()))
            with L.reviewed_moves({old: (new, '0x20', 16)}):
                self.assertEqual((L.compare(base, st()), P.protect(base, st(), scope)), ([], []))
                for bad in (st(size=15), st(rva='0x24'), st(status='FUNCTION_MATCH_STRICT'), st('?other@@YAXXZ')):
                    with self.subTest(candidate=bad):
                        self.assertTrue(L.compare(base, bad))
                        self.assertTrue(P.protect(base, bad, scope))

    def test_the_sources_must_define_the_new_symbol(self):
        man, report = apply([{'op': 'rename_functions', 'tu': ONE, 'renames': {'?g@@YAXXZ': '?gg@@YAXXZ'}}])
        info = dict(report, manifest=man)
        root = Path(tempfile.mkdtemp(prefix='delta-rename-'))
        try:
            (root / 'recon/renderer/x').mkdir(parents=True)
            (root / 'recon/renderer/manifest.json').write_text(json.dumps(man))
            (root / TWO).write_bytes(b'int h;\n')
            (root / ONE).write_bytes(b'#include "one.h"\nvoid f() {}\n')
            (root / 'recon/renderer/x/one.h').write_bytes(b'inline void g() {}\n')
            with self.assertRaisesRegex(ValueError, 'do not define'):
                A.delta_defined(root, info)
            (root / 'recon/renderer/x/one.h').write_bytes(b'inline void gg()\n{\n}\n')
            A.delta_defined(root, info)                                       # defined in an included header
            (root / 'recon/renderer/x/one.h').write_bytes(b'void gg(int x);\n')  # a declaration is not a definition
            with self.assertRaisesRegex(ValueError, 'do not define'):
                A.delta_defined(root, info)
        finally:
            shutil.rmtree(root, ignore_errors=True)


class ScopeTreeTests(unittest.TestCase):
    def test_scope_claims(self):
        split, report = apply(SPLIT, {NEW: 'n.cpp'})
        info = dict(report, manifest=split)
        one, two = MAN['translation_units'][:2]
        scope = {'id': ONE, 'kind': 'TU', 'tus': [one], 'functions': [], 'modules': {'a.ren': {}, 'b.ren': {}}}
        out = A.delta_scope(scope, info)
        self.assertEqual([A.tu_key(t) for t in out['tus']], [ONE, NEW])
        self.assertEqual(out['tus'][0]['cflags'], {'a.ren': '-O1 -Qip'})
        self.assertEqual(out['id'], ONE)
        with self.assertRaisesRegex(ValueError, 'outside the claimed scope'):
            A.delta_scope(dict(scope, tus=[two]), info)
        ops = [{'op': 'move_functions', 'from': TWO, 'to': ONE, 'functions': ['h']}, {'op': 'remove_tu', 'tu': TWO}]
        merged, report = apply(ops)
        info = dict(report, manifest=merged)
        self.assertEqual([A.tu_key(t) for t in A.delta_scope(dict(scope, tus=[two, one]), info)['tus']], [ONE])
        with self.assertRaisesRegex(ValueError, 'outside the claimed scope'):
            A.delta_scope(dict(scope, tus=[two]), info)

    def test_region_candidates_in_a_delta_tree(self):
        import search as SE
        split, report = apply(SPLIT, {NEW: 'n.cpp'})
        info = dict(report, manifest=split)
        scope = A.delta_scope({'id': ONE, 'kind': 'TU', 'tus': [MAN['translation_units'][0]], 'functions': [],
                               'modules': {'a.ren': {}, 'b.ren': {}}}, info)
        root = Path(tempfile.mkdtemp(prefix='delta-region-'))
        try:
            (root / 'recon/renderer/x').mkdir(parents=True)
            (root / 'recon/renderer/manifest.json').write_text(json.dumps(split))
            for rel in (ONE, TWO, NEW):
                (root / rel).write_bytes(b'int x;\n')
            whole = root / 'one-candidate.cpp'
            whole.write_bytes(b'int f;\n')
            files, *_ = SE.region_candidate(root, split, scope, whole)        # the claimed TU, not the created one
            self.assertEqual(files, {ONE: b'int f;\n'})
            patch = root / 'new-patch.json'
            A.write_json(patch, {'edits': [{'file': NEW, 'base_sha256': A.sha(b'int x;\n'), 'old': 'int x;', 'new': 'int g;'}]})
            files, *_ = SE.region_candidate(root, split, scope, patch, True)   # --patch may edit the new TU text
            self.assertEqual(files, {NEW: b'int g;\n'})
            with self.assertRaisesRegex(ValueError, 'require --patch'):
                SE.region_candidate(root, split, dict(scope, created=[]), whole)
        finally:
            shutil.rmtree(root, ignore_errors=True)

    def test_tree_deletes_retired_sources_and_requires_every_source(self):
        merged, report = apply([{'op': 'move_functions', 'from': TWO, 'to': ONE, 'functions': ['h']},
                                {'op': 'remove_tu', 'tu': TWO, 'delete_source': True}])
        root = Path(tempfile.mkdtemp(prefix='delta-tree-'))
        try:
            (root / 'recon/renderer/x').mkdir(parents=True)
            (root / 'recon/renderer/manifest.json').write_text(json.dumps(merged))
            (root / ONE).write_text('#include "two.cpp"\n')
            (root / TWO).write_text('int h;\n')
            info = dict(report, manifest=merged)
            with self.assertRaisesRegex(ValueError, 'still include'):
                A.delta_tree(root, info)
            (root / ONE).write_text('int f;\n')
            A.delta_tree(root, info)
            self.assertFalse((root / TWO).exists())
            (root / ONE).unlink()
            with self.assertRaisesRegex(ValueError, 'without source'):
                A.delta_tree(root, dict(info, deleted=[]))
        finally:
            shutil.rmtree(root, ignore_errors=True)


@unittest.skipIf(FAST, '--fast')
class PromotionPublishTests(unittest.TestCase):
    """promote() with a manifest delta on the canonical renderer state; the three builds are stubbed with the
    accepted ledger rows (no compiler runs, --verify-only: nothing is published)."""
    NEW = 'recon/renderer/d3d/ours_unitgate_selftest.cpp'

    def setUp(self):
        self.suite = A.SUITE
        A.configure('renderer')
        self.tmp = Path(tempfile.mkdtemp(prefix='delta-promote-', dir=A.TMP.mkdir(parents=True, exist_ok=True) or A.TMP))
        self.saved = A.RESULTS, A.KNOWLEDGE, A.LOCK, A.RECOVERY_LOCK
        A.RESULTS, A.KNOWLEDGE = self.tmp / 'results', self.tmp / 'knowledge'
        A.LOCK, A.RECOVERY_LOCK = self.tmp / 'promotion.lock', self.tmp / 'recovery.lock'

    def tearDown(self):
        A.RESULTS, A.KNOWLEDGE, A.LOCK, A.RECOVERY_LOCK = self.saved
        A.configure(self.suite)
        shutil.rmtree(self.tmp, ignore_errors=True)

    def pick(self, ledger):
        """A renderer TU whose plain locator names exactly one accepted row of its object in each listed image."""
        for t in A.manifest()['translation_units']:
            for mod in t['modules']:
                for key in t.get('functions', {}).get(mod, {}):
                    rows = [(img, r) for img, rr in sorted(ledger['images'].items()) if img in t['modules'] for r in rr
                            if r[0] == A.tu_obj(t) and A.undecorate(r[1], True) == key]
                    if rows and len({img for img, _ in rows}) == len(rows) and not key.startswith(('?', 're:')):
                        return t, key, rows
        self.skipTest('no renderer TU with an accepted located row')

    def test_publish_set_and_identity_moves_with_stubbed_builds(self):
        ledger = L.load()
        t, key, rows = self.pick(ledger)
        self.assertFalse((A.ROOT / self.NEW).exists())
        winner, source = self.tmp / 'tu.cpp', self.tmp / 'new.cpp'
        winner.write_bytes((A.ROOT / t['source']).read_bytes())
        source.write_bytes(b'// OURS: unit-gate self-test unit (stubbed builds; never compiled)\n')
        entry = {'source': self.NEW, 'modules': list(t['modules']),
                 **{k: json.loads(json.dumps(t[k])) for k in ('include_dirs', 'defines', 'cflags') if k in t}}
        ops = [{'op': 'add_tu', 'after': A.tu_key(t), 'tu': entry},
               {'op': 'move_functions', 'from': A.tu_key(t), 'to': self.NEW, 'functions': [key]}]

        def delta(name, ops=ops, base=None):
            path = self.tmp / name
            path.write_text(json.dumps({'version': 1, 'suite': 'renderer', 'description': 'self-test split',
                                        'base': base or A.manifest_identity(), 'ops': ops, 'files': {self.NEW: str(source)}}))
            return path

        status = L.expand(ledger)
        moved = json.loads(json.dumps(status))
        for img, r in rows:
            row = next(x for x in moved[img]['results'] if x['obj'] == r[0] and x['func'] == r[1])
            row['obj'] = 'ours_unitgate_selftest.obj'
        built = []

        def fake(candidate):
            def build(root, pin_rev=None, **kw):
                label = (Path(root) / '.label').read_text()
                if label != 'accept-base':                               # candidate trees carry the delta
                    self.assertEqual((Path(root) / self.NEW).read_bytes(), source.read_bytes())
                    self.assertIn(self.NEW, [u['source'] for u in A.suites.manifest('renderer', root)['translation_units']])
                built.append(label)
                return {'rc': 0, 'status': json.loads(json.dumps(status if label == 'accept-base' else candidate)),
                        'objects': {}, 'log': '', 'seconds': 0, 'cache': {'hits': 0, 'misses': 0}, 'tools': {}}
            return build

        with mock.patch.object(S, 'build', side_effect=fake(moved)), \
             mock.patch.object(P.T, 'publish', side_effect=AssertionError('verify-only must not publish')):
            report = P.promote(None, winner, tu_hint=A.tu_key(t), verify_only=True, allow_neutral=True, delta=delta('d1.json'))
        self.assertEqual(built, ['accept-base', 'accept-cand', 'accept-repro'])
        record = report['manifest_delta']
        self.assertEqual(record['identity_moves'],
                         [[img, r[0], r[1], 'ours_unitgate_selftest.obj', r[1], r[2], r[3]] for img, r in rows])
        self.assertEqual(record['kept_moves'], [])
        self.assertEqual(record['created'], [self.NEW])
        self.assertEqual(record['files'], {self.NEW: A.sha(source.read_bytes())})
        published = set(report['publish'])
        must = {'recon/renderer/manifest.json', self.NEW} | {'recon/state/%s.tsv' % img for img, _ in rows} | \
               {'analysis/%s_recon_status.json' % s for s in A.suites.SUITES}
        self.assertTrue(must <= published, (must - published))
        self.assertTrue(all(p in must or p.startswith('recon/state/') for p in published), published)
        self.assertEqual(report['region_feedback']['protected_failures'], [])
        self.assertIn(self.NEW, report['tus'])
        self.assertFalse((A.ROOT / self.NEW).exists())

        # The gate stays whole: a moved claim at another size, or a move the delta does not review, is refused.
        resized = json.loads(json.dumps(moved))
        img, r = rows[0]
        next(x for x in resized[img]['results'] if x['func'] == r[1] and x['obj'] == 'ours_unitgate_selftest.obj')['size'] += 1
        unreviewed = [ops[0]]
        for candidate, path in ((resized, delta('d2.json')), (moved, delta('d3.json', unreviewed))):
            with self.subTest(path=path.name):
                with mock.patch.object(S, 'build', side_effect=fake(candidate)), \
                     mock.patch.object(P.T, 'publish', side_effect=AssertionError('refused gate must not publish')):
                    with self.assertRaisesRegex(RuntimeError, 'weakens|regressed'):
                        P.promote(None, winner, tu_hint=A.tu_key(t), verify_only=True, allow_neutral=True, delta=path)
        with mock.patch.object(S, 'build', side_effect=AssertionError('a stale delta must refuse before building')):
            with self.assertRaisesRegex(ValueError, 'Stale manifest delta'):
                P.promote(None, winner, tu_hint=A.tu_key(t), verify_only=True, allow_neutral=True,
                          delta=delta('d4.json', base={'recon/renderer/manifest.json': '0' * 64}))
            with self.assertRaisesRegex(ValueError, 'outside the claimed scope'):
                other = next(u for u in A.manifest()['translation_units'] if A.tu_key(u) != A.tu_key(t))
                P.promote(None, winner, tu_hint=A.tu_key(other), verify_only=True, allow_neutral=True, delta=delta('d5.json'))

    def test_rename_with_stubbed_builds(self):
        ledger = L.load()
        t, key, rows = self.pick(ledger)
        old, new = rows[0][1][1], '?ours_UnitgateRenamed@@YAXXZ'
        self.assertTrue(all(r[1] == old for _, r in rows))
        text = (A.ROOT / t['source']).read_bytes()
        plain, defined = self.tmp / 'plain.cpp', self.tmp / 'defined.cpp'
        plain.write_bytes(text)
        defined.write_bytes(text + b'\n// OURS: unit-gate self-test definition (stubbed builds; never compiled)\n'
                                   b'void ours_UnitgateRenamed()\n{\n}\n')
        path = self.tmp / 'rename.json'
        path.write_text(json.dumps({'version': 1, 'suite': 'renderer', 'description': 'self-test rename',
                                    'base': A.manifest_identity(),
                                    'ops': [{'op': 'rename_functions', 'tu': A.tu_key(t), 'renames': {old: new}}]}))
        status = L.expand(ledger)
        renamed = json.loads(json.dumps(status))
        for img, r in rows:
            next(x for x in renamed[img]['results'] if x['obj'] == r[0] and x['func'] == old)['func'] = new
        resized = json.loads(json.dumps(renamed))
        next(x for x in resized[rows[0][0]]['results'] if x['obj'] == rows[0][1][0] and x['func'] == new)['size'] += 1

        def fake(candidate):
            def build(root, pin_rev=None, **kw):
                label = (Path(root) / '.label').read_text()
                return {'rc': 0, 'status': json.loads(json.dumps(status if label == 'accept-base' else candidate)),
                        'objects': {}, 'log': '', 'seconds': 0, 'cache': {'hits': 0, 'misses': 0}, 'tools': {}}
            return build

        with mock.patch.object(S, 'build', side_effect=fake(renamed)), \
             mock.patch.object(P.T, 'publish', side_effect=AssertionError('verify-only must not publish')):
            report = P.promote(None, defined, tu_hint=A.tu_key(t), verify_only=True, allow_neutral=True, delta=path)
            self.assertEqual(report['manifest_delta']['identity_moves'],
                             [[img, r[0], old, r[0], new, r[2], r[3]] for img, r in rows])
            published = set(report['publish'])
            self.assertTrue({'recon/renderer/manifest.json', t['source']} | {'recon/state/%s.tsv' % img for img, _ in rows}
                            <= published, published)
            self.assertEqual(report['region_feedback']['protected_failures'], [])
            with self.assertRaisesRegex(ValueError, 'do not define'):             # refused before the candidate build
                P.promote(None, plain, tu_hint=A.tu_key(t), verify_only=True, allow_neutral=True, delta=path)
        with mock.patch.object(S, 'build', side_effect=fake(resized)), \
             mock.patch.object(P.T, 'publish', side_effect=AssertionError('refused gate must not publish')):
            with self.assertRaisesRegex(RuntimeError, 'weakens|regressed'):
                P.promote(None, defined, tu_hint=A.tu_key(t), verify_only=True, allow_neutral=True, delta=path)


if __name__ == '__main__':
    unittest.main(argv=[a for a in sys.argv if a != '--fast'], verbosity=2)
