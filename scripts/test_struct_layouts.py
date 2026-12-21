"""Structure offsets that the original Client.exe proves, checked with the original compiler.

These checks are ours. They are here because a declaration of ours inside a source file changes the code that Visual C++ 5 produces.
"""
import os, sys, tempfile, unittest
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build, build_all, suites

INCLUDES = '#include "counter.h"\n#include "bdefs.h"\n#include <string.h>\n#include "de_memory.h"\n#include "de_world_lt1.h"\n'
UNIT = 'src/engine/world/de_mainworld.cpp'
OFFSETS = [('WorldBsp', 'm_ClientDataPos', 0x4), ('WorldBsp', 'm_bLightmapped', 0x118), ('WorldBsp', 'm_pLightmapData', 0x128),
           ('WorldPoly', 'm_LMVec', 0x20), ('WorldPoly', 'm_pLightmap', 0x34)]


def compiles(offsets):
    man = suites.manifest('engine')
    tu = next(t for t in man['translation_units'] if t['source'] == UNIT)
    with tempfile.TemporaryDirectory() as d:
        obj = Path(d) / 'check.obj'
        cmd, env = build_all.command('engine', man, man['modules']['Client.exe'], 'Client.exe', tu, obj)
        source = Path(d) / 'check.cpp'
        source.write_text(INCLUDES + ''.join('LT1_CHECKOFFSET(%s, %s, %d)\n' % o for o in offsets))
        r = build.run_compiler(cmd[:-1] + [str(source)], env=env, cwd=build_all.ROOT / Path(UNIT).parent, capture_output=True, text=True,
                               errors='replace')
        return r.returncode == 0 and obj.exists(), r.stdout + r.stderr


class StructLayouts(unittest.TestCase):
    def test_client_world_offsets(self):
        ok, log = compiles(OFFSETS)
        self.assertTrue(ok, log)

    def test_a_wrong_offset_is_refused(self):
        for name, member, offset in OFFSETS:
            ok, log = compiles([(name, member, offset + 4)])
            self.assertFalse(ok)
            self.assertIn('C2118', log)


if __name__ == '__main__':
    unittest.main()
