"""The Intel compilers must give the same object code in every run (scripts/compiler_process.py)."""
import collections, hashlib, os, subprocess, sys, tempfile, unittest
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


class Selection(unittest.TestCase):
    def test_only_the_intel_driver_gets_the_layout(self):
        with patch.object(C, 'run', return_value='fixed') as fixed, patch.object(C.subprocess, 'run', return_value='plain') as plain:
            self.assertEqual(C.compile(['C:/x/ICL.EXE', 'a.cpp'], cwd='d', env={}, text=True), 'fixed')
            self.assertEqual(C.compile(['C:/x/cl.exe', 'a.cpp'], cwd='d'), 'plain')
        fixed.assert_called_once_with(['C:/x/ICL.EXE', 'a.cpp'], cwd='d', env={}, timeout=None)
        plain.assert_called_once_with(['C:/x/cl.exe', 'a.cpp'], cwd='d')


if __name__ == '__main__':
    unittest.main()
