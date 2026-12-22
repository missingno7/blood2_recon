"""Scratch-only self-test of current ordinary-source gate, locks, rollback, and historical clean builds."""
import json, os, shutil, subprocess, sys, tempfile, time, unittest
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
import knowledge as K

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
        cls._results, cls._knowledge = A.RESULTS, A.KNOWLEDGE
        A.RESULTS, A.KNOWLEDGE = cls.tmp/'results', cls.tmp/'knowledge'
        cls._agent = A.AGENT
        A.AGENT = cls.tmp/'runtime'                     # test-only index/search locks

    @classmethod
    def tearDownClass(cls):
        A.EXPERIMENTS = cls._exp
        A.RESULTS, A.KNOWLEDGE = cls._results, cls._knowledge
        A.AGENT = cls._agent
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
            # shared header of the dependency graph: authorised (consequences are verified image-wide)
            shared = next(f for f in sorted(A.include_closure(root, root / rel, A.tu_include_dirs(root, man, fn['tu'])))
                          if f.endswith('.h') and f not in A.private_files(root, man, fn['tu']))
            self.assertIn(shared, A.shared_headers(root))
            stext = (root / shared).read_text(encoding='latin-1')
            line = next(l for l in stext.splitlines() if l.strip())
            ok = {'tu': A.tu_key(fn['tu']), 'edits': [{'file': shared, 'base_sha256': A.sha((root / shared).read_bytes()),
                                                      'old': line, 'new': line + ' '}]}
            out = A.apply_patch(root, man, fn['tu'], ok)
            self.assertEqual(out[shared].decode('latin-1').count(line + ' '), 1)
            # another TU's own text: refused
            other = next(A.tu_text_path(t) for t in man['translation_units'] if t is not fn['tu'])
            bad = {'edits': [{'file': other, 'base_sha256': A.sha((root / other).read_bytes()), 'old': 'x', 'new': 'y'}]}
            with self.assertRaisesRegex(ValueError, 'outside claimed sources'):
                A.apply_patch(root, man, fn['tu'], bad)
            # a header no manifest TU includes: refused
            stray = (Path(rel).parent / 'ours_unincluded_test.h').as_posix()
            (root / stray).write_bytes(b'int ours_unincluded;\n')
            bad = {'edits': [{'file': stray, 'base_sha256': A.sha((root / stray).read_bytes()),
                              'old': 'int', 'new': 'long'}]}
            with self.assertRaisesRegex(ValueError, 'outside claimed sources'):
                A.apply_patch(root, man, fn['tu'], bad)
            # region candidates may edit such a dormant header, but only when the same patch makes it reachable
            files, pending = A.apply_edits(root, bad['edits'], set(), allow_dormant=True)
            self.assertEqual(pending, [stray])
            with self.assertRaisesRegex(ValueError, 'not included by any manifest TU'):
                A.verify_created(root, pending)
            # created headers: only absent headers in the source trees ...
            for path in ('scripts/ours_created_test.h', Path(stray).with_suffix('.cpp').as_posix(), stray):
                with self.assertRaisesRegex(ValueError, 'may create only'):
                    A.apply_edits(root, [{'file': path, 'create': True, 'old': '', 'new': '/* OURS */'}], set())
            # ... and only when some manifest TU includes them after the patch
            created_rel = os.path.join(os.path.dirname(rel), 'ours_created_test.h').replace(os.sep, '/')
            create = {'file': created_rel, 'create': True, 'old': '', 'new': '/* OURS: test */'}
            files, created = A.apply_edits(root, [create], set())
            self.assertEqual(created, [created_rel])
            (root / created_rel).write_bytes(files[created_rel])
            with self.assertRaisesRegex(ValueError, 'not included by any manifest TU'):
                A.verify_created(root, created)
            raw = (root / rel).read_bytes()
            first = next(l for l in raw.decode('latin-1').splitlines(True) if l.strip())
            (root / created_rel).unlink()
            include = {'file': rel, 'base_sha256': A.sha((root / rel).read_bytes()), 'old': first,
                       'new': '#include "ours_created_test.h"\n' + first}
            files, created = A.apply_edits(root, [create, include], A.private_files(root, man, fn['tu']))
            for path, data in files.items():
                (root / path).write_bytes(data)
            A.verify_created(root, created)                     # the TU includes it now: accepted
            self.assertIn(fn['tu'], A.affected_tus(root, [created_rel]))
            (root / created_rel).unlink()
            (root / rel).write_bytes(raw)
            # stale base hash refused
            stale = {'edits': [{'file': rel, 'base_sha256': '0' * 64, 'old': 'BIND_CANTFINDMODULE;', 'new': 'x'}]}
            with self.assertRaisesRegex(ValueError, 'base_sha256'):
                A.apply_patch(root, man, fn['tu'], stale)
class AtomicWriteTests(unittest.TestCase):
    def test_atomic_bytes_writes_and_fails_fast_on_denied_directory(self):
        with tempfile.TemporaryDirectory() as d:
            target = Path(d) / 'x.json'
            A.atomic_bytes(target, b'one')
            A.atomic_bytes(target, b'two')
            self.assertEqual(target.read_bytes(), b'two')
            self.assertEqual(os.listdir(d), ['x.json'])
            calls = []
            def denied(*a, **k):
                calls.append(a)
                raise PermissionError(13, 'Access is denied')
            with mock.patch.object(A.os, 'open', denied):
                with self.assertRaisesRegex(PermissionError, 'access denied'):
                    A.atomic_bytes(target, b'three')
            self.assertEqual(len(calls), 1)       # no retry loop (tempfile.mkstemp retried forever on Windows)
            self.assertEqual(target.read_bytes(), b'two')

class ReproducibilityTests(Base):
    def test_unproven_codegen_drift_does_not_hide_proof_fact_changes(self):
        strict = {'obj': 'unit.obj', 'func': '?strict@@YAXXZ', 'status': 'EXACT_MATCH',
                  'rva': '0x1000', 'expected': '0x1000', 'size': 16, 'problems': []}
        protected = {'obj': 'unit.obj', 'func': '?not_linked@@YAXXZ', 'status': 'NOT_LINKED',
                     'expected': '0x2000', 'size': 8, 'problems': []}
        unproven = {'obj': 'unit.obj', 'func': '?uncertain@@YAXXZ', 'status': 'UNPROVEN',
                    'expected': '0x3000', 'size': 24, 'problems': ['24 bytes differ']}
        left = {'sample.dll': {'results': [strict.copy(), protected.copy(), unproven.copy()],
                               'bindings': {}, 'conflicts': {}, 'vtables': []}}
        right = json.loads(json.dumps(left))
        right['sample.dll']['results'][2]['size'] = 32
        right['sample.dll']['results'][2]['problems'] = ['32 bytes differ']
        self.assertEqual(P.reproducibility_status(left), P.reproducibility_status(right))
        self.assertTrue(P.same_object_inventory({'sample.dll': {'unit.obj': 'a'}},
                                                {'sample.dll': {'unit.obj': 'b'}}))

        for field, value in [('status', 'FUNCTION_MATCH_STRICT'), ('rva', '0x1010'),
                            ('size', 17), ('obj', 'other.obj')]:
            changed = json.loads(json.dumps(right))
            changed['sample.dll']['results'][0][field] = value
            self.assertNotEqual(P.reproducibility_status(left), P.reproducibility_status(changed), field)
        for field, value in [('expected', '0x2010'), ('size', 9), ('obj', 'other.obj')]:
            changed = json.loads(json.dumps(right))
            changed['sample.dll']['results'][1][field] = value
            self.assertNotEqual(P.reproducibility_status(left), P.reproducibility_status(changed), field)
        changed = json.loads(json.dumps(right))
        changed['sample.dll']['results'][2]['status'] = 'CONTENT_EQUIVALENT_AMBIGUOUS'
        self.assertNotEqual(P.reproducibility_status(left), P.reproducibility_status(changed))
        self.assertFalse(P.same_object_inventory({'sample.dll': {'unit.obj': 'a'}},
                                                 {'sample.dll': {'other.obj': 'b'}}))


class ObjectCacheTests(Base):
    def test_compiler_pass_change_and_macro_include_fail_closed(self):
        root=self.tmp/'passes'; root.mkdir(); compiler=root/'cl.exe'; compiler.write_bytes(b'compiler')
        backend=root/'c2.dll'; backend.write_bytes(b'first backend')
        source=root/'main.cpp'; source.write_text('int main(){return 0;}\n')
        cmd=[str(compiler),'/c','/Fo'+str(root/'main.obj'),'main.cpp']
        def compile(c,**kwargs):
            (root/'main.obj').write_bytes(b'object'); return S.subprocess.CompletedProcess(c,0,'compiled','')
        guard=S._Guard(root,self.tmp/'pass-cache')
        with mock.patch.object(S.subprocess,'run',side_effect=compile):
            guard.run(cmd,cwd=str(root),env={}); guard.run(cmd,cwd=str(root),env={})
            self.assertEqual((guard.hits,guard.misses),(1,1))
            backend.write_bytes(b'changed compiler backend')
            guard.run(cmd,cwd=str(root),env={})
            self.assertEqual((guard.hits,guard.misses),(1,2))
            source.write_text('#include HEADER\nint main(){return 0;}\n')
            guard.run(cmd,cwd=str(root),env={}); guard.run(cmd,cwd=str(root),env={})
            self.assertEqual((guard.hits,guard.misses),(1,4))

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


class NextTaskRankingTests(Base):
    def test_next_excludes_covered_extents_and_counts_only_unresolved_bytes(self):
        renderer, client = 'd3d.ren', 'Client.exe'
        ledger = {'images': {
            renderer: [['unit.obj','entry','0x17d80',0x40,'EXACT_MATCH','unit.cpp']],
            client: [['console.obj','constructor','0x15d80',64,'EXACT_MATCH','console.cpp']],
        }}
        inventory = [{'module':client,'rva':'0x68500','size':24,'state':'THIRD_PARTY_EXTERNAL'}]
        coverage = K.NativeCoverage(ledger, inventory, {})
        cases = {
            (renderer,'register entry'): [(0x17d8c,41)],
            (client,'library'): [(0x68500,24)],
            (client,'constructor alias'): [(0x15d80,50)],
            (client,'partly covered'): [(0x68510,16),(0x68518,8)],
        }
        targets = {label: dict(kind='region', modules=[module], tu=label, sources=[],
                               seed_support={'routes':{'BINARY_GUIDED':1}})
                   for module, label in cases}
        with mock.patch.object(K,'index',return_value={'targets':targets,'clusters':{}}), \
             mock.patch.object(K,'_next_ranking_evidence',return_value=(cases,set(),{})), \
             mock.patch.object(K,'native_coverage',return_value=coverage), \
             mock.patch.object(A.ledgercheck,'load',return_value=ledger), \
             mock.patch.object(A,'read_json',return_value={'capabilities':{'synthesis':{}}}):
            [task] = K.next_tasks()
        self.assertEqual(task['scope'],'partly covered')
        self.assertEqual(task['no_source_bytes'],8)
        self.assertEqual(list(coverage.region_members(client,[{'rva':'0x68510','size':16}])),
                         [{'rva':'0x68518','size':8,'inventory_rva':'0x68510'}])

    def test_fold_closes_an_unlocated_nonemitted_copy_and_keeps_a_distinct_locator(self):
        client = 'Client.exe'
        symbol = '??4?$SmartPointer@VCPacket@@@@QAEPAVCPacket@@ABV0@@Z'
        ctor = '??0VisitPVSRequest@@QAE@XZ'
        ledger = {'images': {
            client: [['shellnet.obj',symbol,'0x5cd70',48,'EXACT_MATCH','shellnet.cpp']],
            'Server.dll': [['ServerMgr.obj',ctor,'0x1d104',41,'EXACT_MATCH','ServerMgr.cpp']],
        }}
        coverage = K.NativeCoverage(ledger, [], {})
        targets = {key: dict(obj=obj, function=symbol, modules=[client], blockers=['old'],
                             observations={client:{'status':'NOT_EMITTED','rva':rva}},
                             residuals={client:{'class':'unknown'}})
                   for key, obj, rva in [('missing','ServerMgr.obj',None),('distinct','other.obj','0x70000')]}
        targets['ctor'] = dict(obj='ServerMgr.obj', function=ctor, modules=[client,'Server.dll'],
                               observations={client:{'status':'NOT_EMITTED'}})
        clusters = {'shared':{'members':[{'target':key,'module':client} for key in targets]}}
        with mock.patch.object(A.suites,'manifest',return_value={'translation_units':[]}):
            idx = K._fold(targets,{}, {},clusters,{}, {},ledger,'build',coverage)
        self.assertTrue(idx['targets']['missing']['closed'])
        self.assertEqual(idx['targets']['missing']['residuals'],{})
        self.assertFalse(idx['targets']['distinct']['closed'])
        self.assertTrue(idx['targets']['ctor']['closed'])
        self.assertEqual(idx['clusters']['shared']['members'],[{'target':'distinct','module':client}])

    def test_current_emitted_header_helper_is_written_without_manifest_anchor(self):
        source=self.tmp/'helper.cpp'
        source.write_text('ordinary source')
        manifest={'translation_units':[{'source':str(source),'obj':'helper.obj',
            'modules':['Server.dll'],'functions':{'Server.dll':{'entry':'0x100','missing':'0x600','not_emitted':'0x700','anchor_only':'0x900'}}}]}
        baseline={'status':{'Server.dll':{'results':[
            {'obj':'helper.obj','func':'entry','size':32,'rva':'0x100','status':'UNPROVEN'},
            {'obj':'helper.obj','func':'missing','size':64,'rva':'0x600','status':'MISSING'},
            {'obj':'helper.obj','func':'not_emitted','size':64,'rva':'0x700','status':'NOT_EMITTED'},
            {'obj':'helper.obj','func':'void __cdecl MatMul(struct DMatrix *,struct DMatrix *,struct DMatrix *)',
             'size':532,'rva':None,'expected':None,'status':'UNPROVEN'},
            {'obj':'library.obj','func':'Library','rva':'0x200','status':'EXACT_MATCH'},
            {'obj':'helper.obj','func':'Ignored','rva':'0x300','status':'IGNORED'},
            {'obj':'helper.obj','func':'Unlinked','rva':'0x400','status':'NOT_LINKED'},
            {'obj':'helper.obj','func':'Unknown','rva':None,'status':'UNPROVEN'}]}}}
        with mock.patch.object(A.suites,'SUITES',('engine',)), \
             mock.patch.object(A.suites,'manifest',return_value=manifest), \
             mock.patch.object(A.ledgercheck,'load',return_value={'images':{}}), \
             mock.patch.object(A,'read_json',return_value={'functions':[
                 {'module':'Server.dll','cluster':'transformmaker','rva':'0x8670','size':532,
                  'name':'MatMul(DMatrix*, DMatrix*, DMatrix*)'},
                 {'module':'Server.dll','cluster':'other','rva':'0x500','size':532,
                  'name':'MatMul(DMatrix*, DMatrix*, int)'}]}), \
             mock.patch.object(E,'baseline',return_value=baseline) as current:
            _, compiled, _=K._next_ranking_evidence()
        self.assertEqual(compiled,{('Server.dll',0x100),('Server.dll',0x8670)})
        current.assert_called_once_with(build=False)

    def test_absent_current_build_never_uses_stale_generated_status(self):
        manifest={'translation_units':[{'source':'recon/helper.cpp','obj':'helper.obj',
            'modules':['Server.dll'],'functions':{'Server.dll':{'entry':'0x100'}}}]}
        with mock.patch.object(A.suites,'SUITES',('engine',)), \
             mock.patch.object(A.suites,'manifest',return_value=manifest), \
             mock.patch.object(A.ledgercheck,'load',return_value={'images':{}}), \
             mock.patch.object(A,'read_json',return_value={'functions':[]}), \
             mock.patch.object(E,'baseline',return_value=None) as current, \
             mock.patch.object(A,'read_status') as stale:
            _, compiled, _=K._next_ranking_evidence()
        self.assertEqual(compiled,set())
        current.assert_called_once_with(build=False)
        stale.assert_not_called()

    def test_accepted_source_owner_remains_written_without_current_cache(self):
        source=self.tmp/'known.cpp';source.write_text('void known() {}')
        manifest={'translation_units':[{'source':str(source),'obj':'known.obj','modules':['Server.dll'],
                                       'functions':{'Server.dll':{'anchor_only':'0x100'}}}]}
        ledger={'images':{'Server.dll':[['known.obj','known','0x200',16,'EXACT_MATCH',str(source)],
                                      ['opaque.obj','opaque','0x300',16,'EXACT_MATCH','opaque.cpp']]}}
        with mock.patch.object(A.suites,'SUITES',('engine',)), \
             mock.patch.object(A.suites,'manifest',return_value=manifest), \
             mock.patch.object(A,'read_json',return_value={'functions':[]}), \
             mock.patch.object(A.ledgercheck,'load',return_value=ledger), \
             mock.patch.object(E,'baseline',return_value=None):
            _,compiled,_=K._next_ranking_evidence()
        self.assertEqual(compiled,{('Server.dll',0x200)})

    def test_next_prioritizes_supported_unwritten_regions_then_clusters_then_discriminators(self):
        targets = {
            'regions/client': {'kind':'region','modules':['Client.exe'],'tu':'client_src',
                'seed_support':{'routes':{'SEED_NEAR':1}},'members':[{'rva':'0x100'}],'sources':[]},
            'regions/d3d': {'kind':'region','modules':['d3d.ren'],'tu':'d3d_src',
                'seed_support':{'routes':{'BINARY_GUIDED':1}},'members':[{'rva':'0x200'}],'sources':[]},
            'regions/server': {'kind':'region','modules':['Server.dll'],'tu':'server_src',
                'seed_support':{'routes':{'SEED_RELATED':1}},'members':[{'rva':'0x300'}],'sources':[]},
            'regions/soft': {'kind':'region','modules':['soft.ren'],'tu':'soft_src',
                'seed_support':{'routes':{'BINARY_GUIDED':1}},'members':[{'rva':'0x400'}],'sources':[]},
            'regions/written': {'kind':'region','modules':['Client.exe'],'tu':'written_src',
                'seed_support':{'routes':{'SEED_NEAR':1}},'members':[{'rva':'0x500'}],'sources':['recon/written.cpp']},
            'regions/unowned': {'kind':'region','modules':['Client.exe'],'tu':'(unlabelled Client.exe 0x9000)',
                'seed_support':{'routes':{'BINARY_GUIDED':1}},'members':[{'rva':'0x600'}],'sources':[]},
            'engine/a': {'kind':'function','tu':'shared.cpp'},
            'engine/b': {'kind':'function','tu':'shared.cpp'},
            'engine/bounded': {'kind':'function','bounded_discriminator':'Try the alternate tail expression'},
        }
        idx = {'targets':targets,'clusters':{'shared':{'members':[{'target':'engine/a','module':'Client.exe'},
            {'target':'engine/b','module':'Server.dll'}]}},'claims':{}}
        cluster_bytes = {
            ('Client.exe','client_src'):[(0x100,3500)],
            ('d3d.ren','d3d_src'):[(0x200,3000)],
            ('Server.dll','server_src'):[(0x300,4000)],
            ('soft.ren','soft_src'):[(0x400,6000)],
            ('Client.exe','written_src'):[(0x500,800)],
            ('Client.exe','(unlabelled Client.exe 0x9000)'):[(0x600,1200)],
        }
        route = {'capabilities':{name:{} for name in ('deep','synthesis','cheap','brute_force')}}
        with mock.patch.object(K,'index',return_value=idx), \
             mock.patch.object(K,'_next_ranking_evidence',return_value=(cluster_bytes,{('Client.exe',0x500)},
                {'Client.exe':1.0,'d3d.ren':0.8,'Server.dll':0.5,'soft.ren':0.3})), \
             mock.patch.object(A,'read_json',return_value=route), \
             mock.patch.object(A.ledgercheck,'load',return_value={'images':{}}):
            tasks=K.next_tasks()
        scopes=[t['scope'] for t in tasks]
        self.assertEqual(scopes[:4],['regions/client','regions/d3d','regions/server','regions/soft'])
        self.assertLess(scopes.index('shared'),scopes.index('regions/written'))
        self.assertGreater(scopes.index('regions/unowned'),scopes.index('regions/written'))
        self.assertEqual(scopes[-1],'engine/bounded')
        self.assertEqual(tasks[0]['no_source_bytes'],3500)
        self.assertIn('ownership and ancestry/layout support',tasks[0]['why'])
        self.assertIn('native bytes without current emitted-source evidence: 3500',tasks[0]['why'])
        self.assertNotIn('Unwritten',tasks[0]['why'])
        self.assertEqual(next(t for t in tasks if t['scope']=='regions/written')['no_source_bytes'],0)


    def test_ranking_counts_emitted_nonstrict_bodies_by_manifest_anchor(self):
        import evidence as EV
        lev = {'functions':[{'module':'Client.exe','cluster':'motion','rva':'0x38c20','size':2921,
                             'name':'CalcMotion(MotionInfo*)'}]}
        tu = {'source':'scripts/agent/knowledge.py','modules':['Client.exe'],
              'functions':{'Client.exe':{'?CalcMotion@@YAHPAUMotionInfo_t@@@Z':'0x38c20'}}}
        status = {'status':{'Client.exe':{'results':[{'obj':A.tu_obj(tu),'func':'?CalcMotion@@YAHPAUMotionInfo_t@@@Z',
                                                       'rva':None,'size':2912,'status':'UNPROVEN'}]}}}
        with mock.patch.object(A,'read_json',return_value=lev), \
             mock.patch.object(A.suites,'SUITES',('engine',)), \
             mock.patch.object(A.suites,'manifest',return_value={'translation_units':[tu]}), \
             mock.patch.object(A.ledgercheck,'load',return_value={'images':{}}), \
             mock.patch.object(EV,'baseline',return_value=status):
            clusters, compiled, _ = K._next_ranking_evidence()
        self.assertIn(('Client.exe',0x38c20), compiled)          # unproven row located by its manifest anchor
        status['status']['Client.exe']['results'][0]['size'] = 0
        with mock.patch.object(A,'read_json',return_value=lev), \
             mock.patch.object(A.suites,'SUITES',('engine',)), \
             mock.patch.object(A.suites,'manifest',return_value={'translation_units':[tu]}), \
             mock.patch.object(A.ledgercheck,'load',return_value={'images':{}}), \
             mock.patch.object(EV,'baseline',return_value=status):
            self.assertNotIn(('Client.exe',0x38c20), K._next_ranking_evidence()[1])   # an anchor alone is not a body


class HistoryTests(Base):
    def test_handoff_prose_preserved_without_becoming_matching_history(self):
        prose = ['Native caller pinned; signature remains unknown.', 'No build or strict credit.']
        row = {'function':FUNC,'obj':'bindmgr.obj','round':4,'suite':'engine','modules':{}}
        value = {'kind':'handoff','observations':prose+[row]}
        p=K.write_receipt(value)
        self.assertEqual(K.read_receipt(p),value)
        self.assertEqual(list(K.receipt_rows(K.read_receipt(p))),[row])
        for kind in ('search','region-search'):
            with self.assertRaisesRegex(ValueError,'structured records'):
                list(K.receipt_rows({'kind':kind,'observations':prose}))

    def test_warm_budget_preserves_every_json_fact(self):
        import receipts as R
        text = 'hypothesis / falsifier / reentry ' * 800
        row = {'family':'test family', 'prediction':text, 'falsifier':text,
               'blocker':'dual oracle', 'verdict':'falsified', 'modules':{'Client.exe':{'first_difference':21}}}
        original = {'kind':'search', 'observations':[dict(row, round=n) for n in range(80)],
                    'provenance':{'git':'commit:path', 'blob':'identity'}}
        p = K.write_receipt(original)
        self.assertEqual(K.read_receipt(p), original)
        self.assertEqual(set(R.facts(K.read_receipt(p))), set(R.facts(original)))
        self.assertLessEqual(p.stat().st_size, R.BUDGET)
        self.assertTrue(all(q.stat().st_size <= R.BUDGET for q in R.fact_dir().rglob('*.json')))
        # A user payload field is not confused with the wrapper's payload.
        q = K.write_receipt({'payload':{'family':'real data'}})
        self.assertEqual(K.read_receipt(q), {'payload':{'family':'real data'}})
        unicode_note = {'conclusion':'\U0001f52c' * 3000}
        q = K.write_receipt(unicode_note)
        self.assertEqual(K.read_receipt(q), unicode_note)
        with self.assertRaisesRegex(ValueError,'Reserved'):
            K.write_receipt({R.REF:'not a schema reference'})

    def test_incremental_ingests_only_new_receipt_and_equals_full_replay(self):
        fn = A.resolve(FUNC)
        def row(round_id):
            return {'function':FUNC, 'suite':'engine', 'obj':fn['obj'], 'tu':A.tu_key(fn['tu']),
                    'round':round_id, 'family':'new test family', 'prediction':'tail shrinks',
                    'falsifier':'tail unchanged', 'verdict':'falsified', 'effective_output_id':'output-'+str(round_id),
                    'modules':{'Client.exe':{'status':'UNPROVEN', 'differing_bytes':4,'first_difference':21,
                                            'peer_losses':[],'strict':False}}}
        K.write_receipt({'observations':[row(1)]})
        K.index(rebuild=True)
        added = K.write_receipt({'observations':[row(2)]})
        with mock.patch.object(K.R, 'read', wraps=K.R.read) as read:
            incremental = K.index()
        self.assertEqual([c.args[0] for c in read.call_args_list], [added])
        stats = A.read_json(A.AGENT/'knowledge-index-ingest.json')
        self.assertEqual(stats['hashed_inputs'], 1)
        self.assertEqual(stats['parsed_inputs'], 1)
        self.assertEqual(incremental, K.index(rebuild=True))
        with mock.patch.object(K.R, 'read', wraps=K.R.read) as read:
            self.assertEqual(incremental, K.index())
        self.assertEqual(read.call_count, 0)
        # Either ignored cache can be discarded independently and regenerated.
        (A.AGENT/'knowledge-inputs.sqlite').unlink()
        regenerated = K.index()
        self.assertEqual(regenerated, incremental)
        self.assertGreater(A.read_json(A.AGENT/'knowledge-index-ingest.json')['parsed_inputs'], 1)
        # Modification and deletion are conservative full replays, never stale facts.
        A.write_json(added, {'observations':[row(3)]})
        changed = K.index()
        self.assertEqual(changed, K.index(rebuild=True))
        added.unlink()
        self.assertEqual(K.index(), K.index(rebuild=True))

    def test_corrupt_shared_warm_fact_fails_closed_even_with_cached_index(self):
        import receipts as R
        p = K.write_receipt({'kind':'test', 'observations':[], 'long_note':'x'*20000})
        K.index()
        node = next(R.fact_dir().rglob('*.json'))
        old = node.read_bytes()
        node.write_bytes(old+b' ')
        try:
            with self.assertRaisesRegex(ValueError,'Corrupt WARM fact'):
                K.index()
        finally:
            node.write_bytes(old)

    def test_output_composition_is_order_independent_and_unknown_is_not_duplicate(self):
        a={'Server.dll':{'effective_output_id':'server'},'Client.exe':{'effective_output_id':'client'}}
        self.assertEqual(K.output_identity(a),K.output_identity(dict(reversed(list(a.items())))))
        self.assertIsNone(K.output_identity({'Client.exe':{'effective_output_id':None}}))

    def test_immutable_receipts_global_outputs_and_negative_knowledge(self):
        fn = A.resolve(FUNC)
        r = {'function':FUNC,'suite':'engine','obj':fn['obj'],'tu':A.tu_key(fn['tu']),
             'round':1,'variant':'probe','family':'register order','verdict':'falsified',
             'conclusion':'Reversing loads preserves the residual.','effective_output_id':'same-output',
             'modules':{'Client.exe':{'status':'UNPROVEN','differing_bytes':4,'first_difference':21,
                                     'peer_losses':[],'strict':False}}}
        path = K.write_receipt({'suite':'engine','observations':[r]})
        before = path.read_bytes()
        with self.assertRaises(FileExistsError): K.write_receipt({'observations':[]},path)
        self.assertEqual(before,path.read_bytes())
        self.assertEqual(K.index()['outputs']['same-output'][0]['target'],K.target_id('engine',fn['obj'],FUNC))
        observed=next(row for row in E.history(FUNC) if row.get('effective_output_id')=='same-output')
        self.assertEqual(observed['conclusion'],r['conclusion'])
        with self.assertRaisesRegex(ValueError,'new_discriminator'):
            K.guard_family(fn,{'family':'register order'})
        K.guard_family(fn,{'family':'register order','new_discriminator':'Changed prototype evidence'})
        # No new shared JSONL, and the queried failure is from a single immutable receipt.
        self.assertFalse(list(A.EXPERIMENTS.rglob('*.jsonl')))

    def test_residual_clusters_and_insight_propagation(self):
        fn = A.resolve(FUNC)
        tid = K.target_id('engine',fn['obj'],FUNC)
        # Use an unresolved member so closure does not hide it from the cluster.
        q = {'id':'engine/test','suite':'engine','obj':'test.obj','function':'unresolved',
             'tu':A.tu_key(fn['tu']),'modules':['Client.exe'],
             'source_identity':A.sha((A.ROOT/fn['tu']['source']).read_bytes()),
             'build_identity':A.digest([A.inputs_digest(A.build_inputs()),None]),
             'residuals':{'Client.exe':{'class':'register allocation','shape_hash':'shared'}}}
        A.write_json(A.KNOWLEDGE/'test.json',q)
        K.write_receipt({'kind':'cluster','id':'register allocation:shared','insights':['Investigate common declaration context.']})
        index = K.index()
        self.assertIn('engine/test',[m['target'] for m in index['clusters']['register allocation:shared']['members']])
        self.assertEqual(index['clusters']['register allocation:shared']['insights'],['Investigate common declaration context.'])

    def test_plateau_filter_survives_compact_migration(self):
        import leverage
        fn=A.resolve(FUNC)
        rows=[{'function':FUNC,'suite':'engine','obj':fn['obj'],'round':n,
               'modules':{'Client.exe':{'status':'UNPROVEN','strict':False,'differing_bytes':4,
                  'first_difference':3,'peer_losses':[],'expected_rva':hex(fn['modules']['Client.exe']['expected'])}}}
              for n in range(1,13)]
        K.write_receipt({'observations':rows})
        plateau=leverage.plateau_histories()
        self.assertEqual(plateau['Client.exe',hex(fn['modules']['Client.exe']['expected'])]['stagnant_rounds'],11)

class LockTests(Base):
    def test_stale_lock_of_a_dead_process_is_reclaimed(self):
        lock = self.tmp / 'stale.lock'
        dead = subprocess.Popen([sys.executable, '-c', 'pass']); dead.wait()
        lock.write_text(str(dead.pid))
        with A.exclusive(lock):
            self.assertEqual(lock.read_text(), str(os.getpid()))
        self.assertFalse(lock.exists())
        lock.write_text('')                                    # no PID yet: a creator may still be writing it
        with self.assertRaises(A.LockHeld):
            with A.exclusive(lock):
                pass
        lock.write_text(str(os.getpid()))                      # live owner
        with self.assertRaises(A.LockHeld):
            with A.exclusive(lock):
                pass
        lock.unlink()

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
        self.assertIn(A.suites.manifest_path('engine', A.ROOT).relative_to(A.ROOT).as_posix(), r['publish'])
        self.assertIn('recon/state/Client.exe.tsv', r['publish'])

    def test_renderer_driver_gate_smoke(self):
        """Ordinary-source neutral maintenance traverses the real eight-image gate, never publishing."""
        ledger = A.ledgercheck.expand(A.ledgercheck.load())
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
        finally:
            P.T.publish = real
            A.configure(original_suite)

    def test_intel_symbol_normalization_still_rejects_a_code_byte_edit(self):
        import coff
        original=A.ROOT/'build/renderer/d3d.ren/d3d_particles.obj'
        if not original.exists(): self.skipTest('needs one renderer build in this checkout: python scripts/build_renderer.py')
        left=self.tmp/'intel-a/build/renderer/d3d.ren/d3d_particles.obj'
        right=self.tmp/'intel-b/build/renderer/d3d.ren/d3d_particles.obj'
        for p in (left,right): p.parent.mkdir(parents=True); p.write_bytes(original.read_bytes())
        self.assertTrue(P.same_object(left,right))
        data=bytearray(right.read_bytes()); obj=coff.CoffObj(data)
        section=next(s for s in obj.sections if s['flags'] & 0x20 and s['size'])
        data[section['ptr']] ^= 1; right.write_bytes(data)
        self.assertFalse(P.same_object(left,right))


class LedgerTests(Base):
    def test_library_game_guard_requires_full_images_and_native_proofs(self):
        import library_gate as LG
        names=[t[0] for t in LG.measure.TARGETS]
        def state():
            return {'images':{n:{'image':n,'report':{'functions':{'status':{'f|a.obj':'EXACT_MATCH'}}},
                                 'facts':[['f','a.obj',0x20,0x10,8,'SAME_ADDR_EXACT',1]]} for n in names}}
        base=state()
        with mock.patch.object(LG.PC,'Image',side_effect=lambda p:p), \
                mock.patch.object(LG.PC,'normalized',return_value=b'fixed image'):
            self.assertEqual(LG.game_guard(base,state()),[])
            bad=state();bad['images'].pop(names[0]);self.assertTrue(LG.game_guard(base,bad))
            bad=state();bad['images'][names[0]]['report']['functions']['status']['f|a.obj']='FUNCTION_MATCH_STRICT'
            self.assertTrue(LG.game_guard(base,bad))
            for field,value in ((3,0x14),(4,7),(1,'different.obj')):
                bad=state();bad['images'][names[0]]['facts'][0][field]=value
                self.assertTrue(LG.game_guard(base,bad))
        with mock.patch.object(LG.PC,'Image',side_effect=lambda p:p), \
                mock.patch.object(LG.PC,'normalized',side_effect=[b'old',b'new']*len(names)):
            self.assertTrue(LG.game_guard(base,state()))

    def test_library_object_guard_keeps_all_methods_and_relocations(self):
        import library_gate as LG
        oracle=self.tmp/'BareList.lib';oracle.write_bytes(b'fixture oracle')
        obj=self.tmp/'BareList.obj';obj.write_bytes(b'fixture candidate')
        facts={'rows':[{'class':'code','key':name,'size_ref':size,'status':'EXACT'} for name,size in LG.METHODS.items()]+
                      [{'class':'data','key':'data','size_ref':0,'status':'EXACT'},
                       {'class':'meta','key':'directives','size_ref':8,'status':'EXACT'}]}
        with mock.patch.object(LG.A.suites,'input_path',return_value=str(oracle)), \
                mock.patch.object(LG,'LIBRARY_SHA',A.sha(oracle.read_bytes())), \
                mock.patch.object(LG.OC,'load',return_value=[('BareList.obj',b'original')]), \
                mock.patch.object(LG.OC,'compare_objects',return_value=facts):
            self.assertEqual(LG.object_proof(obj),facts)
            diagnostic=dict(facts,_objs=(object(),object(),{},{}))
            with mock.patch.object(LG.OC,'compare_objects',return_value=diagnostic):
                result=LG.object_proof(obj)
                self.assertEqual(json.loads(A.json_bytes(result)),facts)
                self.assertIn('_objs',diagnostic)
            for index in (0,3,5,6):
                bad=json.loads(json.dumps(facts));bad['rows'][index]['status']='DIFF'
                with mock.patch.object(LG.OC,'compare_objects',return_value=bad):
                    with self.assertRaisesRegex(RuntimeError,'differ'):LG.object_proof(obj)
            bad=json.loads(json.dumps(facts));bad['rows'].pop(0)
            with mock.patch.object(LG.OC,'compare_objects',return_value=bad):
                with self.assertRaisesRegex(RuntimeError,'differ'):LG.object_proof(obj)

    def test_state_roundtrip_and_two_lane_merge(self):
        import subprocess
        ledger = A.ledgercheck.load()
        serialized = A.ledgercheck.state_files(ledger)
        for rel,data in serialized.items():
            self.assertEqual((A.ROOT/rel).read_bytes(),data)
        # Two independent promotion-shaped deltas in the same image, without commits/worktrees.
        module = 'Client.exe'
        base = serialized['recon/state/'+module+'.tsv']
        left,right = json.loads(json.dumps(ledger)),json.loads(json.dumps(ledger))
        left['images'][module].append(['aaa_lane_a.obj','?LaneA@@YAXXZ','0x100000',8,'EXACT_MATCH','lane-a.cpp'])
        right['images'][module].append(['zzz_lane_b.obj','?LaneB@@YAXXZ','0x100010',8,'EXACT_MATCH','lane-b.cpp'])
        paths = [self.tmp/name for name in ('left.tsv','base.tsv','right.tsv')]
        for p,b in zip(paths,(A.ledgercheck.state_files(left)['recon/state/'+module+'.tsv'],base,
                            A.ledgercheck.state_files(right)['recon/state/'+module+'.tsv'])): p.write_bytes(b)
        r = subprocess.run(['git','merge-file','-p',*[str(p) for p in paths]],capture_output=True)
        self.assertEqual(r.returncode,0,r.stderr)
        self.assertIn(b'?LaneA@@',r.stdout); self.assertIn(b'?LaneB@@',r.stdout)
        # Worker receipts add distinct paths; neither lane modifies canonical files.
        a = K.write_receipt({'kind':'handoff','lane':'lane-a','observations':[]})
        b = K.write_receipt({'kind':'handoff','lane':'lane-b','observations':[]})
        self.assertNotEqual(a,b)

    def test_rva_size_and_missing_rows_refuse(self):
        base = {'m': {'results': [{'obj': 'x.obj', 'func': 'f', 'status': 'EXACT_MATCH', 'rva': '0x10', 'size': 8}]}}
        for field, value in [('rva', '0x20'), ('size', 7), ('status', 'FUNCTION_MATCH_STRICT')]:
            changed = json.loads(json.dumps(base)); changed['m']['results'][0][field] = value
            self.assertTrue(A.ledgercheck.compare(base, changed))
        self.assertTrue(A.ledgercheck.compare(base, {}))

    def test_identity_migration_only_with_same_proof(self):
        L = A.ledgercheck
        old_key, new_key = ('m', 'a.obj', 'f'), ('m', 'b.obj', 'f')
        def st(*rows):
            return {'m': {'results': [dict(obj=o, func='f', rva=r, size=8, status=s) for o, r, s in rows]}}
        base = st(('a.obj', '0x10', 'EXACT_MATCH'))
        with mock.patch.object(L, 'identity_migrations', return_value={old_key: (new_key, '0x10', 8)}):
            self.assertEqual(L.compare(base, st(('b.obj', '0x10', 'EXACT_MATCH'))), [])
            # The old copy may stay emitted when it is no longer strict (e.g. a COMDAT copy not kept).
            self.assertEqual(L.compare(base, st(('a.obj', '0x10', 'IGNORED'), ('b.obj', '0x10', 'EXACT_MATCH'))), [])
            for new in [st(('a.obj', '0x10', 'IGNORED'), ('b.obj', '0x10', 'UNPROVEN')),
                        st(('a.obj', '0x10', 'IGNORED'), ('b.obj', '0x14', 'EXACT_MATCH')),
                        st(('a.obj', '0x10', 'IGNORED'))]:
                self.assertTrue(L.compare(base, new))
            self.assertTrue(L.compare(base, st(('b.obj', '0x10', 'EXACT_MATCH')), exact=True))
        with mock.patch.object(L, 'identity_migrations', return_value={old_key: (new_key, '0x20', 8)}):
            self.assertTrue(L.compare(base, st(('b.obj', '0x10', 'EXACT_MATCH'))))
            # A non-strict baseline row of a migrated identity (an unlocated duplicate copy, rva None)
            # carries no claim: nothing to move, nothing to refuse.
            self.assertEqual(L.compare(st(('a.obj', None, 'UNPROVEN')), st(('a.obj', None, 'UNPROVEN'))), [])
            self.assertEqual(L.compare(st(('a.obj', None, 'UNPROVEN')), {}), [])
        with mock.patch.object(L, 'identity_migrations', return_value={}):
            self.assertTrue(L.compare(base, st(('a.obj', '0x10', 'IGNORED'), ('b.obj', '0x10', 'EXACT_MATCH'))))


    def test_reviewed_correction_guards_fail_closed_and_count_no_gain(self):
        L = A.ledgercheck
        old, new = ('m','a.obj','old'), ('m','a.obj','new')
        def status(name='new', **changes):
            row = dict(obj='a.obj',func=name,rva='0x10',size=8,status='EXACT_MATCH')
            row.update(changes)
            return {'m':{'results':[row]}}
        base, good = status('old'), status()
        scope = dict(id='a.cpp',kind='TU',tus=[dict(source='a.cpp',obj='a.obj')],modules=['m'])
        with mock.patch.object(L,'identity_migrations',return_value={old:(new,'0x10',8)}):
            self.assertEqual(L.proof_key(old,L.rows(base)[old],L.rows(good)),new)
            self.assertEqual(L.compare(base,good),[])
            self.assertTrue(L.compare(base,good,exact=True))
            self.assertEqual(P.protect(base,good,scope),[])
            self.assertEqual(P.target_gate(base,good,scope),([],[],{'m':{'gains':[],'losses':[]}}))
            self.assertEqual(S.peer_delta(base,good,'m'),([],[]))
            feedback,_=SE.region_feedback({'status':good,'objects':{},'rc':0},{'status':base,'objects':{}},scope)
            counts=feedback['images']['m']['counts']
            self.assertEqual((counts['newly_strict'],counts['unchanged_strict'],counts['regressed']),(0,1,0))
            self.assertEqual(feedback['images']['m']['identity_corrections'],{'a.obj!old':'a.obj!new'})
            self.assertTrue(feedback['strict_safe_exploratory'])
            # An already accepted replacement copy must not become a false loss.
            duplicate = {'m':{'results':base['m']['results']+good['m']['results']}}
            self.assertEqual(S.peer_delta(duplicate,good,'m'),([],[]))
            for bad in ({'m':{'results':[]}}, status(rva='0x20'), status(size=7),
                        status(status='FUNCTION_MATCH_STRICT'), status(status='UNPROVEN'),
                        status(status='CODEGEN_EQUIVALENT'), status(obj='b.obj'),
                        {'other':good['m']}):
                with self.subTest(candidate=bad):
                    self.assertEqual(L.proof_key(old,L.rows(base)[old],L.rows(bad)),old)
                    self.assertTrue(L.compare(base,bad))
                    self.assertTrue(P.protect(base,bad,scope))
                    self.assertEqual(P.target_gate(base,bad,scope)[1],['m'])
                    self.assertIn('a.obj!old',S.peer_delta(base,bad,'m')[1])
            # Never hide a still-strict old key that has weakened or moved.
            still_old = {'m':{'results':status('old',status='FUNCTION_MATCH_STRICT')['m']['results']+good['m']['results']}}
            self.assertEqual(L.proof_key(old,L.rows(base)[old],L.rows(still_old)),old)
            self.assertTrue(L.compare(base,still_old))
            # Binding conflicts and fully verified vtables retain independent vetoes.
            conflicts = json.loads(json.dumps(good)); conflicts['m']['conflicts']={'new binding':[]}
            self.assertTrue(P.protect(base,conflicts,scope))
            vbase = json.loads(json.dumps(base));vbase['m']['vtables']=[dict(vtable='v',rva='0x40',slots=[[0,'f','0x10',True]])]
            self.assertTrue(P.protect(vbase,good,scope))
            # A renamed class keeps its vtable's address and targets; anything less is a loss.
            named = lambda *tables: dict(good, m=dict(good['m'], vtables=[dict(vtable=n,rva=r,slots=s) for n,r,s in tables]))
            slot = [[0,'g','0x10',True]]
            self.assertEqual(P.protect(vbase,named(('w','0x40',slot)),scope),[])
            for tables in ([('w','0x44',slot)],[('w','0x40',[[0,'g','0x14',True]])],[('w','0x40',[[0,'g','0x10',False]])],
                           [('w','0x40',slot+[[1,'h','0x20',True]])],[('w','0x40',slot),('x','0x40',slot)],
                           [('v','0x40',[[0,'f','0x10',False]]),('w','0x40',slot)]):
                self.assertTrue(P.protect(vbase,named(*tables),scope),tables)
            for protected in ('NOT_LINKED','IGNORED'):
                pbase=status('old',status=protected)
                self.assertTrue(P.protect(pbase,good,scope))
                self.assertEqual(P.target_gate(pbase,good,scope)[1],['m'])
        for moves in ({}, {old:(new,'0x20',8)}, {old:(new,'0x10',9)}):
            with mock.patch.object(L,'identity_migrations',return_value=moves):
                self.assertEqual(L.identity_target(old,L.rows(base)[old]),old)
                self.assertTrue(L.compare(base,good))
                self.assertTrue(P.protect(base,good,scope))
                self.assertEqual(P.target_gate(base,good,scope)[1],['m'])
                self.assertIn('a.obj!old',S.peer_delta(base,good,'m')[1])


class RegionTests(Base):
    def test_unwritten_packet_reports_only_unresolved_fragments(self):
        import context
        region = dict(kind='region', modules=['Client.exe'],
                      members=[{'rva':'0x68518','size':8,'inventory_rva':'0x68510'}])
        with mock.patch.object(K,'index',return_value={'targets':{'region':region}}):
            packet = context.region_packet(cluster='region')
        self.assertEqual(packet['functions'],region['members'])
        self.assertEqual(packet['unresolved_native_bytes'],{'Client.exe':8})

    def test_missing_native_anchor_stays_hot_without_inventing_emitted_or_unlocated_bytes(self):
        import context
        tu=A.find_tu(A.manifest(),'Huffman.cpp');obj=A.tu_obj(tu)
        decode='?Decode@Huffman@@QAEHPAXK0AAK@Z'
        funcs=[{'symbol':name,'tu':tu,'obj':obj,'modules':{'Client.exe':{'expected':rva,'not_linked':False}}}
               for name,rva in ((decode,0x27920),('unlocated',None),('inlined_unanchored',None))]
        scope={'id':A.tu_key(tu),'kind':'TU','tus':[tu],'functions':funcs,'modules':{'Client.exe':{}}}
        full={'Client.exe':{'results':[{'obj':obj,'func':'unlocated','size':16,'status':'UNPROVEN'}]}}
        index={'targets':{},'claims':{},'region_frontiers':{},'clusters':{}}
        # The anchor must stay unaccepted whatever the live ledger holds (Decode itself became strict in d2586d48).
        with mock.patch.object(K,'index',return_value=index), \
             mock.patch.object(A.ledgercheck,'load',return_value={'images':{}}), \
             mock.patch.object(K,'native_coverage',return_value=K.NativeCoverage({'images':{}},[],{})), \
             mock.patch.object(A,'resolve_scope',return_value=scope), \
             mock.patch.object(A,'read_status',return_value=full), \
             mock.patch.object(K,'record',side_effect=lambda fn,*args:{'id':fn['symbol']}), \
             mock.patch.object(S,'original_size',return_value=123) as native:
            packet=context.region_packet(tu_hint='Huffman.cpp')
        self.assertEqual({row['function'] for row in packet['unresolved']},{decode,'unlocated'})
        row=packet['functions'][0]['images']['Client.exe']
        self.assertEqual(row['status'],'NOT_EMITTED');self.assertFalse(row['accepted'])
        self.assertEqual(row['rva'],'0x27920');self.assertIn('not an emitted-body claim',row['location_basis'])
        self.assertEqual(packet['unresolved_native_bytes'],{'Client.exe':123})
        native.assert_called_once_with('Client.exe',0x27920)

    def test_local_correction_rechecks_original_extent_and_bytes(self):
        L=A.ledgercheck
        old,new=('m','a.obj','old'),('m','a.obj','new')
        row=dict(obj='a.obj',func='old',rva='0x10',size=5,status='EXACT_MATCH')
        base={'status':{'m':{'results':[row]}}}
        local={'status':base['status'],'objects':{'m':{'a.obj':'unused/a.obj'}}}
        scope={'tus':[{'source':'a.cpp','obj':'a.obj'}],'modules':['m']}
        code=bytes.fromhex('e900000000');mask=bytes([1,0,0,0,0])
        def run(body, moves, old_body=None):
            def lookup(path,sym): return old_body if sym=='old' else body if sym=='new' else None
            with mock.patch.object(L,'identity_migrations',return_value=moves), \
                    mock.patch.object(A,'module_config',return_value={'image':'mock'}), \
                    mock.patch.object(A.suites,'input_path',return_value='mock'), \
                    mock.patch.object(S,'obj_function',side_effect=lookup), \
                    mock.patch.object(S,'image_text',return_value=(0x10,code+bytes.fromhex('c3')+bytes(192))), \
                    mock.patch.object(S,'original_size',return_value=198):
                return SE.local_discriminator([local],base,scope)
        moves={old:(new,'0x10',5)}
        body=(None,0,code,mask,[])
        self.assertIsNone(run(body,moves))
        for bad in (None,(None,0,b'\xc3'+code[1:],mask,[]),
                    (None,0,code[:-1],mask[:-1],[]),(None,0,code+b'\xc3',mask+b'\x01',[])):
            self.assertEqual(run(bad,moves)['known_strict_byte_losses'],['m:a.obj!old'])
        for wrong in ({},{old:(new,'0x20',5)},{old:(new,'0x10',6)}):
            self.assertEqual(run(body,wrong)['known_strict_byte_losses'],['m:a.obj!old'])
        changed_old=(None,0,b'\xc3'+code[1:],mask,[])
        self.assertEqual(run(body,moves,old_body=changed_old)['known_strict_byte_losses'],['m:a.obj!old'])

    def test_object_lookup_keeps_anonymous_global_section_identity_and_relocations(self):
        import coff, objmatch
        path = self.tmp / 'ima.obj'
        path.write_bytes(b'fixture')
        obj = mock.Mock()
        obj.symbols = [{'index': 42, 'name': 'handler'}]
        obj.relocs.return_value = [(1, 42, 6)]
        code, mask = bytes.fromhex('e900000000'), bytes([1, 0, 0, 0, 0])
        sections = [(3, '.text', [('named',)], b'\xc3', b'\x01'),
                    (14, '.text$x', [], code, mask)]
        with mock.patch.object(coff, 'CoffObj', return_value=obj), \
                mock.patch.object(objmatch, 'patterns', return_value=sections):
            self.assertEqual(S.obj_function(path, '.text$x#15'),
                             (obj, 14, code, mask, [(1, 'handler')]))
            self.assertEqual(S.obj_function(path, 'named')[1:4], (3, b'\xc3', b'\x01'))
            for wrong in ('.text$x#2', '.text$x#14', '.text#15', '.text$x#16', 'missing'):
                self.assertIsNone(S.obj_function(path, wrong), wrong)

    def local_stub_gate(self, code, mask, missing=False):
        # Fixture: VC5 /O1 emits this five-byte relocated initializer jump and
        # the following one-byte ret for an ordinary empty-ctor global object.
        # These bytes stay in the mock image; no oracle/build is modified.
        stub = bytes.fromhex('e900000000')
        row = dict(obj='a.obj',func='initializer',rva='0x10',size=5,status='EXACT_MATCH')
        base = {'status':{'m':{'results':[row]}}}
        local = {'status':base['status'],'objects':{'m':{'a.obj':'unused/a.obj'}}}
        scope = {'tus':[{'source':'a.cpp','obj':'a.obj'}],'modules':['m']}
        body = None if missing else (None,0,code,mask,[])
        with mock.patch.object(A,'module_config',return_value={'image':'mock'}), \
                mock.patch.object(A.suites,'input_path',return_value='mock'), \
                mock.patch.object(S,'obj_function',return_value=body), \
                mock.patch.object(S,'image_text',return_value=(0x10,stub+bytes.fromhex('c3')+bytes(192))), \
                mock.patch.object(S,'original_size',return_value=198):
            return SE.local_discriminator([local],base,scope)

    def test_local_gate_uses_accepted_extent_when_inventory_coalesces_neighbors(self):
        self.assertIsNone(self.local_stub_gate(bytes.fromhex('e900000000'),bytes([1,0,0,0,0])))

    def test_local_gate_rejects_changed_instruction_missing_body_and_size(self):
        stub = bytes.fromhex('e900000000');mask=bytes([1,0,0,0,0])
        for code,keep,missing in [(bytes([stub[0]^1])+stub[1:],mask,False),
                                  (stub[:-1],mask[:-1],False),
                                  (stub+bytes.fromhex('c3'),mask+bytes([1]),False),
                                  (stub,mask,True)]:
            with self.subTest(size=len(code),missing=missing):
                result=self.local_stub_gate(code,keep,missing)
                self.assertEqual(result['known_strict_byte_losses'],['m:a.obj!initializer'])

    def test_local_gate_still_defers_relocated_operand_binding_to_full_verifier(self):
        self.assertIsNone(self.local_stub_gate(bytes.fromhex('e901020304'),bytes([1,0,0,0,0])))

    def test_source_artifact_keeps_only_separated_unique_hunks(self):
        man=A.manifest(); tu=A.find_tu(man,'Huffman.cpp')
        with S.tree(label='hunk-replay') as root:
            before=(root/tu['source']).read_bytes()
            after=before.replace(b'// Masks that clear bit n of a byte.',b'// OURS: hunk control near start.').replace(
                         b'static HBNode* PopSmallest(CMoArray<HBNode*> &nodes)\r\n{',
                         b'// OURS: hunk control near end.\r\nstatic HBNode* PopSmallest(CMoArray<HBNode*> &nodes)\r\n{')
            if after.count(b'hunk control near end')==0:
                after+=b'\n// OURS: hunk control near end.\n'
            patch=SE.source_artifact(tu,before,after)
            self.assertGreaterEqual(len(patch['edits']),2)
            self.assertLess(len(A.json_bytes(patch)),len(before))
            replay=A.apply_patch(root,man,tu,patch)
            self.assertEqual(replay[tu['source']],after)

    def test_multi_tu_cluster_uses_all_owning_contexts(self):
        import context
        tus=[A.find_tu(A.manifest(),name) for name in ('Huffman.cpp','bindmgr.cpp')]
        K.write_receipt({'kind':'cluster','id':'test:two-tus',
                        'sources':[tus[0]['source']],'members':[], 'insights':['Reviewed common interface scope.']})
        K.write_receipt({'kind':'cluster','id':'test:two-tus',
                        'sources':[t['source'] for t in tus],'members':[]})
        scope=A.resolve_scope(cluster='test:two-tus')
        self.assertEqual(len(scope['tus']),2)
        self.assertEqual(K.index()['clusters']['test:two-tus']['sources'],[t['source'] for t in tus])
        self.assertEqual(set(scope['modules']),{'Server.dll','Client.exe'})
        self.assertEqual(len(context.region_packet(cluster='test:two-tus')['owning_tus']),2)
        with S.tree(label='cluster-test') as root:
            edits=[]
            for t in tus:
                data=(root/t['source']).read_bytes(); text=data.decode('latin-1')
                old=next(line for line in text.splitlines(True) if line.strip())
                edits.append({'file':t['source'],'base_sha256':A.sha(data),'old':old,'new':old+'// OURS: cluster control.\n'})
            patch=self.tmp/'cluster-patch.json'; A.write_json(patch,{'edits':edits})
            changed,*_=SE.region_candidate(root,A.manifest(),scope,patch,True)
            self.assertEqual(set(changed),{t['source'] for t in tus})

    def test_unmapped_region_is_research_packet(self):
        import context
        A.write_json(A.KNOWLEDGE/'unwritten.json',{'id':'regions:unwritten','kind':'region',
                   'members':[{'rva':'0x10','name':'uncertain'}],'modules':['Client.exe'],'sources':[],
                   'seed_support':{'source':'analysis/leverage.json'}})
        self.assertTrue(context.region_packet(cluster='regions:unwritten')['blockers'])
        with self.assertRaisesRegex(ValueError,'confirmed source ownership'):
            A.resolve_scope(cluster='regions:unwritten')

    def test_region_local_discriminator_skips_known_strict_loss(self):
        scope=A.resolve_scope(tu_hint='bindmgr.cpp')
        # Bytes, not read_text: universal newlines would turn bindmgr.cpp's CRLF into LF and trip the churn guard.
        original=(A.ROOT/scope['tus'][0]['source']).read_bytes().decode('latin-1')
        candidate=self.write('region-wrong.cpp',original.replace('return BIND_CANTFINDMODULE;','return BIND_CANTFINDMODULE + 7;'))
        _,result=SE.search_region([candidate],tu_hint='bindmgr.cpp',meta={'family':'test local rejection'},quiet=True)
        receipt=K.read_receipt(result['result_file'])
        self.assertEqual(receipt['summaries'][0]['stage'],'local-TU/accepted-byte-loss')
        self.assertEqual(receipt['summaries'][0]['build']['stages'],1)
        self.assertFalse(receipt['summaries'][0]['feedback']['strict_safe_exploratory'])

    @unittest.skipIf(FAST,'--fast')
    def test_region_full_gate_keeps_all_eight_protections(self):
        scope = A.resolve_scope(tu_hint='Huffman.cpp')
        candidate = self.tmp/'region-neutral.cpp'
        candidate.write_bytes((A.ROOT/scope['tus'][0]['source']).read_bytes()+b'\n// OURS: neutral region gate smoke.\n')
        before = A.canonical_inputs()
        with mock.patch.object(P.T,'publish',side_effect=AssertionError('dry run must not publish')):
            result = P.promote(None,candidate,tu_hint='Huffman.cpp',verify_only=True,allow_neutral=True)
        self.assertEqual(result['kind'],'TU')
        self.assertEqual(set(result['baseline']),set(A.ledgercheck.load()['images']))
        self.assertEqual(result['region_feedback']['protected_failures'],[])
        self.assertEqual(before,A.canonical_inputs())

    def test_scope_packet_search_dedupe_and_handoff(self):
        import context
        scope = A.resolve_scope(tu_hint='Huffman.cpp')
        self.assertEqual(set(scope['modules']),{'Server.dll','Client.exe'})
        self.assertGreater(len(scope['functions']),1)
        packet = context.region_packet(tu_hint='Huffman.cpp')
        self.assertEqual(packet['kind'],'TU')
        self.assertIn('functions',packet); self.assertIn('unresolved_native_bytes',packet)
        original = (A.ROOT/scope['tus'][0]['source']).read_bytes()
        a,b = self.tmp/'region-a.cpp',self.tmp/'region-b.cpp'
        a.write_bytes(original+b'\n// OURS: test spelling A.\n')
        b.write_bytes(original+b'\n// OURS: test spelling B.\n')
        rows,result = SE.search_region([a],tu_hint='Huffman.cpp',meta={'lane':'test','family':'comment control'},quiet=True)
        receipt = K.read_receipt(result['result_file'])
        self.assertTrue(receipt['summaries'][0]['feedback']['strict_safe_exploratory'])
        self.assertIn('handoff',receipt)
        rows,second = SE.search_region([b],tu_hint='Huffman.cpp',meta={'lane':'test','family':'comment control'},quiet=True)
        reused = K.read_receipt(second['result_file'])
        self.assertEqual(reused['summaries'][0]['stage'],'identical-region/regression-reused')
        self.assertEqual(receipt['summaries'][0]['region_output_id'],reused['summaries'][0]['region_output_id'])
        self.assertEqual(len(reused['summaries'][0]['feedback']['protected_failures']),0)

    def test_region_patch_may_edit_shared_headers(self):
        scope = A.resolve_scope(tu_hint='Huffman.cpp')
        tu = scope['tus'][0]
        with S.tree(label='region-shared-test') as root:
            man = A.manifest()
            shared = next(f for f in sorted(A.include_closure(root, root / A.tu_text_path(tu), A.tu_include_dirs(root, man, tu)))
                          if f in A.shared_headers(root) and f not in A.private_files(root, man, tu))
            data = (root / shared).read_bytes()
            line = next(l for l in data.decode('latin-1').splitlines() if l.strip())
            patch = self.tmp / 'shared.json'
            A.write_json(patch, {'edits': [{'file': shared, 'base_sha256': A.sha(data), 'old': line,
                                            'new': line + ' '}]})
            changed, *_ = SE.region_candidate(root, man, scope, patch, True)
            self.assertEqual(set(changed), {shared})
            consumers = A.affected_tus(root, [shared])
            self.assertIn(tu, consumers)
            self.assertGreater(len(consumers), 1)              # a shared header has several consumers

    def test_seed_stores_a_clean_build_once(self):
        obj = self.tmp/'x.obj'; obj.write_bytes(b'obj')
        r = {'rc':0,'status':{'M':{'results':[]}},'objects':{'M':{'x.obj':str(obj)}},'tools':{},'log':''}
        with mock.patch.object(E,'BASELINES',self.tmp/'baselines'):
            d = E.seed(r,{'recon/a.cpp':'1'})
            meta = json.loads((self.tmp/'baselines'/d/'baseline.json').read_text())
            self.assertEqual((self.tmp/'baselines'/d/'M'/'x.obj').read_bytes(), b'obj')
            self.assertEqual(meta['digest'], d)
            obj.write_bytes(b'changed')
            self.assertEqual(E.seed(r,{'recon/a.cpp':'1','recon/state/x.tsv':'2'}), d)   # state is not a build input
            self.assertEqual((self.tmp/'baselines'/d/'M'/'x.obj').read_bytes(), b'obj')  # first writer wins
            with self.assertRaises(ValueError):
                E.seed(dict(r,rc=1),{'recon/a.cpp':'1'})

    def test_tu_set_claims_every_listed_tu(self):
        one = A.resolve_scope(tu_hint='Huffman.cpp')
        both = A.resolve_scope(tu_hint='Huffman.cpp, bindmgr.cpp,Huffman.cpp')
        self.assertEqual([A.tu_key(t) for t in both['tus']],
                         [A.tu_key(one['tus'][0]), A.tu_key(A.find_tu(A.manifest(), 'bindmgr.cpp'))])
        self.assertTrue(both['id'].startswith('tuset-'))
        self.assertTrue(set(one['modules']) <= set(both['modules']))
        patch = self.tmp/'set.json'
        with S.tree(label='tuset-patch-test') as root:
            man = A.manifest()
            rel = A.tu_text_path(both['tus'][1])
            data = (root/rel).read_bytes()
            line = next(l for l in data.decode('latin-1').splitlines() if l.strip())
            A.write_json(patch,{'edits':[{'file':rel,'base_sha256':A.sha(data),'old':line,'new':line+' '}]})
            changed, *_ = SE.region_candidate(root,man,both,patch,True)
            self.assertEqual(set(changed),{rel})
            with self.assertRaisesRegex(ValueError,'outside claimed'):
                SE.region_candidate(root,man,one,patch,True)

    def test_region_patch_cannot_escape_claimed_tu(self):
        scope = A.resolve_scope(tu_hint='Huffman.cpp')
        patch = self.tmp/'escape.json'
        A.write_json(patch,{'edits':[{'file':'recon/engine/DE/win/bindmgr.cpp','base_sha256':'0'*64,'old':'x','new':'y'}]})
        with S.tree(label='region-patch-test') as root:
            with self.assertRaisesRegex(ValueError,'outside claimed'):
                SE.region_candidate(root,A.manifest(),scope,patch,True)

    def test_frontier_counts_target_regression_as_unsafe(self):
        rows = [{'round':1,'modules':{'Server.dll':{'status':'UNPROVEN','baseline_status':'EXACT_MATCH',
                 'strict':False,'peer_losses':[],'differing_bytes':1,'first_difference':3},
                 'Client.exe':{'status':'EXACT_MATCH','baseline_status':'UNPROVEN','strict':True,
                 'peer_losses':[],'differing_bytes':0,'first_difference':None}}}]
        self.assertTrue(K.unsafe(rows[0]))
        self.assertFalse(G.classify_rounds(rows)[1])


_LOCKS = {}


def setUpModule():
    # Tests must never take the production promotion lock: a running suite would refuse real promotions.
    _LOCKS['dir'] = Path(tempfile.mkdtemp(prefix='agent-locks-'))
    _LOCKS['saved'] = (A.LOCK, A.RECOVERY_LOCK)
    A.LOCK, A.RECOVERY_LOCK = _LOCKS['dir'] / 'promotion.lock', _LOCKS['dir'] / 'promotion-recovery.lock'


def tearDownModule():
    A.LOCK, A.RECOVERY_LOCK = _LOCKS['saved']
    shutil.rmtree(_LOCKS['dir'], ignore_errors=True)


class FindTuExactKeyTests(unittest.TestCase):
    def test_exact_key_selects_unqualified_entry(self):
        man={'translation_units':[{'source':'r/common/drawsprite.cpp'},
                                  {'source':'r/common/drawsprite.cpp','obj':'drawsprite_xform.obj'}]}
        self.assertEqual(A.find_tu(man,'r/common/drawsprite.cpp'), man['translation_units'][0])
        self.assertEqual(A.find_tu(man,'r/common/drawsprite.cpp@drawsprite_xform.obj'), man['translation_units'][1])


if __name__ == '__main__':
    argv = [a for a in sys.argv if a != '--fast']
    unittest.main(argv=argv, verbosity=2, warnings='ignore')
