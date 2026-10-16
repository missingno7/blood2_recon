"""Focused tests of the compiler knowledge base (scripts/compiler_kb.py, recon/knowledge/compiler/).

  python scripts/test_compiler_kb.py [-v]

Checks the symptom extractor on synthetic instruction pairs, rule-file consistency with the miner, retrieval
behaviour that agents rely on, portable-reference hygiene/staleness, and (when a current baseline build exists)
that a strictly matching function produces no symptoms at all (relocation normalisation).
"""
import os, re, sys, unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, 'agent'))
import compiler_kb as KB
import deltaclass as D


class _Cap:                                    # the capstone fields deltaclass._mk reads
    def __init__(self, text):
        mn, _, ops = text.partition(' ')
        self.mnemonic, self.op_str, self.size = mn, ops.strip(), 2 + len(ops) // 4


def insns(*texts):
    out = []
    for k, t in enumerate(texts):
        callee = t.split()[1] if t.startswith('call ') and '[' not in t else None
        out.append(D._mk(_Cap(t), k * 4, lambda h, _i=None: False, callee))
    return out


def tags(a, b):
    return set(KB.symptoms(insns(*a), insns(*b))['tags'])


class Symptoms(unittest.TestCase):
    def test_identical(self):
        s = KB.symptoms(insns('mov eax, dword ptr [ecx + 8]', 'ret'), insns('mov eax, dword ptr [ecx + 8]', 'ret'))
        self.assertTrue(s.get('identical'))
        self.assertEqual(s['tags'], [])

    def test_regalloc(self):
        t = tags(['mov eax, dword ptr [ecx + 8]', 'add eax, 1', 'ret'], ['mov edx, dword ptr [ecx + 8]', 'add edx, 1', 'ret'])
        self.assertIn('regalloc_only', t)

    def test_store_reorder(self):
        t = tags(['mov dword ptr [esi + 4], eax', 'mov dword ptr [esi + 8], ecx', 'ret'],
                 ['mov dword ptr [esi + 8], ecx', 'mov dword ptr [esi + 4], eax', 'ret'])
        self.assertTrue({'reorder_only', 'store_reorder'} <= t)

    def test_x87_operand_order(self):
        t = tags(['fld dword ptr [eax]', 'fmul dword ptr [ecx]', 'ret'], ['fld dword ptr [ecx]', 'fmul dword ptr [eax]', 'ret'])
        self.assertIn('x87_operand_order', t)

    def test_mirrored_compare_is_not_semantic(self):
        t = tags(['cmp ecx, edi', 'je 0x10', 'ret'], ['cmp edi, ecx', 'je 0x10', 'ret'])
        self.assertIn('condition_mirrored', t)
        self.assertNotIn('condition_differs', t)

    def test_condition_change_is_semantic(self):
        t = tags(['cmp eax, 5', 'jl 0x10', 'ret'], ['cmp eax, 5', 'jle 0x10', 'ret'])
        self.assertIn('condition_differs', t)

    def test_immediate_change(self):
        t = tags(['mov eax, 0x10', 'ret'], ['mov eax, 0x11', 'ret'])
        self.assertIn('immediate_differs', t)

    def test_reload_counts(self):
        t = tags(['mov eax, dword ptr [esi + 8]', 'mov ecx, dword ptr [eax]', 'mov eax, dword ptr [esi + 8]',
                  'mov edx, dword ptr [eax + 4]', 'ret'],
                 ['mov eax, dword ptr [esi + 8]', 'mov ecx, dword ptr [eax]', 'mov edx, dword ptr [eax + 4]', 'ret'])
        self.assertIn('native_more_loads', t)

    def test_and_zero_is_a_store(self):
        self.assertEqual(KB._nonstack_reads(insns('and dword ptr [edi + 0xc], 0')[0]), 0)
        self.assertEqual(KB._nonstack_reads(insns('add dword ptr [edi + 0xc], 1')[0]), 1)

    def test_block_reorder(self):
        a = ['test eax, eax', 'je 0x20', 'mov ecx, 1', 'jmp 0x24', 'mov ecx, 2', 'ret']
        b = ['test eax, eax', 'jne 0x20', 'mov ecx, 2', 'jmp 0x24', 'mov ecx, 1', 'ret']
        self.assertIn('block_reorder', tags(a, b))


class Rules(unittest.TestCase):
    def test_lint(self):
        self.assertEqual(KB.lint(), [])

    def test_corpus_transforms_exist(self):
        import vc5mine
        for r in KB.load('vc5'):
            for t in r.get('evidence', {}).get('corpus_transforms', []):
                self.assertIn(t, vc5mine.TRANSFORMS, r['id'])

    def test_compilers_separate(self):
        self.assertTrue(all(r['id'].startswith('VC5-') for r in KB.load('vc5')))
        self.assertTrue(all(r['id'].startswith('ICL-') for r in KB.load('icl')))


@unittest.skipUnless(KB.corpus('vc5'), 'no corpus model (python scripts/vc5mine.py run && publish)')
class Retrieval(unittest.TestCase):
    def test_reload_points_to_direct_access(self):
        self.assertIn('VC5-LOC-01', KB.ranked_ids(['native_more_loads', 'size_differs'], 'O2', top=3))

    def test_semantic_controls(self):
        self.assertEqual(KB.ranked_ids(['condition_differs', 'size_differs'], 'O1', top=1), ['VC5-SEM-01'])
        self.assertEqual(KB.ranked_ids(['immediate_differs'], 'O2', top=1), ['VC5-SEM-01'])

    def test_context_for_tie_breaks(self):
        self.assertIn('VC5-CTX-01', KB.ranked_ids(['x87_operand_order'], 'O1', top=3))

    def test_branch_layout(self):
        self.assertEqual(KB.ranked_ids(['block_reorder'], 'O1', top=1), ['VC5-CTL-01'])

    def test_no_tags_no_hints(self):
        self.assertEqual(KB.ranked_ids([], 'O2'), [])

    def test_negative_rules_never_likely(self):
        likely, also, avoid = KB.rank(['x87_operand_order', 'regalloc_only'], 'O2')
        self.assertFalse([r for r in likely + also if r['scope'] == 'negative' or r['tier'] == 'FALSIFIED'])

    def test_inert_spellings_are_not_causes(self):
        post = KB.posterior(['regalloc_only'], 'O2')
        for t in ('not_to_eq0', 'if_to_ne0', 'postinc_to_preinc', 'index_to_ptr', 'rename_local'):
            self.assertNotIn(t, post)

    def test_icl_retrieval_is_separate(self):
        likely, also, _ = KB.rank(['block_reorder'], None, 'icl')
        self.assertTrue(all(r['id'].startswith('ICL-') for r in likely + also))


class Portable(unittest.TestCase):
    def test_no_project_identifiers(self):
        text = KB.portable_text()
        bad = re.findall(r'Client\.exe|Server\.dll|\b0x[0-9a-f]{5,}\b|\bShogo\b|\bCPacket\b|\bVEC_[A-Z]+|\bLithTech\b|memory:|recon/results', text)
        self.assertEqual(bad, [])

    def test_committed_reference_is_current(self):
        with open(KB.PORTABLE, encoding='utf-8') as f:
            self.assertEqual(f.read(), KB.portable_text(), 'run: python scripts/compiler_kb.py portable')


class RealObject(unittest.TestCase):
    def test_strict_function_has_no_symptoms(self):
        import agentlib as A
        import evidence as E
        A.configure('engine')
        try:
            base = E.baseline(build=False)
        except Exception:
            base = None
        if not base:
            self.skipTest('no current engine baseline build')
        for module in ('Server.dll', 'Client.exe'):
            image = A.suites.input_path(A.module_config(module)['image'])
            rows = [r for r in base['status'][module]['results'] if r['status'] in A.STRICT and r.get('size', 0) > 64
                    and base['objects'].get(module, {}).get(r['obj'])][:25]
            for r in rows:
                rva = int(r['rva'], 16) if isinstance(r['rva'], str) else r['rva']
                s = KB.symptoms_for(module, image, base['objects'][module][r['obj']], r['func'], rva)
                if s is not None:
                    self.assertEqual(s['tags'], [], '%s %s' % (module, r['func']))


if __name__ == '__main__':
    unittest.main()
