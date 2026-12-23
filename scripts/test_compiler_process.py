"""The Intel compilers must give the same object code in every run (scripts/compiler_process.py)."""
import collections, hashlib, os, shutil, subprocess, sys, tempfile, unittest
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build_renderer, coff, compiler_process as C, suites

RUNS = 60                                       # the unit used to differ in about 1 of 20 runs


def code(path):
    data = Path(path).read_bytes()
    parts = [data[s['ptr']:s['ptr'] + s['size']] for s in coff.CoffObj(data).sections if s['flags'] & 0x20]
    return hashlib.sha256(b'\0'.join(parts)).hexdigest()


@unittest.skipUnless(sys.platform == 'win32', 'historical compilers run on Windows')
class FixedLayout(unittest.TestCase):
    def repeat(self, module):
        man = build_renderer.load_manifest()
        tu = [t for t in man['translation_units'] if t['source'].endswith('/world_visibility.cpp') and module in t['modules']]
        self.assertEqual(len(tu), 1)
        with tempfile.TemporaryDirectory() as tmp:
            def one(i):
                out = Path(tmp) / ('r%d' % i)
                out.mkdir()
                done, failed = build_renderer.compile_module(module, man['modules'][module], man, str(out), tu)
                self.assertFalse(failed)
                return code(done[0][1])
            with ThreadPoolExecutor(8) as pool:
                return collections.Counter(pool.map(one, range(RUNS)))

    def test_retail_compiler_is_reproducible(self):
        self.assertEqual(len(self.repeat('d3d.ren')), 1)

    def test_sdk_compiler_is_reproducible(self):
        self.assertEqual(len(self.repeat('d3d.ren@sdk24.2a')), 1)

    def test_output_exit_code_and_children(self):
        r = C.run('cmd /d /c "echo one& cmd /d /c "echo two& exit 3""')
        self.assertEqual((r.returncode, r.stdout.split()), (3, ['one', 'two']))

    def test_timeout_stops_the_process_tree(self):
        with self.assertRaises(subprocess.TimeoutExpired):
            C.run(['cmd', '/d', '/c', 'ping -n 30 127.0.0.1 >nul'], timeout=1)


class Paths(unittest.TestCase):
    """The compiler must see the same command and folders wherever the checkout is."""
    def test_folder_name_does_not_reach_the_object(self):
        man = build_renderer.load_manifest()
        tu = [t for t in man['translation_units'] if t['source'].endswith('/world_visibility.cpp')]
        objects = []
        with tempfile.TemporaryDirectory() as tmp:
            for name in ('a', 'another folder with a longer name'):
                root = Path(tmp) / name
                shutil.copytree(Path(build_renderer.ROOT) / 'src', root / 'src')
                out = root / 'build' / 'renderer' / name
                out.mkdir(parents=True)
                with patch.object(build_renderer, 'ROOT', str(root)):
                    done, failed = build_renderer.compile_module('d3d.ren', man['modules']['d3d.ren'], man, str(out), tu)
                self.assertFalse(failed)
                data = bytearray(Path(done[0][1]).read_bytes())
                data[4:8] = bytes(4)                                    # time stamp
                objects.append(bytes(data))
        self.assertEqual(objects[0], objects[1])

    def test_drives_are_private_and_lead_to_the_folders(self):
        with tempfile.TemporaryDirectory() as tmp:
            (Path(tmp) / 'here.txt').write_text('x')
            before = os.path.exists('O:\\here.txt')
            with C.drives({'O': tmp}) as table:
                inner = 'dir /b O:\\&&cmd /d /c dir /b O:\\'
                r = C.run(f'"{C.shell()}" /d /s /c "{inner}"', cwd=tmp, drives=table)
                self.assertEqual(os.path.exists('O:\\here.txt'), before)
            self.assertEqual((r.returncode, r.stdout.split()), (0, ['here.txt'] * 2))

    def test_source_root(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(os.path.realpath(tmp))
            for folder, root in (('t/src/renderer/src/a', 't'), ('t/src', 't'), ('t/other', 't/other')):
                (tmp / folder).mkdir(parents=True, exist_ok=True)
                self.assertEqual(C.source_root(tmp / folder), tmp / root)

    def test_uncontrolled_32_bit_process_is_refused(self):
        shell = os.path.join(os.environ['SystemRoot'], 'SysWOW64', 'cmd.exe')
        with patch.object(C.Child, 'arm'), self.assertRaisesRegex(OSError, 'without the fixed memory layout'):
            C.run([shell, '/d', '/c', 'exit 0'])


class Selection(unittest.TestCase):
    def test_only_the_intel_driver_gets_the_layout(self):
        done = subprocess.CompletedProcess('', 0, 'text', '')
        with patch.object(C, 'run', return_value=done) as fixed, patch.object(C.subprocess, 'run', return_value='plain') as plain:
            r = C.compile(['C:/x/ICL.EXE', '/Foa.obj', 'a.cpp'], cwd=os.getcwd(), env={'temp': os.getcwd()}, text=True)
            self.assertEqual((r.args[0], r.returncode, r.stdout), ('C:/x/ICL.EXE', 0, 'text'))
            self.assertEqual(C.compile(['C:/x/cl.exe', 'a.cpp'], cwd='d'), 'plain')
        fixed.assert_called_once()
        self.assertIn('/FoO:\\a.obj a.cpp', fixed.call_args.args[0])
        self.assertEqual(fixed.call_args.kwargs['env'], {'TEMP': 'T:\\', 'TMP': 'T:\\'})
        plain.assert_called_once_with(['C:/x/cl.exe', 'a.cpp'], cwd='d')

    def test_shell_characters_are_refused(self):
        with self.assertRaisesRegex(ValueError, 'shell'):
            C.compile(['C:/x/icl.exe', '/DA=%B%', 'a.cpp'], cwd=os.getcwd())


if __name__ == '__main__':
    unittest.main()
