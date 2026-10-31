"""OURS: vc5phase._cmdline (used by compiler_kb try / vc5phase scan) composes drivers commands like build_drivers.py."""
import os, sys, unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import suites
import vc5phase as V


class DriversCmdline(unittest.TestCase):
    def test_module_include_dirs_and_dx_environment(self):
        man = suites.manifest('drivers', V.ROOT)
        tu = next(t for t in man['translation_units'] if 'ima.dll' in t['modules'] and t['source'].endswith('ima.cpp'))
        env, cmd = V._cmdline(man, tu, 'ima.dll')
        incs = {os.path.normcase(os.path.normpath(cmd[i + 1])) for i, x in enumerate(cmd) if x == '/I'}
        for d in man['modules']['ima.dll']['include_dirs']:       # e.g. recon/drivers/ImaMgr (ImaMgr.h)
            self.assertIn(os.path.normcase(os.path.normpath(suites.include_path(V.ROOT, d))), incs)
        self.assertEqual(env, V.toolchain_env(man['modules']['ima.dll']['toolchain'], 'dx6sdk'))


if __name__ == '__main__':
    unittest.main()
