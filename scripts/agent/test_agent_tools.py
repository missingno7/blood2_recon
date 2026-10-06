"""Self-test of the agent tools. Runs only in scratch: no canonical file is written, promotion runs only
with --verify-only semantics and with publication disabled, experiment history goes to a temporary
directory. Uses build_engine.py / engverify.py as committed at HEAD (--pin-rev HEAD), so the test does
not depend on work in progress in the working tree.

Usage: python scripts/agent/test_agent_tools.py [-v] [-k PATTERN] [--fast]
  --fast   skip the clean multi-build tests (location independence, promote --verify-only runs)

Covered:
  scratch builds are location independent (two equal-length roots: identical objects modulo the COFF
    timestamp) and the object cache reproduces cold statuses
  search on an EXACT function with its canonical body: EXACT_MATCH in both modules, no peer loss
  search on a deliberately wrong body: the regression is reported per module
  promote --verify-only: refuses the wrong body (target weakens) and accepts a real pending candidate
    (manifest RVA from vtable evidence) without publishing
  publication journal: failpoint rollback, crash recovery (--recover), concurrent-edit preservation,
    fail-closed readers
  locks: per-function search lock, global promotion lock, recovery refusing a live promotion
  acceptance syntax (asm/volatile/pragma) and the private-header rule for TU patches
  seeded re-derivation: no-op publishes nothing; an edit materializes back to the candidate text
"""
import json, os, shutil, sys, tempfile, time, unittest
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agentlib as A
import scratch as S
import evidence as E
import search as SE
import promote as P
import seeded as SD
import transaction as T

PIN = 'HEAD'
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
        files = {'recon/engine/DE/x.cpp': b'old source\r\n', 'recon/seeded/u/edits.json': b'[old]',
                 'analysis/engine_recon_status.json': b'{"old": 1}'}
        for rel, data in files.items():
            (root / rel).parent.mkdir(parents=True, exist_ok=True)
            (root / rel).write_bytes(data)
        return root, files

    def test_failpoint_rolls_back(self):
        root, files = self.fake_root()
        journal = root / 'journal.json'
        changes = [(rel, data, data.replace(b'old', b'new')) for rel, data in files.items()]
        changes.append(('recon/seeded/u/own/new.h', None, b'new file'))
        seen = []

        def failpoint(rel):
            seen.append(rel)
            if len(seen) == 3:
                raise RuntimeError('injected failure')
        with self.assertRaisesRegex(RuntimeError, 'injected'):
            T.publish(changes, root=root, journal=journal, failpoint=failpoint)
        for rel, data in files.items():
            self.assertEqual((root / rel).read_bytes(), data)
        self.assertFalse((root / 'recon/seeded/u/own/new.h').exists())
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


class SeededTests(Base):
    def test_rederive(self):
        man = A.manifest()
        fn = A.resolve(FUNC, man=man)
        unit, fname = fn['tu']['seeded'], fn['tu']['source']
        with S.tree(label='test') as root:
            text = (root / 'build' / 'seeded' / unit / fname).read_bytes()
        d0, pub0, _ = SD.rederive(unit, {fname: text})
        self.assertEqual(pub0, {}, 'a no-op re-derivation must not change the stored form')
        new = text.replace(b'return BIND_CANTFINDMODULE;', b'return BIND_CANTFINDMODULE; // OURS: test', 1)
        d1, pub1, rep = SD.rederive(unit, {fname: new})
        self.assertEqual(sorted(pub1), ['recon/seeded/%s/edits.json' % unit, 'recon/seeded/%s/seed.json' % unit])
        out = Path(tempfile.mkdtemp(dir=self.tmp))
        S.materialize_unit(unit, out, d1)
        self.assertEqual((out / fname).read_bytes(), new)
        stored = pub1['recon/seeded/%s/edits.json' % unit].decode('latin-1')
        self.assertIn('OURS: test', stored)
        # the edit stores our line only, not the seed text around it
        self.assertNotIn('LoadLibrary(pModuleName)', stored.split('OURS: test')[0][-200:])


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
        self.assertEqual(r['publish'], ['recon/engine/manifest.json', 'analysis/engine_recon_status.json'])


if __name__ == '__main__':
    argv = [a for a in sys.argv if a != '--fast']
    unittest.main(argv=argv, verbosity=2, warnings='ignore')
