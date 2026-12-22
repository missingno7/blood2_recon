"""Controls for the shared source-admissibility predicate and core patch replay."""
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import agentlib as A
import search
import syntax_gate as gate


ASM = '__asm { nop }'
BODY = 'void f() {}\n'
SOURCE = 'recon/engine/test.cpp'


class SyntaxFixture(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.register = self.root / 'register.json'
        self.write_rows([])
        (self.root / 'receipt.json').write_text('{"control": "test fixture"}', encoding='ascii')

    def write_rows(self, rows):
        self.register.write_text(json.dumps({'version': 1, 'records': rows}), encoding='ascii')

    def ref(self, rel, base='repo'):
        root = self.root if base == 'repo' else A.suites.oracle_root()
        return {'root': base, 'path': rel, 'sha256': gate.sha((root / rel).read_bytes())}

    def row(self, final, kind, witness=None, *, source=SOURCE, images=('test|Release',), owner=None):
        items = gate.inspect(gate.preprocess(final), set())
        [item] = [c for c in items if c.kind == kind and (owner is None or owner == c.owner)]
        receipt = self.ref('receipt.json')
        return {'path': source, 'kind': kind, 'owner': item.owner, 'images': list(images),
                'construct': json.loads(item.construct), 'range_sha256': item.range_sha256,
                'multiplicity': items[item], 'receipt': receipt, 'reviewer': 'integrator test fixture',
                'negative_control': 'Verify the wrong scope and absent witness fail.',
                'witness': witness or {'kind': 'native', 'detail': 'Test witness',
                                       'scope_and_effects': 'One block in f.', 'artifact': receipt}}

    def compare(self, before, final, *, source=SOURCE, bodies=(), macros=(), images=None):
        return gate.compare({source: (before.encode('latin-1'), final.encode('latin-1'))}, root=self.root,
                            oracle_root=A.suites.oracle_root(), register=self.register,
                            configurations=lambda _: {'test|Release': None} if images is None else images,
                            macro_sources=macros, bodies=bodies)


class SyntaxControls(SyntaxFixture):
    def test_r1_hash_literal_in_body(self):
        body = '{ const char *s = "#"; }'
        self.assertEqual(self.compare(BODY, 'void f() ' + body, bodies=[body]), {})

    def test_r1_volatile_literal_in_body(self):
        body = '{ const char *s = "volatile"; }'
        self.assertEqual(self.compare(BODY, 'void f() ' + body, bodies=[body]), {})

    def test_r1_comment_containing_asm(self):
        body = '{ /* __asm { nop } */ char c = \'#\'; // volatile\n }'
        self.assertEqual(self.compare(BODY, 'void f() ' + body, bodies=[body]), {})

    def test_r1_dead_arm_is_an_evidence_review_subject(self):
        # Ordinary C++ is outside lexical special-construct evidence.
        body = '{ int x=0; if (0) ++x; }'
        self.assertEqual(self.compare(BODY, 'void f() ' + body, bodies=[body]), {})

    def test_r1_pack_without_record(self):
        with self.assertRaisesRegex(gate.Review, 'pragma pack'):
            self.compare(BODY, '#pragma pack(4)\n' + BODY)

    def test_r1_unwitnessed_declspec(self):
        with self.assertRaisesRegex(gate.Review, 'addition of declspec at f'):
            self.compare(BODY, '__declspec(dllexport) ' + BODY)

    def test_r1_volatile_to_asm_swap(self):
        with self.assertRaisesRegex(gate.Review, 'empty asm block'):
            self.compare('void f() { volatile int x; }', 'void f() { __asm {} }')

    def test_r1_two_bare_asm_lines_cannot_consume_one_row(self):
        rel = A.suites.migrated_path('recon/renderer/d3d/d3d_dynamic_lightmap.cpp')
        current = (A.ROOT / rel).read_bytes().decode('latin-1')
        live = gate.load_register(A.ROOT / gate.REGISTER)
        [row] = [row for (path, _), row in live.items() if path == rel]
        self.write_rows([row])
        with self.assertRaisesRegex(gate.Review, 'empty asm block'):
            self.compare(current, current + 'void extra() {\n__asm\n{}\n__asm\n{}\n}', source=rel)

    def test_r1_asm_on_unlisted_path(self):
        final = 'void f() { ' + ASM + ' }'
        self.write_rows([self.row(final, 'asm')])
        self.assertTrue(self.compare(BODY, final)[SOURCE]['introduced'])
        with self.assertRaisesRegex(gate.Review, 'addition of asm at f'):
            self.compare(BODY, final, source='elsewhere/test.cpp')

    def test_asm_move_replacement_removal_and_formatting(self):
        final = 'void f() { ' + ASM + ' }\nvoid g() {}'
        self.write_rows([self.row(final, 'asm')])
        self.assertEqual(self.compare(final, final.replace('nop', '/* comment */ nop')), {})
        self.assertEqual(self.compare(final, final.replace('nop', 'nop ; assembler comment with { and "\n')), {})
        literal = 'void f() { ' + ASM + ' const char *s = "old"; }'
        self.assertEqual(self.compare(literal, literal.replace('"old"', '"volatile"')), {})
        with self.assertRaisesRegex(gate.Review, 'move of asm at g'):
            self.compare(final, 'void f() {} void g() { ' + ASM + ' }')
        with self.assertRaisesRegex(gate.Review, 'replacement of asm at f'):
            self.compare(final, final.replace('nop', 'inc eax'))
        self.assertTrue(self.compare(final, BODY)[SOURCE]['removed'])

    def test_witness_cannot_be_reused_beyond_its_multiplicity(self):
        once = 'extern "C" __declspec(dllexport) int g();\n'
        row = self.row(once, 'declspec')
        self.write_rows([row])
        with self.assertRaisesRegex(gate.Review, 'multiplicity 1 differs from final count 2'):
            self.compare(once, once + once)

    def test_native_export_from_released_header_with_witness(self):
        from measure import TARGETS, target_oracle

        rel = 'assets/blood2src/AppHeaders/clientshell_de.h'
        released = (A.suites.oracle_root() / rel).read_bytes().decode('latin-1')
        final = released
        before = final.replace('__declspec(dllexport) int GetClientShellVersion()', 'int GetClientShellVersion()')
        self.assertNotEqual(before, final)
        images = {f'{name}|{cfg}': target_oracle(oracle, True) for name, proj, cfg, _, oracle in TARGETS
                  if proj == 'cshell'}
        witness = {'kind': 'native', 'detail': 'Released AppHeaders prototype and both native export tables.',
                   'bindings': {config: {'name': 'GetClientShellVersion', 'ordinal': 2,
                                         'image_sha256': gate.sha(Path(image).read_bytes())}
                                for config, image in images.items()}}
        row = self.row(final, 'declspec', witness, source=rel, images=images, owner='GetClientShellVersion')
        row['receipt'] = self.ref(rel, 'oracle')
        self.write_rows([row])
        def verify():
            return gate.compare({rel: (before.encode('latin-1'), final.encode('latin-1'))}, root=self.root,
                                oracle_root=A.suites.oracle_root(), register=self.register,
                                configurations=lambda _: images,
                                related_sources=lambda _: [(SOURCE, b'SETUP_CLIENTSHELL()\n')])

        self.assertEqual(len(verify()[rel]['introduced']), 1)
        witness['bindings']['cshell_2.1|Release']['ordinal'] = 3
        self.write_rows([row])
        with self.assertRaisesRegex(gate.Review, 'binding is absent'):
            verify()

    def test_historical_pack_pair_required_to_restore_and_cover_the_exact_range(self):
        original = 'struct P { char a; int b; };\n'
        final = '#pragma pack(push, 1)\n' + original + '#pragma pack(pop)\n'
        header = self.root / 'original.h'
        header.write_bytes(final.encode())
        witness = {'kind': 'historical-header', 'detail': 'Same historical declaration.',
                   'artifact': self.ref('original.h'), 'restoration': 'Following probe compares default alignment.'}
        self.write_rows([self.row(final, 'pack-pair', witness)])
        introduced = self.compare(original, final)[SOURCE]['introduced']
        self.assertEqual(next(iter(introduced)).owner, 'P')
        with self.assertRaisesRegex(gate.Review, 'unrestored pragma pack'):
            self.compare(final, final.replace('#pragma pack(pop)', ''))
        with self.assertRaisesRegex(gate.Review, 'replacement of pack-pair'):
            self.compare(final, final.replace('int b', 'short b'))

    def test_standing_header_directives_and_pointer_qualification(self):
        final = ('#pragma once\n#pragma warning(disable: 4786)\n#pragma comment(lib, "old.lib")\n'
                 'typedef int *volatile Qualified;\n')
        (self.root / 'dependency.h').write_bytes(final.encode())
        (self.root / 'old.lib').write_bytes(b'fixture dependency')
        witness = {'kind': 'historical-header', 'detail': 'Matching header and known dependency.',
                   'artifact': self.ref('dependency.h'), 'dependency': self.ref('old.lib')}
        rows = [self.row(final, kind, witness) for kind in ('pragma once', 'pragma warning', 'pragma comment', 'volatile')]
        self.write_rows(rows)
        self.assertEqual(len(self.compare('', final)[SOURCE]['introduced']), 4)
        altered = final.replace('int *volatile', 'volatile int *')
        self.write_rows([*rows[:-1], self.row(altered, 'volatile', witness)])
        with self.assertRaisesRegex(gate.Review, 'historical header lacks the corresponding volatile'):
            self.compare(final, altered)

    def test_optimize_pair_and_configuration_scope(self):
        final = '#pragma optimize("", off)\n' + BODY + '#pragma optimize("", on)\n'
        self.write_rows([self.row(final, 'optimize-island')])
        self.assertTrue(self.compare(BODY, final)[SOURCE]['introduced'])
        with self.assertRaisesRegex(gate.Review, 'does not cover affected image'):
            self.compare(BODY, final, images={'other|Release': None})
        # A second function makes it a setting of the whole file, which has its own rule and needs its own record.
        with self.assertRaisesRegex(gate.Review, 'optimize-unit at <file> requires scoped evidence'):
            self.compare(final, final.replace('void f() {}', 'void f() {} void g() {}'))
        with self.assertRaisesRegex(gate.Review, 'unresolved optimization island scope'):
            self.compare(final, 'void other() {}\n' + final.replace('void f() {}', 'void f() {} void g() {}'))

    def test_witness_receipts_are_hash_checked_and_duplicates_are_refused(self):
        final = 'void f() { ' + ASM + ' }'
        row = self.row(final, 'asm')
        self.write_rows([row, row])
        with self.assertRaisesRegex(gate.Review, 'Duplicate syntax evidence'):
            self.compare(BODY, final)
        self.write_rows([row])
        (self.root / 'receipt.json').write_bytes(b'changed')
        with self.assertRaisesRegex(gate.Review, 'reference hash mismatch'):
            self.compare(BODY, final)

    def test_macro_origin_aliases_paste_splices_and_directive_operators(self):
        for definition, addition, reason in (
            ('#define RAW __asm\n#define ALIAS RAW\n', 'void f() { ALIAS { nop } }', 'macro expansion'),
            ('#define JOIN(a,b) a %:%: b\n', 'void f() { JOIN(__,asm) { nop } }', 'macro expansion'),
            ('#define RAW __asm\n#define ALIAS R##AW\n', 'void f() { ALIAS { nop } }', 'macro expansion'),
            ('#define RAW /* comment\ncontinued */ __asm\n', 'void f() { RAW { nop } }', 'macro expansion'),
            ('', 'void f() { __a\\\nsm { nop } }', 'asm'),
            ('', '%: pragma pack(1)\nvoid f() {}', 'pragma pack'),
            ('', '# /* comment\ncontinued */ pragma pack(1)\nvoid f() {}', 'pragma pack'),
            ('', 'void f() { __pragma(pack(1)) }', 'pragma operator'),
            ('', '_Pragma("pack(1)")\nvoid f() {}', 'pragma operator'),
        ):
            with self.subTest(addition=addition), self.assertRaisesRegex(gate.Review, reason):
                self.compare(definition + BODY, definition + addition)
        macros = gate.macro_definitions(b'#define DECL __declspec(dllexport)\n')
        with self.assertRaisesRegex(gate.Review, 'unresolved macro expansion'):
            self.compare(BODY, 'DECL ' + BODY, macros=macros)
        guarded = '#define MODE 0\n#if MODE\nvoid f() { ' + ASM + ' }\n#endif\n'
        with self.assertRaisesRegex(gate.Review, 'replacement of asm'):
            self.compare(guarded, guarded.replace('MODE 0', 'MODE 1'))
        local = '#define INSTRUCTION nop\nvoid f() { __asm { INSTRUCTION } }'
        with self.assertRaisesRegex(gate.Review, 'replacement of asm'):
            self.compare(local, local.replace('nop', 'inc eax'))

    def test_modified_header_macro_cannot_change_existing_asm_in_consumer(self):
        before = b'#define INSTRUCTION nop\n'
        final = b'#define INSTRUCTION inc eax\n'
        consumer = b'void f() { __asm { INSTRUCTION } }'
        with self.assertRaisesRegex(gate.Review, 'macro binding changed in defs.h for asm at f'):
            gate.compare({'defs.h': (before, final)}, root=self.root, oracle_root=self.root,
                         register=self.register, configurations=lambda _: {},
                         related_sources=lambda _: [(SOURCE, consumer)])

    def test_plain_alias_may_be_removed_when_nothing_else_defines_the_name(self):
        header = b'extern "C" __declspec(dllimport) void f(int);\n'
        rest = b'#include "defs.h"\n'
        def compare(before, final=rest, other=b''):
            return gate.compare({SOURCE: (before, final)}, macro_sources=gate.macro_definitions(other), root=self.root,
                                oracle_root=self.root, register=self.register, configurations=lambda _: {},
                                related_sources=lambda _: [('defs.h', header), (SOURCE, final)])
        compare(b'#define f f_other_version\n' + rest + b'#undef f\n')
        for before, final, other in ((b'#define f f_other\n' + rest, b'#define f f_third\n' + rest, b''),     # still an alias
                                     (b'#define f f_other\n' + rest, rest, b'#define f __asm\n'),             # defined elsewhere
                                     (b'#define f volatile\n' + rest, rest, b''),                             # hid a construct
                                     (b'#define dllimport\n#define __declspec(x)\n' + rest, rest, b'')):     # hid the attribute
            with self.subTest(before=before), self.assertRaises(gate.Review):
                compare(before, final, other)

    def test_a_new_file_may_define_an_unconditional_empty_macro(self):
        header = b'inline void f(int e) { ASSERT(e); }\n'
        def compare(before, final):
            return gate.compare({SOURCE: (before, final)}, macro_sources=gate.macro_definitions(b'#define ASSERT(e) __asm { int 3 }\n'),
                                root=self.root, oracle_root=self.root, register=self.register, configurations=lambda _: {},
                                related_sources=lambda _: [('defs.h', header), (SOURCE, final)])
        empty = b'#define ASSERT(e)\nint g;\n'
        compare(b'', empty)
        for before, final in ((b'int g;\n', empty),                                             # an existing file: its binding changes
                              (b'', b'#define ASSERT(e) (void)(e)\n'),                          # not empty
                              (b'', b'#ifdef X\n#define ASSERT(e)\n#endif\n')):                # conditional
            with self.subTest(final=final), self.assertRaisesRegex(gate.Review, 'macro binding changed'):
                compare(before, final)

    def test_an_unconditional_empty_macro_may_go_with_its_retired_file(self):
        header = b'inline void f(int e) { ASSERT(e); }\n'
        def compare(before, final=b'', retired=lambda _: True):
            return gate.compare({SOURCE: (before, final)}, macro_sources=gate.macro_definitions(b'#define ASSERT(e) __asm { int 3 }\n'),
                                root=self.root, oracle_root=self.root, register=self.register, configurations=lambda _: {},
                                related_sources=lambda _: [('defs.h', header)], retired=retired)
        empty = b'#define ASSERT(e)\t\t// release build\n#include "defs.h"\nint g;\n'
        compare(empty)
        asked = []
        for name, before, final, retired in (
                ('still built or included', empty, b'', lambda _: False),
                ('nobody can tell', empty, b'', None),
                ('the file remains and loses the macro', empty, b'#include "defs.h"\nint g;\n', lambda p: asked.append(p) or True),
                ('the file remains as a comment', empty, b'// gone\n', lambda p: asked.append(p) or True),
                ('the macro has a body', empty.replace(b'(e)', b'(e) (void)(e)', 1), b'', lambda _: True),
                ('the macro is conditional', b'#ifdef X\n' + empty + b'#endif\n', b'', lambda _: True),
                ('one of two definitions has a body', empty + b'#undef ASSERT\n#define ASSERT(e) __asm { int 3 }\n', b'', lambda _: True)):
            with self.subTest(name), self.assertRaisesRegex(gate.Review, 'macro binding changed'):
                compare(before, final, retired)
        self.assertEqual(asked, [])                     # the exemption is not even considered for a file that remains

    def test_existing_construct_in_a_new_config_requires_coverage(self):
        final = BODY.replace('{}', '{ ' + ASM + ' }')
        row = self.row(final, 'asm')
        self.write_rows([row])
        with self.assertRaisesRegex(gate.Review, 'does not cover affected image'):
            gate.compare({}, root=self.root, oracle_root=self.root, register=self.register,
                         configurations=lambda _: {}, reconfigured=True,
                         new_configurations=lambda: [(SOURCE, final.encode(), {'new|Release': None})])

    def test_external_packing_fragments_require_review_in_the_includer(self):
        (self.root / 'push.h').write_bytes(b'#pragma pack(push, 1)\n')
        (self.root / 'pop.h').write_bytes(b'#pragma pack(pop)\n')
        structures = 'struct P { char a; int b; };\n'
        packed = '#include "push.h"\n' + structures + '#include "pop.h"\n'
        context = list(gate.source_syntax([self.root]))
        self.assertEqual(self.compare(packed, packed + '/* formatting */\n', macros=context), {})
        with self.assertRaisesRegex(gate.Review, 'unresolved stateful include'):
            self.compare(structures, packed, macros=context)
        with self.assertRaisesRegex(gate.Review, 'removal of stateful include'):
            self.compare(packed, packed.replace('#include "pop.h"\n', ''), macros=context)

    def test_incomplete_lexical_scope_and_body_directives_refuse(self):
        with self.assertRaisesRegex(gate.Review, 'unterminated.*scope'):
            self.compare(BODY, 'void f() { __asm { nop }')
        with self.assertRaisesRegex(gate.Review, 'unterminated literal'):
            self.compare(BODY, 'void f() { const char *s = "asm; }')
        with self.assertRaisesRegex(gate.Review, 'scoped TU patch'):
            self.compare(BODY, BODY, bodies=['{\n#define X 1\n}'])
        gate.require_body('{\n#if ENABLE\nreturn;\n#endif\n}')

    def test_split_edits_are_compared_once_after_final_replay(self):
        source = self.root / SOURCE
        source.parent.mkdir(parents=True)
        before = 'void f() {\nvolatile int x;\nint a;\n}\n'
        source.write_bytes(before.encode())
        patch_path = self.root / 'candidate.json'
        identity = gate.sha(source.read_bytes())
        edits = [{'file': SOURCE, 'base_sha256': identity, 'old': old, 'new': new}
                 for old, new in [('volatile int x;', '__'), ('int a;', 'asm { nop }'), ('__\nasm', '__asm')]]
        patch_path.write_text(json.dumps({'edits': edits}), encoding='ascii')
        tu = {'source': SOURCE}
        scope = {'kind': 'tu', 'tus': [tu]}

        def verify(changes, root, bodies, reconfigured):
            self.assertEqual(list(changes), [SOURCE])
            old, final = changes[SOURCE]
            self.assertIn(b'volatile', old)
            self.assertIn(b'__asm { nop }', final)
            self.compare(old.decode(), final.decode())

        with patch.object(A, 'private_files_many', return_value={SOURCE}), patch.object(A, 'core_source_syntax', verify):
            with self.assertRaisesRegex(gate.Review, 'replacement of asm'):
                search.prepare_candidate(self.root, {}, scope, patch_path, True)

    def test_migrated_records_bind_one_optimize_island_and_seven_asm_blocks(self):
        records = gate.load_register(A.ROOT / gate.REGISTER)
        self.assertEqual(sorted(c.kind for _, c in records), ['asm'] * 7 + ['declspec', 'optimize-island'] + ['optimize-unit'] * 2)
        for (_, item), row in records.items():
            with self.subTest(owner=item.owner, path=row['path']):
                before = (A.ROOT / row['path']).read_bytes().decode('latin-1')
                items = gate.inspect(gate.preprocess(before), set())
                self.assertEqual(items[item], 1)
                images = dict.fromkeys(row['images'])
                if item.kind == 'optimize-unit':
                    images = shipped_images(row['path'])
                elif item.kind == 'declspec':
                    images = {m: A.suites.input_path(A.suites.manifest('engine')['modules'][m]['image']) for m in row['images']}
                gate.check_record(item, row, images, items[item], A.ROOT, A.suites.oracle_root())


def shipped_images(source):
    man = A.suites.manifest('engine')
    [tu] = [t for t in man['translation_units'] if t['source'] == source]
    out = {}
    for m in tu['modules']:
        out[m] = gate.NativeImage(A.suites.input_path(man['modules'][m]['image']))
        out[m].cflags = tu.get('cflags', {}).get(m, man['modules'][m]['cflags'])
    return out


class UnitOptimization(SyntaxFixture):
    """A setting for a whole source file needs evidence that the shipped programs confirm."""
    LOCAL = 'src/engine/networking/LocalDriver.cpp'
    OFF, ON = '#pragma optimize("", off)\n', '#pragma optimize("", on)\n'

    def setUp(self):
        super().setUp()
        self.text = (A.ROOT / self.LOCAL).read_bytes().decode('latin-1')
        self.images = shipped_images(self.LOCAL)
        rows = json.loads((A.ROOT / gate.REGISTER).read_text(encoding='utf-8'))['records']
        [self.record] = [r for r in rows if r['path'] == self.LOCAL]

    def check(self, before, final, record=None, source=None, images=None):
        self.write_rows([record or self.record])
        source = source or self.LOCAL
        return gate.compare({source: (before.encode('latin-1'), final.encode('latin-1'))}, root=A.ROOT,
                            oracle_root=A.suites.oracle_root(), register=self.register,
                            configurations=lambda _: self.images if images is None else images)

    def altered(self, change):
        record = json.loads(json.dumps(self.record))
        change(record, record['witness']['native']['Client.exe'])
        return record

    def refuse(self, reason, change, final=None, images=None):
        with self.assertRaisesRegex(gate.Review, reason):
            self.check(self.text.replace(self.OFF, '').replace(self.ON, ''), final or self.text, self.altered(change), images=images)

    def test_proven_unit_is_accepted_and_its_functions_stay_editable(self):
        plain = self.text.replace(self.OFF, '').replace(self.ON, '')
        self.assertTrue(self.check(plain, self.text)[self.LOCAL]['introduced'])
        self.assertEqual(self.check(self.text, self.text.replace('m_DriverFlags = 0;', 'm_DriverFlags = 1;')), {})

    def test_unit_without_record_or_in_another_file_is_refused(self):
        plain = self.text.replace(self.OFF, '').replace(self.ON, '')
        with self.assertRaisesRegex(gate.Review, 'optimize-unit at <file> requires scoped evidence'):
            self.check(plain, self.text, source='src/engine/networking/NetMgr.cpp')
        code = 'void a() {}\nvoid b() {}\nvoid c() {}\n'
        with self.assertRaisesRegex(gate.Review, 'requires scoped evidence'):
            self.check(code, self.OFF + code + self.ON)

    def test_setting_added_only_to_match_is_refused_by_the_shipped_code(self):
        # The addresses belong to functions of NetMgr.cpp, which the original compiler optimized.
        rows = [l.split('\t') for l in (A.ROOT / 'recon/state/Client.exe.tsv').read_text(encoding='utf-8').splitlines()]
        rvas = list(dict.fromkeys(r[2] for r in rows if r[-1].endswith('/NetMgr.cpp') and r[2].startswith('0x')))
        def forge(record, native):
            native['functions'] = dict(zip(native['functions'], rvas))
        self.refuse('was compiled with optimization', forge)

    def test_one_optimized_function_refuses_the_unit(self):
        def forge(record, native):
            native['functions']['CLocalDriver::Init'] = next(iter(native['control'].values()))
        self.refuse('CLocalDriver::Init at .* was compiled with optimization', forge)

    def test_evidence_must_name_every_function(self):
        self.refuse('covers other functions than the setting', lambda r, n: n['functions'].pop('CLocalDriver::Init'))
        self.refuse('without its own code needs a reason', lambda r, n: n['expanded'].update({'CBaseDriver::CBaseDriver': ''}))
        more = self.text.replace(self.ON, 'void added() {}\n' + self.ON)
        with self.assertRaisesRegex(gate.Review, 'optimize-unit at <file> requires scoped evidence'):
            self.check(self.text, more)

    def test_controls_must_be_optimized_code(self):
        self.refuse('is no control', lambda r, n: n['control'].update(x='0x35570'))
        self.refuse('three of other files', lambda r, n: n.update(control={}))

    def test_programs_and_compiler_flags_are_part_of_the_approval(self):
        self.refuse('for other compiler flags', lambda r, n: n.update(cflags='/nologo /Od'))
        self.refuse('differs from the one in the evidence', lambda r, n: n.update(image_sha256='0' * 64))
        self.refuse('exactly the programs', lambda r, n: None, images={'Client.exe': self.images['Client.exe']})
        self.refuse('does not cover affected image', lambda r, n: None, images={**self.images, 'other.exe': None})

    def test_setting_that_covers_only_a_part_stays_unresolved(self):
        moved = self.text.replace(self.ON, '').replace('DRESULT CLocalDriver::Init()', self.ON + 'DRESULT CLocalDriver::Init()')
        with self.assertRaisesRegex(gate.Review, 'unresolved optimization island scope'):
            self.check(self.text, moved)

    def test_other_flags_and_nested_settings_need_their_own_record(self):
        for final in (self.text.replace(self.OFF, self.OFF + '#pragma optimize("asy", on)\n'),
                      self.text.replace(self.OFF, self.OFF + '#pragma optimize("g", on)\n')):
            with self.assertRaisesRegex(gate.Review, 'requires scoped evidence'):
                self.check(self.text, final)
        with self.assertRaises(gate.Review):
            self.check(self.text, self.text.replace('DRESULT CLocalDriver::Init()', self.ON + self.OFF + 'DRESULT CLocalDriver::Init()'))

    def test_frame_pointers_cannot_prove_a_setting_that_omits_them(self):
        final = self.text.replace(self.OFF, self.OFF + '#pragma optimize("asy", on)\n')
        [item] = [i for i in gate.inspect(gate.preprocess(final), set()) if i.kind == 'optimize-unit']
        def bind(record, native):
            record.update(construct=json.loads(item.construct), range_sha256=item.range_sha256)
        self.refuse('cannot prove', bind, final)

    def test_ancestry_needs_the_setting_in_the_related_source(self):
        other = 'src/engine/networking/NetMgr.cpp'

        def forge(record, native):
            record['witness'].update(kind='ancestry', artifact={'root': 'repo', 'path': other, 'sha256': gate.sha((A.ROOT / other).read_bytes())})
        self.refuse('related source does not have', forge)

    def test_header_cannot_carry_a_setting_for_its_users(self):
        with self.assertRaisesRegex(gate.Review, 'not to a header'):
            record = self.altered(lambda r, n: r.update(path='src/engine/networking/local.h'))
            self.check('', self.text, record, source='src/engine/networking/local.h')


class PackageImportTests(unittest.TestCase):
    def test_agentlib_imports_as_package_member(self):
        # measure.py imports agent.agentlib with only scripts/ on sys.path.
        import subprocess, sys as _sys
        scripts = Path(__file__).resolve().parents[1]
        code = 'import sys; sys.path.insert(0, %r); from agent import agentlib' % str(scripts)
        r = subprocess.run([_sys.executable, '-I', '-c', code], capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stderr)


if __name__ == '__main__':
    unittest.main()

