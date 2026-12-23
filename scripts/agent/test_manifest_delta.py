"""OURS: manifest deltas (reviewed TU structure, locators, declared not-linked rows, folded locators, inert checks and
the per-image `modules` filter): validation/application, scoped identity moves under the reviewed migration rule,
scope/tree preparation, rename definitions (function-template instances in both mangling forms), and stubbed promotion
and region search (no compiler runs).
python scripts/agent/test_manifest_delta.py [--fast]"""
import collections, contextlib, io, json, os, shutil, sys, tempfile, types, unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agentlib as A
import scratch as S
import promote as P
import mkpatch as MK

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
LOC = lambda tu, module, functions, **more: dict({'op': 'locate_functions', 'tu': tu, 'module': module, 'functions': functions}, **more)
# Plain keys (renderer style), decorated keys, a plain key beside a decorated overload of its name, protected facts.
KEYED = dict(MAN, translation_units=[
    {'source': ONE, 'modules': ['a.ren'], 'functions': {'a.ren': {'f': '0x10', '?o@@YAXH@Z': '0x20', 'p': '0x28',
                                                                   '?p@@YAXF@Z': '0x2c', '?q@@YAXXZ': '0x30'}},
     'not_linked': {'a.ren': ['n']}, 'ignore': {'a.ren': ['?i@@YAXXZ']}},
    {'source': TWO, 'modules': ['a.ren', 'b.ren'], 'functions': {'a.ren': {'h': '0x70', 're:^___sti__two_cpp_': '0x78'}},
     'not_linked': {'a.ren': ['re:^__[0-9a-f]+$']}}])


# The d3d.ren unit-A shape: three images keep a function set in one TU; a second TU is built into two of them only.
UNIT = 'recon/renderer/x/unit.cpp'
TRIO = {'modules': {'a.ren': {}, 'b.ren': {}, 'c.ren': {}}, 'include_dirs': [], 'libraries': {}, 'translation_units': [
    {'source': ONE, 'modules': ['a.ren', 'b.ren', 'c.ren'],
     'functions': {'a.ren': {'ClipNear': '0x10', 'ClipFar': '0x20', 'k': '0x30'},
                   'b.ren': {'ClipNear': '0x110', 'ClipFar': '0x120', 'k': '0x130', 'bonly': '0x140'},
                   'c.ren': {'ClipNear': '0x210', 'ClipFar': '0x220', 'k': '0x230'}},
     'not_linked': {'a.ren': ['ClipTop'], 'b.ren': ['ClipTop']},
     'ignore': {'a.ren': ['?dup@@YAXXZ'], 'c.ren': ['?dup@@YAXXZ']}},
    {'source': UNIT, 'modules': ['a.ren', 'c.ren'], 'functions': {'a.ren': {'u': '0x40'}}}]}
CLIPS = ['ClipNear', 'ClipFar', 'ClipTop', '?dup@@YAXXZ']
LEDGER3 = {'images': {img: [['one.obj', '?ClipNear@@YAXXZ', '0x%x' % (base + 0x10), 16, 'EXACT_MATCH', ONE],
                            ['one.obj', '?ClipFar@@YAXXZ', '0x%x' % (base + 0x20), 16, 'EXACT_MATCH', ONE]]
                      for img, base in (('a.ren', 0), ('b.ren', 0x100), ('c.ren', 0x200))}}


SETTINGS = json.loads(json.dumps(TRIO))                    # TRIO with per-image build settings on its first TU
SETTINGS['translation_units'][0].update(cflags={'a.ren': '-O1', 'b.ren': '-O2'}, defines={'a.ren': ['A'], 'c.ren': ['C']},
                                        toolchain={'a.ren': 'icl'})
OWNED_A = ['ClipNear', 'ClipFar', 'k', 'ClipTop', '?dup@@YAXXZ']        # everything TRIO's first TU owns in a.ren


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

    def test_include_directories_change_only_inside_the_source_tree(self):
        man = json.loads(json.dumps(MAN)); man['include_dirs'] = ['src/a', 'C:/sdk']
        op = lambda *dirs: [{'op': 'set_include_dirs', 'tu': ONE, 'include_dirs': list(dirs)}]
        out, report = apply(op('src/b', 'src/a', 'C:/sdk'), man=man)
        self.assertEqual(out['translation_units'][0]['include_dirs'], ['src/b', 'src/a', 'C:/sdk'])
        self.assertEqual(out['include_dirs'], man['include_dirs'])
        self.assertEqual(report['touched'], [ONE])
        for dirs in (['src/a'], ['src/a', 'C:/sdk', 'C:/other'], ['src/../x', 'C:/sdk'], ['src/a', 'src/a', 'C:/sdk'], [], ['srcx', 'C:/sdk']):
            with self.subTest(dirs=dirs), self.assertRaisesRegex(ValueError, 'include_dirs|source-tree'):
                apply(op(*dirs), man=man)

    def test_the_default_include_path_touches_every_unit_that_uses_it(self):
        man = json.loads(json.dumps(MAN)); man['include_dirs'] = ['src/a', 'C:/sdk']
        man['translation_units'][0]['include_dirs'] = ['src/b', 'C:/sdk']
        default = {'op': 'set_default_include_dirs', 'include_dirs': ['src/a', 'src/b', 'C:/sdk']}
        out, report = apply([default], man=man)
        self.assertEqual((out['include_dirs'], report['touched']), (default['include_dirs'], [TWO, PART]))
        out, report = apply([default, {'op': 'set_include_dirs', 'tu': ONE, 'include_dirs': None}], man=man)
        self.assertNotIn('include_dirs', out['translation_units'][0])
        self.assertEqual(report['touched'], [TWO, PART, ONE])
        for ops in ([dict(default, include_dirs=['src/a'])], [dict(default, include_dirs=None)], [dict(default, tu=ONE)],
                    [{'op': 'set_include_dirs', 'tu': ONE}]):
            with self.subTest(ops=ops), self.assertRaisesRegex(ValueError, 'include_dirs|source-tree|unknown fields'):
                apply(ops, man=man)

    def test_library_include_dirs(self):
        man = json.loads(json.dumps(MAN))
        man['libraries'] = {'sound': {'include_dirs': ['src/a', 'build/src/b2_21/AppHeaders', 'C:/sdk']}}
        man['translation_units'][1]['lib'] = 'sound'
        op = {'op': 'set_default_include_dirs', 'library': 'sound', 'include_dirs': ['src/a', 'src/public', 'C:/sdk']}
        out, report = apply([op], man=man)
        self.assertEqual((out['libraries']['sound']['include_dirs'], report['touched']), (op['include_dirs'], [TWO]))
        for ops in ([dict(op, library='none')], [dict(op, include_dirs=['src/a', 'src/public'])]):
            with self.subTest(ops=ops), self.assertRaisesRegex(ValueError, 'unknown library|source-tree'):
                apply(ops, man=man)

    def test_only_a_delta_may_come_without_text_edits(self):
        empty = b'{"edits": []}'
        self.assertEqual(A.patch_value(empty, allow_empty=True), {'edits': []})
        with self.assertRaisesRegex(ValueError, 'Empty TU patch'):
            A.patch_value(empty)

    def test_refusals(self):
        dup = json.loads(json.dumps(MAN))
        dup['translation_units'][1]['functions']['a.ren']['f'] = '0x10'
        new = lambda **tu: {'op': 'add_tu', 'after': TWO, 'tu': dict({'source': NEW, 'modules': ['a.ren']}, **tu)}
        cases = [
            ('unknown op', [{'op': 'rename_tu', 'tu': ONE}], None, MAN),
            ('matches 0 manifest entries', [{'op': 'set_flags', 'tu': 'recon/renderer/x/none.cpp', 'cflags': {'a.ren': '-O2'}}], None, MAN),
            ('unknown fields', [{'op': 'set_flags', 'tu': ONE, 'cflags': {'a.ren': '-O2'}, 'defines': {}}], None, MAN),
            ('cflags maps modules', [{'op': 'set_flags', 'tu': TWO, 'cflags': {'b.ren': '-O2'}}], None, MAN),
            ('defines maps modules', [{'op': 'set_defines', 'tu': TWO, 'defines': {'b.ren': ['X']}}], None, MAN),
            ('defines maps modules', [{'op': 'set_defines', 'tu': TWO, 'defines': {'a.ren': []}}], None, MAN),
            ('defines maps modules', [{'op': 'set_defines', 'tu': TWO, 'defines': {'a.ren': ['X /O1']}}], None, MAN),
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

    def test_a_retired_header_is_deleted_only_when_no_unit_includes_it(self):
        header = A.SOURCE_TREES[0] + 'old.h'
        man = json.loads(json.dumps(MAN))
        run = lambda ops, there=(ONE, TWO, header): A.apply_delta(man, {'version': 1, 'ops': ops}, lambda rel: rel in there)
        _, report = run([{'op': 'delete_header', 'file': header}])
        self.assertEqual(report['deleted'], [header])
        with self.assertRaisesRegex(ValueError, 'cannot delete'):
            run([{'op': 'delete_header', 'file': header}], (ONE, TWO))
        for name in (ONE, 'docs/old.h', None):
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, 'one header of the source tree'):
                run([{'op': 'delete_header', 'file': name}])
        with tempfile.TemporaryDirectory() as d:
            (Path(d) / header).parent.mkdir(parents=True)
            (Path(d) / header).write_text('int x;')
            with mock.patch.object(A, 'dependency_graph', return_value={header: {('a', ONE)}}), self.assertRaisesRegex(ValueError, 'still include'):
                A.delta_retire(d, {'deleted': [header]})
            self.assertTrue((Path(d) / header).exists())

    def test_an_unused_source_file_is_deleted_by_name(self):
        rel = A.SOURCE_TREES[0] + 'old.cpp'
        run = lambda file, there=None: A.apply_delta(json.loads(json.dumps(MAN)), {'version': 1, 'ops': [{'op': 'delete_file', 'file': file}]},
                                                     lambda r: r in (ONE, TWO, there or file))
        self.assertEqual(run(rel)[1]['deleted'], [rel])
        for name in ('docs/old.cpp', A.SOURCE_TREES[0] + 'old.txt', '../' + rel, None):
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, 'one source file of the source tree'):
                run(name)
        with self.assertRaisesRegex(ValueError, 'cannot delete'):
            run(rel, there=ONE)                                                     # no such file
        with mock.patch.object(A, 'SOURCE_TREES', ('recon/renderer/',)), self.assertRaisesRegex(ValueError, 'cannot delete'):
            run(ONE)                                                                # a TU is still built from it


class RetiredFileTests(unittest.TestCase):
    """core_source_syntax and delta_retire on small trees: which deletions of a file with an empty ASSERT pass."""
    OLD, USER, HEAD = 'src/engine/old.cpp', 'src/engine/user.cpp', 'src/engine/defs.h'
    EMPTY = '#define ASSERT(e)\n#include "defs.h"\nint old;\n'

    def setUp(self):
        self.dirs = [Path(tempfile.mkdtemp(prefix='retired-')) for _ in range(2)]
        self.addCleanup(lambda: [shutil.rmtree(d, ignore_errors=True) for d in self.dirs])

    def check(self, old_units, new_units, edits=None, extra=None, text=EMPTY, retire=True):
        before, after = self.dirs
        for d in self.dirs:
            shutil.rmtree(d, ignore_errors=True)
        files = {self.OLD: text, self.USER: '#include "defs.h"\nint user;\n', self.HEAD: 'inline void f(int e) { ASSERT(e); }\n',
                 'src/engine/debug.h': '#define ASSERT(e) __asm { int 3 }\n', **(extra or {})}
        final = {**files, **(edits or {})}
        final.pop(self.OLD)
        for d, content in ((before, files), (after, final)):
            for rel, body in content.items():
                (d / rel).parent.mkdir(parents=True, exist_ok=True)
                (d / rel).write_text(body)
        if retire:
            (after / self.OLD).write_text(files[self.OLD])
        unit = lambda rel: {'source': rel, 'modules': []}
        units = lambda root: new_units if Path(root) == after else old_units
        man = lambda suite, root=None: {'modules': {}, 'translation_units': [unit(r) for r in units(root)] if suite == 'engine' else []}
        changes = {rel: (files[rel].encode(), final.get(rel, '').encode()) for rel in files if files[rel] != final.get(rel)}
        with mock.patch.object(A, 'ROOT', before), mock.patch.object(A, 'SOURCE_TREES', ('src/',)), \
             mock.patch.object(A.suites, 'manifest', man), mock.patch.object(A, 'tu_include_dirs', lambda *_: []), \
             mock.patch.object(A, 'external_include_dirs', lambda _: []), mock.patch.object(A, 'syntax_include_dirs', lambda _: []):
            if retire:
                A.delta_retire(after, {'deleted': [self.OLD]})
                self.assertFalse((after / self.OLD).exists())
            A.core_source_syntax(changes, after, reconfigured=True)

    def test_permitted(self):
        self.check([self.OLD, self.USER], [self.USER])                              # its own unit leaves the build with it
        self.check([self.USER], [self.USER])                                        # it was unused before

    def test_still_reachable(self):
        for name, new, edits in (('its unit is still built', [self.OLD, self.USER], None),
                                 ('a unit includes it', [self.USER], {self.USER: '#include "old.cpp"\n'}),
                                 ('a unit includes it through a header', [self.USER], {self.HEAD: '#include "old.cpp"\n'})):
            with self.subTest(name), self.assertRaisesRegex(ValueError, 'still include'):
                self.check([self.OLD, self.USER], new, edits)

    def test_named_by_another_build(self):
        for rel, text in (('src/engine/unused.cpp', '#if 0\n#include "old.cpp"\n#endif\n'), ('src/game/x.h', '#include "..\\\\engine\\\\OLD.cpp"\n'),
                          ('src/game/game.dsp', 'SOURCE=..\\engine\\old.cpp\n'), ('tools/make.cmd', 'cl /c old.cpp\n'),
                          ('src/engine/any.cpp', '#define F "old.cpp"\n#include F\n')):
            with self.subTest(rel), self.assertRaisesRegex(ValueError, 'can still bring into a build'):
                self.check([self.OLD, self.USER], [self.USER], extra={rel: text})

    def test_macro_rule_still_refuses(self):
        both = [self.OLD, self.USER]
        for name, kw in (('conditional', dict(text='#ifdef X\n#define ASSERT(e)\n#endif\n#include "defs.h"\n')),
                         ('not empty', dict(text='#define ASSERT(e) (void)(e)\n#include "defs.h"\n'))):
            with self.subTest(name), self.assertRaisesRegex(ValueError, 'macro binding changed'):
                self.check(both, [self.USER], **kw)
        # Another unit contained the file: its other lines lose the macro, although the include is gone as well.
        with self.assertRaisesRegex(ValueError, 'macro binding changed|include context changed'):
            self.check(both, [self.USER], extra={self.USER: '#include "old.cpp"\n#include "defs.h"\n'}, edits={self.USER: '#include "defs.h"\n'})


class DeclareNotLinkedTests(unittest.TestCase):
    DETAIL = {'reason': 'the emitted copy has no native out-of-line body',
              'evidence': ['all native uses expand inside the strict caller', 'masked body pattern is absent']}

    @staticmethod
    def op(tu=TWO, module='a.ren', functions=None):
        return {'op': 'declare_not_linked', 'tu': tu, 'module': module,
                'functions': ({'?ours_NotLinked@@YAXXZ': DeclareNotLinkedTests.DETAIL}
                              if functions is None else functions)}

    def test_adds_and_records_audited_not_linked_facts(self):
        symbol = '?ours_NotLinked@@YAXXZ'
        before = A._tu_facts(MAN['translation_units'])
        manifest, report = apply([self.op()])
        self.assertEqual(manifest['translation_units'][1]['not_linked'], {'a.ren': [symbol]})
        self.assertEqual(A._tu_facts(manifest['translation_units']) - before,
                         collections.Counter({('not_linked', 'a.ren', symbol, None): 1}))
        declared = [{'op': 1, 'tu': TWO, 'obj': 'two.obj', 'module': 'a.ren', 'functions': {symbol: self.DETAIL}}]
        self.assertEqual(report['not_linked_declared'], declared)
        info = dict(report, manifest=manifest, sha256='0' * 64, identity='1' * 64,
                    value={'version': 1, 'ops': [self.op()]}, files={})
        self.assertEqual(A.delta_record(info, {}, {})['not_linked_declared'], declared)

    def test_refuses_bad_module_names_facts_evidence_and_duplicates(self):
        symbol = '?ours_NotLinked@@YAXXZ'
        detail = self.DETAIL
        cases = [
            ('module must be an image', [self.op(module='b.ren')], MAN),
            ('functions maps status symbols', [self.op(functions={})], MAN),
            ('already has a functions fact', [self.op(tu=ONE, functions={'f': detail})], MAN),
            ('already has a ignore fact', [self.op(tu=ONE, module='a.ren', functions={'?dup@@YAXXZ': detail})], MAN),
            ('already has a not_linked fact', [self.op(tu=ONE, module='b.ren', functions={'k': detail})], MAN),
            ('generated-name pattern', [self.op(functions={'re:^ours_': detail})], MAN),
            ('non-empty reason', [self.op(functions={symbol: {'reason': '  ', 'evidence': ['evidence']}})], MAN),
            ('non-empty reason', [self.op(functions={symbol: {'reason': 'reason', 'evidence': []}})], MAN),
            ('non-empty reason', [self.op(functions={symbol: {'reason': 'reason', 'evidence': ['  ']}})], MAN),
            ('unknown fields', [self.op(functions={symbol: {'reason': 'reason', 'evidence': ['evidence'], 'extra': 1}})], MAN),
            ('declared not_linked twice', [self.op(), self.op()], MAN),
            ('declared not_linked twice', [self.op(), self.op(functions={'ours_NotLinked': detail})], MAN),
        ]
        for message, ops, manifest in cases:
            with self.subTest(message=message, ops=ops):
                with self.assertRaisesRegex(ValueError, message):
                    apply(ops, man=manifest)

    def test_accepted_strict_row_of_the_object_cannot_be_declared_absent(self):
        symbol = '?ours_AcceptedStrict@@YAXXZ'
        manifest, report = apply([self.op(functions={symbol: self.DETAIL})])
        info = dict(report, manifest=manifest)
        ledger = {'images': {'a.ren': [['two.obj', symbol, '0x40', 8, 'EXACT_MATCH', TWO]]}}
        with self.assertRaisesRegex(ValueError, 'accepted strict row'):
            A.delta_moves(info, ledger)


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

    def test_locate_only_delta_needs_no_files_and_states_each_symbol_once(self):
        ops = [LOC(TWO, 'a.ren', {'?m@@YAXXZ': '0x40', 'ours_n': '0x44'})]
        info = A.load_delta(self.delta(ops=ops, files={}), self.root)
        self.assertEqual((info['files'], info['created'], info['touched']), ({}, [], [TWO]))
        self.assertEqual(info['located'][0]['functions'], {'?m@@YAXXZ': '0x40', 'ours_n': '0x44'})
        self.assertEqual(info['manifest']['translation_units'][1]['functions']['a.ren']['ours_n'], '0x44')
        self.assertEqual(A.delta_record(info, {}, {})['located'], info['located'])
        with self.assertRaisesRegex(ValueError, 'already has the locator'):      # refused when the delta loads
            A.load_delta(self.delta(ops=[LOC(TWO, 'a.ren', {'h': '0x99'})], files={}), self.root)
        path = self.delta(ops=ops, files={})
        text = path.read_text()
        self.assertIn('"ours_n": "0x44"', text)
        path.write_text(text.replace('"ours_n": "0x44"', '"ours_n": "0x44", "ours_n": "0x48"'))   # json.loads would keep the last
        with self.assertRaisesRegex(ValueError, 'states .*ours_n.* twice'):
            A.load_delta(path, self.root)

    def test_module_filter_loads_from_a_file(self):
        ops = [{'op': 'move_functions', 'from': ONE, 'to': PART, 'functions': ['f'], 'modules': ['a.ren']}]
        info = A.load_delta(self.delta(ops=ops, files={}), self.root)
        self.assertEqual(info['moved'][0]['modules'], ['a.ren'])
        self.assertEqual(info['manifest']['translation_units'][0]['functions'], {'a.ren': {'g': '0x20'}, 'b.ren': {'f': '0x110', 'g': '0x120'}})
        self.assertEqual(info['manifest']['translation_units'][2]['functions'], {'a.ren': {'f': '0x10'}})
        self.assertEqual(A.delta_record(info, {}, {})['moved'][0]['modules'], ['a.ren'])
        with self.assertRaisesRegex(ValueError, 'are not built into'):                          # PART is built into a.ren only
            A.load_delta(self.delta(ops=[dict(ops[0], modules=['b.ren'])], files={}), self.root)

    def test_folded_locators_load_from_a_file(self):
        info = A.load_delta(self.delta(ops=[LOC(TWO, 'a.ren', {'z': '0x10'}, folded=['z'])], files={}), self.root)
        self.assertEqual((info['located'], [e['functions'] for e in info['folded']]), ([], [{'z': '0x10'}]))
        self.assertEqual(info['folded'][0]['shared'], {'z': ['f (%s)' % ONE]})                  # the address recon/.../one.cpp holds
        self.assertEqual(A.delta_record(info, {}, {})['folded'], info['folded'])
        with self.assertRaisesRegex(ValueError, 'list the symbol in folded'):                   # the fold is opt-in
            A.load_delta(self.delta(ops=[LOC(TWO, 'a.ren', {'z': '0x10'})], files={}), self.root)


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


class DefinesTests(unittest.TestCase):
    def test_set_defines_replaces_and_clears_one_images_list(self):
        man, report = apply([{'op': 'set_defines', 'tu': ONE, 'defines': {'a.ren': None, 'b.ren': ['PART=1']}}], man=SETTINGS, exists=lambda rel: True)
        one = man['translation_units'][0]
        self.assertEqual(one['defines'], {'b.ren': ['PART=1'], 'c.ren': ['C']})
        self.assertEqual((one['cflags'], report['touched']), (SETTINGS['translation_units'][0]['cflags'], [ONE]))
        man, _ = apply([{'op': 'set_defines', 'tu': ONE, 'defines': {'a.ren': None, 'c.ren': None}}], man=SETTINGS, exists=lambda rel: True)
        self.assertNotIn('defines', man['translation_units'][0])


class DeclareAliasTests(unittest.TestCase):
    """declare_alias: one entry per contribution of the TU's own object, and only with the verifier's proof in the candidate build."""
    SPEC = {'object': 'new.obj', 'section': 6, 'offset': 0, 'names': ['.data1', 'cppeh1.0.5'], 'rva': '0x900', 'size': 64,
            'sha256': '0' * 64}
    ADD = {'op': 'add_tu', 'after': ONE, 'tu': {'source': NEW, 'modules': ['a.ren'], 'functions': {'a.ren': {'n': '0x40'}}}}

    def setUp(self):
        self.addCleanup(A.configure, A.SUITE)
        A.configure('renderer')

    def op(self, tu=NEW, module='a.ren', **change):
        return {'op': 'declare_alias', 'tu': tu, 'module': module, 'alias': dict(self.SPEC, **change)}

    def test_new_unit_takes_the_entry(self):
        man, report = apply([self.ADD, self.op()], {NEW: 'n.cpp'})
        self.assertEqual(man['modules']['a.ren']['coff_aliases'], [self.SPEC])
        self.assertEqual([s['obj'] for s in report['aliases']], ['new.obj'])
        self.assertNotIn('coff_aliases', MAN['modules']['a.ren'])

    def test_published_unit_adds_or_renames_its_entry(self):
        first = dict(self.SPEC, object='one.obj')
        man, report = apply([self.op(tu=ONE, object='one.obj')])
        self.assertEqual((man['modules']['a.ren']['coff_aliases'], report['touched']), ([first], [ONE]))
        new = dict(first, names=['.data1', 'cppeh1.0.6'])
        rename = dict(self.op(tu=ONE, **{k: new[k] for k in ('object', 'names')}), replaces=first['names'])
        after, report = apply([rename], man=man)
        self.assertEqual(after['modules']['a.ren']['coff_aliases'], [new])
        self.assertEqual((report['aliases'][0]['alias'], report['aliases'][0]['replaces']), (new, first['names']))
        for what, op in (('duplicate or overlapping', {k: v for k, v in rename.items() if k != 'replaces'}),
                         ('no such alias entry', dict(rename, replaces=['.data1', 'cppeh1.0.7'])),
                         ('no such alias entry', dict(rename, replaces=new['names'])),
                         ('no such alias entry', dict(rename, alias=dict(new, sha256='1' * 64))),
                         ('no such alias entry', dict(rename, alias=dict(new, rva='0xa00'))),
                         ('no such alias entry', dict(rename, alias=dict(new, section=7)))):
            with self.subTest(what=what, op=op), self.assertRaisesRegex(ValueError, what):
                apply([op], man=man)

    def test_refusals(self):
        for what, ops, files in (('invalid alias identity', [self.op(tu=ONE)], None),
                                 ('an image it is built into', [self.ADD, self.op(module='b.ren')], {NEW: 'n.cpp'}),
                                 ('invalid alias identity', [self.ADD, self.op(object='one.obj')], {NEW: 'n.cpp'}),
                                 ('invalid alias identity', [self.ADD, self.op(offset=4)], {NEW: 'n.cpp'}),
                                 ('duplicate or overlapping', [self.ADD, self.op(), self.op(section=7, rva='0x920')], {NEW: 'n.cpp'})):
            with self.subTest(what=what, ops=ops), self.assertRaisesRegex(ValueError, what):
                apply(ops, files)

    def test_build_must_prove_it(self):
        info = {'aliases': [{'op': 2, 'tu': NEW, 'obj': 'new.obj', 'module': 'a.ren', 'alias': self.SPEC}]}
        reader = ['?n@@YAXXZ', 0, 0, 0, 0, 0, True]
        def status(proof=self.SPEC, readers=(reader,), conflicts=(), bound='0x900'):
            return {'a.ren': {'results': [], 'conflicts': {n: ['0x900'] for n in conflicts}, 'bindings': {
                'new.obj!.data1': '0x900', 'new.obj!cppeh1.0.5': bound,
                '_coff_aliases': {'0x900': {'contribution': proof, 'readers': list(readers)}} if proof else {}}}}
        A.delta_inert(info, status())
        for bad in (status(proof=None), status(proof=dict(self.SPEC, size=32)), status(readers=()), status(bound='0x910'),
                    status(readers=[reader[:6] + [False]]), status(conflicts=['new.obj!.data1'])):
            with self.assertRaisesRegex(ValueError, 'not proven'):
                A.delta_inert(info, bad)
        with self.assertRaisesRegex(ValueError, 'was not built'):
            A.delta_inert(info, {})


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

    def test_rename_of_an_absent_function_needs_its_protected_row(self):
        # ?k is only a not_linked fact: the rename needs no accepted row, but the baseline must hold its protected row.
        man, report = apply([{'op': 'rename_functions', 'tu': ONE, 'renames': {'?k@@YAXXZ': '?kk@@YAXXZ'}}])
        info = dict(report, manifest=man)
        self.assertEqual(A.delta_moves(info, self.LEDGER), {})
        row = dict(obj='one.obj', func='?k@@YAXXZ', status='NOT_LINKED', size=64)
        self.assertEqual(A.delta_kept(info, {'b.ren': {'results': [row]}}),
                         {('b.ren', 'one.obj', '?k@@YAXXZ'): (('b.ren', 'one.obj', '?kk@@YAXXZ'), 'NOT_LINKED', None, 64)})
        for bad in ([], [dict(row, status='UNPROVEN')], [dict(row, obj='two.obj')]):
            with self.assertRaisesRegex(ValueError, 'neither an accepted nor a protected'):
                A.delta_kept(info, {'b.ren': {'results': bad}})
        # a symbol that no fact and no accepted row names still refuses
        man, report = apply([{'op': 'rename_functions', 'tu': ONE, 'renames': {'?nosuch@@YAXXZ': '?kk@@YAXXZ'}}])
        with self.assertRaisesRegex(ValueError, 'names no accepted row'):
            A.delta_moves(dict(report, manifest=man), self.LEDGER)

    def test_rename_of_an_absent_handler_needs_its_protected_row(self):
        # An exception handler is named by its section number and has no manifest fact.
        man, report = apply([{'op': 'rename_functions', 'tu': ONE, 'renames': {'.text$x#39': '.text$x#41'}}])
        info = dict(report, manifest=man)
        self.assertEqual(A.delta_moves(info, self.LEDGER), {})
        row = dict(obj='one.obj', func='.text$x#39', status='NOT_LINKED', size=21)
        self.assertEqual(A.delta_kept(info, {'b.ren': {'results': [row]}}),
                         {('b.ren', 'one.obj', '.text$x#39'): (('b.ren', 'one.obj', '.text$x#41'), 'NOT_LINKED', None, 21)})
        for bad in ([], [dict(row, status='UNPROVEN')], [dict(row, func='.text$x#40')]):
            with self.assertRaisesRegex(ValueError, 'neither an accepted nor a protected'):
                A.delta_kept(info, {'b.ren': {'results': bad}})
        man, report = apply([{'op': 'rename_functions', 'tu': ONE, 'renames': {'.text$x#39': '?kk@@YAXXZ'}}])
        with self.assertRaisesRegex(ValueError, 'names no accepted row'):
            A.delta_moves(dict(report, manifest=man), self.LEDGER)

    def test_two_units_give_up_their_own_copy_of_one_symbol(self):
        move = lambda src, dst: {'op': 'move_functions', 'from': src, 'to': dst, 'functions': ['g']}
        man, report = apply(SPLIT[:2] + [move(TWO, NEW)], {NEW: 'n.cpp'})
        ledger = {'images': {'a.ren': [['one.obj', '?g@@YAXXZ', '0x20', 16], ['two.obj', '?g@@YAXXZ', '0x20', 16]]}}
        moves = A.delta_moves(dict(report, manifest=man), ledger)
        self.assertEqual({k[1]: v[0] for k, v in moves.items()},
                         {o: ('a.ren', 'new.obj', '?g@@YAXXZ') for o in ('one.obj', 'two.obj')})
        for again in (move(ONE, TWO), move(NEW, TWO)):              # the same copy again, or a chain
            with self.assertRaisesRegex(ValueError, 'a second time'):
                apply(SPLIT[:2] + [again], {NEW: 'n.cpp'})

    def test_signature_only_rename_keeps_the_plain_key(self):
        # A plain-keyed locator (renderer manifests) whose decorated symbol only changes its signature keeps its key;
        # the rename is still recorded, so the accepted row moves to the new decorated identity.
        man, report = apply([{'op': 'rename_functions', 'tu': ONE, 'renames': {'?g@@YAXXZ': '?g@@YAXH@Z'}}])
        self.assertEqual(man['translation_units'][0]['functions'], {'a.ren': {'f': '0x10', 'g': '0x20'},
                                                                    'b.ren': {'f': '0x110', 'g': '0x120'}})
        self.assertEqual(report['renamed'], [{'op': 1, 'tu': ONE, 'obj': 'one.obj', 'renames': {'?g@@YAXXZ': '?g@@YAXH@Z'}}])
        moves = A.delta_moves(dict(report, manifest=man), self.LEDGER)
        self.assertEqual(moves[('a.ren', 'one.obj', '?g@@YAXXZ')], (('a.ren', 'one.obj', '?g@@YAXH@Z'), '0x20', 16))

    def test_rename_to_overloads_keeps_decorated_keys(self):
        # Plain-keyed facts renamed to overloads of one plain name (the d3d.ren clippers -> DoClip<C,TLVertex>
        # instances) keep the decorated new symbols as keys instead of collapsing onto one plain key.
        man, report = apply([{'op': 'rename_functions', 'tu': ONE,
                              'renames': {'?f@@YAXXZ': '?d@@YAXH@Z', '?g@@YAXXZ': '?d@@YAXM@Z'}}])
        self.assertEqual(man['translation_units'][0]['functions'],
                         {'a.ren': {'?d@@YAXH@Z': '0x10', '?d@@YAXM@Z': '0x20'},
                          'b.ren': {'?d@@YAXH@Z': '0x110', '?d@@YAXM@Z': '0x120'}})
        self.assertEqual(report['renamed'][0]['renames'], {'?f@@YAXXZ': '?d@@YAXH@Z', '?g@@YAXXZ': '?d@@YAXM@Z'})

    def test_rename_to_an_overload_of_another_unit(self):
        # TWO locates the plain name h in a.ren. The new key stays decorated there, and TWO's accepted row must prove that
        # its h is another overload; without such a row, or with the same symbol, the rename is refused.
        man, report = apply([{'op': 'rename_functions', 'tu': ONE, 'renames': {'?g@@YAXXZ': '?h@@YAXH@Z'}}])
        self.assertEqual(man['translation_units'][0]['functions'],
                         {'a.ren': {'f': '0x10', '?h@@YAXH@Z': '0x20'}, 'b.ren': {'f': '0x110', 'h': '0x120'}})
        self.assertEqual(man['translation_units'][1]['functions'], {'a.ren': {'h': '0x30'}})
        info = dict(report, manifest=man)
        ledger = lambda *rows: {'images': dict(self.LEDGER['images'], **{'a.ren': self.LEDGER['images']['a.ren'] + list(rows)})}
        row = lambda s: ['two.obj', s, '0x30', 16, 'EXACT_MATCH', TWO]
        moves = A.delta_moves(info, ledger(row('?h@@YAXM@Z')))
        self.assertEqual(moves[('a.ren', 'one.obj', '?g@@YAXXZ')], (('a.ren', 'one.obj', '?h@@YAXH@Z'), '0x20', 16))
        for rows in ((), (row('?h@@YAXH@Z'),), (row('?h@@YAXM@Z'), row('?h@@YAXH@Z'))):
            with self.assertRaisesRegex(ValueError, 'duplicates the name'):
                A.delta_moves(info, ledger(*rows))

    def test_rename_refusals(self):
        r = lambda renames, tu=ONE: {'op': 'rename_functions', 'tu': tu, 'renames': renames}
        for message, ops in (('no chains', [r({'?g@@YAXXZ': '?x@@YAXXZ', '?x@@YAXXZ': '?y@@YAXXZ'})]),
                             ('distinct', [r({'?g@@YAXXZ': '?x@@YAXXZ', '?f@@YAXXZ': '?x@@YAXXZ'})]),
                             ('no re:', [r({'re:^___sti__one_cpp_': '?x@@YAXXZ'})]),
                             ('distinct', [r({})]),
                             ('already in', [r({'?g@@YAXXZ': '?f@@YAXXZ'})]),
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

    def test_a_definition_the_scan_never_saw_is_left_to_the_build(self):
        # The text scan cannot see a compiler-generated constructor. It refuses a rename only when it sees the OLD symbol
        # in the current sources; otherwise the accepted row must come out of the candidate build.
        ctor = {'??0Box@@QAE@XZ': '??0Box_t@@QAE@XZ'}
        man, report = apply([{'op': 'rename_functions', 'tu': ONE, 'renames': ctor}])
        info = dict(report, manifest=man)
        with tempfile.TemporaryDirectory(prefix='delta-unseen-') as tmp:
            now, new = Path(tmp) / 'now', Path(tmp) / 'new'
            for base in (now, new):
                (base / 'recon/renderer/x').mkdir(parents=True)
                (base / 'recon/renderer/manifest.json').write_text(json.dumps(man))
                (base / TWO).write_bytes(b'int h;\n')
            (new / ONE).write_bytes(b'struct Box_t { V m; };\n')
            with mock.patch.object(A, 'ROOT', now):
                (now / ONE).write_bytes(b'struct Box { V m; };\n')                # generated: never visible
                A.delta_defined(new, info)
                (now / ONE).write_bytes(b'struct Box { V m; Box() {} };\nBox::Box()\n{\n}\n')    # visible, then gone
                with self.assertRaisesRegex(ValueError, 'do not define'):
                    A.delta_defined(new, info)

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


# Function-template instances: ICL 3.0 (-Qvc5) mangles one like a plain function, VC5 spells the template arguments ('??$').
ICL = '?DoClip@@YAHAAVNearZClip@@AAPAVTLVertex@@AAH1@Z'
VC5 = '??$DoClip@VNearZClip@@VTLVertex@@@@YAHAAVNearZClip@@AAPAVTLVertex@@AAH1@Z'
DOCLIP = 'template<class C, class V>\nint DoClip(C &clipper, V* &pVerts, int &nVerts, V* &pOut)\n{\n\treturn 1;\n}\n'   # d3d_model_draw.cpp's shape


class TemplateDefinitionTests(unittest.TestCase):
    """function_spans / delta_defined see function-template instances, in both mangling forms, and nothing else."""
    PLAIN = 'int DoClip(NearZClip &c, TLVertex *&v, int &n, TLVertex *&o)\n{\n\treturn 2;\n}\n'
    CALLS = ('int use(NearZClip &a, TLVertex *&v, int &n, TLVertex *&o)\n{\n\tif(!DoClip(a, v, n, o))\n\t\treturn 0;\n'
             '\twhile(DoClip(a, v, n, o)) {\n\t}\n\treturn DoClip(a, v, n, o);\n}\n')

    @staticmethod
    def bodies(text, sym):
        return [text[lo:hi] for lo, hi in A.function_spans(text, sym)]

    def test_both_mangling_forms_see_the_template_definition(self):
        specialization = ('template<> int DoClip<NearZClip, TLVertex>(NearZClip &c, TLVertex *&v, int &n, TLVertex *&o)\n'
                          '{\n\treturn 3;\n}\n')
        for sym in (ICL, VC5):
            with self.subTest(sym=sym[:12]):
                self.assertEqual(self.bodies(DOCLIP, sym), ['{\n\treturn 1;\n}'])
                self.assertEqual(self.bodies(self.CALLS + DOCLIP, sym), ['{\n\treturn 1;\n}'])        # calls are no definitions
                self.assertEqual(self.bodies(specialization, sym), ['{\n\treturn 3;\n}'])             # nor is a specialization a stranger
                spaced = DOCLIP.replace('template<class C, class V>\nint', 'template <class C,\n          class V>\nstatic inline int\n')
                self.assertEqual(self.bodies(spaced, sym), ['{\n\treturn 1;\n}'])

    def test_a_different_base_name_or_signature_never_matches(self):
        other = {'another name': DOCLIP.replace('DoClip', 'DoClipX'), 'a longer name': DOCLIP.replace('DoClip', 'DoClipper'),
                 'a prefixed name': DOCLIP.replace('DoClip', 'MyDoClip'), 'a member of a class': DOCLIP.replace('int DoClip', 'int Foo::DoClip'),
                 'another parameter count': 'template<class C>\nint DoClip(C &clipper)\n{\n\treturn 1;\n}\n',
                 'a declaration': 'template<class C, class V> int DoClip(C &c, V *&v, int &n, V *&o);\n', 'calls': self.CALLS}
        for sym in (ICL, VC5):
            for what, text in other.items():
                with self.subTest(sym=sym[:12], what=what):
                    self.assertEqual(A.function_spans(text, sym), [])
        for sym in ('?DoClipX@@YAHAAVNearZClip@@AAPAVTLVertex@@AAH1@Z', '??$DoClipX@VNearZClip@@VTLVertex@@@@YAHAAVNearZClip@@AAPAVTLVertex@@AAH1@Z',
                    '?Clip@@YAHAAVNearZClip@@AAPAVTLVertex@@AAH1@Z', '?DoClip@Foo@@QAEHAAVNearZClip@@AAPAVTLVertex@@AAH1@Z',
                    '?DoClip@@YAHH@Z', '??$DoClip@H@@YAHH@Z'):                                          # the template is for DoClip<..>(4 params)
            with self.subTest(sym=sym):
                self.assertEqual(A.function_spans(DOCLIP, sym), [])

    def test_plain_functions_keep_their_overload_resolution(self):
        text = 'int Foo(int a)\n{\n\treturn a;\n}\ntemplate<class T>\nint Foo(T a, T b)\n{\n\treturn b;\n}\n'
        self.assertEqual(self.bodies(text, '?Foo@@YAHH@Z'), ['{\n\treturn a;\n}'])               # the one-parameter overload only
        self.assertEqual(self.bodies(text, '?Foo@@YAHHH@Z'), ['{\n\treturn b;\n}'])              # the two-parameter template only
        self.assertEqual(A.function_spans(text, '?Foo@@YAHHHH@Z'), [])                            # a mismatched signature still refuses
        self.assertEqual(A.function_spans('int Foo(int a)\n{\n\treturn a;\n}\n', '?Foo@@YAHHH@Z'), [])
        self.assertEqual(A.function_spans('int Foo(int a)\n{\n\treturn a;\n}\n', '??$Foo@H@@YAHH@Z'), [])   # and no template, no instance

    def test_plain_and_template_definitions_of_one_name_are_ambiguous_for_the_plain_looking_symbol_only(self):
        text = self.PLAIN + DOCLIP
        self.assertEqual(self.bodies(text, ICL), ['{\n\treturn 2;\n}', '{\n\treturn 1;\n}'])      # both fit: ICL cannot tell them apart
        with self.assertRaisesRegex(ValueError, '2 definitions'):
            A.body_span(text, ICL)                                                                 # so a body overlay refuses to guess
        self.assertEqual(self.bodies(text, VC5), ['{\n\treturn 1;\n}'])                          # '??$' names an instance: the template
        lo, hi = A.body_span(text, VC5)                                                            # so a body overlay can take it
        self.assertEqual(text[lo:hi], '{\n\treturn 1;\n}')
        self.assertEqual(A.function_spans(self.PLAIN, VC5), [])                                    # a plain function never defines it
        self.assertEqual(self.bodies(self.PLAIN, ICL), ['{\n\treturn 2;\n}'])

    def test_a_template_header_belongs_to_its_own_declaration(self):
        after_declaration = 'template<class T>\nint Foo(T x);\n' + self.PLAIN
        after_class = 'template<class T>\nstruct X\n{\n\tT t;\n};\n' + self.PLAIN
        after_definition = 'template<class T>\nint Foo(T x)\n{\n}\n' + self.PLAIN                          # a '}' ends a declaration too
        for text in (after_declaration, after_class, after_definition):
            self.assertEqual(A.function_spans(text, VC5), [])                                      # the plain function is not under a header
            self.assertEqual(len(A.function_spans(text, ICL)), 1)
        inside = 'struct S\n{\n\ttemplate<class C, class V> int DoClip(C &c, V *&v, int &n, V *&o) { return 1; }\n};\n'
        self.assertEqual(len(A.function_spans(inside, VC5)), 1)                                    # a member template defined in place

    def test_qualified_names_and_template_arguments(self):
        cases = (('??$g@UA@NS@@@NS@@YAXXZ', 'template<class T> void NS::g()\n{\n}\n'),                        # '::' inside the arguments
                 ('??$Max@H@Util@@YAHHH@Z', 'template<class T> int Util::Max(T a, T b)\n{\n\treturn a;\n}\n'),
                 ('??$f@V?$vec@H@@@@YAXPAV?$vec@H@@@Z', 'template<class T> void f(T *p)\n{\n}\n'),               # nested arguments
                 ('?Init@?$CMoArray@UDRecord_t@@VDefaultCache@@@@QAEHKG@Z',
                  'template<class T, class C> int CMoArray<T, C>::Init(DWORD n, WORD g)\n{\n\treturn 1;\n}\n'),
                 ('??0?$CMoArray@UDRecord_t@@VDefaultCache@@@@QAE@XZ', 'template<class T, class C> CMoArray<T, C>::CMoArray()\n{\n}\n'),
                 ('??1?$CMoArray@UDRecord_t@@VDefaultCache@@@@QAE@XZ', 'template<class T, class C> CMoArray<T, C>::~CMoArray()\n{\n}\n'),
                 ('??Hfoo@@QAEHH@Z', 'int foo::operator+(int x)\n{\n\treturn x;\n}\n'),                       # operators are as before
                 ('??6foo@@QAEHH@Z', 'int foo::operator<<(int x)\n{\n\treturn x;\n}\n'))
        for sym, text in cases:
            with self.subTest(sym=sym):
                self.assertEqual(len(A.function_spans(text, sym)), 1)
        for text in ('template<class T> void NS::h()\n{\n}\n', 'template<class T> void Other::g()\n{\n}\n'):
            self.assertEqual(A.function_spans(text, '??$g@UA@NS@@@NS@@YAXXZ'), [])                 # another base name, another scope

    def test_delta_defined_sees_template_instances_in_the_tu_or_its_headers(self):
        root = Path(tempfile.mkdtemp(prefix='delta-template-'))
        header = root / 'recon/renderer/x/one.h'
        try:
            (root / 'recon/renderer/x').mkdir(parents=True)
            (root / TWO).write_bytes(b'int h;\n')
            for sym in (ICL, VC5):
                man, report = apply([{'op': 'rename_functions', 'tu': ONE, 'renames': {'?zz@@YAXXZ': sym}}])
                info = dict(report, manifest=man)
                (root / 'recon/renderer/manifest.json').write_text(json.dumps(man))
                (root / ONE).write_bytes(b'#include "one.h"\nvoid f() {}\n')
                with self.subTest(sym=sym[:12]):
                    header.write_bytes(b'inline void g() {}\n')
                    with self.assertRaisesRegex(ValueError, 'do not define'):
                        A.delta_defined(root, info)
                    header.write_bytes(DOCLIP.encode())
                    A.delta_defined(root, info)                                                    # the template in an included header
                    header.write_bytes(b'inline void g() {}\n')
                    (root / ONE).write_bytes(b'void f() {}\n' + DOCLIP.encode())
                    A.delta_defined(root, info)                                                    # or in the TU text
                    for text in (DOCLIP.replace('DoClip', 'DoClipX'), 'template<class C>\nint DoClip(C &c)\n{\n}\n',
                                 'template<class C, class V> int DoClip(C &c, V *&v, int &n, V *&o);\n'):
                        (root / ONE).write_bytes(text.encode())                                    # base name, signature, a declaration
                        with self.assertRaisesRegex(ValueError, 'do not define'):
                            A.delta_defined(root, info)
            (root / ONE).write_bytes(self.PLAIN.encode())                                          # a plain function: ICL's instance only
            icl, report = apply([{'op': 'rename_functions', 'tu': ONE, 'renames': {'?zz@@YAXXZ': ICL}}])
            A.delta_defined(root, dict(report, manifest=icl))
            vc5, report = apply([{'op': 'rename_functions', 'tu': ONE, 'renames': {'?zz@@YAXXZ': VC5}}])
            with self.assertRaisesRegex(ValueError, 'do not define'):
                A.delta_defined(root, dict(report, manifest=vc5))
        finally:
            shutil.rmtree(root, ignore_errors=True)

    def test_the_promoted_unit_a_instances_resolve_to_one_definition_each(self):
        source, state = A.ROOT / 'src/renderer/d3d/drawmodel.cpp', A.ROOT / 'recon/state/d3d.ren.tsv'
        self.addCleanup(A.configure, A.SUITE)
        A.configure('renderer')
        man = A.manifest()
        unit = next(t for t in man['translation_units'] if t['source'] == 'src/renderer/d3d/drawmodel.cpp')
        texts = [(A.ROOT / f).read_bytes().decode('latin-1') for f in
                 sorted(A.include_closure(A.ROOT, source, A.tu_include_dirs(A.ROOT, man, unit)))]
        syms = [r[1] for r in (line.split('\t') for line in state.read_text(encoding='utf-8').splitlines()[1:])
                if r[0] == 'drawmodel.obj' and A.undecorate(r[1], True) == 'DoClip']
        self.assertEqual(len(syms), 6)
        for sym in syms:
            with self.subTest(sym=sym):
                self.assertEqual(sum(len(A.function_spans(text, sym)) for text in texts), 1)


class ModuleFilterTests(unittest.TestCase):
    """move_functions / rename_functions with `modules`: only those images' facts and accepted rows change."""
    exists = staticmethod(lambda rel: rel in (ONE, UNIT))

    def run_ops(self, ops, man=TRIO):
        return apply(ops, man=man, exists=self.exists)

    @staticmethod
    def move(modules=None, syms=CLIPS, src=ONE, dst=UNIT):
        return dict({'op': 'move_functions', 'from': src, 'to': dst, 'functions': syms}, **({} if modules is None else {'modules': modules}))

    @staticmethod
    def rename(renames, modules=None, tu=ONE):
        return dict({'op': 'rename_functions', 'tu': tu, 'renames': renames}, **({} if modules is None else {'modules': modules}))

    def test_a_move_limited_to_one_image_leaves_the_other_images_where_they_are(self):
        man, report = self.run_ops([self.move(['a.ren'])])
        one, unit = man['translation_units']
        self.assertEqual(unit['functions'], {'a.ren': {'u': '0x40', 'ClipNear': '0x10', 'ClipFar': '0x20'}})
        self.assertEqual((unit['not_linked'], unit['ignore']), ({'a.ren': ['ClipTop']}, {'a.ren': ['?dup@@YAXXZ']}))
        self.assertEqual(one['functions'], dict(TRIO['translation_units'][0]['functions'], **{'a.ren': {'k': '0x30'}}))
        self.assertEqual((one['not_linked'], one['ignore']), ({'b.ren': ['ClipTop']}, {'c.ren': ['?dup@@YAXXZ']}))
        self.assertEqual(report['moved'], [{'op': 1, 'from': ONE, 'to': UNIT, 'from_obj': 'one.obj', 'to_obj': 'unit.obj',
                                            'to_modules': ['a.ren', 'c.ren'], 'functions': CLIPS, 'emitted_only': [], 'modules': ['a.ren']}])
        # Two images: the receiving TU is built into both; the third keeps everything.
        man, _ = self.run_ops([self.move(['a.ren', 'c.ren'])])
        one, unit = man['translation_units']
        self.assertEqual(unit['functions'], {'a.ren': {'u': '0x40', 'ClipNear': '0x10', 'ClipFar': '0x20'},
                                             'c.ren': {'ClipNear': '0x210', 'ClipFar': '0x220'}})
        self.assertEqual(unit['ignore'], {'a.ren': ['?dup@@YAXXZ'], 'c.ren': ['?dup@@YAXXZ']})
        self.assertEqual((one['functions']['b.ren'], one['not_linked']), (TRIO['translation_units'][0]['functions']['b.ren'], {'b.ren': ['ClipTop']}))
        self.assertNotIn('ignore', one)
        with self.assertRaisesRegex(ValueError, 'would be lost'):          # unfiltered, b.ren's facts cannot follow: the old refusal
            self.run_ops([self.move()])
        # Without the filter the unit reports no `modules`; with it the report and the receipt say which images.
        _, report = self.run_ops([self.move(['a.ren'], ['ClipNear'])])
        _, plain = self.run_ops([self.move(None, ['ClipNear'])], man=dict(TRIO, translation_units=[
            TRIO['translation_units'][0], dict(TRIO['translation_units'][1], modules=['a.ren', 'b.ren', 'c.ren'])]))
        self.assertEqual(('modules' in report['moved'][0], 'modules' in plain['moved'][0]), (True, False))

    def test_fact_conservation_holds_per_image(self):
        before = A._tu_facts(TRIO['translation_units'])
        per_image = lambda counter, image: sorted((k[:1] + k[2:] for k in counter.elements() if k[1] == image), key=str)
        for modules in (['a.ren'], ['c.ren'], ['a.ren', 'c.ren']):
            with self.subTest(modules=modules):
                man, _ = self.run_ops([self.move(modules)])
                after = A._tu_facts(man['translation_units'])
                self.assertEqual(after, before)                                  # a move changes the owner of facts, nothing else
                for image in TRIO['modules']:
                    self.assertEqual(per_image(after, image), per_image(before, image))
                for image in set(TRIO['modules']) - set(modules):                # outside the filter every fact stays in the source
                    for fact in A.TU_FACTS:
                        self.assertEqual(man['translation_units'][0].get(fact, {}).get(image), TRIO['translation_units'][0].get(fact, {}).get(image))
                    self.assertEqual({fact: man['translation_units'][1].get(fact, {}).get(image) for fact in A.TU_FACTS},
                                     {fact: TRIO['translation_units'][1].get(fact, {}).get(image) for fact in A.TU_FACTS})
        # A rename relabels exactly the listed image's facts.
        renames = {'?ClipNear@@YAXXZ': '?DoClipNear@@YAXXZ', 'ClipTop': '?DoClipTop@@YAXXZ'}
        man, _ = self.run_ops([self.rename(renames, ['b.ren'])])
        after = A._tu_facts(man['translation_units'])
        self.assertEqual(before - after, collections.Counter({('functions', 'b.ren', 'ClipNear', '0x110'): 1, ('not_linked', 'b.ren', 'ClipTop', None): 1}))
        self.assertEqual(after - before, collections.Counter({('functions', 'b.ren', 'DoClipNear', '0x110'): 1,
                                                               ('not_linked', 'b.ren', '?DoClipTop@@YAXXZ', None): 1}))

    def test_a_function_without_facts_in_the_filter_is_an_emitted_row_of_those_images(self):
        # `bonly` has a locator in b.ren only: limited to a.ren it moves nothing and names an accepted row of one.obj in a.ren.
        ledger = {'images': {'a.ren': [['one.obj', '?ghost@@YAXXZ', '0x70', 8, 'EXACT_MATCH', ONE]],
                             'c.ren': [['one.obj', '?ghost@@YAXXZ', '0x270', 8, 'EXACT_MATCH', ONE]],
                             'b.ren': [['one.obj', '?bonly@@YAXXZ', '0x140', 8, 'EXACT_MATCH', ONE]]}}
        man, report = self.run_ops([self.move(['a.ren'], ['ghost'])])
        self.assertEqual(report['moved'][0]['emitted_only'], ['ghost'])
        moves = A.delta_moves(dict(report, manifest=man), ledger)
        self.assertEqual(moves, {('a.ren', 'one.obj', '?ghost@@YAXXZ'): (('a.ren', 'unit.obj', '?ghost@@YAXXZ'), '0x70', 8)})   # not c.ren's
        man, report = self.run_ops([self.move(['a.ren'], ['bonly'])])
        self.assertEqual((report['moved'][0]['emitted_only'], man['translation_units'][0]['functions']['b.ren']['bonly']), (['bonly'], '0x140'))
        with self.assertRaisesRegex(ValueError, r"neither a manifest fact of .* nor an accepted row of one\.obj in \['a\.ren'\]"):
            A.delta_moves(dict(report, manifest=man), ledger)

    def test_delta_moves_and_kept_rows_follow_only_the_listed_images(self):
        all3 = dict(TRIO, translation_units=[TRIO['translation_units'][0], dict(TRIO['translation_units'][1], modules=['a.ren', 'b.ren', 'c.ren'])])
        status = {img: {'results': [dict(obj='one.obj', func='?dup@@YAXXZ', status='IGNORED', size=8, rva='0x50'),
                                    dict(obj='one.obj', func='?ClipTop@@YAXXZ', status='NOT_LINKED', size=8),
                                    dict(obj='one.obj', func='?k@@YAXXZ', status='UNPROVEN', size=8)]} for img in TRIO['modules']}
        step = lambda image: {(image, 'one.obj', '?ClipNear@@YAXXZ'): ((image, 'unit.obj', '?ClipNear@@YAXXZ'), LEDGER3['images'][image][0][2], 16),
                              (image, 'one.obj', '?ClipFar@@YAXXZ'): ((image, 'unit.obj', '?ClipFar@@YAXXZ'), LEDGER3['images'][image][1][2], 16)}
        for modules, images in ((None, ['a.ren', 'b.ren', 'c.ren']), (['a.ren'], ['a.ren']), (['b.ren', 'c.ren'], ['b.ren', 'c.ren'])):
            with self.subTest(modules=modules):
                man, report = self.run_ops([self.move(modules)], man=all3)
                info = dict(report, manifest=man)
                self.assertEqual(A.delta_moves(info, LEDGER3), {k: v for image in images for k, v in step(image).items()})
                kept = A.delta_kept(info, status)
                self.assertEqual(sorted(kept), sorted((image, 'one.obj', sym) for image in images for sym in ('?ClipTop@@YAXXZ', '?dup@@YAXXZ')))
                self.assertEqual(kept[images[0], 'one.obj', '?dup@@YAXXZ'], ((images[0], 'unit.obj', '?dup@@YAXXZ'), 'IGNORED', '0x50', 8))

    def test_a_rename_limited_to_one_image(self):
        renames = {'?ClipNear@@YAXXZ': '?DoClipNear@@YAXXZ', 'ClipTop': '?DoClipTop@@YAXXZ'}
        man, report = self.run_ops([self.rename(renames, ['b.ren'])])
        one = man['translation_units'][0]
        original = TRIO['translation_units'][0]
        self.assertEqual(list(one['functions']['b.ren'].items()), [('DoClipNear', '0x110'), ('ClipFar', '0x120'), ('k', '0x130'), ('bonly', '0x140')])
        self.assertEqual((one['functions']['a.ren'], one['functions']['c.ren']), (original['functions']['a.ren'], original['functions']['c.ren']))
        self.assertEqual((one['not_linked'], one['ignore']), ({'a.ren': ['ClipTop'], 'b.ren': ['?DoClipTop@@YAXXZ']}, original['ignore']))
        self.assertEqual(report['renamed'], [{'op': 1, 'tu': ONE, 'obj': 'one.obj', 'renames': renames, 'modules': ['b.ren']}])
        # The accepted rows and the protected rows follow the same images only.
        info = dict(report, manifest=man)
        with self.assertRaisesRegex(ValueError, r"renamed \['ClipTop'\] names no accepted row of one\.obj in \['b\.ren'\]"):
            A.delta_moves(info, LEDGER3)
        man, report = self.run_ops([self.rename({'?ClipNear@@YAXXZ': '?DoClipNear@@YAXXZ'}, ['b.ren'])])
        info = dict(report, manifest=man)
        self.assertEqual(A.delta_moves(info, LEDGER3),
                         {('b.ren', 'one.obj', '?ClipNear@@YAXXZ'): (('b.ren', 'one.obj', '?DoClipNear@@YAXXZ'), '0x110', 16)})
        status = {img: {'results': [dict(obj='one.obj', func='?ClipNear@@YAXXZ', status='NOT_LINKED', size=8)]} for img in TRIO['modules']}
        self.assertEqual(A.delta_kept(info, status),
                         {('b.ren', 'one.obj', '?ClipNear@@YAXXZ'): (('b.ren', 'one.obj', '?DoClipNear@@YAXXZ'), 'NOT_LINKED', None, 8)})
        # Without the filter every image is relabeled, as before.
        man, report = self.run_ops([self.rename({'?ClipNear@@YAXXZ': '?DoClipNear@@YAXXZ'})])
        self.assertTrue(all('DoClipNear' in man['translation_units'][0]['functions'][img] for img in TRIO['modules']))
        self.assertNotIn('modules', report['renamed'][0])
        self.assertEqual(len(A.delta_moves(dict(report, manifest=man), LEDGER3)), 3)

    def test_move_then_rename_in_the_receiving_tu_for_the_same_image(self):
        ops = [self.move(['a.ren'], ['ClipNear', 'ClipFar']),
               self.rename({'?ClipNear@@YAXXZ': '?DoClipNear@@YAXXZ'}, ['a.ren'], tu=UNIT)]
        man, report = self.run_ops(ops)
        one, unit = man['translation_units']
        self.assertEqual(unit['functions'], {'a.ren': {'u': '0x40', 'DoClipNear': '0x10', 'ClipFar': '0x20'}})
        self.assertEqual(one['functions']['b.ren']['ClipNear'], '0x110')            # the other images keep the old name and place
        self.assertEqual([(r['op'], r['modules']) for r in report['moved'] + report['renamed']], [(1, ['a.ren']), (2, ['a.ren'])])
        self.assertEqual(A.delta_moves(dict(report, manifest=man), LEDGER3),
                         {('a.ren', 'one.obj', '?ClipNear@@YAXXZ'): (('a.ren', 'unit.obj', '?DoClipNear@@YAXXZ'), '0x10', 16),
                          ('a.ren', 'one.obj', '?ClipFar@@YAXXZ'): (('a.ren', 'unit.obj', '?ClipFar@@YAXXZ'), '0x20', 16)})

    def test_refusals(self):
        taken = dict(TRIO, translation_units=[TRIO['translation_units'][0],
                                              dict(TRIO['translation_units'][1], functions={'a.ren': {'ClipNear': '0x99'}})])
        cases = [
            ('unknown images', [self.move(['z.ren'])], TRIO),
            ('unknown images', [self.move(['a.ren', 'z.ren'])], TRIO),
            ('unknown images', [self.rename({'ClipTop': 'ClipTopX'}, ['z.ren'])], TRIO),
            ('are not built into .*unit.cpp', [self.move(['b.ren'])], TRIO),                    # UNIT is not built into b.ren
            ('are not built into .*unit.cpp', [self.move(['a.ren', 'b.ren'], src=UNIT, dst=ONE)], TRIO),   # nor is the source
            ('are not built into .*unit.cpp', [self.rename({'u': 'uu'}, ['b.ren'], tu=UNIT)], TRIO),
            ('modules lists distinct images', [self.move([])], TRIO),
            ('modules lists distinct images', [self.move('a.ren')], TRIO),
            ('modules lists distinct images', [self.move(['a.ren', 'a.ren'])], TRIO),
            ('modules lists distinct images', [self.move([7])], TRIO),
            ('modules lists distinct images', [dict(self.move(), modules=None)], TRIO),
            ('modules lists distinct images', [self.rename({'ClipTop': 'ClipTopX'}, [])], TRIO),
            ('unknown fields', [dict(self.move(['a.ren']), module='a.ren')], TRIO),
            ('unknown fields', [dict(self.rename({'ClipTop': 'ClipTopX'}), module='a.ren')], TRIO),
            ('unknown fields', [{'op': 'set_flags', 'tu': ONE, 'cflags': {'a.ren': '-O2'}, 'modules': ['a.ren']}], TRIO),
            ('unknown fields', [LOC(ONE, 'a.ren', {'z': '0x99'}, modules=['a.ren'])], TRIO),
            ('would be lost', [self.move()], TRIO),                                              # every image: b.ren cannot follow
            ('already in', [self.move(['a.ren'])], taken),                                       # the receiving TU has it in a.ren
            ('a second time', [self.move(['a.ren']), self.move(['c.ren'])], TRIO),               # a symbol moves once per delta
            ('second time', [self.rename({'ClipTop': 'ClipTopX'}, ['a.ren']), self.rename({'ClipTop': 'ClipTopY'}, ['b.ren'])], TRIO),
            ('generated-name', [self.move(['a.ren'], ['re:^___sti__one_cpp_'])], TRIO),
            ('no chains', [self.rename({'ClipTop': 'ClipTopX', 'ClipTopX': 'ClipTopY'}, ['a.ren'])], TRIO),
            ('distinct from/to', [self.move(['a.ren'], src=ONE, dst=ONE)], TRIO),
        ]
        for message, ops, man in cases:
            with self.subTest(message=message, ops=ops):
                with self.assertRaisesRegex(ValueError, message):
                    self.run_ops(ops, man)

    def test_locate_guards_look_at_the_listed_images_only(self):
        here = lambda image: LOC(ONE, image, {'ClipX': '0x150'})
        move = self.move(['a.ren'], ['ClipX'])
        for message, ops in (('which this delta locates', [here('a.ren'), move]),             # located in a listed image
                             ('moves or is renamed away', [move, here('a.ren')])):
            with self.subTest(ops=ops):
                with self.assertRaisesRegex(ValueError, message):
                    self.run_ops(ops)
        for ops in ([here('b.ren'), move], [move, here('b.ren')]):                            # b.ren did not move
            with self.subTest(ops=ops):
                man, _ = self.run_ops(ops)
                self.assertEqual(man['translation_units'][0]['functions']['b.ren']['ClipX'], '0x150')
        rename = self.rename({'ClipX': '?ClipXX@@YAXXZ'}, ['a.ren'])
        with self.assertRaisesRegex(ValueError, 'which this delta locates'):
            self.run_ops([here('a.ren'), rename])
        with self.assertRaisesRegex(ValueError, 'moves or is renamed away'):
            self.run_ops([rename, here('a.ren')])
        self.run_ops([rename, here('b.ren')])

    def test_the_record_keeps_the_filter(self):
        ops = [self.move(['a.ren'], ['ClipNear', 'ClipFar']), self.rename({'?ClipNear@@YAXXZ': '?DoClipNear@@YAXXZ'}, ['a.ren'], tu=UNIT)]
        man, report = self.run_ops(ops)
        info = dict(report, manifest=man, sha256='0' * 64, identity='1' * 64, value={'version': 1, 'ops': ops}, files={})
        moves = A.delta_moves(info, LEDGER3)
        record = json.loads(json.dumps(A.delta_record(info, moves, {})))
        self.assertEqual([m['modules'] for m in record['moved']], [['a.ren']])
        self.assertEqual([m['modules'] for m in record['renamed']], [['a.ren']])
        self.assertEqual(sorted({row[0] for row in record['identity_moves']}), ['a.ren'])        # only the listed image's claims move
        self.assertEqual(record['content']['ops'], ops)

    def test_the_gate_follows_only_the_listed_images(self):
        man, report = self.run_ops([self.move(['a.ren'], ['ClipNear', 'ClipFar'])])
        info = dict(report, manifest=man)
        moves = A.delta_moves(info, LEDGER3)
        scope = A.delta_scope({'id': ONE, 'kind': 'TU', 'tus': TRIO['translation_units'], 'functions': [],
                               'modules': {'a.ren': {}, 'b.ren': {}, 'c.ren': {}}}, info)
        rows = lambda image, obj: [dict(obj=obj, func=r[1], status='EXACT_MATCH', rva=r[2], size=r[3]) for r in LEDGER3['images'][image]]
        base = {img: {'results': rows(img, 'one.obj')} for img in TRIO['modules']}
        good = dict(base, **{'a.ren': {'results': rows('a.ren', 'unit.obj')}})                  # only the reviewed image's rows moved
        bad = dict(good, **{'b.ren': {'results': rows('b.ren', 'unit.obj')}})                    # and b.ren's too: nobody reviewed that
        with mock.patch.object(L, 'recorded_migrations', return_value={}):
            self.assertTrue(L.compare(base, good))                                              # unreviewed, the claims are lost
            with L.reviewed_moves(moves):
                self.assertEqual((L.compare(base, good), P.protect(base, good, scope), P.target_gate(base, good, scope)[1]), ([], [], []))
                self.assertTrue(L.compare(base, bad))
                self.assertTrue(P.protect(base, bad, scope))
                self.assertEqual(P.target_gate(base, bad, scope)[1], ['b.ren'])


class AddModulesTests(unittest.TestCase):
    """add_modules: an existing TU is also built for further images; it owns nothing there until it is located."""
    ADD = {'op': 'add_modules', 'tu': UNIT, 'modules': ['b.ren'], 'cflags': {'b.ren': '-O2'}}
    run_ops = lambda self, ops: apply(ops, man=SETTINGS, exists=lambda rel: rel in (ONE, UNIT))

    def test_the_tu_is_built_for_the_image(self):
        before = json.dumps(SETTINGS)
        man, report = self.run_ops([self.ADD, LOC(UNIT, 'b.ren', {'z': '0x999'})])
        one, unit = man['translation_units']
        old = SETTINGS['translation_units'][1]
        self.assertEqual(json.dumps(SETTINGS), before)
        self.assertEqual(one, SETTINGS['translation_units'][0])
        self.assertEqual((unit['modules'], unit['cflags']), (old['modules'] + ['b.ren'], dict(old.get('cflags', {}), **{'b.ren': '-O2'})))
        self.assertEqual(unit['functions'], dict(old['functions'], **{'b.ren': {'z': '0x999'}}))
        self.assertEqual((report['added'][0]['modules'], report['touched']), (['b.ren'], [UNIT]))
        self.assertEqual(self.run_ops([self.ADD, {'op': 'drop_modules', 'tu': UNIT, 'modules': ['b.ren']}])[0]['translation_units'][1]['modules'],
                         old['modules'])

    def test_refusals(self):
        for message, ops in [('already built for', [dict(self.ADD, modules=['a.ren'], cflags={})]),
                             ('already built for', [self.ADD, self.ADD]),
                             ('unknown images', [dict(self.ADD, modules=['z.ren'], cflags={})]),
                             ('modules lists distinct images', [dict(self.ADD, modules=['b.ren', 'b.ren'])]),
                             ('modules lists the images to add', [{'op': 'add_modules', 'tu': UNIT}]),
                             ('cflags maps the added images', [dict(self.ADD, cflags={'a.ren': '-O2'})]),
                             ('cflags maps the added images', [dict(self.ADD, cflags={'b.ren': ' '})]),
                             ('unknown fields', [dict(self.ADD, defines={})])]:
            with self.subTest(message=message, ops=ops), self.assertRaisesRegex(ValueError, message):
                self.run_ops(ops)

    def test_a_class_pattern_moves_and_a_file_pattern_does_not(self):
        key = r're:^\?\?_GCThing@'
        man = dict(MAN, translation_units=[{'source': ONE, 'modules': ['a.ren'], 'functions': {'a.ren': {key: '0x10', 're:^__[0-9a-f]+$': '0x20'}}},
                                           {'source': UNIT, 'modules': ['a.ren'], 'functions': {}}])
        move = lambda s: apply([{'op': 'move_functions', 'from': ONE, 'to': UNIT, 'functions': [s]}], man=man,
                               exists=lambda rel: rel in (ONE, UNIT))[0]['translation_units']
        self.assertEqual([t['functions'] for t in move(key)], [{'a.ren': {'re:^__[0-9a-f]+$': '0x20'}}, {'a.ren': {key: '0x10'}}])
        with self.assertRaisesRegex(ValueError, 'generated-name'):
            move('re:^__[0-9a-f]+$')
        # During the run the receiving object's emitted destructor has the moved identity, and only there.
        emitted = '??_GCThing@@UAEPAXI@Z'
        with L.reviewed_moves({('a.ren', 'one.obj', key): (('a.ren', 'unit.obj', key), '0x10', 48)}):
            self.assertEqual([L.stable_symbol('a.ren', o, emitted) for o in ('unit.obj', 'two.obj')], [key, emitted])
        self.assertEqual(L.stable_symbol('a.ren', 'unit.obj', emitted), emitted)


class DropModulesTests(unittest.TestCase):
    """drop_modules: a TU stops building for images it owns nothing in; its accepted and protected rows there must move."""
    exists = staticmethod(lambda rel: rel in (ONE, UNIT))
    DROP = {'op': 'drop_modules', 'tu': ONE, 'modules': ['a.ren']}
    GHOST = ['one.obj', '?ghost@@YAXXZ', '0x70', 8, 'FUNCTION_MATCH_STRICT', ONE]          # an accepted row with no locator

    def run_ops(self, ops, man=SETTINGS):
        return apply(ops, man=man, exists=self.exists)

    @staticmethod
    def move(syms=OWNED_A, modules=('a.ren',)):
        return {'op': 'move_functions', 'from': ONE, 'to': UNIT, 'functions': list(syms), 'modules': list(modules)}

    def test_the_image_leaves_the_tu_with_its_build_settings(self):
        before = json.dumps(SETTINGS)
        man, report = self.run_ops([self.move(), self.DROP])
        one, unit = man['translation_units']
        self.assertEqual(json.dumps(SETTINGS), before)                                         # the input manifest is not mutated
        self.assertEqual(one['modules'], ['b.ren', 'c.ren'])
        self.assertEqual((one['cflags'], one['defines']), ({'b.ren': '-O2'}, {'c.ren': ['C']}))
        self.assertNotIn('toolchain', one)                                                      # nothing of it was left
        self.assertEqual(sorted(one['functions']), ['b.ren', 'c.ren'])
        self.assertEqual(unit['modules'], ['a.ren', 'c.ren'])                                    # the receiving TU is not touched
        self.assertEqual(report['dropped'], [{'op': 2, 'tu': ONE, 'obj': 'one.obj', 'modules': ['a.ren'], 'remaining': ['b.ren', 'c.ren'],
                                              'settings': {'cflags': {'a.ren': '-O1'}, 'defines': {'a.ren': ['A']},
                                                           'toolchain': {'a.ren': 'icl'}}}])
        self.assertEqual(report['touched'], [ONE, UNIT])
        self.assertEqual(A._tu_facts(man['translation_units']), A._tu_facts(SETTINGS['translation_units']))   # no fact lost or made
        # Two images at once; the settings that name only dropped images go altogether.
        man, report = self.run_ops([self.move(modules=('a.ren', 'c.ren')), dict(self.DROP, modules=['a.ren', 'c.ren'])])
        one = man['translation_units'][0]
        self.assertEqual((one['modules'], one['cflags'], sorted(one['functions'])), (['b.ren'], {'b.ren': '-O2'}, ['b.ren']))
        self.assertNotIn('defines', one)
        self.assertEqual(report['dropped'][0]['settings']['defines'], {'a.ren': ['A'], 'c.ren': ['C']})

    def test_empty_per_image_entries_go_with_the_image(self):
        bare = dict(MAN, translation_units=[{'source': ONE, 'modules': ['a.ren', 'b.ren'], 'functions': {'a.ren': {}, 'b.ren': {'f': '0x110'}},
                                             'not_linked': {'a.ren': []}, 'ignore': {'a.ren': []}, 'cflags': {'a.ren': '-O1'},
                                             'notes': {'a.ren': 'kept: documentation'}}])
        man, report = apply([self.DROP], man=bare)
        one = man['translation_units'][0]
        self.assertEqual((one['modules'], one['functions'], one['cflags'] if 'cflags' in one else None), (['b.ren'], {'b.ren': {'f': '0x110'}}, None))
        self.assertTrue('not_linked' not in one and 'ignore' not in one)
        self.assertEqual(one['notes'], {'a.ren': 'kept: documentation'})                        # notes are documentation
        self.assertEqual(report['dropped'][0]['settings'], {'cflags': {'a.ren': '-O1'}})
        self.assertEqual(report['touched'], [ONE])                                              # the drop itself claims the TU

    def test_refusals(self):
        two = dict(MAN, translation_units=[{'source': ONE, 'modules': ['a.ren', 'b.ren']}])
        drop = lambda *mods, tu=ONE: {'op': 'drop_modules', 'tu': tu, 'modules': list(mods)}
        cases = [
            ('still owns', [self.DROP], SETTINGS),                                               # its facts must move first
            ('still owns', [drop('a.ren'), self.move()], SETTINGS),                               # and before, not after
            (r'still owns .*not_linked a\.ren ClipTop', [self.move(['ClipNear', 'ClipFar', 'k', '?dup@@YAXXZ']), self.DROP], SETTINGS),
            ('unknown images', [drop('z.ren')], SETTINGS),
            ('are not built into .*unit.cpp', [drop('b.ren', tu=UNIT)], SETTINGS),
            ('use remove_tu', [drop('a.ren', 'b.ren', 'c.ren')], SETTINGS),                      # every image: that is remove_tu
            ('use remove_tu', [drop('a.ren'), drop('b.ren')], two),                                # the last one
            ('modules lists distinct images', [drop()], SETTINGS),
            ('modules lists distinct images', [drop('a.ren', 'a.ren')], SETTINGS),
            ('modules lists distinct images', [dict(self.DROP, modules='a.ren')], SETTINGS),
            ('modules lists distinct images', [dict(self.DROP, modules=[7])], SETTINGS),
            ('modules lists the images to drop', [{'op': 'drop_modules', 'tu': ONE}], SETTINGS),
            ('unknown fields', [dict(self.DROP, module='a.ren')], SETTINGS),
            ('unknown fields', [dict(self.DROP, functions=['k'])], SETTINGS),
            ('matches 0 manifest entries', [drop('a.ren', tu='recon/renderer/x/none.cpp')], SETTINGS),
            ('are not built into', [self.move(), self.DROP, self.DROP], SETTINGS),                # the same image twice
            ('module must be', [self.move(), self.DROP, LOC(ONE, 'a.ren', {'z': '0x99'})], SETTINGS),    # nothing is located there later
            ('cflags maps modules', [self.move(), self.DROP, {'op': 'set_flags', 'tu': ONE, 'cflags': {'a.ren': '-O2'}}], SETTINGS),
            ('are not built into', [self.move(), self.DROP, self.move(['z'])], SETTINGS),         # nor moved from, nor renamed
            ('are not built into', [self.move(), self.DROP,
                                    {'op': 'rename_functions', 'tu': ONE, 'renames': {'z': 'y'}, 'modules': ['a.ren']}], SETTINGS),
        ]
        for message, ops, man in cases:
            with self.subTest(message=message, ops=ops):
                with self.assertRaisesRegex(ValueError, message):
                    self.run_ops(ops, man)
        # Unfiltered ops go on working on what is left, and a drop does not change any fact.
        man, _ = self.run_ops([self.move(), self.DROP, {'op': 'rename_functions', 'tu': ONE, 'renames': {'ClipNear': 'ClipNearX'}}])
        self.assertEqual(sorted(man['translation_units'][0]['functions']['b.ren']), ['ClipFar', 'ClipNearX', 'bonly', 'k'])

    def test_accepted_rows_of_the_object_must_move_with_the_image(self):
        ledger = {'images': dict(LEDGER3['images'], **{
            'a.ren': LEDGER3['images']['a.ren'] + [self.GHOST],
            'b.ren': LEDGER3['images']['b.ren'] + [['one.obj', '?ghost@@YAXXZ', '0x170', 8, 'FUNCTION_MATCH_STRICT', ONE]]})}
        rename = {'op': 'rename_functions', 'tu': ONE, 'renames': {'?ghost@@YAXXZ': '?ghost2@@YAXXZ'}, 'modules': ['a.ren']}
        man, report = self.run_ops([self.move(), self.DROP])
        with self.assertRaisesRegex(ValueError, r'dropping \[.a\.ren.\] from .* would remove accepted rows of one\.obj without an identity '
                                                r'move.*a\.ren \?ghost@@YAXXZ'):
            A.delta_moves(dict(report, manifest=man), ledger)                                  # the unlocated accepted row stays behind
        man, report = self.run_ops([self.move(), rename, self.DROP])
        with self.assertRaisesRegex(ValueError, r'a\.ren \?ghost@@YAXXZ'):
            A.delta_moves(dict(report, manifest=man), ledger)                                  # renamed within the object: it still vanishes
        man, report = self.run_ops([self.move(OWNED_A + ['ghost']), self.DROP])               # an emitted-only move accounts for it
        moves = A.delta_moves(dict(report, manifest=man), ledger)
        self.assertEqual(sorted(k[2] for k in moves), ['?ClipFar@@YAXXZ', '?ClipNear@@YAXXZ', '?ghost@@YAXXZ'])
        self.assertEqual({k[0] for k in moves}, {'a.ren'})                                     # b.ren keeps its rows in one.obj
        self.assertEqual(moves[('a.ren', 'one.obj', '?ghost@@YAXXZ')], (('a.ren', 'unit.obj', '?ghost@@YAXXZ'), '0x70', 8))
        # Rows of the object in an image that is not dropped, and no rows at all, need nothing.
        man, report = self.run_ops([self.move(), self.DROP])
        self.assertEqual(len(A.delta_moves(dict(report, manifest=man), LEDGER3)), 2)
        self.assertEqual(A.delta_moves(dict(report, manifest=man), {'images': {'b.ren': LEDGER3['images']['b.ren']}}), {})

    def test_protected_rows_of_the_object_must_move_with_the_image(self):
        protected = lambda image: [dict(obj='one.obj', func='?dup@@YAXXZ', status='IGNORED', size=8, rva='0x50'),
                                   dict(obj='one.obj', func='?ClipTop@@YAXXZ', status='NOT_LINKED', size=8),
                                   dict(obj='one.obj', func='?k@@YAXXZ', status='UNPROVEN', size=8)]
        status = {image: {'results': protected(image)} for image in ('a.ren', 'b.ren')}
        man, report = self.run_ops([self.move(), self.DROP])
        info = dict(report, manifest=man)
        kept = A.delta_kept(info, status)
        self.assertEqual(sorted(kept), [('a.ren', 'one.obj', '?ClipTop@@YAXXZ'), ('a.ren', 'one.obj', '?dup@@YAXXZ')])
        self.assertEqual(kept['a.ren', 'one.obj', '?dup@@YAXXZ'], (('a.ren', 'unit.obj', '?dup@@YAXXZ'), 'IGNORED', '0x50', 8))
        stale = {image: {'results': list(rr['results'])} for image, rr in status.items()}
        stale['a.ren']['results'].append(dict(obj='one.obj', func='?stale@@YAXXZ', status='IGNORED', size=8))
        with self.assertRaisesRegex(ValueError, r'would remove protected NOT_LINKED/IGNORED rows of one\.obj without an identity move.*'
                                                r'a\.ren \?stale@@YAXXZ'):
            A.delta_kept(info, stale)                                                          # nothing moves it
        stale['b.ren']['results'].append(dict(obj='one.obj', func='?stale@@YAXXZ', status='IGNORED', size=8))
        stale['a.ren']['results'].pop()
        A.delta_kept(info, stale)                                                              # only the dropped image's rows count

    def test_scope_record_and_the_feedback_of_a_dropped_image(self):
        import search as SE
        ops = [self.move(), self.DROP]
        man, report = self.run_ops(ops)
        info = dict(report, manifest=man, sha256='0' * 64, identity='1' * 64, value={'version': 1, 'ops': ops}, files={})
        one, unit = SETTINGS['translation_units']
        modules = {'a.ren': {}, 'b.ren': {}, 'c.ren': {}}
        scope = A.delta_scope({'id': ONE, 'kind': 'TU', 'tus': [one, unit], 'functions': [], 'modules': modules}, info)
        self.assertEqual(scope['dropped'], [('a.ren', 'one.obj')])
        self.assertEqual(sorted(scope['modules']), ['a.ren', 'b.ren', 'c.ren'])                 # the image stays: its rows are still checked
        self.assertEqual(scope['tus'][0]['modules'], ['b.ren', 'c.ren'])                         # the TU is the one the delta leaves
        with self.assertRaisesRegex(ValueError, 'outside the claimed scope'):
            A.delta_scope({'id': UNIT, 'kind': 'TU', 'tus': [unit], 'functions': [], 'modules': modules}, info)
        moves = A.delta_moves(info, LEDGER3)
        self.assertEqual(json.loads(json.dumps(A.delta_record(info, moves, {})))['dropped'], report['dropped'])
        # The gate: the accepted rows follow, the dropped object's other rows vanish without being a loss.
        row = lambda obj, func, st, rva=None: dict(obj=obj, func=func, status=st, size=16, problems=[], **({'rva': rva} if rva else {}))
        strict = lambda obj, func, rva: row(obj, func, 'EXACT_MATCH', rva)
        fixed = {'b.ren': {'results': [strict('one.obj', '?ClipNear@@YAXXZ', '0x110'), strict('one.obj', '?ClipFar@@YAXXZ', '0x120')]},
                 'c.ren': {'results': [strict('one.obj', '?ClipNear@@YAXXZ', '0x210'), strict('one.obj', '?ClipFar@@YAXXZ', '0x220')]}}
        base = dict(fixed, **{'a.ren': {'results': [strict('one.obj', '?ClipNear@@YAXXZ', '0x10'), strict('one.obj', '?ClipFar@@YAXXZ', '0x20'),
                                                    row('one.obj', '?stray@@YAXXZ', 'CONTENT_EQUIVALENT_AMBIGUOUS'),
                                                    row('one.obj', '?worse@@YAXXZ', 'UNPROVEN')]}})
        good = dict(fixed, **{'a.ren': {'results': [strict('unit.obj', '?ClipNear@@YAXXZ', '0x10'), strict('unit.obj', '?ClipFar@@YAXXZ', '0x20')]}})
        lost = dict(fixed, **{'a.ren': {'results': [strict('unit.obj', '?ClipNear@@YAXXZ', '0x10')]}})          # ClipFar is emitted nowhere
        feedback = lambda cand: SE.region_feedback({'status': cand, 'objects': {}, 'rc': 0}, {'status': base, 'objects': {}}, scope)[0]
        with mock.patch.object(L, 'recorded_migrations', return_value={}):
            self.assertTrue(L.compare(base, good))                                              # unreviewed, the claims would be lost
            with L.reviewed_moves(moves):
                self.assertEqual((L.compare(base, good), P.protect(base, good, scope), P.target_gate(base, good, scope)[:2]), ([], [], ([], [])))
                fb = feedback(good)
                items = fb['images']['a.ren']['items']
                self.assertEqual(sorted(items['dropped']), ['one.obj!?stray@@YAXXZ [dropped]', 'one.obj!?worse@@YAXXZ [dropped]'])
                self.assertEqual((items['regressed'], fb['images']['a.ren']['counts']['dropped']), ([], 2))
                self.assertEqual(sorted(items['unchanged_strict']), ['unit.obj!?ClipFar@@YAXXZ', 'unit.obj!?ClipNear@@YAXXZ'])
                self.assertNotIn('dropped', fb['images']['b.ren']['items'])                       # only the dropped image reports it
                self.assertEqual((fb['strict_safe_exploratory'], fb['protected_failures']), (True, []))
                # A strict row that is nowhere afterwards is a loss, and stays one in the feedback.
                fb = feedback(lost)
                self.assertEqual(fb['images']['a.ren']['items']['regressed'], ['one.obj!?ClipFar@@YAXXZ [missing]'])
                self.assertFalse(fb['strict_safe_exploratory'])
                self.assertTrue(fb['protected_failures'] and L.compare(base, lost))
                self.assertEqual(P.target_gate(base, lost, scope)[1], ['a.ren'])
            plain = A.delta_scope({'id': ONE, 'kind': 'TU', 'tus': [one, unit], 'functions': [], 'modules': modules},
                                  dict(info, dropped=[]))
            self.assertEqual(plain['dropped'], [])                                              # without a drop nothing is classified as one


class LocateTests(unittest.TestCase):
    """locate_functions: declared native locators for functions that have none, in batch; nothing already declared changes."""

    def test_adds_locators_in_order_and_reports_them(self):
        before = json.dumps(MAN)
        man, report = apply([LOC(TWO, 'a.ren', {'?m@@YAXXZ': '0x0040', 'ours_n': '0x44'}), LOC(ONE, 'b.ren', {'?m@@YAXXZ': '0x140'})])
        self.assertEqual(json.dumps(MAN), before)                       # the input manifest is not mutated
        one, two = man['translation_units'][:2]
        self.assertEqual(list(two['functions']['a.ren'].items()), [('h', '0x30'), ('?m@@YAXXZ', '0x40'), ('ours_n', '0x44')])
        self.assertEqual(one['functions']['b.ren'], {'f': '0x110', 'g': '0x120', '?m@@YAXXZ': '0x140'})
        self.assertEqual(one['functions']['a.ren'], {'f': '0x10', 'g': '0x20'})
        self.assertEqual(report['located'],
                         [{'op': 1, 'tu': TWO, 'obj': 'two.obj', 'module': 'a.ren', 'functions': {'?m@@YAXXZ': '0x40', 'ours_n': '0x44'}},
                          {'op': 2, 'tu': ONE, 'obj': 'one.obj', 'module': 'b.ren', 'functions': {'?m@@YAXXZ': '0x140'}}])
        self.assertEqual([report[k] for k in ('touched', 'created', 'removed', 'deleted', 'moved', 'renamed')],
                         [[TWO, ONE], [], [], [], [], []])
        # The located facts are exactly the declared difference: nothing lost, nothing else added.
        added = A._tu_facts(man['translation_units']) - A._tu_facts(MAN['translation_units'])
        self.assertEqual(added, collections.Counter({('functions', 'a.ren', '?m@@YAXXZ', '0x40'): 1, ('functions', 'a.ren', 'ours_n', '0x44'): 1,
                                                     ('functions', 'b.ren', '?m@@YAXXZ', '0x140'): 1}))
        self.assertEqual(A._tu_facts(MAN['translation_units']) - A._tu_facts(man['translation_units']), collections.Counter())
        # A TU without a function table gets one; the same symbol in another TU, an RVA of another image are other functions.
        bare, _ = apply([LOC(ONE, 'a.ren', {'f': '0x10'})], man=dict(MAN, translation_units=[{'source': ONE, 'modules': ['a.ren']}]))
        self.assertEqual(bare['translation_units'][0]['functions'], {'a.ren': {'f': '0x10'}})
        man, _ = apply([LOC(TWO, 'a.ren', {'g': '0x50'}), LOC(ONE, 'b.ren', {'z': '0x10'})])
        self.assertEqual((man['translation_units'][1]['functions']['a.ren']['g'], man['translation_units'][0]['functions']['b.ren']['z']),
                         ('0x50', '0x10'))

    def test_conservation_counts_exactly_the_located_facts(self):
        real = A._locate

        def extra(tus, t, *args):                              # defect: a fact the op does not declare
            added = real(tus, t, *args)
            t['not_linked'].setdefault('a.ren', []).append('?zz@@YAXXZ')
            return added

        def short(tus, t, mod, *args):                         # defect: a declared locator that is not in the manifest
            added = real(tus, t, mod, *args)
            del t['functions'][mod][next(iter(added))]
            return added
        for defect in (extra, short):
            with self.subTest(defect=defect.__name__), mock.patch.object(A, '_locate', defect):
                with self.assertRaisesRegex(ValueError, 'loses or duplicates TU facts'):
                    apply([LOC(ONE, 'a.ren', {'?m@@YAXXZ': '0x40'})])

    def test_keys_follow_the_with_rvas_rule(self):
        import search as SE
        tu = KEYED['translation_units'][0]
        fs = tu['functions']['a.ren']
        for sym, key in (('?f@@YAXXZ', 'f'),                   # the TU keys it plainly: that key (the op refuses it as located)
                         ('?o@@YAXF@Z', '?o@@YAXF@Z'),         # no plain key: the symbol as given
                         ('?p@@YAXH@Z', '?p@@YAXH@Z'),         # a plain key beside a decorated overload: the plain name is ambiguous
                         ('r', 'r'), ('?r@@YAXXZ', '?r@@YAXXZ')):
            with self.subTest(sym=sym):
                self.assertEqual(A.locator_key(fs, sym), key)
                _, t = SE.with_rvas(KEYED, tu, sym, {'a.ren': 0x99})
                self.assertEqual(t['functions']['a.ren'][key], '0x99')
        twin = {'source': ONE, 'modules': ['a.ren'], 'functions': {'a.ren': {'f': '0x10', '?f@@YAXXZ': '0x10'}}}   # a legacy twin
        _, t = SE.with_rvas(dict(MAN, translation_units=[twin]), twin, '?f@@YAXXZ', {'a.ren': 0x99})
        self.assertEqual(t['functions']['a.ren'], {'f': '0x99'})
        man, _ = apply([LOC(TWO, 'a.ren', {'?w@@YAXH@Z': '0x50', '?w@@YAXF@Z': '0x54'})])          # overloads are not twins
        self.assertEqual(list(man['translation_units'][1]['functions']['a.ren']), ['h', '?w@@YAXH@Z', '?w@@YAXF@Z'])
        for sym in ('?o@@YAXF@Z', '?p@@YAXH@Z', '?r@@YAXXZ', 'r'):      # the op stores the symbol as given and never a twin
            with self.subTest(located=sym):
                man, report = apply([LOC(ONE, 'a.ren', {sym: '0x99'})], man=KEYED)
                got = man['translation_units'][0]['functions']['a.ren']
                self.assertEqual((list(got)[-1], got[sym], len(got), got['p']), (sym, '0x99', 6, '0x28'))
                self.assertEqual(report['located'][0]['functions'], {sym: '0x99'})

    def test_refusals(self):
        far = lambda **more: dict(LOC(TWO, 'a.ren', {'z': '0x50'}), **more)
        cases = [
            ('unknown fields', [far(note='x')], MAN),
            ('matches 0 manifest entries', [LOC('recon/renderer/x/none.cpp', 'a.ren', {'z': '0x50'})], MAN),
            ('module must be', [LOC(TWO, 'b.ren', {'z': '0x50'})], MAN),             # TWO is not built into b.ren
            ('module must be', [LOC(TWO, 'z.ren', {'z': '0x50'})], MAN),
            ('module must be', [{'op': 'locate_functions', 'tu': TWO, 'functions': {'z': '0x50'}}], MAN),
            ('hex RVAs', [LOC(TWO, 'a.ren', {})], MAN),
            ('hex RVAs', [LOC(TWO, 'a.ren', ['z'])], MAN),
            ('hex RVAs', [LOC(TWO, 'a.ren', {'z': 80})], MAN),
            ('hex RVAs', [LOC(TWO, 'a.ren', {'z': '50'})], MAN),
            ('hex RVAs', [LOC(TWO, 'a.ren', {'z': '0x'})], MAN),
            ('hex RVAs', [LOC(TWO, 'a.ren', {'': '0x50'})], MAN),
            ('hex RVAs', [LOC(TWO, 'a.ren', {' z': '0x50'})], MAN),
            ('generated-name', [LOC(TWO, 'a.ren', {'re:^___sti__two_cpp_': '0x50'})], MAN),
            ('names one function twice', [LOC(TWO, 'a.ren', {'z': '0x50', '?z@@YAXXZ': '0x54'})], MAN),
            ('already has the locator', [LOC(ONE, 'a.ren', {'f': '0x99'})], MAN),            # a changed locator is a protected change
            ('already has the locator', [LOC(ONE, 'a.ren', {'f': '0x10'})], MAN),            # and so is the same one stated again
            ('already has the locator', [LOC(ONE, 'a.ren', {'?f@@YAXXZ': '0x99'})], MAN),    # the TU keys f plainly: no decorated twin
            ('already has the locator', [LOC(ONE, 'a.ren', {'p': '0x99'})], KEYED),
            ('already has the locator', [LOC(ONE, 'a.ren', {'q': '0x99'})], KEYED),          # a decorated key, the plain name
            ('already has the locator', [LOC(ONE, 'a.ren', {'?q@@YAXXZ': '0x99'})], KEYED),
            ('already has the locator', [LOC(TWO, 'a.ren', {'___sti__two_cpp_9f': '0x99'})], KEYED),   # a re: pattern locates it
            ('NOT_LINKED/IGNORED', [LOC(ONE, 'b.ren', {'k': '0x99'})], MAN),
            ('NOT_LINKED/IGNORED', [LOC(ONE, 'b.ren', {'?k@@YAXXZ': '0x99'})], MAN),
            ('NOT_LINKED/IGNORED', [LOC(ONE, 'a.ren', {'?dup@@YAXXZ': '0x99'})], MAN),
            ('NOT_LINKED/IGNORED', [LOC(ONE, 'a.ren', {'dup': '0x99'})], MAN),
            ('NOT_LINKED/IGNORED', [LOC(ONE, 'a.ren', {'n': '0x99'})], KEYED),
            ('NOT_LINKED/IGNORED', [LOC(ONE, 'a.ren', {'i': '0x99'})], KEYED),
            ('NOT_LINKED/IGNORED', [LOC(TWO, 'a.ren', {'__1a2b3c': '0x99'})], KEYED),         # a re: pattern declares it absent
            ('already the locator of f', [LOC(TWO, 'a.ren', {'z': '0x10'})], MAN),           # another TU of the module
            ('already the locator of f', [LOC(TWO, 'a.ren', {'z': '0x010'})], MAN),          # spelled differently
            ('already the locator of h', [LOC(ONE, 'a.ren', {'z': '0x30'})], MAN),
            ('already the locator of z', [LOC(TWO, 'a.ren', {'z': '0x50', 'y': '0x50'})], MAN),      # within one op
            ('already the locator of z', [LOC(TWO, 'a.ren', {'z': '0x50'}), LOC(ONE, 'a.ren', {'y': '0x50'})], MAN),   # across ops
            ('not an image address', [LOC(TWO, 'a.ren', {'z': '0x0'})], MAN),
            ('not an image address', [LOC(TWO, 'a.ren', {'z': '0x100000000'})], MAN),
            ('a second time', [LOC(TWO, 'a.ren', {'z': '0x50'}), LOC(TWO, 'a.ren', {'z': '0x60'})], MAN),
            ('a second time', [LOC(TWO, 'a.ren', {'z': '0x50'}), LOC(TWO, 'a.ren', {'?z@@YAXXZ': '0x60'})], MAN),
            ('a second time', [LOC(TWO, 'a.ren', {'?z@@YAXXZ': '0x50'}), LOC(TWO, 'a.ren', {'z': '0x60'})], MAN),
        ]
        for message, ops, man in cases:
            with self.subTest(message=message, ops=ops):
                with self.assertRaisesRegex(ValueError, message):
                    apply(ops, man=man)

    def test_move_then_locate_in_the_receiving_tu(self):
        move = {'op': 'move_functions', 'from': ONE, 'to': PART, 'functions': ['?m@@YAXXZ']}      # an emitted strict row, no facts
        man, report = apply([move, LOC(PART, 'a.ren', {'?m@@YAXXZ': '0x60'})])
        self.assertEqual(man['translation_units'][2]['functions'], {'a.ren': {'?m@@YAXXZ': '0x60'}})
        self.assertEqual((report['moved'][0]['emitted_only'], report['touched'], report['located'][0]['obj']),
                         (['?m@@YAXXZ'], [ONE, PART], 'one_part.obj'))
        ledger = {'images': {'a.ren': [['one.obj', '?m@@YAXXZ', '0x60', 8, 'FUNCTION_MATCH_STRICT', ONE]]}}
        self.assertEqual(A.delta_moves(dict(report, manifest=man), ledger),                 # the claim moves at the same RVA
                         {('a.ren', 'one.obj', '?m@@YAXXZ'): (('a.ren', 'one_part.obj', '?m@@YAXXZ'), '0x60', 8)})
        with self.assertRaisesRegex(ValueError, 'already has the locator'):                 # facts move with the function
            apply([{'op': 'move_functions', 'from': TWO, 'to': ONE, 'functions': ['h']}, LOC(ONE, 'a.ren', {'h': '0x99'})])

    def test_a_function_leaving_the_tu_is_never_located_there(self):
        move = lambda s, src=ONE, dst=PART: {'op': 'move_functions', 'from': src, 'to': dst, 'functions': [s]}
        rename = {'op': 'rename_functions', 'tu': ONE, 'renames': {'?m@@YAXXZ': '?mm@@YAXXZ'}}
        here = LOC(ONE, 'a.ren', {'?m@@YAXXZ': '0x40'})
        for message, ops in (('which this delta locates', [here, move('?m@@YAXXZ')]),
                             ('which this delta locates', [here, move('m')]),                 # spelled plainly: the same function
                             ('moves or is renamed away', [move('?m@@YAXXZ'), here]),
                             ('moves or is renamed away', [move('h', TWO, ONE), LOC(TWO, 'a.ren', {'h': '0x99'})]),
                             ('which this delta locates', [here, rename]),
                             ('moves or is renamed away', [rename, here])):
            with self.subTest(ops=ops):
                with self.assertRaisesRegex(ValueError, message):
                    apply(ops)
        man, _ = apply([rename, LOC(ONE, 'a.ren', {'?mm@@YAXXZ': '0x40'})])                 # the new name is another symbol
        self.assertEqual(man['translation_units'][0]['functions']['a.ren'], {'f': '0x10', 'g': '0x20', '?mm@@YAXXZ': '0x40'})
        man, _ = apply([here, move('h', TWO, ONE)])                                          # other functions move freely
        self.assertEqual(man['translation_units'][0]['functions']['a.ren'], {'f': '0x10', 'g': '0x20', '?m@@YAXXZ': '0x40', 'h': '0x30'})

    def test_locate_in_a_tu_the_delta_creates(self):
        man, report = apply([SPLIT[0], LOC(NEW, 'a.ren', {'?m@@YAXXZ': '0x60'})], {NEW: 'n.cpp'})
        self.assertEqual(man['translation_units'][0]['functions'], {'a.ren': {'?m@@YAXXZ': '0x60'}})
        self.assertEqual((report['created'], report['touched'], report['located'][0]['tu']), ([NEW], [], NEW))

    def test_scope_moves_kept_and_record(self):
        ops = [LOC(ONE, 'a.ren', {'?m@@YAXXZ': '0x40'}), LOC(TWO, 'a.ren', {'?n@@YAXXZ': '0x44'})]
        man, report = apply(ops)
        info = dict(report, manifest=man)
        one, two = MAN['translation_units'][:2]
        scope = {'id': ONE, 'kind': 'TU', 'tus': [one], 'functions': [], 'modules': {'a.ren': {}, 'b.ren': {}}}
        with self.assertRaisesRegex(ValueError, 'outside the claimed scope'):               # every located TU is claimed
            A.delta_scope(scope, info)
        out = A.delta_scope(dict(scope, id='tuset', tus=[one, two]), info)
        self.assertEqual([A.tu_key(t) for t in out['tus']], [ONE, TWO])
        self.assertEqual((out['tus'][0]['functions']['a.ren']['?m@@YAXXZ'], out['created']), ('0x40', []))
        self.assertEqual(A.delta_moves(info, MoveTests.LEDGER), {})                         # a locator moves no accepted claim
        protected = {'a.ren': {'results': [KeptTests.row('one.obj', 'IGNORED', 32, rva='0x40')]}}
        self.assertEqual(A.delta_kept(info, protected), {})                                  # nor a protected row
        record = A.delta_record(dict(info, sha256='0' * 64, identity='1' * 64, value={'version': 1, 'ops': ops}, files={}), {}, {})
        self.assertEqual((record['located'], record['touched'], record['identity_moves'], record['kept_moves']),
                         (report['located'], [ONE, TWO], [], []))
        self.assertEqual(json.loads(json.dumps(record))['content']['ops'], ops)             # receipts are JSON

    def test_a_located_row_may_gain_and_every_protection_stays(self):
        man, report = apply([LOC(TWO, 'a.ren', {'?m@@YAXXZ': '0x40'})])
        scope = A.delta_scope({'id': TWO, 'kind': 'TU', 'tus': [MAN['translation_units'][1]], 'functions': [],
                               'modules': {'a.ren': {}}}, dict(report, manifest=man))
        row = lambda obj, func, status, rva=None, size=8: dict(obj=obj, func=func, status=status, size=size, **({'rva': rva} if rva else {}))
        status = lambda *rows: {'a.ren': {'results': list(rows)}}
        copy = lambda obj, st='CONTENT_EQUIVALENT_AMBIGUOUS', rva=None: row(obj, '?m@@YAXXZ', st, rva)
        mine, peer = row('two.obj', '?h@@YAXXZ', 'EXACT_MATCH', '0x30', 16), row('one.obj', '?f@@YAXXZ', 'FUNCTION_MATCH_STRICT', '0x10', 12)
        base = status(copy('two.obj'), copy('one.obj'), mine, peer)          # two copies of one function, neither located
        gain = status(copy('two.obj', 'EXACT_MATCH', '0x40'), copy('one.obj'), mine, peer)
        with mock.patch.object(L, 'recorded_migrations', return_value={}):
            self.assertEqual(P.target_gate(base, gain, scope),                # the other object's copy stays ambiguous: no loss
                             (['a.ren'], [], {'a.ren': {'gains': ['two.obj!?m@@YAXXZ'], 'losses': []}}))
            self.assertEqual((P.protect(base, gain, scope), L.compare(base, gain)), ([], []))
            wrong = status(copy('two.obj', 'UNPROVEN'), copy('one.obj'), mine, peer)       # nothing at the declared address
            self.assertEqual(P.target_gate(base, wrong, scope)[:2], ([], []))              # no gain: promote asks --allow-neutral
            self.assertEqual((P.protect(base, wrong, scope), L.compare(base, wrong)), ([], []))
            lost = status(copy('two.obj', 'EXACT_MATCH', '0x40'), copy('one.obj'), mine, row('one.obj', '?f@@YAXXZ', 'CONTENT_EQUIVALENT_AMBIGUOUS'))
            self.assertEqual(P.protect(base, lost, scope), ['a.ren one.obj!?f@@YAXXZ: FUNCTION_MATCH_STRICT -> CONTENT_EQUIVALENT_AMBIGUOUS'])
            self.assertTrue(L.compare(base, lost))
            moved = status(copy('two.obj', 'EXACT_MATCH', '0x40'), copy('one.obj'), row('two.obj', '?h@@YAXXZ', 'EXACT_MATCH', '0x34', 16), peer)
            self.assertTrue(L.compare(base, moved))                                         # accepted rows keep RVA and size

    def test_folded_symbols_may_share_an_address(self):
        # A new symbol shares an address an existing locator holds (the report keeps it apart and names what it shares with).
        man, report = apply([LOC(TWO, 'a.ren', {'z': '0x10'}, folded=['z'])])
        self.assertEqual(man['translation_units'][1]['functions']['a.ren'], {'h': '0x30', 'z': '0x10'})
        self.assertEqual(report['located'], [])
        self.assertEqual(report['folded'], [{'op': 1, 'tu': TWO, 'obj': 'two.obj', 'module': 'a.ren', 'functions': {'z': '0x10'},
                                             'shared': {'z': ['f (%s)' % ONE]}}])
        added = A._tu_facts(man['translation_units']) - A._tu_facts(MAN['translation_units'])
        self.assertEqual(added, collections.Counter({('functions', 'a.ren', 'z', '0x10'): 1}))        # folded locators are declared facts
        self.assertEqual(A._tu_facts(MAN['translation_units']) - A._tu_facts(man['translation_units']), collections.Counter())
        # Four symbols at one free address in one op (the CMoArray<T> Init family), beside an unfolded one.
        inits = {'?i%d@@YAXXZ' % k: '0x50' for k in range(4)}
        man, report = apply([LOC(TWO, 'a.ren', dict(inits, y='0x60'), folded=list(inits))])
        self.assertEqual(report['located'][0]['functions'], {'y': '0x60'})
        self.assertEqual(report['folded'][0]['functions'], inits)
        self.assertEqual(report['folded'][0]['shared']['?i0@@YAXXZ'], ['?i%d@@YAXXZ (%s)' % (k, TWO) for k in (1, 2, 3)])
        # Across ops and TUs; the same number in another image is another address, an empty fold list changes nothing.
        man, report = apply([LOC(TWO, 'a.ren', {'p': '0x50'}, folded=['p']), LOC(ONE, 'a.ren', {'q': '0x50'}, folded=['q']),
                             LOC(ONE, 'b.ren', {'r': '0x50'})])
        self.assertEqual([(e['op'], e['functions'], e['shared']) for e in report['folded']],
                         [(1, {'p': '0x50'}, {'p': ['q (%s)' % ONE]}), (2, {'q': '0x50'}, {'q': ['p (%s)' % TWO]})])
        self.assertEqual([(e['op'], e['module']) for e in report['located']], [(3, 'b.ren')])
        man, report = apply([LOC(TWO, 'a.ren', {'z': '0x50'}, folded=[])])
        self.assertEqual((report['located'][0]['functions'], report['folded']), ({'z': '0x50'}, []))

    def test_folded_relaxes_only_the_shared_address(self):
        move = {'op': 'move_functions', 'from': TWO, 'to': ONE, 'functions': ['h']}
        cases = [
            ('list the symbol in folded', [LOC(TWO, 'a.ren', {'z': '0x10'})], MAN),                         # the refusal says how
            ('already the locator of f', [LOC(TWO, 'a.ren', {'z': '0x10', 'y': '0x10'}, folded=['z'])], MAN),   # y is not listed
            ('already the locator of z', [LOC(TWO, 'a.ren', {'z': '0x50'}, folded=['z']), LOC(ONE, 'a.ren', {'y': '0x50'})], MAN),
            ('list it too', [LOC(TWO, 'a.ren', {'z': '0x50'}), LOC(ONE, 'a.ren', {'y': '0x50'}, folded=['y'])], MAN),   # z must be listed
            ('list it too', [LOC(TWO, 'a.ren', {'z': '0x50', 'y': '0x50'}, folded=['y'])], MAN),
            ('already has the locator', [LOC(ONE, 'a.ren', {'f': '0x10'}, folded=['f'])], MAN),
            ('already has the locator', [LOC(ONE, 'a.ren', {'?f@@YAXXZ': '0x10'}, folded=['?f@@YAXXZ'])], MAN),
            ('NOT_LINKED/IGNORED', [LOC(ONE, 'b.ren', {'k': '0x110'}, folded=['k'])], MAN),
            ('NOT_LINKED/IGNORED', [LOC(ONE, 'a.ren', {'?dup@@YAXXZ': '0x10'}, folded=['?dup@@YAXXZ'])], MAN),
            ('generated-name', [LOC(TWO, 'a.ren', {'re:^x': '0x10'}, folded=['re:^x'])], MAN),
            ('a second time', [LOC(TWO, 'a.ren', {'z': '0x10'}, folded=['z']), LOC(TWO, 'a.ren', {'z': '0x10'}, folded=['z'])], MAN),
            ('not an image address', [LOC(TWO, 'a.ren', {'z': '0x0'}, folded=['z'])], MAN),
            ('hex RVAs', [LOC(TWO, 'a.ren', {'z': '16'}, folded=['z'])], MAN),
            ('module must be', [LOC(TWO, 'b.ren', {'z': '0x10'}, folded=['z'])], MAN),
            ('moves or is renamed away', [move, LOC(TWO, 'a.ren', {'h': '0x30'}, folded=['h'])], MAN),
            ('folded lists', [LOC(TWO, 'a.ren', {'z': '0x10'}, folded=['y'])], MAN),                         # not a symbol of functions
            ('folded lists', [LOC(TWO, 'a.ren', {'z': '0x10'}, folded='z')], MAN),
            ('folded lists', [LOC(TWO, 'a.ren', {'z': '0x10'}, folded=['z', 'z'])], MAN),
            ('folded lists', [LOC(TWO, 'a.ren', {'z': '0x10'}, folded=[7])], MAN),
            ('folded lists', [LOC(TWO, 'a.ren', {'?z@@YAXXZ': '0x10'}, folded=['z'])], MAN),                 # spelled as in functions
            ('unknown fields', [dict(LOC(TWO, 'a.ren', {'z': '0x10'}), fold=['z'])], MAN),                     # a typo is not a fold
        ]
        for message, ops, man in cases:
            with self.subTest(message=message, ops=ops):
                with self.assertRaisesRegex(ValueError, message):
                    apply(ops, man=man)
        # The end-of-delta backstop still flags every other duplicate at a folded address: only the folded count as already there.
        addq = lambda rva: {'op': 'add_tu', 'before': ONE, 'tu': {'source': NEW, 'modules': ['a.ren'], 'functions': {'a.ren': {'q': rva}}}}
        for ops in ([addq('0x10'), LOC(TWO, 'a.ren', {'z': '0x10'}, folded=['z'])],
                    [addq('0x50'), LOC(TWO, 'a.ren', {'z': '0x50', 'y': '0x50'}, folded=['z', 'y'])]):
            with self.subTest(ops=ops):
                with self.assertRaisesRegex(ValueError, 'duplicates'):
                    apply(ops, {NEW: 'n.cpp'})

    def test_folded_record_scope_and_moves(self):
        ops = [LOC(TWO, 'a.ren', {'z': '0x10'}, folded=['z'])]
        man, report = apply(ops)
        info = dict(report, manifest=man)
        scope = {'id': TWO, 'kind': 'TU', 'tus': [MAN['translation_units'][1]], 'functions': [], 'modules': {'a.ren': {}}}
        with self.assertRaisesRegex(ValueError, 'outside the claimed scope'):
            A.delta_scope(dict(scope, tus=[MAN['translation_units'][0]]), info)
        self.assertEqual([A.tu_key(t) for t in A.delta_scope(scope, info)['tus']], [TWO])
        self.assertEqual(A.delta_moves(info, MoveTests.LEDGER), {})
        record = A.delta_record(dict(info, sha256='0' * 64, identity='1' * 64, value={'version': 1, 'ops': ops}, files={}), {}, {})
        self.assertEqual((record['located'], record['folded']), ([], report['folded']))
        self.assertEqual(json.loads(json.dumps(record))['folded'][0]['shared'], {'z': ['f (%s)' % ONE]})


class InertTests(unittest.TestCase):
    """delta_inert: located and declared symbols belong to their TU's emitted object and verify as declared."""
    INFO = {'located': [{'op': 1, 'tu': TWO, 'obj': 'two.obj', 'module': 'a.ren',
                         'functions': {'?f@@YAXXZ': '0x40', '?g@@YAXXZ': '0x44'}}],
            'folded': [{'op': 2, 'tu': TWO, 'obj': 'two.obj', 'module': 'a.ren', 'functions': {'?h@@YAXXZ': '0x30'}, 'shared': {}}]}

    def setUp(self):
        self.suite = A.SUITE

    def tearDown(self):
        A.configure(self.suite)

    @staticmethod
    def status(**images):
        return {image: {'results': [dict(obj=o, func=f, status='UNPROVEN', size=8) for o, f in rows]} for image, rows in images.items()}

    def test_every_located_and_folded_function_needs_a_row_of_its_object(self):
        has = [('two.obj', '?f@@YAXXZ'), ('two.obj', '?g@@YAXXZ'), ('two.obj', '?h@@YAXXZ'), ('one.obj', '?z@@YAXXZ')]
        A.configure('engine')
        A.delta_inert(self.INFO, self.status(**{'a.ren': has}))
        A.delta_inert({'located': [], 'folded': []}, {})                                       # nothing located: nothing to check
        A.delta_inert(self.INFO, self.status(**{'a.ren': has[:2]}), self.status(**{'a.ren': has[2:]}))   # statuses are pooled
        for what, rows, message in (
                ('a located function without a row', has[:1] + has[2:], r'a\.ren two\.obj!\?g@@YAXXZ'),
                ('a folded function without a row', has[:2] + has[3:], r'a\.ren two\.obj!\?h@@YAXXZ'),
                ('rows of another object only', [('one.obj', o[1]) for o in has[:3]], r'two\.obj!\?f@@YAXXZ.*no rows|two\.obj!\?f@@YAXXZ'),
                ('only another overload', has[:1] + [('two.obj', '?g@@YAXH@Z')] + has[2:], r'\?g@@YAXXZ \(rows of that name: \?g@@YAXH@Z\)')):
            with self.subTest(what=what):
                with self.assertRaisesRegex(ValueError, 'not rows of their object.*' + message):
                    A.delta_inert(self.INFO, self.status(**{'a.ren': rows}))
        with self.assertRaisesRegex(ValueError, 'that object has no rows'):                  # another image's rows are no rows of a.ren
            A.delta_inert(self.INFO, self.status(**{'b.ren': has}))

    def test_resolution_follows_the_suite_build(self):
        plain = {'located': [{'op': 1, 'tu': TWO, 'obj': 'two.obj', 'module': 'a.ren', 'functions': {'g': '0x44'}}], 'folded': []}
        one = self.status(**{'a.ren': [('two.obj', '?g@@YAXXZ')]})
        two = self.status(**{'a.ren': [('two.obj', '?g@@YAXH@Z'), ('two.obj', '?g@@YAXF@Z')]})
        A.configure('renderer')
        A.delta_inert(plain, one)                                                            # a plain name is unique among the rows
        A.delta_inert(plain, self.status(**{'a.ren': [('two.obj', 'g')]}))                   # or the row's own name
        with self.assertRaisesRegex(ValueError, 'not rows of their object'):                 # overloads: the plain name resolves to none
            A.delta_inert(plain, two)
        for suite in ('engine', 'drivers'):                                                  # these builds match the symbol exactly
            A.configure(suite)
            with self.subTest(suite=suite):
                with self.assertRaisesRegex(ValueError, r'g \(rows of that name: \?g@@YAXXZ\)'):
                    A.delta_inert(plain, one)
                A.delta_inert(plain, self.status(**{'a.ren': [('two.obj', 'g')]}))

    def test_declared_not_linked_rows_must_be_emitted_and_confirmed_absent(self):
        symbol = '?ours_NotLinkedSelftest@@YAXXZ'
        info = {'located': [], 'folded': [], 'not_linked_declared': [
            {'op': 1, 'tu': TWO, 'obj': 'two.obj', 'module': 'a.ren',
             'functions': {symbol: {'reason': 'unused copy', 'evidence': ['no image hit']}}}]}
        row = lambda status, func=symbol: {'obj': 'two.obj', 'func': func, 'status': status, 'size': 8}
        A.configure('engine')
        A.delta_inert(info, {'a.ren': {'results': [row('NOT_LINKED')]}})
        with self.assertRaisesRegex(ValueError, 'not rows of their object'):
            A.delta_inert(info, {'a.ren': {'results': [row('NOT_LINKED', '?ours_Other@@YAXXZ')]}})
        with self.assertRaisesRegex(ValueError, 'NOT_LINKED_UNCONFIRMED'):
            A.delta_inert(info, {'a.ren': {'results': [row('NOT_LINKED_UNCONFIRMED')]}})
        with self.assertRaisesRegex(ValueError, 'did not verify as NOT_LINKED'):
            A.delta_inert(info, {'a.ren': {'results': [row('UNPROVEN')]}})

    def test_message_lists_the_first_six(self):
        many = {'located': [{'op': 1, 'tu': TWO, 'obj': 'two.obj', 'module': 'a.ren',
                             'functions': {'?f%d@@YAXXZ' % n: '0x%x' % (0x100 + n) for n in range(8)}}], 'folded': []}
        A.configure('engine')
        with self.assertRaises(ValueError) as e:
            A.delta_inert(many, self.status(**{'a.ren': [('one.obj', '?z@@YAXXZ')]}))
        self.assertIn('?f5@@YAXXZ', str(e.exception))
        self.assertNotIn('?f6@@YAXXZ', str(e.exception))
        self.assertTrue(str(e.exception).endswith('... (8 in all)'))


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
                (root / rel).write_bytes(b'int x;\nint y;\n' if rel == NEW else b'int x;\n')
            whole = root / 'one-candidate.cpp'
            whole.write_bytes(b'int f;\n')
            files, *_ = SE.region_candidate(root, split, scope, whole)        # the claimed TU, not the created one
            self.assertEqual(files, {ONE: b'int f;\n'})
            patch = root / 'new-patch.json'
            new_source = b'int x;\nint y;\n'
            converted = b'int g;\r\nint h;\r\n'
            A.write_json(patch, {'edits': [{'file': NEW, 'base_sha256': A.sha(new_source),
                                            'old': new_source.decode(), 'new': converted.decode()}]})
            files, *_ = SE.region_candidate(root, split, scope, patch, True)   # --patch may edit the new TU text
            self.assertEqual(files, {NEW: converted})             # a manifest-delta TU is a new file, so endings are free
            with self.assertRaisesRegex(ValueError, 'require --patch'):
                SE.region_candidate(root, split, dict(scope, created=[]), whole)
        finally:
            shutil.rmtree(root, ignore_errors=True)

    def test_a_locate_only_delta_takes_the_unchanged_source_as_candidate(self):
        import search as SE
        one, two = MAN['translation_units'][:2]
        text = b'// text\nint x;\n'
        root = Path(tempfile.mkdtemp(prefix='delta-locate-'))
        try:
            (root / 'recon/renderer/x').mkdir(parents=True)
            for rel in (ONE, TWO):
                (root / rel).write_bytes(text)
            same = root / 'unchanged.cpp'
            same.write_bytes(text)
            modules = {'a.ren': {}, 'b.ren': {}}
            # One TU: the canonical text is the candidate; the gate drops the no-op edit, only the manifest changes.
            single, report = apply([LOC(ONE, 'a.ren', {'?m@@YAXXZ': '0x40'})])
            (root / 'recon/renderer/manifest.json').write_text(json.dumps(single))
            scope = A.delta_scope({'id': ONE, 'kind': 'TU', 'tus': [one], 'functions': [], 'modules': modules}, dict(report, manifest=single))
            files, _, kind, artifact = SE.region_candidate(root, single, scope, same)
            self.assertEqual((files, kind, artifact, (root / ONE).read_bytes()), ({}, 'region_source', None, text))
            # Several TUs are one --patch region: a hash-checked edit that replaces a line by itself is dropped the same way.
            both, report = apply([LOC(ONE, 'a.ren', {'?m@@YAXXZ': '0x40'}), LOC(TWO, 'a.ren', {'?n@@YAXXZ': '0x44'})])
            (root / 'recon/renderer/manifest.json').write_text(json.dumps(both))
            scope = A.delta_scope({'id': 'tuset', 'kind': 'TU', 'tus': [one, two], 'functions': [], 'modules': modules},
                                  dict(report, manifest=both))
            with self.assertRaisesRegex(ValueError, 'require --patch'):
                SE.region_candidate(root, both, scope, same)
            noop = root / 'noop.json'
            with mock.patch.object(A, 'ROOT', root), contextlib.redirect_stdout(io.StringIO()):   # mkpatch.py --noop REL
                MK.main([str(noop), '--noop', ONE])
                (root / TWO).write_bytes(b'a\na\n')
                with self.assertRaises(SystemExit):                          # no line of a text occurs exactly once
                    MK.noop_edit(TWO)
            self.assertEqual(A.read_json(noop), {'edits': [{'file': ONE, 'base_sha256': A.sha(text), 'old': '// text\n', 'new': '// text\n'}]})
            files, _, kind, _ = SE.region_candidate(root, both, scope, noop, True)
            self.assertEqual((files, kind), ({}, 'region_patch'))
            self.assertEqual((root / ONE).read_bytes(), text)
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
            A.delta_tree(root, info)                                    # the candidate's edits are still to come
            with self.assertRaisesRegex(ValueError, 'still include'):
                A.delta_retire(root, info)
            (root / ONE).write_text('int f;\n')
            A.delta_retire(root, info)
            self.assertFalse((root / TWO).exists())
            (root / ONE).unlink()
            with self.assertRaisesRegex(ValueError, 'without source'):
                A.delta_tree(root, dict(info, deleted=[]))
        finally:
            shutil.rmtree(root, ignore_errors=True)


RENDERER_MANIFEST = A.suites.manifest_path('renderer', A.ROOT).relative_to(A.ROOT).as_posix()


@unittest.skipIf(FAST, '--fast')
class PromotionPublishTests(unittest.TestCase):
    """promote() with a manifest delta on the canonical renderer state; the three builds are stubbed with the
    accepted ledger rows (no compiler runs, --verify-only: nothing is published)."""
    NEW = 'src/renderer/d3d/ours_unitgate_selftest.cpp'

    def setUp(self):
        self.suite = A.SUITE
        A.configure('renderer')
        self.tmp = Path(tempfile.mkdtemp(prefix='delta-promote-', dir=A.TMP.mkdir(parents=True, exist_ok=True) or A.TMP))
        self.saved = A.RESULTS, A.KNOWLEDGE, A.LOCK, A.RECOVERY_LOCK, A.EXPERIMENTS
        A.RESULTS, A.KNOWLEDGE, A.EXPERIMENTS = self.tmp / 'results', self.tmp / 'knowledge', self.tmp / 'experiments'
        A.LOCK, A.RECOVERY_LOCK = self.tmp / 'promotion.lock', self.tmp / 'recovery.lock'

    def tearDown(self):
        A.RESULTS, A.KNOWLEDGE, A.LOCK, A.RECOVERY_LOCK, A.EXPERIMENTS = self.saved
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
        must = {RENDERER_MANIFEST, self.NEW} | {'recon/state/%s.tsv' % img for img, _ in rows} | \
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
                          delta=delta('d4.json', base={RENDERER_MANIFEST: '0' * 64}))
            with self.assertRaisesRegex(ValueError, 'outside the claimed scope'):
                other = next(u for u in A.manifest()['translation_units'] if A.tu_key(u) != A.tu_key(t))
                P.promote(None, winner, tu_hint=A.tu_key(other), verify_only=True, allow_neutral=True, delta=delta('d5.json'))

    def pick_images(self, ledger, count):
        """A renderer TU with a plain locator whose accepted row exists in at least COUNT images (one row per image)."""
        for t in A.manifest()['translation_units']:
            for key in sorted({k for fs in t.get('functions', {}).values() for k in fs if not k.startswith(('?', 're:'))}):
                rows = [(img, r) for img, rr in sorted(ledger['images'].items()) if img in t['modules'] for r in rr
                        if r[0] == A.tu_obj(t) and A.undecorate(r[1], True) == key]
                if len({img for img, _ in rows}) == len(rows) >= count:
                    return t, key, rows
        self.skipTest('no renderer TU with the accepted rows of one function in %d images' % count)

    def test_per_image_move_with_stubbed_builds(self):
        """The unit-A shape: a function set accepted in several images moves to a new TU for one image only (`modules`); the
        other images keep their facts and rows, and a candidate that moves more than the delta reviews is refused."""
        ledger = L.load()
        t, key, rows = self.pick_images(ledger, 2)
        images = [img for img, _ in rows]
        mod = next((m for m in images if key in t.get('functions', {}).get(m, {})), images[0])
        others = [m for m in images if m != mod]
        fact = key in t.get('functions', {}).get(mod, {})
        winner, source, path = self.tmp / 'tu.cpp', self.tmp / 'new.cpp', self.tmp / 'perimage.json'
        winner.write_bytes((A.ROOT / t['source']).read_bytes())
        source.write_bytes(b'// OURS: unit-gate self-test unit (stubbed builds; never compiled)\n')
        entry = {'source': self.NEW, 'modules': [mod], **{k: {mod: json.loads(json.dumps(t[k][mod]))} for k in ('defines', 'cflags')
                                                           if mod in t.get(k, {})},
                 **({'include_dirs': json.loads(json.dumps(t['include_dirs']))} if 'include_dirs' in t else {})}
        ops = [{'op': 'add_tu', 'after': A.tu_key(t), 'tu': entry},
               {'op': 'move_functions', 'from': A.tu_key(t), 'to': self.NEW, 'functions': [key], 'modules': [mod]}]
        path.write_text(json.dumps({'version': 1, 'suite': 'renderer', 'description': 'self-test per-image move',
                                    'base': A.manifest_identity(), 'ops': ops, 'files': {self.NEW: str(source)}}))
        status = L.expand(ledger)
        new_obj = 'ours_unitgate_selftest.obj'

        def relocate(st, images):
            for img, r in rows:
                if img in images:
                    next(x for x in st[img]['results'] if x['obj'] == r[0] and x['func'] == r[1])['obj'] = new_obj
        moved, wrong = json.loads(json.dumps(status)), json.loads(json.dumps(status))
        relocate(moved, [mod])
        relocate(wrong, images)                                                      # every image: the delta reviews one only
        built = []

        def fake(candidate):
            def build(root, pin_rev=None, **kw):
                label = (Path(root) / '.label').read_text()
                if label != 'accept-base':                                          # candidate trees carry the per-image move
                    tus = {A.tu_key(u): u for u in A.suites.manifest('renderer', root)['translation_units']}
                    old, new = tus[A.tu_key(t)].get('functions', {}), tus[self.NEW].get('functions', {})
                    self.assertEqual(tus[self.NEW]['modules'], [mod])
                    self.assertEqual((key in old.get(mod, {}), key in new.get(mod, {})), (False, fact))
                    for other in others:                                             # the other images keep the function where it was
                        self.assertEqual(old.get(other, {}).get(key), t.get('functions', {}).get(other, {}).get(key))
                        self.assertNotIn(other, new)
                built.append(label)
                return {'rc': 0, 'status': json.loads(json.dumps(status if label == 'accept-base' else candidate)),
                        'objects': {}, 'log': '', 'seconds': 0, 'cache': {'hits': 0, 'misses': 0}, 'tools': {}}
            return build

        with mock.patch.object(S, 'build', side_effect=fake(moved)), \
             mock.patch.object(P.T, 'publish', side_effect=AssertionError('verify-only must not publish')):
            report = P.promote(None, winner, tu_hint=A.tu_key(t), verify_only=True, allow_neutral=True, delta=path)
        self.assertEqual(built, ['accept-base', 'accept-cand', 'accept-repro'])
        record = report['manifest_delta']
        (img, r), = [(i, x) for i, x in rows if i == mod]
        self.assertEqual(record['identity_moves'], [[img, r[0], r[1], new_obj, r[1], r[2], r[3]]])      # the one image's claim only
        self.assertEqual(record['moved'][0]['modules'], [mod])                                          # and the receipt says so
        published = set(report['publish'])
        self.assertTrue({RENDERER_MANIFEST, self.NEW, 'recon/state/%s.tsv' % mod} <= published, published)
        self.assertFalse(published & {'recon/state/%s.tsv' % other for other in others}, published)     # the other images' rows did not change
        self.assertEqual(report['region_feedback']['protected_failures'], [])
        with mock.patch.object(S, 'build', side_effect=fake(wrong)), \
             mock.patch.object(P.T, 'publish', side_effect=AssertionError('refused gate must not publish')):
            with self.assertRaisesRegex(RuntimeError, 'weakens|regressed'):                              # unreviewed moves of the others
                P.promote(None, winner, tu_hint=A.tu_key(t), verify_only=True, allow_neutral=True, delta=path)

    def drop_fixture(self):
        """The retail unit now owns w_GetLightVal: it moves to a new unit for d3d.ren only, and w_get_light_val.cpp then stops
        building for d3d.ren (the SDK images keep it), on the real renderer manifest and ledger, with a stray row of the old
        object that disappears and stubbed statuses of the builds."""
        ledger = L.load()
        t = next((u for u in A.manifest()['translation_units'] if u['source'].endswith('/w_get_light_val.cpp')), None)
        mod, key = 'd3d.ren', 'w_GetLightVal'
        if t is None or mod not in t['modules'] or len(t['modules']) < 2:
            self.skipTest('no w_get_light_val unit built into d3d.ren and another image')
        obj, others = A.tu_obj(t), [m for m in t['modules'] if m != mod]
        rows = [r for r in ledger['images'][mod] if r[0] == obj]
        if [(f, s) for f in A.TU_FACTS for s in t.get(f, {}).get(mod, ())] != [('functions', key)] or len(rows) != 1:
            self.skipTest('w_get_light_val owns more than w_GetLightVal in d3d.ren')
        row = rows[0]
        new_obj, stray = 'ours_unitgate_selftest.obj', '?w_GetLightValStray@@YAXXZ'
        source, winner, path = self.tmp / 'new.cpp', self.tmp / 'tu.cpp', self.tmp / 'drop.json'
        source.write_bytes(b'// OURS: unit-gate self-test unit (stubbed builds; never compiled)\n')
        winner.write_bytes((A.ROOT / t['source']).read_bytes())
        entry = {'source': self.NEW, 'modules': [mod], **{k: {mod: json.loads(json.dumps(t[k][mod]))} for k in ('defines', 'cflags') if mod in t.get(k, {})},
                 **({'include_dirs': json.loads(json.dumps(t['include_dirs']))} if 'include_dirs' in t else {})}
        ops = [{'op': 'add_tu', 'after': A.tu_key(t), 'tu': entry},
               {'op': 'move_functions', 'from': A.tu_key(t), 'to': self.NEW, 'functions': [key], 'modules': [mod]},
               {'op': 'drop_modules', 'tu': A.tu_key(t), 'modules': [mod]}]
        path.write_text(json.dumps({'version': 1, 'suite': 'renderer', 'description': 'self-test drop', 'base': A.manifest_identity(),
                                    'ops': ops, 'files': {self.NEW: str(source)}}))
        base = L.expand(ledger)
        base[mod]['results'].append(dict(obj=obj, func=stray, size=12, status='CONTENT_EQUIVALENT_AMBIGUOUS', hits=[], expected=None, problems=[]))
        cand = json.loads(json.dumps(base))
        cand[mod]['results'] = [dict(r, obj=new_obj) if (r['obj'], r['func']) == (obj, row[1]) else r
                                for r in cand[mod]['results'] if r['func'] != stray]
        broken = json.loads(json.dumps(cand))
        broken[mod]['results'] = [r for r in broken[mod]['results'] if r['obj'] != new_obj]            # the unit emits nothing
        return types.SimpleNamespace(t=t, mod=mod, key=key, obj=obj, others=others, row=row, new_obj=new_obj, stray=stray, source=source,
                                     winner=winner, path=path, base=base, cand=cand, broken=broken)

    def test_drop_modules_with_stubbed_builds(self):
        f = self.drop_fixture()
        t, mod, key, obj = f.t, f.mod, f.key, f.obj
        built = []

        def fake(candidate):
            def build(root, pin_rev=None, **kw):
                label = (Path(root) / '.label').read_text()
                tus = {A.tu_key(u): u for u in A.suites.manifest('renderer', root)['translation_units']}
                here = tus[A.tu_key(t)]
                self.assertEqual(mod in here['modules'], label == 'accept-base')                      # the candidate trees stop building it
                self.assertEqual(all(m in here['modules'] for m in f.others), True)                   # for d3d.ren only
                if label != 'accept-base':
                    self.assertEqual(tus[self.NEW]['functions'][mod][key], t['functions'][mod][key])
                    self.assertEqual(sorted(k for k in ('cflags', 'defines') if mod in here.get(k, {})), [])   # no settings left for it
                built.append(label)
                return {'rc': 0, 'status': json.loads(json.dumps(f.base if label == 'accept-base' else candidate)),
                        'objects': {}, 'log': '', 'seconds': 0, 'cache': {'hits': 0, 'misses': 0}, 'tools': {}}
            return build

        with mock.patch.object(S, 'build', side_effect=fake(f.cand)), \
             mock.patch.object(P.T, 'publish', side_effect=AssertionError('verify-only must not publish')):
            report = P.promote(None, f.winner, tu_hint=A.tu_key(t), verify_only=True, allow_neutral=True, delta=f.path)
        self.assertEqual(built, ['accept-base', 'accept-cand', 'accept-repro'])
        record = report['manifest_delta']
        settings = {k: {mod: t[k][mod]} for k in A.IMAGE_SETTINGS if isinstance(t.get(k), dict) and mod in t[k]}
        self.assertEqual(record['dropped'], [{'op': 3, 'tu': A.tu_key(t), 'obj': obj, 'modules': [mod], 'remaining': f.others, 'settings': settings}])
        self.assertEqual(record['identity_moves'], [[mod, obj, f.row[1], f.new_obj, f.row[1], f.row[2], f.row[3]]])    # the one claim moves
        feedback = report['region_feedback']
        items = feedback['images'][mod]['items']
        self.assertEqual((items['dropped'], items['regressed']), ([obj + '!' + f.stray + ' [dropped]'], []))      # the stray row is no loss
        self.assertEqual((feedback['protected_failures'], feedback['strict_safe_exploratory']), ([], True))
        self.assertEqual(report['target'][mod], {'gains': [], 'losses': []})
        published = set(report['publish'])
        self.assertTrue({RENDERER_MANIFEST, self.NEW, 'recon/state/%s.tsv' % mod} <= published, published)
        self.assertFalse(published & {'recon/state/%s.tsv' % m for m in f.others}, published)                  # the SDK rows did not change
        built.clear()
        with mock.patch.object(S, 'build', side_effect=fake(f.broken)), \
             mock.patch.object(P.T, 'publish', side_effect=AssertionError('refused gate must not publish')):
            with self.assertRaisesRegex(RuntimeError, 'weakens|regressed'):                                     # the unit must emit it
                P.promote(None, f.winner, tu_hint=A.tu_key(t), verify_only=True, allow_neutral=True, delta=f.path)

    def test_search_region_with_a_dropped_image(self):
        """search.search_region on the same delta, builds stubbed like the real ones: the TU's local build has no row of the
        dropped image, the image stays in the checks, and the vanished stray row is reported as dropped, not regressed."""
        import evidence as E, knowledge as K, search as SE
        f = self.drop_fixture()
        calls, seen = [], {}

        def build(root, modules=None, cache=None, pin_rev=None, tu_filter=None, **kw):
            calls.append('local' if tu_filter else 'whole')
            status = f.cand
            if tu_filter:                                                   # like the worker: rows of that TU's object, in its images
                entry = next(u for u in A.suites.manifest('renderer', root)['translation_units'] if u['source'] == tu_filter)
                status = {m: {'results': [r for r in f.cand[m]['results'] if r['obj'] == A.tu_obj(entry)]} for m in entry['modules'] if m in f.cand}
                seen[tu_filter] = sorted(status)
            return {'rc': 0, 'status': json.loads(json.dumps(status)), 'objects': {}, 'log': '', 'seconds': 0,
                    'cache': {'hits': 0, 'misses': 0}, 'tools': {}}
        with mock.patch.object(E, 'baseline', return_value={'digest': 'b' * 64, 'status': json.loads(json.dumps(f.base)), 'objects': {}, 'rc': 0}), \
             mock.patch.object(K, 'index', return_value={'histories': {}, '_regions': {}, 'outputs': {}}), \
             mock.patch.object(K, 'guard_family', return_value={}), \
             mock.patch.object(A, 'canonical_inputs', return_value={}), \
             mock.patch.object(S, 'build', side_effect=build):
            records, out = SE.search_region([f.winner], tu_hint=A.tu_key(f.t), delta=f.path, quiet=True)
        self.assertEqual(calls, ['local', 'local', 'whole'])
        self.assertEqual((f.mod in seen[f.t['source']], f.mod in seen[self.NEW]), (False, True))
        summary = out['summaries'][0]
        counts = summary['counts'][f.mod]
        self.assertEqual((summary['error'], summary['safe'], counts['dropped'], counts['regressed']), (None, True, 1, 0))
        self.assertEqual(out['manifest_delta']['dropped'], 1)
        self.assertEqual(K.read_receipt(out['result_file'])['manifest_delta']['dropped'][0]['modules'], [f.mod])

    def locate_fixture(self):
        """A renderer TU, one plain function located at a free address and one folded onto an address an existing locator
        holds, as a delta file, the unchanged TU text as the candidate, and the stubbed statuses of the builds."""
        ledger = L.load()
        t, _, rows = self.pick(ledger)
        mod, obj, size = rows[0][0], A.tu_obj(t), 12
        sym, folded = '?ours_LocateSelftest@@YAXXZ', '?ours_LocateSelftestFolded@@YAXXZ'
        located = [(k, v, u) for u in A.manifest()['translation_units'] for k, v in u.get('functions', {}).get(mod, {}).items()
                   if not k.startswith('re:')]
        rva = max(int(v, 16) for _, v, _ in located) + 0x100
        shared_key, shared_rva, shared_tu = located[0]
        winner, path = self.tmp / 'tu.cpp', self.tmp / 'locate.json'
        winner.write_bytes((A.ROOT / t['source']).read_bytes())
        path.write_text(json.dumps({'version': 1, 'suite': 'renderer', 'description': 'self-test locators', 'base': A.manifest_identity(),
                                    'ops': [{'op': 'locate_functions', 'tu': A.tu_key(t), 'module': mod, 'functions': {sym: hex(rva)}},
                                            {'op': 'locate_functions', 'tu': A.tu_key(t), 'module': mod,
                                             'functions': {folded: shared_rva}, 'folded': [folded]}]}))
        row = lambda func, status, **more: dict(obj=obj, func=func, size=size, status=status, problems=[], **more)
        base = L.expand(ledger)
        base[mod]['results'] += [row(sym, 'CONTENT_EQUIVALENT_AMBIGUOUS', hits=[], expected=None),     # emitted, in no manifest
                                 row(folded, 'CONTENT_EQUIVALENT_AMBIGUOUS', hits=[], expected=None)]
        gain = json.loads(json.dumps(base))
        gain[mod]['results'][-2:] = [row(sym, 'EXACT_MATCH', rva=hex(rva)), row(folded, 'EXACT_MATCH', rva=shared_rva)]
        peer = next(r for r in gain[mod]['results'] if r['status'] in A.STRICT and r['obj'] != obj)
        lost = json.loads(json.dumps(gain))
        next(r for r in lost[mod]['results'] if r['obj'] == peer['obj'] and r['func'] == peer['func'])['status'] = 'CONTENT_EQUIVALENT_AMBIGUOUS'
        inert = json.loads(json.dumps(gain))
        inert[mod]['results'] = [r for r in inert[mod]['results'] if r['func'] != folded]               # the object does not emit it
        return types.SimpleNamespace(t=t, mod=mod, obj=obj, sym=sym, folded=folded, rva=hex(rva), shared=shared_rva, winner=winner,
                                     path=path, base=base, gain=gain, lost=lost, inert=inert,
                                     label='%s (%s)' % (shared_key, A.tu_key(shared_tu)))

    def test_locate_only_delta_with_stubbed_builds(self):
        """A locate-only delta with the unchanged canonical TU text as the candidate: the located rows are the gain (no
        --allow-neutral), only the manifest and the accepted rows publish, and the strict protections stay."""
        f = self.locate_fixture()
        t, mod, obj, sym, folded = f.t, f.mod, f.obj, f.sym, f.folded
        built = []

        def fake(candidate):
            def build(root, pin_rev=None, **kw):
                label = (Path(root) / '.label').read_text()
                unit = next(u for u in A.suites.manifest('renderer', root)['translation_units'] if A.tu_key(u) == A.tu_key(t))
                got = unit.get('functions', {}).get(mod, {})
                self.assertEqual((got.get(sym), got.get(folded)), (None, None) if label == 'accept-base' else (f.rva, f.shared))
                self.assertEqual((Path(root) / t['source']).read_bytes(), f.winner.read_bytes())          # the text never changes
                built.append(label)
                return {'rc': 0, 'status': json.loads(json.dumps(f.base if label == 'accept-base' else candidate)),
                        'objects': {}, 'log': '', 'seconds': 0, 'cache': {'hits': 0, 'misses': 0}, 'tools': {}}
            return build

        with mock.patch.object(S, 'build', side_effect=fake(f.gain)), \
             mock.patch.object(P.T, 'publish', side_effect=AssertionError('verify-only must not publish')):
            report = P.promote(None, f.winner, tu_hint=A.tu_key(t), verify_only=True, delta=f.path)
        self.assertEqual(built, ['accept-base', 'accept-cand', 'accept-repro'])
        record = report['manifest_delta']
        self.assertEqual(record['located'], [{'op': 1, 'tu': A.tu_key(t), 'obj': obj, 'module': mod, 'functions': {sym: f.rva}}])
        self.assertEqual(record['folded'], [{'op': 2, 'tu': A.tu_key(t), 'obj': obj, 'module': mod, 'functions': {folded: f.shared},
                                             'shared': {folded: [f.label]}}])                             # recorded apart, with its partner
        self.assertEqual((record['identity_moves'], record['kept_moves'], record['created'], record['files']), ([], [], [], {}))
        gains = sorted([obj + '!' + sym, obj + '!' + folded])
        self.assertEqual((report['verdict']['gained_in'], sorted(report['target'][mod]['gains'])), ([mod], gains))
        self.assertEqual(sorted(report['region_feedback']['images'][mod]['items']['newly_strict']), gains)
        self.assertEqual(report['region_feedback']['protected_failures'], [])
        published = set(report['publish'])
        self.assertTrue({RENDERER_MANIFEST, 'recon/state/%s.tsv' % mod} <= published, published)
        self.assertNotIn(t['source'], published)                  # only the manifest and the accepted rows are published
        self.assertTrue(all(p.startswith(('recon/state/', 'analysis/')) or p == RENDERER_MANIFEST for p in published), published)
        for error, message, candidate in ((RuntimeError, 'gains strictness in no module', f.base),   # nothing proven at the addresses
                                          (RuntimeError, 'weakens|regressed', f.lost),              # a strict peer lost: the batch is refused
                                          (ValueError, 'not rows of their object.*' + folded, f.inert)):   # an inert locator
            with self.subTest(message=message):
                built.clear()
                with mock.patch.object(S, 'build', side_effect=fake(candidate)), \
                     mock.patch.object(P.T, 'publish', side_effect=AssertionError('refused gate must not publish')):
                    with self.assertRaisesRegex(error, message):
                        P.promote(None, f.winner, tu_hint=A.tu_key(t), verify_only=True, delta=f.path)
                if error is ValueError:
                    self.assertEqual(built, ['accept-base', 'accept-cand'])                          # refused before the repro build

    def test_search_region_with_a_locate_only_delta(self):
        """search.search_region on the same delta with builds, baseline and index stubbed: the unchanged canonical text is
        the candidate; a locator that is no row of the candidate is refused before the whole-module build."""
        import evidence as E, knowledge as K, search as SE
        f = self.locate_fixture()
        for candidate, builds, refused in ((f.gain, ['local', 'whole'], False), (f.inert, ['local'], True)):
            calls = []

            def build(root, modules=None, cache=None, pin_rev=None, tu_filter=None, **kw):
                calls.append('local' if tu_filter else 'whole')
                status = candidate if not tu_filter else {m: {'results': [r for r in candidate[m]['results'] if r['obj'] == f.obj]}
                                                          for m in f.t['modules'] if m in candidate}
                return {'rc': 0, 'status': json.loads(json.dumps(status)), 'objects': {}, 'log': '', 'seconds': 0,
                        'cache': {'hits': 0, 'misses': 0}, 'tools': {}}
            with self.subTest(refused=refused), \
                 mock.patch.object(E, 'baseline', return_value={'digest': 'b' * 64, 'status': json.loads(json.dumps(f.base)),
                                                                'objects': {}, 'rc': 0}), \
                 mock.patch.object(K, 'index', return_value={'histories': {}, '_regions': {}, 'outputs': {}}), \
                 mock.patch.object(K, 'guard_family', return_value={}), \
                 mock.patch.object(A, 'canonical_inputs', return_value={}), \
                 mock.patch.object(S, 'build', side_effect=build):
                records, out = SE.search_region([f.winner], tu_hint=A.tu_key(f.t), delta=f.path, quiet=True)
                self.assertEqual(calls, builds)
                summary = out['summaries'][0]
                receipt = K.read_receipt(out['result_file'])
                self.assertEqual(receipt['manifest_delta']['located'][0]['functions'], {f.sym: f.rva})
                self.assertEqual(receipt['manifest_delta']['folded'][0]['shared'], {f.folded: [f.label]})
                if refused:
                    self.assertEqual((records, summary['stage'], summary['safe']), ([], None, None))
                    self.assertRegex(summary['error'], 'not rows of their object.*' + f.folded)
                    self.assertNotIn(f.sym, summary['error'])
                else:
                    self.assertEqual((out['manifest_delta']['located'], out['manifest_delta']['folded']), (1, 1))
                    self.assertEqual((summary['error'], summary['safe'], summary['counts'][f.mod]['newly_strict']), (None, True, 2))
                    self.assertEqual(sorted(r['function'] for r in records if r['modules'].get(f.mod, {}).get('status') in A.STRICT
                                            and r['function'] in (f.sym, f.folded)), sorted([f.sym, f.folded]))   # a record may lack the image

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
            self.assertTrue({RENDERER_MANIFEST, t['source']} | {'recon/state/%s.tsv' % img for img, _ in rows}
                            <= published, published)
            self.assertEqual(report['region_feedback']['protected_failures'], [])
            with self.assertRaisesRegex(ValueError, 'do not define'):             # refused before the candidate build
                P.promote(None, plain, tu_hint=A.tu_key(t), verify_only=True, allow_neutral=True, delta=path)
        with mock.patch.object(S, 'build', side_effect=fake(resized)), \
             mock.patch.object(P.T, 'publish', side_effect=AssertionError('refused gate must not publish')):
            with self.assertRaisesRegex(RuntimeError, 'weakens|regressed'):
                P.promote(None, defined, tu_hint=A.tu_key(t), verify_only=True, allow_neutral=True, delta=path)

    def not_linked_fixture(self, status='NOT_LINKED'):
        ledger = L.load()
        t, _, rows = self.pick(ledger)
        mod, obj = rows[0][0], A.tu_obj(t)
        symbol = '?ours_NotLinkedSelftest@@YAXXZ'
        winner, path = self.tmp / 'notlinked.cpp', self.tmp / 'notlinked.json'
        winner.write_bytes((A.ROOT / t['source']).read_bytes())
        reason = 'the object emits an unused out-of-line copy absent from this image'
        evidence = ['all native uses are inlined into the verified caller', 'the masked body pattern has no image hit']
        delta = {'version': 1, 'suite': 'renderer', 'description': 'self-test declared not-linked row',
                 'base': A.manifest_identity(),
                 'ops': [{'op': 'declare_not_linked', 'tu': A.tu_key(t), 'module': mod,
                          'functions': {symbol: {'reason': reason, 'evidence': evidence}}}]}
        path.write_text(json.dumps(delta))
        base = L.expand(ledger)
        candidate = json.loads(json.dumps(base))
        candidate[mod]['results'].append(dict(obj=obj, func=symbol, status=status, size=8, problems=[], hits=[], expected=None))
        return types.SimpleNamespace(t=t, mod=mod, obj=obj, symbol=symbol, reason=reason, evidence=evidence,
                                     winner=winner, path=path, base=base, candidate=candidate)

    def test_declare_not_linked_promotes_as_neutral_and_keeps_evidence(self):
        import knowledge as K
        f = self.not_linked_fixture()
        built = []

        def fake(candidate):
            def build(root, pin_rev=None, **kw):
                label = (Path(root) / '.label').read_text()
                built.append(label)
                status = f.base if label == 'accept-base' else candidate
                return {'rc': 0, 'status': json.loads(json.dumps(status)), 'objects': {}, 'log': '', 'seconds': 0,
                        'cache': {'hits': 0, 'misses': 0}, 'tools': {}}
            return build

        with mock.patch.object(S, 'build', side_effect=fake(f.candidate)), \
             mock.patch.object(P.T, 'publish', side_effect=AssertionError('verify-only must not publish')):
            report = P.promote(None, f.winner, tu_hint=A.tu_key(f.t), verify_only=True,
                               allow_neutral=True, delta=f.path)
        self.assertEqual(built, ['accept-base', 'accept-cand', 'accept-repro'])
        self.assertEqual(report['target'][f.mod], {'gains': [], 'losses': []})
        self.assertEqual(report['region_feedback']['protected_failures'], [])
        declared = report['manifest_delta']['not_linked_declared'][0]
        self.assertEqual(declared['functions'][f.symbol], {'reason': f.reason, 'evidence': f.evidence})
        receipt = K.read_receipt(report['result_file'])
        self.assertEqual(receipt['report']['manifest_delta']['not_linked_declared'],
                         report['manifest_delta']['not_linked_declared'])
        self.assertIn(RENDERER_MANIFEST, report['publish'])

    def test_promote_refuses_not_linked_unconfirmed_before_reproduction(self):
        f = self.not_linked_fixture('NOT_LINKED_UNCONFIRMED')
        built = []

        def build(root, pin_rev=None, **kw):
            label = (Path(root) / '.label').read_text()
            built.append(label)
            status = f.base if label == 'accept-base' else f.candidate
            return {'rc': 0, 'status': json.loads(json.dumps(status)), 'objects': {}, 'log': '', 'seconds': 0,
                    'cache': {'hits': 0, 'misses': 0}, 'tools': {}}

        with mock.patch.object(S, 'build', side_effect=build), \
             mock.patch.object(P.T, 'publish', side_effect=AssertionError('refused gate must not publish')):
            with self.assertRaisesRegex(ValueError, 'NOT_LINKED_UNCONFIRMED'):
                P.promote(None, f.winner, tu_hint=A.tu_key(f.t), verify_only=True,
                          allow_neutral=True, delta=f.path)
        self.assertEqual(built, ['accept-base', 'accept-cand'])

    def test_search_treats_confirmed_not_linked_as_neutral(self):
        import evidence as E, knowledge as K, search as SE
        f = self.not_linked_fixture()
        calls = []

        def build(root, modules=None, cache=None, pin_rev=None, tu_filter=None, **kw):
            if tu_filter:
                calls.append('local')
                entry = next(t for t in A.suites.manifest('renderer', root)['translation_units'] if t['source'] == tu_filter)
                status = {m: {'results': [r for r in f.candidate[m]['results'] if r['obj'] == A.tu_obj(entry)]}
                          for m in entry['modules'] if m in f.candidate}
            else:
                calls.append('whole')
                status = f.candidate
            return {'rc': 0, 'status': json.loads(json.dumps(status)), 'objects': {}, 'log': '', 'seconds': 0,
                    'cache': {'hits': 0, 'misses': 0}, 'tools': {}}

        with mock.patch.object(E, 'baseline', return_value={'digest': 'b' * 64, 'status': f.base, 'objects': {}, 'rc': 0}), \
             mock.patch.object(K, 'index', return_value={'histories': {}, '_regions': {}, 'outputs': {}}), \
             mock.patch.object(K, 'guard_family', return_value={}), \
             mock.patch.object(A, 'canonical_inputs', return_value={}), \
             mock.patch.object(S, 'build', side_effect=build):
            records, out = SE.search_region([f.winner], tu_hint=A.tu_key(f.t), delta=f.path, quiet=True)
        self.assertEqual(calls, ['local', 'whole'])
        summary = out['summaries'][0]
        counts = summary['counts'][f.mod]
        self.assertEqual((summary['safe'], counts['newly_strict'], counts['regressed']), (True, 0, 0))
        self.assertEqual(out['manifest_delta']['not_linked_declared'], 1)
        receipt = K.read_receipt(out['result_file'])
        self.assertEqual(receipt['manifest_delta']['not_linked_declared'][0]['functions'][f.symbol]['evidence'], f.evidence)

    def test_search_refuses_not_linked_unconfirmed_before_whole_module_build(self):
        import evidence as E, knowledge as K, search as SE
        f = self.not_linked_fixture('NOT_LINKED_UNCONFIRMED')
        calls = []

        def build(root, modules=None, cache=None, pin_rev=None, tu_filter=None, **kw):
            calls.append('local' if tu_filter else 'whole')
            entry = next(t for t in A.suites.manifest('renderer', root)['translation_units'] if t['source'] == tu_filter) if tu_filter else None
            status = ({m: {'results': [r for r in f.candidate[m]['results'] if r['obj'] == A.tu_obj(entry)]}
                       for m in entry['modules'] if m in f.candidate} if entry else f.candidate)
            return {'rc': 0, 'status': json.loads(json.dumps(status)), 'objects': {}, 'log': '', 'seconds': 0,
                    'cache': {'hits': 0, 'misses': 0}, 'tools': {}}

        with mock.patch.object(E, 'baseline', return_value={'digest': 'b' * 64, 'status': f.base, 'objects': {}, 'rc': 0}), \
             mock.patch.object(K, 'index', return_value={'histories': {}, '_regions': {}, 'outputs': {}}), \
             mock.patch.object(K, 'guard_family', return_value={}), \
             mock.patch.object(A, 'canonical_inputs', return_value={}), \
             mock.patch.object(S, 'build', side_effect=build):
            records, out = SE.search_region([f.winner], tu_hint=A.tu_key(f.t), delta=f.path, quiet=True)
        self.assertEqual(calls, ['local'])
        self.assertEqual(records, [])
        self.assertEqual(out['summaries'][0]['outcome'], 'not_linked_unconfirmed')
        self.assertIn('NOT_LINKED_UNCONFIRMED', out['summaries'][0]['error'])


if __name__ == '__main__':
    unittest.main(argv=[a for a in sys.argv if a != '--fast'], verbosity=2)
