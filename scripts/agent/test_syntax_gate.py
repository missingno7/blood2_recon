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


class SyntaxControls(unittest.TestCase):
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
        with self.assertRaisesRegex(gate.Review, 'unresolved optimization island scope'):
            self.compare(final, final.replace('void f() {}', 'void f() {} void g() {}'))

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
        self.assertEqual(sorted(c.kind for _, c in records), ['asm'] * 7 + ['optimize-island'])
        for (_, item), row in records.items():
            with self.subTest(owner=item.owner, path=row['path']):
                before = (A.ROOT / row['path']).read_bytes().decode('latin-1')
                items = gate.inspect(gate.preprocess(before), set())
                self.assertEqual(items[item], 1)
                gate.check_record(item, row, dict.fromkeys(row['images']), items[item], A.ROOT, A.suites.oracle_root())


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

