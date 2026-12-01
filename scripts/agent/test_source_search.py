"""Deterministic source diagnostics. Unit tests use no historical compiler calls."""
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import agentlib as A
import source_forms as F
import source_search as S


class HunkTests(unittest.TestCase):
    def test_round_trip_preserves_mixed_terminators_and_last_line(self):
        base = b'a\r\nb\nc\rd'
        candidate = b'a\r\nreplacement\nc\rx\r\nd'
        self.assertEqual(S.assemble(base, S.changes(base, candidate)), candidate)

    def test_shared_edit_and_insert_conflict(self):
        first = S.Hunk(1, 2, b'x\n')
        self.assertFalse(S.overlaps(first, first))
        self.assertFalse(S.overlaps(first, S.Hunk(2, 3, b'z\n')))
        self.assertTrue(S.overlaps(first, S.Hunk(2, 2, b'y\n')))
        with self.assertRaisesRegex(ValueError, 'Overlapping'):
            S.assemble(b'a\nb\nc\n', [first, S.Hunk(2, 2, b'y\n')])

    def test_split_declaration_and_split_braces_detected(self):
        base = b'{\nkeep();\nuse(old);\nmore();\nfinish();\n}\n'
        candidate = b'{\nunsigned int newer = 0;\nkeep();\nuse(newer);\nif (ready) {\nmore();\n}\nfinish();\n}\n'
        hunks = S.changes(base, candidate)
        self.assertEqual(len(hunks), 3)
        conflicts, requires = S.relations(base, hunks, [range(3)], ['f'] * 3)
        self.assertEqual(conflicts, set())
        self.assertEqual(requires[1], [(0, 2)])
        self.assertEqual(requires[2], [(1,)])
        self.assertEqual(S._closure([1], requires, conflicts), (0, 1, 2))
        self.assertEqual(S._closure([0], requires, conflicts), (0,))

    def test_alternate_prerequisites_are_independent(self):
        requires = {0: [(1,), (2,)], 1: [()], 2: [()], 3: [()]}
        self.assertEqual(S._closure([0, 3], requires, {(1, 3)}), (0, 2, 3))
        self.assertIsNone(S._closure([0, 3], requires, {(1, 3), (2, 3)}))


class ReceiptTests(unittest.TestCase):
    def test_patch_requires_exact_baseline_and_one_file(self):
        base = b'a\r\nb\n'
        edit = {'file': 'tu.cpp', 'base_sha256': A.sha(base), 'old': 'a\r\n', 'new': 'x\r\n'}
        self.assertEqual(S._patch({'edits': [edit]}, 'tu.cpp', base), b'x\r\nb\n')
        with self.assertRaisesRegex(ValueError, 'different baseline'):
            S._patch({'edits': [edit]}, 'tu.cpp', base + b'c\n')
        with self.assertRaisesRegex(ValueError, 'source-only'):
            S._patch({'edits': [edit, edit | {'file': 'extra.h'}]}, 'tu.cpp', base)

    def test_mixed_receipt_build_baselines_are_refused(self):
        base = b'a\nb\n'
        with tempfile.TemporaryDirectory() as temp, patch.object(A, 'EXPERIMENTS', Path(temp)):
            directory = Path(temp)
            (directory / 'patches').mkdir()
            refs = []
            for value in ('x', 'y'):
                edit = {'file': 'tu.cpp', 'base_sha256': A.sha(base), 'old': 'a\n', 'new': value + '\n'}
                data = A.json_bytes({'edits': [edit]})
                key = A.sha(data)
                (directory / 'patches' / (key + '.json')).write_bytes(data)
                receipt = directory / (value + '.json')
                receipt.write_text(json.dumps({'kind': 'region-search', 'scope': 'tu.cpp', 'baseline': value,
                                               'source_identity': {'tu.cpp': A.sha(base)},
                                               'summaries': [{'candidate_sha256': key, 'variant': value,
                                                              'feedback': {'strict_safe_exploratory': True}}]}))
                refs.append(str(receipt) + '#' + value)
            with self.assertRaisesRegex(ValueError, 'different build baseline'):
                S.read_candidates(refs, 'tu.cpp', 'tu.cpp', base)


def result(key, distances, gains=None, safe=True, stage='single'):
    return {'sha256': key, 'strict_safe_local': safe, 'trials': [{'stage': stage, 'hunks': []}], 'complete': True,
            'cross_image_disagreements': [], 'images': {m: {'strict_gains': gains or [], 'strict_losses': [] if safe else ['lost'],
                                                          'differing_bytes': n, 'mismatch_islands': n, 'absolute_size_delta': 0}
                                                      for m, n in zip(('Client.exe', 'Server.dll'), distances)}}


class SearchTests(unittest.TestCase):
    def test_frontier_keeps_both_image_tradeoffs_and_removes_unsafe(self):
        rows = [result('a', (4, 5)), result('b', (3, 5)), result('c', (4, 4)),
                result('d', (1, 1), safe=False), result('e', (4, 4))]
        self.assertEqual([r['sha256'] for r in S.frontier(rows)], ['b', 'c'])

    def test_pairs_before_beam_honors_budget_and_logs_identical_sources(self):
        class FakeProbe:
            base = b'first\nline2\nsecond\nline4\nthird\n'
            rel = 'tu.cpp'
            modules = ['Client.exe', 'Server.dll']
            budget = 16

            def __init__(self):
                self.seen = {}
                self.compiles = 0
                self.trials = []

            def measure(self, source, label, stage, members=()):
                self.trials.append((source, stage))
                key = A.sha(source)
                if key not in self.seen:
                    if self.compiles + len(self.modules) > self.budget:
                        return None
                    self.compiles += len(self.modules)
                    self.seen[key] = result(key, (10-len(members), 10-len(members)), stage=stage)
                    self.seen[key]['trials'][0]['hunks'] = list(members)
                return self.seen[key]

        probe = FakeProbe()
        first = probe.base.replace(b'first', b'a').replace(b'second', b'b')
        second = probe.base.replace(b'third', b'c')
        detail = S.combine(probe, [(['first.cpp'], first), (['second.cpp'], second)], [], 2, 3)
        self.assertEqual((detail['pair_tests'], detail['beam_tests']), (2, 1))
        self.assertEqual(probe.compiles, 16)
        best, = S.frontier(probe.seen.values())
        self.assertEqual(best['trials'][0]['stage'], 'beam')
        self.assertEqual(len(probe.trials) - len(probe.seen), 1)

    def test_identical_source_is_measured_once_even_after_compile_error(self):
        build = {'rc': 1, 'cache': {'misses': 2, 'hits': 0}, 'objects': {}, 'status': {}, 'log': 'compile failed'}
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            probe = S.Probe.__new__(S.Probe)
            probe.root, probe.rel, probe.obj = root, 'tu.cpp', 'tu.obj'
            probe.base, probe.budget = b'a\n', 2
            probe.modules = ['Client.exe', 'Server.dll']
            probe.module_suite = dict.fromkeys(probe.modules, 'engine')
            probe.seen, probe.base_status = {}, None
            probe.compiles = probe.cache_hits = probe.reuses = 0
            with patch.multiple(A, ROOT=root, AGENT=root/'build'/'agent'), patch.object(A, 'ensure_consistent'), \
                    patch.object(S.S, 'build', return_value=build) as compiled:
                first = probe.measure(b'b\n', 'first', 'single')
                self.assertIs(probe.measure(b'b\n', 'same', 'retained'), first)
                self.assertIsNone(probe.measure(b'c\n', 'different', 'pair'))
                compiled.assert_called_once()
            self.assertEqual((probe.compiles, probe.reuses), (2, 1))
            self.assertEqual(list(first['images']), probe.modules)
            self.assertEqual((root / first['source']).read_bytes(), b'b\n')
            self.assertTrue(first['trials'][1]['source_cache_hit'])


class FormTests(unittest.TestCase):
    def forms(self, body, family, prefix=b'', suffix=b'', **opts):
        src = prefix + body + suffix
        return [s for _, s in F.variants(src, (len(prefix), len(prefix)+len(body)), family, 16, **opts)]

    def test_real_regalloc_forms_are_type_preserving_and_body_local(self):
        body = b'{\r\n  int x = 1;\r\n  int y = 2;\r\n  int z;\r\n  z = x + y;\r\n  return z;\r\n}'
        options = self.forms(body, 'regalloc', prefix=b'// before\r\n', suffix=b'\r\n// after', line=6)
        self.assertEqual(len(options), 2)
        self.assertTrue(any(b'z = y + x;' in s for s in options))
        self.assertTrue(any(b'int oursScalarValue = x + y;' in s and b'/* OURS:' in s for s in options))
        self.assertTrue(all(s.startswith(b'// before\r\n') and s.endswith(b'\r\n// after') for s in options))

    def test_no_extra_fp_store_or_compound_operand_swap(self):
        body = b'{\n  float x = 1.0f;\n  float y = Convert();\n  if (x < y) return x;\n  x = x + y;\n  return x;\n}'
        options = self.forms(body, 'x87')
        self.assertEqual(options, [body.replace(b'x < y', b'y > x')])
        self.assertEqual(self.forms(body, 'regalloc'), [])

    def test_shadow_and_overloaded_expressions_declined(self):
        body = b'{\n  int x = 1;\n  int y = 2;\n  {\n    Fancy z, x = Read();\n    if (x < y) return 1;\n  }\n  return 0;\n}'
        self.assertTrue(all(b'if (x < y)' in s for s in self.forms(body, 'regalloc')))
        self.assertFalse(self.forms(b'{\n#ifdef A\n  int x;\n#endif\n  return 0;\n}', 'stack'))

    def test_control_and_inlining_safe_subsets(self):
        body = b'{\n  int i = 1;\n  int a[2];\n  for (; Ready(); ) { continue; }\n  for (; i < 2; ) { continue; }\n  if (Ready) { return 0; } else { return a[i]; }\n}'
        options = self.forms(body, 'control')
        self.assertTrue(any(b'while (i < 2) { continue; }' in s for s in options))
        self.assertTrue(any(b'return *(a + i);' in s for s in options))
        self.assertTrue(any(b'{ if (Ready) { return 0; }  { return a[i]; } }' in s for s in options))
        prefix = b'static inline int Wrap(int v) { return v; }\nint Foo() '
        body = b'{\n  int i = 1;\n  return ::Wrap(i);\n}'
        self.assertEqual(self.forms(body, 'inlining', prefix), [prefix + body.replace(b'::Wrap(i)', b'i')])
        self.assertEqual(self.forms(body.replace(b'::Wrap', b'Wrap'), 'inlining', prefix), [])
        forwarding = b'static int Read(int v) { return v & 1; }\n' + prefix.replace(b'return v;', b'return ::Read(v);')
        self.assertEqual(self.forms(body, 'inlining', forwarding), [forwarding + body.replace(b'Wrap(i)', b'Read(i)')])
        self.assertEqual(self.forms(body, 'inlining', forwarding.replace(b'static int Read', b'static long Read')), [])
        conditional = b'#ifdef A\n' + prefix.replace(b'int Foo()', b'#endif\nint Foo()')
        self.assertEqual(self.forms(body, 'inlining', conditional), [])


if __name__ == '__main__':
    unittest.main()
