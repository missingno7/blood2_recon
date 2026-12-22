"""An include change is accepted only when the compiler shows that no unchanged line expands differently."""
import json, os, sys, tempfile, unittest
from pathlib import Path
from unittest.mock import patch

sys.path[:0] = [os.path.dirname(os.path.abspath(__file__)), os.path.dirname(os.path.dirname(os.path.abspath(__file__)))]
import agentlib as A, expansion as E, suites, syntax_gate as G

UNIT = 'src/engine/core/unit.cpp'
SAFE = '#ifndef CHECK\n#define CHECK(x)\n#endif\n'
BODY = 'void f(int a)\n{\n\tCHECK(a);\n\ta++;\n}\n'


class LineTests(unittest.TestCase):
    def test_markers_repeated_inclusion_and_indented_markers(self):
        text = '#line 1 "a.cpp"\nint x;\n\n#line 1 "h.h"\nint h;\n#line 3 "a.cpp"\n\t\t#line 7 "a.cpp"\n  y  (  1 );\n#line 1 "h.h"\nint h2;\n'
        with tempfile.TemporaryDirectory() as d:
            self.assertEqual(E.lines_of(text, Path(d) / 'a.cpp', d), {1: ['int x;'], 7: ['y ( 1 );']})
            self.assertEqual(E.lines_of(text, Path(d) / 'h.h', d), {1: ['int h;', 'int h2;']})

    def test_moved_equal_lines_and_differences(self):
        before, after = 'a\nCHECK(1);\n', 'new\na\nCHECK(1);\n'
        self.assertEqual(E.difference(before, after, {1: ['a']}, {1: ['new'], 2: ['a']}, {'CHECK'}), '')
        self.assertIn('line 3', E.difference(before, after, {1: ['a']}, {2: ['a'], 3: ['__asm nop']}, {'CHECK'}))
        self.assertIn('changed line uses CHECK', E.difference('a\n', 'a\nCHECK(2);\n', {}, {}, {'CHECK'}))


@unittest.skipUnless(sys.platform == 'win32', 'historical compilers run on Windows')
class CompilerTests(unittest.TestCase):
    def compare(self, header, head='#include "extra.h"\n', body=BODY, defines=None):
        """Verdict of the measurement when UNIT gains HEAD, whose header holds HEADER."""
        man = suites.manifest('engine')
        cfg = json.loads(json.dumps({'modules': {'Client.exe': man['modules']['Client.exe']}, 'include_dirs': ['src/engine/core'], 'libraries': {},
                                     'translation_units': [{'source': UNIT, 'modules': ['Client.exe'], 'functions': {},
                                                            'defines': {'Client.exe': defines or []}}]}))
        with tempfile.TemporaryDirectory() as d, patch.object(suites, 'SUITES', ('engine',)), \
                patch.object(suites, 'manifest', lambda suite, root=None: cfg):
            base, root = Path(d) / 'base', Path(d) / 'root'
            before, after = (SAFE + body).encode(), (head + SAFE + body).encode()
            for tree, data in ((base, before), (root, after)):
                (tree / UNIT).parent.mkdir(parents=True)
                (tree / UNIT).write_bytes(data)
                (tree / 'src/engine/core/extra.h').write_bytes(header.encode())
            return E.proof(UNIT, before, after, {'CHECK', '__asm'}, base, root, {('engine', A.tu_key(cfg['translation_units'][0]))})

    def test_unrelated_header_is_proven_harmless(self):
        self.assertEqual(self.compare('struct S;\n#define OTHER 1\n'), '')

    def test_rebound_macro_is_refused(self):
        self.assertIn('expands to', self.compare('#define CHECK(x) __asm { nop }\n'))

    def test_guard_that_hides_the_definition_is_refused(self):
        self.assertIn('expands to', self.compare('#define CHECK\n'))

    def test_changed_arm_is_refused(self):
        self.assertIn('expands to', self.compare('#define WIDE\n', body='#ifdef WIDE\nint wide;\n#endif\n' + BODY))

    def test_a_new_use_on_a_changed_line_is_refused(self):
        self.assertIn('changed line', self.compare('int s;\n', head='#include "extra.h"\n#define LATE CHECK(1)\n'))

    def test_a_unit_that_does_not_preprocess_is_refused(self):
        self.assertIn('failed', self.compare('#error stop\n'))


@unittest.skipUnless(sys.platform == 'win32', 'historical compilers run on Windows')
class OrdinaryCodeTests(unittest.TestCase):
    """A macro that is special in some other header needs no evidence where it expands to ordinary code."""
    def verdict(self, header, body=BODY, consumers=True):
        man = suites.manifest('engine')
        cfg = {'modules': {'Client.exe': man['modules']['Client.exe']}, 'include_dirs': ['src/engine/core'], 'libraries': {},
               'translation_units': [{'source': UNIT, 'modules': ['Client.exe'], 'functions': {}}]}
        text = ('#include "extra.h"\n' + body).encode()
        with tempfile.TemporaryDirectory() as d, patch.object(suites, 'SUITES', ('engine',)), \
                patch.object(suites, 'manifest', lambda suite, root=None: cfg):
            (Path(d) / UNIT).parent.mkdir(parents=True)
            (Path(d) / UNIT).write_bytes(text)
            (Path(d) / 'src/engine/core/extra.h').write_bytes(header.encode())
            return E.ordinary(UNIT, text, {'CHECK'}, G.SPECIAL, d, {('engine', A.tu_key(cfg['translation_units'][0]))} if consumers else set())

    def test_release_assertion_is_ordinary(self):
        self.assertEqual(self.verdict(SAFE), '')
        self.assertEqual(self.verdict('#define CHECK(x) if(!(x)) f(0)\n'), '')

    def test_special_expansion_is_refused(self):
        for header in ('#define CHECK(x) __asm { nop }\n', '#define CHECK(x) volatile int y\n', '#define RAW __asm\n#define CHECK(x) RAW { nop }\n'):
            self.assertIn('expands to', self.verdict(header))

    def test_a_call_over_several_lines_is_read_to_its_end(self):
        self.assertIn('expands to', self.verdict('#define CHECK(x) x\n', body='void f()\n{\n\tCHECK(\n\t__asm { nop }\n\t);\n}\n'))

    def test_what_cannot_be_measured_is_refused(self):
        self.assertTrue(self.verdict('#error stop\n'))
        self.assertTrue(self.verdict(SAFE, consumers=False))


@unittest.skipUnless(sys.platform == 'win32', 'historical compilers run on Windows')
class AbsentCodeTests(unittest.TestCase):
    """A header that a program starts to include brings no declspec along when nothing there calls the macro that holds it."""
    HEADER = '#define SETUP() extern "C" __declspec(dllexport) int Version();\nstruct S { int a; };\n'

    def verdict(self, header=HEADER, body='int g;\n', modules=('Client.exe',), consumers=True, data=None):
        man = suites.manifest('engine')
        cfg = {'modules': {'Client.exe': man['modules']['Client.exe']}, 'include_dirs': ['src/engine/core'], 'libraries': {},
               'translation_units': [{'source': UNIT, 'modules': ['Client.exe'], 'functions': {}}]}
        rel = 'src/engine/core/extra.h'
        with tempfile.TemporaryDirectory() as d, patch.object(suites, 'SUITES', ('engine',)), \
                patch.object(suites, 'manifest', lambda suite, root=None: cfg):
            (Path(d) / UNIT).parent.mkdir(parents=True)
            (Path(d) / UNIT).write_bytes(('#include "extra.h"\n' + body).encode())
            (Path(d) / rel).write_bytes(header.encode())
            return E.absent(rel, header.encode() if data is None else data, '__declspec', d,
                            {('engine', A.tu_key(cfg['translation_units'][0]))} if consumers else set(), modules)

    def test_uncalled_macro_is_absent(self):
        self.assertEqual(self.verdict(), '')

    def test_a_condition_that_hides_the_header_is_absent(self):
        self.assertEqual(self.verdict(header='#ifdef NEVER\n__declspec(dllexport) int g_x;\n#endif\n'), '')

    def test_a_call_or_a_plain_declaration_is_found(self):
        self.assertIn('contains __declspec', self.verdict(body='SETUP()\n'))
        self.assertIn('contains __declspec', self.verdict(header='__declspec(dllexport) int g_x;\n'))
        self.assertIn('contains __declspec', self.verdict(body='#define E __declspec(dllexport)\nE int g_y;\n'))

    def test_what_cannot_be_measured_is_refused(self):
        self.assertTrue(self.verdict(header='#error stop\n'))
        self.assertTrue(self.verdict(consumers=False))
        self.assertTrue(self.verdict(modules=('Client.exe', 'Server.dll')))
        self.assertTrue(self.verdict(data=b'other text'))


class GateTests(unittest.TestCase):
    def test_declspec_of_a_newly_included_header_needs_evidence_unless_it_is_absent(self):
        text = b'#define SETUP() __declspec(dllexport) int Version();\n'
        run = lambda measure: G.compare({}, root=A.ROOT, oracle_root=A.ROOT, register=A.ROOT / G.REGISTER, configurations=lambda _: {},
                                        reconfigured=True, new_configurations=lambda: [('src/h.h', text, {'new': None})], absent_code=measure)
        with self.assertRaisesRegex(G.Review, 'new configuration use of declspec'):
            run(None)
        with self.assertRaisesRegex(G.Review, 'new: a.cpp contains __declspec'):
            run(lambda *_: 'new: a.cpp contains __declspec')
        run(lambda *_: '')

    def test_without_a_measurement_the_change_needs_review(self):
        text = b'#define CHECK(x) __asm { nop }\nvoid f() { CHECK(1); }\n'
        run = lambda proof: G.compare({'src/a.cpp': (text, b'#include "x.h"\n' + text)}, root=A.ROOT, oracle_root=A.ROOT,
                                      register=A.ROOT / G.REGISTER, configurations=lambda _: {}, binding_proof=proof)
        with self.assertRaisesRegex(G.Review, 'no candidate tree to measure'):
            run(None)
        with self.assertRaisesRegex(G.Review, 'line 9 differs'):
            run(lambda *_: 'line 9 differs')

    def test_new_macro_call_needs_evidence_unless_it_was_measured(self):
        text = b'void f() { CHECK(1); }\n'
        macros = [*G.macro_definitions(b'#define CHECK(x) __asm { nop }\n')]
        run = lambda measure: G.compare({'src/a.cpp': (b'void f() {}\n', text)}, root=A.ROOT, oracle_root=A.ROOT, macro_sources=macros,
                                        register=A.ROOT / G.REGISTER, configurations=lambda _: {}, ordinary_code=measure)
        with self.assertRaisesRegex(G.Review, 'unresolved macro expansion'):
            run(None)
        with self.assertRaisesRegex(G.Review, 'line 1 expands to __asm'):
            run(lambda *_: 'line 1 expands to __asm')
        self.assertTrue(run(lambda *_: ''))

    def test_a_macro_bound_in_an_existing_file_needs_evidence_unless_its_uses_were_measured(self):
        header = b'#define REMOVE(n) ASSERT(n)\n'
        final = b'#define ASSERT(e)\nint g;\n'
        macros = [*G.macro_definitions(b'#define ASSERT(e) __asm { int 3 }\n')]
        run = lambda measure: G.compare({'src/a.cpp': (b'int g;\n', final)}, root=A.ROOT, oracle_root=A.ROOT, macro_sources=macros,
                                        register=A.ROOT / G.REGISTER, configurations=lambda _: {}, rebound_code=measure,
                                        related_sources=lambda _: [('src/defs.h', header), ('src/a.cpp', final)])
        with self.assertRaisesRegex(G.Review, 'no candidate tree to measure'):
            run(None)
        with self.assertRaisesRegex(G.Review, 'line 1 expands to __asm'):
            run(lambda *_: 'line 1 expands to __asm')
        calls = []
        run(lambda *args: calls.append(args) or '')
        self.assertTrue(calls)
        self.assertEqual({(origin, path) for origin, path, _, _ in calls}, {('src/a.cpp', 'src/defs.h')})


if __name__ == '__main__':
    unittest.main()
