"""OURS: tests of the gate-layout compile path of compiler_kb.py try / vc5phase.py scan|bisect|listing.

  python scripts/test_vc5phase_faithful.py [-v]

The pure helpers (exact command, overlays, absolute-include warnings, scratch-tree leases) need no compiler. One test
compiles a TU of the checkout twice -- through vc5phase._compile_tu (what `try`/`scan` do) and through the gate's worker
(scripts/agent/scratch.build -> build_engine.py) in the same tree -- and requires identical objects, and one compiles a
header overlay that must break the build, proving the compiler reads the overlay through its canonical include path.
"""
import os, sys, tempfile, unittest
from pathlib import Path

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, 'agent'))
import suites
import vc5phase as V

TU = 'recon/engine/units/engine_avp2/SoundInstance.cpp'       # a TU with several shared headers, ~0.3 s to compile
HEADER = 'recon/engine/include/engine_avp2/soundmgr.h'


def engine_tu():
    man = suites.manifest('engine', V.ROOT)
    return man, next(t for t in man['translation_units'] if t['source'] == TU)


def write(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(data)


class ExactCommand(unittest.TestCase):
    def test_exact_command_is_the_build_scripts_command(self):
        man, tu = engine_tu()
        root = os.path.join(tempfile.gettempdir(), 'no-such-scratch-root')
        env, cmd = V._cmdline(man, tu, 'Client.exe', root=root, exact=True)
        dirs = [cmd[i + 1] for i, x in enumerate(cmd) if x == '/I']
        # build_engine.py: one /I per include dir of the TU (or of the manifest), resolved against the tree root, and no
        # /I of the TU's own directory (the TU is compiled from there by base name)
        want = [suites.include_path(root, d) for d in tu.get('include_dirs', man['include_dirs'])]
        self.assertEqual(dirs, want)
        self.assertNotIn(os.path.dirname(os.path.join(root, tu['source'])), dirs)
        self.assertTrue(all(d.startswith(root) for d, rel in zip(dirs, tu.get('include_dirs', man['include_dirs']))
                            if rel.startswith('recon/')))
        self.assertEqual(cmd[0].lower().endswith('cl.exe'), True)

    def test_exact_command_equals_build_engine_for_every_engine_tu(self):
        """Drift alarm: the command and cwd build_engine.py really issues (compiler call recorded, nothing compiled) for
        every TU of every engine module equal vc5phase's exact form plus /c /Fo<obj> <base name>."""
        import contextlib, io, shutil, subprocess, warnings
        import build_engine as be
        calls = []

        class Recorder:
            def run(self, cmd, **kw):
                calls.append((list(cmd), kw.get('cwd')))
                return subprocess.CompletedProcess(cmd, 1, stdout='recorded, not compiled', stderr='')
        with tempfile.TemporaryDirectory() as root:
            os.makedirs(os.path.join(root, 'recon', 'engine'))
            for name in os.listdir(os.path.join(V.ROOT, 'recon', 'engine')):
                if name.startswith('manifest') and name.endswith('.json'):
                    shutil.copy(os.path.join(V.ROOT, 'recon', 'engine', name), os.path.join(root, 'recon', 'engine', name))
            real, be.subprocess = be.subprocess, Recorder()
            try:
                with contextlib.redirect_stdout(io.StringIO()), warnings.catch_warnings():
                    warnings.simplefilter('ignore', ResourceWarning)           # build_engine leaves its status file unclosed
                    be.main(['--root', root])
            finally:
                be.subprocess = real
            man = suites.manifest('engine', root)
            want = []
            for mod in man['modules']:
                for tu in man['translation_units']:
                    if mod in tu['modules']:
                        src = os.path.join(root, tu['source'])
                        obj = os.path.join(root, 'build', 'engine', mod, os.path.splitext(os.path.basename(src))[0] + '.obj')
                        want.append((V._cmdline(man, tu, mod, root=root, exact=True)[1] + ['/c', '/Fo' + obj, os.path.basename(src)],
                                     os.path.dirname(src)))
        self.assertGreater(len(want), 100)
        self.assertEqual(calls, want)

    def test_default_command_keeps_the_diagnostic_form(self):
        man, tu = engine_tu()
        env, cmd = V._cmdline(man, tu, 'Client.exe')
        self.assertEqual(cmd[cmd.index('/I') + 1], os.path.dirname(os.path.join(V.ROOT, tu['source'])))
        env2, cmd2 = V._cmdline(man, tu, 'Client.exe', root=V.ROOT, exact=False)
        self.assertEqual(cmd, cmd2)


class Overlays(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = os.path.join(self.tmp.name, 'checkout')
        for rel in ('recon/a/one.h', 'recon/a/dup.h', 'recon/b/dup.h', 'recon/c/Case.cpp', 'recon/d/case.cpp',
                    'recon/experiments/skipped.h', 'recon/e/LOG.md'):
            write(os.path.join(self.root, rel), b'canonical ' + rel.encode())
        self.pkg = os.path.join(self.tmp.name, 'pkg')

    def cand(self, name, data=b'candidate'):
        write(os.path.join(self.pkg, name), data)
        return os.path.join(self.pkg, name)

    def test_rel_equals_path(self):
        p = self.cand('x.h', b'X')
        got = V.overlay_map(['recon\\a\\one.h=' + p], root=self.root)
        self.assertEqual(got, {'recon/a/one.h': b'X'})
        self.assertEqual(V.overlay_report(got, root=self.root)[0]['new_file'], False)
        self.assertEqual(V.overlay_report({'recon/a/new.h': b'N'}, root=self.root)[0]['new_file'], True)

    def test_targets_outside_recon_are_refused(self):
        p = self.cand('x.h')
        for bad in ('analysis/x.h', '../x.h', 'recon/../x.h', '/abs/x.h', 'C:/x.h', 'x.h'):
            with self.assertRaises(SystemExit, msg=bad):
                V.overlay_map([bad + '=' + p], root=self.root)
        with self.assertRaises(SystemExit):
            V.overlay_map(['recon/a/one.h'], root=self.root)                  # no =PATH
        with self.assertRaises(SystemExit):
            V.overlay_map(['recon/a/one.h=' + os.path.join(self.tmp.name, 'missing.h')], root=self.root)

    def test_pkg_maps_unique_names_only(self):
        self.cand('one.h', b'1')
        self.cand('README.txt', b'not a source file')                           # skipped: not a source/header suffix
        self.assertEqual(V.overlay_map(pkgs=[self.pkg], root=self.root), {'recon/a/one.h': b'1'})
        self.cand('dup.h')
        with self.assertRaises(SystemExit) as e:                                # two canonical dup.h
            V.overlay_map(pkgs=[self.pkg], root=self.root)
        self.assertIn('ambiguous', str(e.exception))
        os.remove(os.path.join(self.pkg, 'dup.h'))
        self.cand('nosuch.h')
        with self.assertRaises(SystemExit) as e:
            V.overlay_map(pkgs=[self.pkg], root=self.root)
        self.assertIn('no canonical file', str(e.exception))

    def test_pkg_prefers_the_case_exact_name(self):
        os.makedirs(self.pkg, exist_ok=True)
        self.cand('Case.cpp', b'C')
        self.assertEqual(V.overlay_map(pkgs=[self.pkg], root=self.root), {'recon/c/Case.cpp': b'C'})   # not recon/d/case.cpp

    def test_scratch_tree_exclusions_are_not_canonical_names(self):
        self.cand('skipped.h')
        with self.assertRaises(SystemExit):
            V.overlay_map(pkgs=[self.pkg], root=self.root)                      # recon/experiments is not in a scratch tree

    def test_patch_replays_hash_checked_edits_like_the_gate(self):
        import hashlib, json
        old = b'line one\r\nline two\r\n'
        write(os.path.join(self.root, 'recon/engine/include/x/h.h'), old)
        edit = {'file': 'recon/engine/include/x/h.h', 'base_sha256': hashlib.sha256(old).hexdigest(), 'old': 'line two', 'new': 'line 2'}
        create = {'file': 'recon/engine/include/x/new.h', 'create': True, 'old': '', 'new': '// new header\r\n'}
        patch = os.path.join(self.tmp.name, 'p.json')
        write(patch, json.dumps({'edits': [edit, create]}).encode())
        got = V.overlay_map(patches=[patch], root=self.root)
        self.assertEqual(got, {'recon/engine/include/x/h.h': b'line one\r\nline 2\r\n',
                               'recon/engine/include/x/new.h': b'// new header\r\n'})
        self.assertEqual([r['new_file'] for r in V.overlay_report(got, root=self.root)], [False, True])
        edit['base_sha256'] = '0' * 64                                          # a stale patch is refused, as by the gate
        write(patch, json.dumps({'edits': [edit]}).encode())
        with self.assertRaises(SystemExit) as e:
            V.overlay_map(patches=[patch], root=self.root)
        self.assertIn('base_sha256', str(e.exception))
        with self.assertRaises(SystemExit):                                     # the same file from a patch and from --overlay
            edit['base_sha256'] = hashlib.sha256(old).hexdigest()
            write(patch, json.dumps({'edits': [edit]}).encode())
            other = self.cand('other.h', b'different')
            V.overlay_map(['recon/engine/include/x/h.h=' + other], patches=[patch], root=self.root)

    def test_conflicting_overlays_are_refused(self):
        a, b = self.cand('a.h', b'A'), self.cand('b.h', b'B')
        with self.assertRaises(SystemExit):
            V.overlay_map(['recon/a/one.h=' + a, 'recon/a/one.h=' + b], root=self.root)

    def test_tu_text_sources(self):
        man, tu = engine_tu()
        canonical = V._read(os.path.join(V.ROOT, TU))
        ov = {TU: b'overlay text', HEADER: b'h'}
        self.assertEqual(V._tu_text(tu, None, {}), (canonical, {}))
        self.assertEqual(V._tu_text(tu, None, ov), (b'overlay text', {HEADER: b'h'}))
        src = self.cand('s.cpp', b'src text')
        self.assertEqual(V._tu_text(tu, src, {HEADER: b'h'}), (b'src text', {HEADER: b'h'}))
        with self.assertRaises(SystemExit):
            V._tu_text(tu, src, ov)                                             # the TU text named twice


class AbsoluteIncludes(unittest.TestCase):
    def test_only_absolute_path_includes_are_flagged(self):
        text = (b'#include "bdefs.h"\r\n#include <math.h>\r\n  #  include "C:/lab/soundmgr.h"\r\n#include "..\\x.h"\r\n'
                b'// #include "D:/commented/out.h"\r\n#include "/usr/x.h"\r\n#include "\\\\srv\\share\\y.h"\r\n'
                b'#include <D:\\sdk\\z.h>\r\n')
        self.assertEqual(V.abs_includes(text), ['C:/lab/soundmgr.h', '/usr/x.h', '\\\\srv\\share\\y.h', 'D:\\sdk\\z.h'])
        warnings = V.layout_warnings({'--src': text, 'clean': b'#include "a.h"\r\n'})
        self.assertEqual(len(warnings), 4)
        self.assertTrue(all(w.startswith('--src: ') and '--overlay' in w for w in warnings))


class Trees(unittest.TestCase):
    def test_leases_are_equal_length_canonical_layouts_with_overlays_and_are_cleaned_up(self):
        header = os.path.join(V.ROOT, HEADER)
        ov = {HEADER: b'// candidate header\r\n'}
        with V._Trees(ov, 'test-trees') as trees:
            with trees.lease() as one, trees.lease() as two:                    # two concurrent leases: two trees
                self.assertNotEqual(one, two)
                self.assertEqual(len(one), len(two))                            # equal-length roots (scratch.tree rule)
                for r in (one, two):
                    self.assertEqual(V._read(os.path.join(r, HEADER)), ov[HEADER])
                    self.assertTrue(os.path.isfile(os.path.join(r, TU)))
                    # one copy of the header, at its canonical path: no sibling copies beside a redirect
                    copies = [str(p) for p in Path(r, 'recon').rglob(os.path.basename(HEADER))]
                    self.assertEqual(copies, [os.path.join(r, HEADER).replace('/', os.sep)])
            self.assertNotEqual(V._read(header), ov[HEADER])          # the checkout itself is untouched
            with trees.lease() as again:
                self.assertIn(again, (one, two))                                # trees are reused, not rebuilt
        self.assertFalse(os.path.exists(one) or os.path.exists(two))


def _compiler_available():
    try:
        env = V.toolchain_env('msvc5_sp3', None)
        V.tool(env, 'cl')
        return os.path.exists(suites.input_path('assets/b2.1/Client.exe'))
    except BaseException:
        return False


@unittest.skipUnless(_compiler_available(), 'needs the VC5 toolchain and the original Client.exe')
class GateEquivalence(unittest.TestCase):
    """try/scan compile through vc5phase._compile_tu; the gate compiles through scratch.build (build_engine.py)."""

    def test_overlay_is_read_through_its_canonical_path(self):
        man, tu = engine_tu()
        ov = {HEADER: V._read(os.path.join(V.ROOT, HEADER)) + b'\r\n#error tryfix overlay probe\r\n'}
        with V._Trees(ov, 'test-probe') as trees, trees.lease() as root:
            obj, err = V._compile_tu(man, tu, 'Client.exe', root, os.path.join(root, 'build', 'engine', 'Client.exe', 'p.obj'))
        self.assertIsNone(obj)
        self.assertIn('tryfix overlay probe', err)

    def test_scan_reports_failed_compiles(self):
        import contextlib, io
        broken = {HEADER: V._read(os.path.join(V.ROOT, HEADER)) + b'\r\n#error tryfix scan probe\r\n'}
        err = io.StringIO()
        with contextlib.redirect_stderr(err):
            res = V._scan('Client.exe', 'SoundInstance.cpp', None, 'late', [0], 1, overlays=broken)
        self.assertEqual(res, {0: None})                                        # used to vanish into an empty row
        self.assertIn('1 of 1 compiles failed', err.getvalue())
        self.assertIn('tryfix scan probe', err.getvalue())

    def test_try_object_equals_the_scratch_build_object(self):
        import agentlib as A, scratch as S
        man, tu = engine_tu()
        # candidate header at its canonical path: 40 extra declarations (a count probe; shifts every later id)
        header = V._read(os.path.join(V.ROOT, HEADER))
        ov = {HEADER: header + b'\r\n' + b''.join(b'extern int tryfix_fill_%d;\r\n' % i for i in range(40))}
        with S.tree(overrides=ov, label='test-equal') as tree:
            root = str(tree)
            mine, err = V._compile_tu(man, tu, 'Client.exe', root, os.path.join(root, 'build', 'direct', 'Client.exe', 'a.obj'))
            self.assertIsNone(err)
            built = S.build(root, modules=['Client.exe'], tu_filter=TU)
            self.assertEqual(built['rc'], 0, built['log'][-600:])
            gate = built['objects']['Client.exe']['SoundInstance.obj']
            a, b = bytearray(V._read(mine)), bytearray(V._read(gate))
        a[4:8] = b[4:8] = b'\0\0\0\0'                                           # COFF time stamp
        self.assertEqual(len(a), len(b))
        self.assertEqual(bytes(a), bytes(b))


if __name__ == '__main__':
    unittest.main()
