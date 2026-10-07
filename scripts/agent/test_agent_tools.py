"""Scratch-only self-test of current ordinary-source gate, locks, rollback, and historical clean builds."""
import json, os, shutil, sys, tempfile, time, unittest
from pathlib import Path
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agentlib as A
import scratch as S
import evidence as E
import search as SE
import promote as P
import transaction as T
import progress as G

PIN = None
FUNC = '?bm_BindModule@@YAHPADPAPAVCBindModuleType@@@Z'     # seeded engine_avp2 bindmgr.cpp, EXACT in both modules
FAST = '--fast' in sys.argv


def retry(f, *a, **k):
    """Another agent may be editing the canonical tree: retry when a run refuses for that reason."""
    for attempt in range(5):
        try:
            return f(*a, **k)
        except (RuntimeError, E.InputsChanged) as e:
            if 'Canonical inputs changed' not in str(e) or attempt == 4:
                raise
            time.sleep(5)


class Base(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = Path(tempfile.mkdtemp(prefix='agenttest-', dir=A.TMP.mkdir(parents=True, exist_ok=True) or A.TMP))
        cls._exp = A.EXPERIMENTS
        A.EXPERIMENTS = cls.tmp / 'experiments'           # history of test rounds never mixes with real history

    @classmethod
    def tearDownClass(cls):
        A.EXPERIMENTS = cls._exp
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def canonical_body(self, sym=FUNC):
        man = A.manifest()
        fn = A.resolve(sym, man=man)
        with S.tree(label='test') as root:
            rel, lo, hi = A.locate_body(root, man, fn['tu'], fn['symbol'])
            return (root / rel).read_bytes().decode('latin-1')[lo:hi]

    def write(self, name, text):
        p = self.tmp / name
        p.write_bytes(text.encode('latin-1'))
        return p


class SearchTests(Base):
    def test_canonical_body_exact_in_both_modules(self):
        p = self.write('canon.cpp', self.canonical_body())
        records, result = retry(SE.search, FUNC, [p], pin_rev=PIN, quiet=True)
        r = records[0]
        self.assertEqual(r['outcome'], 'observed', r)
        self.assertEqual(set(r['modules']), {'Server.dll', 'Client.exe'})
        for mod, m in r['modules'].items():
            self.assertEqual(m['status'], 'EXACT_MATCH', (mod, m))
            self.assertEqual(m['differing_bytes'], 0, (mod, m))
            self.assertEqual(m['peer_losses'], [], (mod, m))
        self.assertEqual(result['strict_in_all_modules'], ['canon'])
        hist = E.history(FUNC)
        self.assertEqual(len(hist), 1)
        self.assertTrue((A.EXPERIMENTS / 'bodies' / (r['candidate_sha256'] + '.cpp')).exists())

    def test_wrong_body_reports_regression(self):
        body = self.canonical_body()
        wrong = body.replace('return BIND_CANTFINDMODULE;', 'return BIND_CANTFINDMODULE + 7;')
        self.assertNotEqual(body, wrong)
        p = self.write('wrong.cpp', wrong)
        records, result = retry(SE.search, FUNC, [p], pin_rev=PIN, quiet=True,
                                meta={'family': 'test', 'prediction': 'regresses', 'falsifier': 'stays exact'})
        r = records[0]
        for mod, m in r['modules'].items():
            self.assertEqual(m['baseline_status'], 'EXACT_MATCH')
            self.assertNotIn(m['status'], A.STRICT, (mod, m))
            self.assertGreater(m['differing_bytes'], 0)
            self.assertIsNotNone(m['first_difference'])
        self.assertEqual(result['strict_in_all_modules'], [])
        self.assertEqual(r['family'], 'test')

    def test_productivity_ignores_novel_worse_and_peer_regressing_outputs(self):
        rows = [
            {'round': 1, 'new_effective_output': True, 'modules': {'Client.exe': {
                'status': 'UNPROVEN', 'baseline_status': 'UNPROVEN', 'strict': False,
                'differing_bytes': 10, 'first_difference': 4, 'peer_losses': []}}},
            {'round': 2, 'new_effective_output': True, 'modules': {'Client.exe': {
                'status': 'UNPROVEN', 'baseline_status': 'UNPROVEN', 'strict': False,
                'differing_bytes': 12, 'first_difference': 1, 'peer_losses': []}}},
            {'round': 3, 'new_effective_output': True, 'modules': {'Client.exe': {
                'status': 'UNPROVEN', 'baseline_status': 'UNPROVEN', 'strict': False,
                'differing_bytes': 2, 'first_difference': 8, 'peer_losses': ['peer.obj!f']}}},
            {'round': 4, 'new_effective_output': False, 'insight': 'new theory', 'modules': {'Client.exe': {
                'status': 'UNPROVEN', 'baseline_status': 'UNPROVEN', 'strict': False,
                'differing_bytes': 10, 'first_difference': 7, 'peer_losses': []}}},
        ]
        self.assertEqual(G.classify_rounds(rows), {1: True, 2: False, 3: False, 4: True})
        self.assertEqual(G.stagnant_tail(rows), 0)

    def test_patch_rules(self):
        man = A.manifest()
        fn = A.resolve(FUNC, man=man)
        with S.tree(label='test') as root:
            rel = A.tu_text_path(fn['tu'])
            text = (root / rel).read_text(encoding='latin-1')
            # shared header: refused by the private-header rule
            shared = next(f for f in sorted(A.include_closure(root, root / rel, A.tu_include_dirs(root, man, fn['tu'])))
                          if f.endswith('.h') and f not in A.private_files(root, man, fn['tu']))
            stext = (root / shared).read_text(encoding='latin-1')
            line = next(l for l in stext.splitlines() if l.strip())
            bad = {'tu': A.tu_key(fn['tu']), 'edits': [{'file': shared, 'base_sha256': A.sha((root / shared).read_bytes()),
                                                       'old': line, 'new': line + ' '}]}
            with self.assertRaisesRegex(ValueError, 'not the TU text or a header private'):
                A.apply_patch(root, man, fn['tu'], bad)
            # stale base hash refused
            stale = {'edits': [{'file': rel, 'base_sha256': '0' * 64, 'old': 'BIND_CANTFINDMODULE;', 'new': 'x'}]}
            with self.assertRaisesRegex(ValueError, 'base_sha256'):
                A.apply_patch(root, man, fn['tu'], stale)
        with self.assertRaisesRegex(ValueError, 'asm'):
            A.acceptance_syntax_body('{ __asm nop; return 0; }')
        with self.assertRaisesRegex(ValueError, 'introduces'):
            A.acceptance_syntax_patch([{'old': 'int x;', 'new': 'volatile int x;'}])
        A.acceptance_syntax_patch([{'old': 'volatile int x;', 'new': 'volatile int  x;'}])   # existing token kept


class ObjectCacheTests(Base):
    def test_cache_uses_only_each_tus_compile_closure(self):
        root = self.tmp / 'cache-root'
        src = root / 'recon' / 'src'
        out = root / 'out'
        cache = self.tmp / 'object-cache'
        src.mkdir(parents=True); out.mkdir()
        compiler = root / 'cl.exe'
        compiler.write_bytes(b'fake compiler identity')
        (src / 'a.cpp').write_text('#include "a.h"\nint a(){return A;}\n')
        (src / 'a.h').write_text('#define A 1\n')
        (src / 'b.cpp').write_text('#include "b.h"\nint b(){return B;}\n')
        (src / 'b.h').write_text('#define B 2\n')
        commands = [
            [str(compiler), '/DVALUE=1', '/I', str(src), '/c', '/Fo' + str(out / 'a.obj'), 'a.cpp'],
            [str(compiler), '/DVALUE=1', '/I', str(src), '/c', '/Fo' + str(out / 'b.obj'), 'b.cpp'],
        ]
        def fake_compile(cmd, **kwargs):
            Path(next(a[3:] for a in cmd if str(a).startswith('/Fo'))).write_bytes(b'fake object')
            return S.subprocess.CompletedProcess(cmd, 0, 'compiled', '')
        guard = S._Guard(root, cache, {S._toolchain_lookup_key(compiler, ''): ['test-toolchain']})
        def build_all():
            for cmd in commands:
                guard.run(cmd, cwd=str(src), env={'INCLUDE': ''})
        with mock.patch.object(S.subprocess, 'run', side_effect=fake_compile):
            build_all()
            self.assertEqual((guard.hits, guard.misses), (0, 2))
            build_all()
            self.assertEqual((guard.hits, guard.misses), (2, 2))
            note = root / 'recon' / 'experiments' / 'note.json'
            note.parent.mkdir(parents=True)
            note.write_text('{"unrelated": true}')
            build_all()
            self.assertEqual((guard.hits, guard.misses), (4, 2))
            (src / 'a.h').write_text('#define A 3\n')
            build_all()
        self.assertEqual((guard.hits, guard.misses), (5, 3))

    def test_cache_key_tracks_compile_settings(self):
        root = self.tmp / 'settings-root'
        src = root / 'src'; src.mkdir(parents=True)
        (src / 'main.cpp').write_text('int main(){return 0;}\n')
        compiler = root / 'cl.exe'; compiler.write_bytes(b'compiler')
        cache = self.tmp / 'settings-cache'; out = root / 'out'; out.mkdir()
        cmd = [str(compiler), '/DVALUE=1', '/c', '/Fo' + str(out / 'main.obj'), 'main.cpp']
        def fake_compile(c, **kwargs):
            Path(next(a[3:] for a in c if str(a).startswith('/Fo'))).write_bytes(b'object')
            return S.subprocess.CompletedProcess(c, 0, 'compiled', '')
        guard = S._Guard(root, cache)
        with mock.patch.object(S.subprocess, 'run', side_effect=fake_compile):
            guard.run(cmd, cwd=str(src), env={})
            changed = list(cmd); changed[1] = '/DVALUE=2'
            guard.run(changed, cwd=str(src), env={})
        self.assertEqual((guard.hits, guard.misses), (0, 2))


class HistoryTests(Base):
    def test_negative_knowledge_scans_journals_log_and_reuses_index(self):
        self.assertFalse(E._contains_term('WriteRaw family', ['Write']))
        self.assertTrue(E._contains_term('SSMemStream::Write residue', ['SSMemStream::Write']))
        root = self.tmp / 'history-root'
        engine = root / 'recon' / 'experiments' / 'engine'
        engine.mkdir(parents=True)
        (engine / 'function.jsonl').write_text(json.dumps({
            'function': '?ProbeFn@@YAXXZ', 'round': 1, 'family': 'register order',
            'conclusion': 'Reversing the loads made no progress.',
            'modules': {'Client.exe': {'differing_bytes': 4, 'first_difference': 21}},
        }) + '\n')
        (engine / 'wave.json').write_text(json.dumps({
            'target': 'ProbeFn', 'hypothesis': 'shared reset schedule',
            'variants': [{'modules': {'Server.dll': {'differing_bytes': 3, 'first_difference': 40}}}],
        }))
        log = root / 'recon' / 'engine' / 'LOG.md'; log.parent.mkdir(parents=True)
        log.write_text('ProbeFn: the reset schedule is shared across readers.\n')
        cache = self.tmp / 'history-index.json'
        first = E.negative_history('?ProbeFn@@YAXXZ', 'ProbeFn', root=root, cache_path=cache)
        self.assertLessEqual(len(first), 40)
        self.assertTrue(any('register order' in line for line in first), first)
        self.assertTrue(any('4 bytes' in line for line in first), first)
        self.assertTrue(any('LOG.md:L1' in line for line in first), first)
        second = E.negative_history('?ProbeFn@@YAXXZ', 'ProbeFn', root=root, cache_path=cache)
        self.assertIn('0 reread', second[0])

class LockTests(Base):
    def test_search_lock_refuses(self):
        lock = A.AGENT / 'locks' / ('search-%s.lock' % A.slug(FUNC))
        with A.exclusive(lock):
            p = self.write('lock.cpp', self.canonical_body())
            with self.assertRaises(A.LockHeld):
                SE.search(FUNC, [p], pin_rev=PIN, quiet=True)

    def test_promotion_lock_refuses(self):
        saved = A.LOCK
        A.LOCK = self.tmp / 'promotion.lock'
        try:
            with A.exclusive(A.LOCK):
                with self.assertRaises(A.LockHeld):
                    P.promote(FUNC, self.write('l2.cpp', '{ return 0; }'), verify_only=True, pin_rev=PIN)
                # recovery refuses while the lock holder (this process) is alive
                with self.assertRaisesRegex(RuntimeError, 'still running'):
                    T.recover(root=self.tmp, journal=self.tmp / 'j.json', lock=A.LOCK, recovery_lock=self.tmp / 'r.lock')
        finally:
            A.LOCK = saved


class JournalTests(Base):
    def fake_root(self):
        root = Path(tempfile.mkdtemp(prefix='jroot-', dir=self.tmp))
        files = {'recon/engine/DE/x.cpp': b'old source\r\n', 'recon/libs/u/file.cpp': b'[old]',
                 'analysis/engine_recon_status.json': b'{"old": 1}'}
        for rel, data in files.items():
            (root / rel).parent.mkdir(parents=True, exist_ok=True)
            (root / rel).write_bytes(data)
        return root, files

    def test_failpoint_rolls_back(self):
        root, files = self.fake_root()
        journal = root / 'journal.json'
        changes = [(rel, data, data.replace(b'old', b'new')) for rel, data in files.items()]
        changes.append(('recon/libs/u/new.h', None, b'new file'))
        seen = []

        def failpoint(rel):
            seen.append(rel)
            if len(seen) == 3:
                raise RuntimeError('injected failure')
        with self.assertRaisesRegex(RuntimeError, 'injected'):
            T.publish(changes, root=root, journal=journal, failpoint=failpoint)
        for rel, data in files.items():
            self.assertEqual((root / rel).read_bytes(), data)
        self.assertFalse((root / 'recon/libs/u/new.h').exists())
        self.assertFalse(journal.exists())
        T.publish(changes, root=root, journal=journal)          # and a clean publication commits all files
        for rel, before, after in changes:
            self.assertEqual((root / rel).read_bytes(), after)
        self.assertFalse(journal.exists())

    def test_crash_recovery_and_fail_closed_readers(self):
        root, files = self.fake_root()
        journal, lock = root / 'journal.json', root / 'promotion.lock'
        changes = [(rel, data, data + b'!') for rel, data in files.items()]

        class Crash(BaseException):
            pass
        real_rollback = T.rollback
        T.rollback = lambda *a: (_ for _ in ()).throw(Crash())    # the process "dies" before rolling back
        try:
            with self.assertRaises(Crash):
                T.publish(changes, root=root, journal=journal, failpoint=lambda rel: (_ for _ in ()).throw(Crash()))
        finally:
            T.rollback = real_rollback
        self.assertTrue(journal.exists())
        saved = A.JOURNAL
        A.JOURNAL = journal
        try:
            with self.assertRaisesRegex(RuntimeError, 'Interrupted promotion'):
                A.ensure_consistent()
            import context
            with self.assertRaisesRegex(RuntimeError, 'Interrupted promotion'):
                context.packet(FUNC)
            with self.assertRaisesRegex(RuntimeError, 'Interrupted promotion'):
                SE.search(FUNC, [self.write('x.cpp', '{}')], quiet=True)
        finally:
            A.JOURNAL = saved
        lock.write_text('999999')                               # stale lock of a dead process
        self.assertTrue(T.recover(root=root, journal=journal, lock=lock, recovery_lock=root / 'r.lock'))
        for rel, data in files.items():
            self.assertEqual((root / rel).read_bytes(), data)
        self.assertFalse(journal.exists() or lock.exists())

    def test_concurrent_edit_preserved(self):
        root, files = self.fake_root()
        journal = root / 'journal.json'
        rel = 'recon/engine/DE/x.cpp'
        A.atomic_bytes(journal, json.dumps({'files': [{'path': rel, 'before': T._b(files[rel]), 'after': T._b(b'after')}]}).encode())
        (root / rel).write_bytes(b'somebody else')
        with self.assertRaisesRegex(RuntimeError, 'Concurrent edit preserved'):
            T.rollback(root, journal)
        self.assertEqual((root / rel).read_bytes(), b'somebody else')
        self.assertTrue(journal.exists())

    def test_unsafe_paths_refused(self):
        root, files = self.fake_root()
        for rel in ('scripts/build_engine.py', '../outside.txt', 'docs/x.md'):
            with self.assertRaises(ValueError):
                T.publish([(rel, None, b'x')], root=root, journal=root / 'j.json')


@unittest.skipIf(FAST, '--fast')
class CleanBuildTests(Base):
    def test_location_independence_and_cache(self):
        objs, stats = [], []
        for i in range(2):
            with S.tree(label='test') as root:
                b = S.build(root, modules=['Server.dll'], pin_rev=PIN)      # cold, no cache
                self.assertEqual(b['rc'], 0, b['log'][-2000:])
                keep = self.tmp / ('o%d' % i)
                shutil.copytree(root / 'build' / 'engine' / 'Server.dll', keep)
                objs.append(keep)
                stats.append(b['status'])
        for p in objs[0].glob('*.obj'):
            self.assertTrue(P.same_object(p, objs[1] / p.name), p.name)
        self.assertEqual(json.dumps(stats[0], sort_keys=True), json.dumps(stats[1], sort_keys=True))
        with S.tree(label='test') as root:
            b = S.build(root, modules=['Server.dll'], cache=E.OBJCACHE, pin_rev=PIN)
            b = S.build(root, modules=['Server.dll'], cache=E.OBJCACHE, pin_rev=PIN)    # second run: all hits
            self.assertEqual(b['cache']['misses'], 0)
            self.assertEqual(json.dumps(b['status'], sort_keys=True), json.dumps(stats[0], sort_keys=True))

    def test_promote_refuses_wrong_body(self):
        wrong = self.canonical_body().replace('return BIND_CANTFINDMODULE;', 'return BIND_CANTFINDMODULE + 7;')
        real = P.T.publish
        P.T.publish = lambda *a, **k: self.fail('test must never publish')
        try:
            with self.assertRaisesRegex(RuntimeError, 'Target weakens'):
                retry(P.promote, FUNC, self.write('pw.cpp', wrong), verify_only=True, pin_rev=PIN, log=lambda *a: None)
            with self.assertRaisesRegex(RuntimeError, 'gains strictness in no module'):
                retry(P.promote, FUNC, self.write('pc.cpp', self.canonical_body()), verify_only=True, pin_rev=PIN,
                      log=lambda *a: None)
        finally:
            P.T.publish = real
        self.assertFalse(A.JOURNAL.exists())
        self.assertFalse(A.LOCK.exists())

    def test_promote_verify_only_accepts_pending_rva(self):
        """Client.exe SMoveAbstract::IsServer: CONTENT_EQUIVALENT_AMBIGUOUS (8 identical bodies); the
        verified SMoveAbstract vtable slot 9 names 0x6bdc0. Canonical body + --rva must pass the full gate."""
        sym = '?IsServer@SMoveAbstract@@UAEHXZ'
        try:
            fn = A.resolve(sym)
        except ValueError:
            self.skipTest('function no longer in the manifest')
        if fn['modules'].get('Client.exe', {}).get('expected') is not None:
            self.skipTest('expected RVA already in the manifest (promoted)')
        real = P.T.publish
        P.T.publish = lambda *a, **k: self.fail('test must never publish')
        try:
            r = retry(P.promote, sym, self.write('isserver.cpp', self.canonical_body(sym)), rvas=['Client.exe=0x6bdc0'],
                      verify_only=True, pin_rev=PIN, log=lambda *a: None)
        finally:
            P.T.publish = real
        self.assertEqual(r['verdict']['gained_in'], ['Client.exe'])
        self.assertEqual(r['target']['Client.exe']['candidate'], 'EXACT_MATCH')
        self.assertIn('recon/engine/manifest.json', r['publish'])
        self.assertIn('recon/strict_ledger.json', r['publish'])

    def test_renderer_driver_gate_smoke(self):
        """Ordinary-source neutral maintenance traverses the real eight-image gate, never publishing."""
        ledger = A.ledgercheck.expand(A.read_json(A.LEDGER))
        original_suite = A.SUITE
        real = P.T.publish
        P.T.publish = lambda *a, **k: self.fail('smoke test must never publish')
        try:
            for suite, module in [('renderer', 'd3d.ren'), ('drivers', 'softsnd.dll'), ('drivers', 'ima.dll')]:
                A.configure(suite)
                man = A.manifest()
                owners = {A.tu_obj(t): t for t in man['translation_units']}
                row = next(r for r in ledger[module]['results'] if r['obj'] in owners and
                           r['func'] in owners[r['obj']].get('functions', {}).get(module, {}))
                tu = owners[row['obj']]
                candidate = self.tmp / (suite + '-' + module + '.cpp')
                candidate.write_bytes((A.ROOT / tu['source']).read_bytes() + b'\n// OURS: ordinary-source gate smoke test.\n')
                before = A.canonical_inputs()
                result = P.promote(row['obj'] + '!' + row['func'], candidate, verify_only=True, allow_neutral=True)
                self.assertIn('Strict acceptance passed', result['result'])
                self.assertIn(tu['source'], result['publish'])
                self.assertEqual(before, A.canonical_inputs())
            # Actual Intel generated-symbol normalization must still reject a code-byte edit.
            import coff
            original=A.ROOT/'build/renderer/d3d.ren/d3d_particles.obj'
            left=self.tmp/'intel-a/build/renderer/d3d.ren/d3d_particles.obj'
            right=self.tmp/'intel-b/build/renderer/d3d.ren/d3d_particles.obj'
            for p in (left,right): p.parent.mkdir(parents=True); p.write_bytes(original.read_bytes())
            self.assertTrue(P.same_object(left,right))
            data=bytearray(right.read_bytes()); obj=coff.CoffObj(data)
            section=next(s for s in obj.sections if s['flags'] & 0x20 and s['size'])
            data[section['ptr']] ^= 1; right.write_bytes(data)
            self.assertFalse(P.same_object(left,right))
        finally:
            P.T.publish = real
            A.configure(original_suite)


class LedgerTests(Base):
    def test_rva_size_and_missing_rows_refuse(self):
        base = {'m': {'results': [{'obj': 'x.obj', 'func': 'f', 'status': 'EXACT_MATCH', 'rva': '0x10', 'size': 8}]}}
        for field, value in [('rva', '0x20'), ('size', 7), ('status', 'FUNCTION_MATCH_STRICT')]:
            changed = json.loads(json.dumps(base)); changed['m']['results'][0][field] = value
            self.assertTrue(A.ledgercheck.compare(base, changed))
        self.assertTrue(A.ledgercheck.compare(base, {}))


if __name__ == '__main__':
    argv = [a for a in sys.argv if a != '--fast']
    unittest.main(argv=argv, verbosity=2, warnings='ignore')
