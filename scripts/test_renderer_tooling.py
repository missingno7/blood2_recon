"""Renderer diagnostic regressions; run: python scripts/test_renderer_tooling.py [-v].

Compile commands are recorded from the unchanged renderer builder for every module/TU.
Real try checks are sequential and bounded; SQLite concurrency tests use no compilers.
"""
import contextlib, io, json, os, sqlite3, subprocess, sys, tempfile, threading, time, unittest
from pathlib import Path
from unittest.mock import patch

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path[:0] = [str(HERE), str(HERE/'agent')]
import agentlib as A
import build_renderer as BR
import compiler_kb as KB
import receipt_index as I
import suites
import vc5phase as V


class RendererCommands(unittest.TestCase):
    def test_every_renderer_command_equals_builder_including_env_and_cwd(self):
        man = suites.manifest('renderer')
        calls = []
        class Recorder:
            def run(self, cmd, **kw):
                calls.append((cmd, kw['env'], kw['cwd']))
                return subprocess.CompletedProcess(cmd, 1, stdout='', stderr='recorded')
        with tempfile.TemporaryDirectory() as root, patch.object(BR, 'ROOT', root), patch.object(BR, 'compile_process', Recorder().run):
            for mod, cfg in man['modules'].items():
                tus = [t for t in man['translation_units'] if mod in t['modules']]
                out = os.path.join(root, 'build', 'renderer', mod)
                BR.compile_module(mod, cfg, man, out, tus)
                want = []
                for tu in tus:
                    src = os.path.join(root, tu['source'])
                    obj = os.path.join(out, suites.object_name(tu))
                    env, cmd = V._cmdline(man, tu, mod, root=root, exact=True)
                    if not tu.get('toolchain', {}).get(mod):
                        obj = suites.relative_object(obj, os.path.dirname(src))
                    want.append((cmd + ['/c', '/Fo' + obj, os.path.basename(src)], env, os.path.dirname(src)))
                self.assertEqual(calls, want, mod)
                calls.clear()

    def test_intel_commands_do_not_contain_the_location_of_the_repository(self):
        man = suites.manifest('renderer')
        commands = []
        for root in ('C:/r', 'C:/a/much/longer/folder/name/for/the/same/repository'):
            commands.append([V._cmdline(man, t, m, root=root, exact=True)[1] for t in man['translation_units'] for m in t['modules']
                             if not t.get('toolchain', {}).get(m)])
        self.assertTrue(commands[0])
        self.assertEqual(*commands)

    def test_renderer_overrides_and_include_order(self):
        man = suites.manifest('renderer')
        tu = next(t for t in man['translation_units'] if t.get('object') == 'transform_q')
        cfg = man['modules']['soft.ren']
        with patch.dict(cfg, include_dirs=['recon/extra']):
            _, cmd = V._cmdline(man, tu, 'soft.ren', exact=True)
        self.assertTrue(cmd[0].lower().endswith('icl.exe'))
        self.assertIn('-Qip', man['modules']['soft.ren'].get('cflags', man.get('cflags', '')).split())
        self.assertNotIn('-Qip', cmd)                   # the unit's own flags replace the image's
        self.assertEqual([c for c in cmd if c.startswith('/D')], ['/DWIN32','/DRENDERER_SOFT','/DXFORM_PART=1'])
        self.assertEqual([cmd[i+1] for i,c in enumerate(cmd) if c == '/I'],
                         [suites.relative_include(V.ROOT, d, tu['source']) for d in tu.get('include_dirs', man['include_dirs']) + ['recon/extra']])
        overrides = [t for t in man['translation_units'] if t.get('toolchain')]
        self.assertTrue(overrides)
        for t in overrides:
            for mod, tc in t['toolchain'].items():
                env, cmd = V._cmdline(man,t,mod,exact=True)
                self.assertEqual(env,V.toolchain_env(tc,man['modules'][mod].get('dx')))
                self.assertTrue(cmd[0].lower().endswith(t.get('compiler',{}).get(mod,'cl.exe')))

    def test_module_and_object_select_renderer_tu(self):
        man, tu = V._tu('soft.ren','transform_s.obj')
        self.assertEqual(tu['defines']['soft.ren'],['XFORM_PART=2'])
        self.assertEqual(man['modules']['soft.ren']['compiler'],'icl.exe')


class RendererResolution(unittest.TestCase):
    def tearDown(self):
        A.configure('engine')

    def test_all_locator_forms_and_modules(self):
        A.configure('renderer')
        sym='?r_InitFrame@@YAHPAUSceneDesc_t@@PAVTLVertex@@@Z'
        for text in (sym,'r_InitFrame','common_draw.obj!r_InitFrame','common_draw.obj!'+sym,'d3d.ren:0x135c0'):
            fn=A.resolve(text,module='d3d.ren')
            self.assertEqual(fn['symbol'],sym)
            self.assertEqual(fn['obj'],'common_draw.obj')
            self.assertEqual(fn['modules']['d3d.ren']['expected'],0x135c0)
        self.assertEqual(A.resolve('d3d.ren:0x16010')['obj'],'common_init.obj')
        self.assertEqual(A.resolve('d3d_Init',module='d3d.ren')['modules']['d3d.ren']['expected'],0x16010)

    def test_regex_locator_and_no_cached_status(self):
        A.configure('renderer')
        name='___sti__common_draw_cpp_1234'
        tu={'source':'recon/test.cpp','object':'test','modules':['d3d.ren'],
            'functions':{'d3d.ren':{'re:^___sti__common_draw_cpp_':'0x1234','r_Foo':'0x5678'}}}
        man={'modules':{'d3d.ren':{}},'translation_units':[tu]}
        with patch.object(A,'read_status',return_value={}):
            fn=A.resolve(name,module='d3d.ren',man=man)
            self.assertEqual(fn['modules']['d3d.ren']['expected'],0x1234)
            sym='?r_Foo@@YAXXZ'
            self.assertEqual(A.resolve(sym,module='d3d.ren',man=man)['modules']['d3d.ren']['expected'],0x5678)
        self.assertEqual(A.resolve_symbol('r_Foo',['?r_Foo@@YAXXZ']),'?r_Foo@@YAXXZ')
        self.assertIsNone(A.resolve_symbol('r_Foo',['?r_Foo@@YAXXZ','?r_Foo@@YAXH@Z']))
        self.assertEqual(A.resolve_symbol('re:^___sti__common_draw_cpp_',[name]),name)

    def test_regex_identity_survives_different_module_and_path_hashes(self):
        A.configure('renderer')
        locator='re:^___sti__common_draw_cpp_'
        native='___sti__common_draw_cpp_retailhash'
        sdk='___sti__common_draw_cpp_sdkhash'
        tu={'source':'recon/test.cpp','object':'test','modules':['d3d.ren','d3d.ren@sdk24.2a'],
            'functions':{'d3d.ren':{locator:'0x1000'},'d3d.ren@sdk24.2a':{locator:'0x2000'}}}
        man={'modules':{'d3d.ren':{},'d3d.ren@sdk24.2a':{}},'translation_units':[tu]}
        status={'d3d.ren':{'results':[{'obj':'test.obj','func':native}]},
                'd3d.ren@sdk24.2a':{'results':[{'obj':'test.obj','func':sdk}]}}
        with patch.object(A,'read_status',return_value=status):
            for text in ('test.obj!'+locator,'test.obj!'+native,'d3d.ren:0x1000'):
                fn=A.resolve(text,man=man)
                self.assertEqual(fn['symbol'],locator)
                self.assertEqual(fn['modules']['d3d.ren@sdk24.2a']['expected'],0x2000)

    def test_ambiguity_scoped_by_module_and_object(self):
        one={'source':'recon/a.cpp','modules':['d3d.ren'],'functions':{'d3d.ren':{'Foo':'0x1000'}}}
        two={'source':'recon/b.cpp','modules':['soft.ren'],'functions':{'soft.ren':{'Foo':'0x2000'}}}
        man={'modules':{'d3d.ren':{},'soft.ren':{}},'translation_units':[one,two]}
        with patch.object(A,'read_status',return_value={}):
            with self.assertRaisesRegex(ValueError,'Ambiguous'):
                A.resolve('Foo',man=man)
            self.assertEqual(A.resolve('Foo',module='d3d.ren',man=man)['obj'],'a.obj')
            self.assertEqual(A.resolve('b.obj!Foo',man=man)['obj'],'b.obj')

    def test_explicit_manifest_locators_remain_primary(self):
        import copy
        A.configure('renderer')
        man=copy.deepcopy(A.manifest())
        tu=next(t for t in man['translation_units'] if t['source'].endswith('common_draw.cpp'))
        tu['functions']['d3d.ren']['r_InitFrame']='0x12345'
        fn=A.resolve('r_InitFrame',module='d3d.ren',man=man)
        self.assertEqual(fn['modules']['d3d.ren']['expected'],0x12345)

    def test_automatic_suite_selection_preserves_engine_default(self):
        A.configure_query(module='d3d.ren')
        self.assertEqual(A.SUITE,'renderer')
        A.configure_query(func='d3d.ren@sdk24.2a:0x14b00')
        self.assertEqual(A.SUITE,'renderer')
        A.configure_query(func='r_InitFrame')
        self.assertEqual(A.SUITE,'renderer')
        A.configure_query(func='bm_BindModule')
        self.assertEqual(A.SUITE,'engine')
        A.configure_query()
        self.assertEqual(A.SUITE,'engine')


class ReceiptConcurrency(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root=Path(self.tmp.name)
        self.patcher=patch.object(A,'AGENT',self.root/'agent')
        self.patcher.start()
        self.addCleanup(self.patcher.stop)
        self.path=A.AGENT/'knowledge-inputs.sqlite'
        self.src=self.root/'receipt.json'
        self.src.write_text('{}')
        with I.inputs([]) as inp:
            inp.complete()

    def test_reader_during_writer_and_commit_retries(self):
        ready=threading.Event()
        errors=[]
        def writer():
            try:
                db=sqlite3.connect(self.path)
                db.execute('BEGIN IMMEDIATE')
                db.execute('INSERT INTO inputs VALUES (?,?,?,?)',('concurrent',1,1,'hash'))
                ready.set()
                time.sleep(0.6)
                db.commit()
                db.close()
            except BaseException as e:
                errors.append(e)
                ready.set()
        thread=threading.Thread(target=writer)
        thread.start()
        try:
            self.assertTrue(ready.wait(2))
            with I.inputs([self.src]) as inp:
                hashes,added,unchanged=inp.scan()
                self.assertEqual(added,[self.src])
                self.assertTrue(unchanged)
                self.assertEqual(hashes[str(self.src)],A.sha(b'{}'))
                with self.assertRaisesRegex(sqlite3.OperationalError,'readonly'):
                    inp.db.execute('DELETE FROM inputs')
                inp.complete()
        finally:
            thread.join(3)
        self.assertFalse(thread.is_alive())
        self.assertFalse(errors,errors)
        with contextlib.closing(sqlite3.connect(self.path)) as db:
            self.assertEqual(db.execute('PRAGMA journal_mode').fetchone()[0],'wal')
            self.assertEqual({r[0] for r in db.execute('SELECT path FROM inputs')},{'concurrent',str(self.src),I._REPLAY})
        with I.inputs([self.src]) as inp:
            self.assertFalse(inp.scan()[2])

    def test_scan_and_parse_never_hold_writer_lock_and_abort_publishes_nothing(self):
        with I.inputs([self.src]) as inp:
            inp.scan()
            with contextlib.closing(sqlite3.connect(self.path,timeout=.1)) as writer:
                writer.execute('BEGIN IMMEDIATE')
                writer.execute('INSERT INTO facts VALUES (?,?,?)',('other',1,1))
        with contextlib.closing(sqlite3.connect(self.path)) as db:
            self.assertEqual(db.execute('SELECT COUNT(*) FROM inputs').fetchone()[0],0)

    def test_complete_rolls_back_on_failure(self):
        with I.inputs([self.src]) as inp:
            inp.scan()
            inp.dependencies['fail']=('fail',1,1)
            with contextlib.closing(sqlite3.connect(self.path)) as db:
                db.execute("CREATE TRIGGER refuse BEFORE INSERT ON facts BEGIN SELECT RAISE(ABORT, 'test refusal'); END")
            with self.assertRaises(sqlite3.IntegrityError):
                inp.complete()
        with contextlib.closing(sqlite3.connect(self.path)) as db:
            self.assertEqual(db.execute('SELECT COUNT(*) FROM inputs').fetchone()[0],0)

    def test_backoff_is_bounded_and_other_errors_are_not_retried(self):
        calls=[]
        def locked():
            calls.append(1)
            raise sqlite3.OperationalError('database is locked')
        start=time.monotonic()
        with patch.object(I,'BUSY_SECONDS',.07), self.assertRaises(sqlite3.OperationalError):
            I._retry(locked)
        self.assertGreater(len(calls),1)
        self.assertLess(time.monotonic()-start,.5)
        def corrupt():
            raise sqlite3.OperationalError('database disk image is malformed')
        with self.assertRaisesRegex(sqlite3.OperationalError,'malformed'):
            I._retry(corrupt)


class Diagnostics(unittest.TestCase):
    def test_debug_sibling_renderer_error_explains_scope(self):
        import debug_sibling as debug
        with self.assertRaisesRegex(SystemExit,'Server-side engine functions only'):
            debug.server_rva('r_InitFrame')

    def test_canonical_try_rows_match_ledger(self):
        ledger=A.ledgercheck.load()
        cases=[('r_ClearLitPolyList','d3d.ren','common_draw.obj'),
               ('r_IsAlphaBlendEnabled','d3d.ren','d3d_model_backend.obj'),
               ('renderer_visit_pvs.obj!VisitPVS','d3d.ren','renderer_visit_pvs.obj'),
               ('r_ClearLitPolyList','soft.ren','common_draw.obj'),
               ('r_ClearLitPolyList','d3d.ren@sdk24.2a','common_draw.obj'),
               ('r_ClearLitPolyList','soft.ren@sdk24.2a','common_draw.obj'),
               ('bm_BindModule','Client.exe','bindmgr.obj'),('bm_BindModule','Server.dll','bindmgr.obj')]
        for func,mod,obj in cases:
            with self.subTest(module=mod,func=func):
                p=subprocess.run([sys.executable,str(HERE/'compiler_kb.py'),'try',func,'--module',mod,'--peers','--lines','2'],
                                 capture_output=True,text=True,timeout=45,cwd=ROOT)
                self.assertEqual(p.returncode,0,p.stderr)
                r=json.loads(p.stdout)[mod]
                self.assertEqual(r.get('differing_bytes'),0,r)
                peers=r['peers']
                accepted=sum(row[0]==obj for row in ledger['images'][mod])
                # The report binds one object alone. These four use variables that other units own, which only a build of
                # the whole module can bind (the gate does); their bytes are equal.
                elsewhere=['?MatVMul_InPlace_H@@YAMPAUDMatrix@@PAV?$_CVector@M@@@Z','?ours_ClipLineSegment@@YAHPAVTLVertex@@K@Z',
                           '?r_DrawModelBox@@YAXXZ','?r_DrawModelShadows@@YAXPAUDMatrix@@@Z'] if obj=='d3d_model_backend.obj' else []
                # Not accepted in this comparison image.
                unproven=['?r_InitFrame@@YAHPAUSceneDesc_t@@PAVTLVertex@@@Z'] if (mod,obj)==('soft.ren@sdk24.2a','common_draw.obj') else []
                self.assertEqual(peers['still_not_strict'],elsewhere+unproven,r)
                accepted-=len(elsewhere)
                self.assertEqual((peers['strict_before'],peers['strict_after']),(accepted,accepted),r)
                self.assertEqual((peers['gained'],peers['lost']),([],[]))


if __name__=='__main__':
    unittest.main(verbosity=2)
