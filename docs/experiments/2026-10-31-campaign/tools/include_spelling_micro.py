"""OURS lane helper (sonnet-tryfix): minimal micro for the VC5 header-file id accounting behind the try/gate divergence.

python micro.py

A guarded header b.h is reached once through the include dirs and a second time through a redirected header a.h
(absolute path) that includes "b.h" itself. Measure the TU counter through the highest $T temporary number of a probe
function (as vc5phase.py calib does) for these layouts:
  N   no sibling b.h next to a.h: the nested include resolves through /I to the already opened file     (re-include, free)
  S1  identical sibling copy of b.h next to a.h                                                           (second path)
  S2  EMPTY sibling copy of b.h next to a.h                                                               (second path, no content)
  R   a.h and b.h both in the include dir, a.h named by an absolute path with '/' separators              (other spelling)
  R2  as R but the absolute path uses '\' separators like the /I composition                              (same spelling, free)
  P   b.h reached a second time under another spelling of the same file (inc/b.h vs the /I form)
  Z   b.h opened only once (reference, no second path)
Prints max $T per layout and the shift against Z / N.
"""
from pathlib import Path
import os, re, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = next(str(p) for p in Path(os.path.abspath(__file__)).parents if (p / 'AGENTS.md').is_file())  # repository root, wherever this tool is copied
sys.path.insert(0, os.path.join(ROOT, 'scripts'))
from build import toolchain_env, tool, run_compiler

GUARDED = b'#ifndef B_H\r\n#define B_H\r\nextern int b_var;\r\n#endif\r\n'
FLAGS = '/nologo /MT /W3 /O2 /D WIN32 /D NDEBUG'.split()
PROBE = b'float zz_probe(float x) { return x * 1.25f; }\r\n'


def write(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'wb').write(data)


def compile_max_t(variant, env):
    d = tempfile.mkdtemp(prefix='tfmicro_')
    try:
        inc, red = os.path.join(d, 'inc'), os.path.join(d, 'red')
        write(os.path.join(inc, 'b.h'), GUARDED)
        a_dir = inc if variant in ('R', 'R2') else red
        write(os.path.join(a_dir, 'a.h'), b'#include "b.h"\r\nextern int a_var;\r\n')
        if variant == 'S1':
            write(os.path.join(red, 'b.h'), GUARDED)
        if variant == 'S2':
            write(os.path.join(red, 'b.h'), b'')
        if variant == 'R2':
            a_inc = '#include "%s\\a.h"\r\n' % a_dir                    # '\' separators, as the /I composition
        else:
            a_inc = '#include "%s/a.h"\r\n' % a_dir.replace('\\', '/')
        lines = ['#include "b.h"\r\n']                  # first open of b.h: through /I inc
        if variant == 'P':
            lines.append('#include "inc/b.h"\r\n')      # same file, other spelling (relative to the TU directory)
        if variant != 'Z':
            lines.append(a_inc)                          # second route to b.h (nested)
        write(os.path.join(d, 'tu.cpp'), ''.join(lines).encode() + PROBE)
        obj = os.path.join(d, 'tu.obj')
        r = run_compiler([tool(env, 'cl')] + FLAGS + ['/I', inc, '/c', '/Fo' + obj, 'tu.cpp'], env=env, cwd=d,
                         capture_output=True, text=True, errors='replace')
        if r.returncode:
            raise RuntimeError(variant + ': ' + r.stdout[-800:])
        nums = [int(x) for x in re.findall(r'\$T(\d+)', open(obj, 'rb').read().decode('latin-1'))]
        return max(nums) if nums else None
    finally:
        shutil.rmtree(d, ignore_errors=True)


if __name__ == '__main__':
    env = toolchain_env('msvc5_sp3', None)
    got = {v: compile_max_t(v, env) for v in ('Z', 'N', 'S1', 'S2', 'R', 'R2', 'P')}
    z, n = got['Z'], got['N']
    for v, label in (('Z', 'b.h opened once (reference)'), ('N', 'nested include resolves through /I to the open file'),
                     ('S1', 'identical sibling copy of b.h next to a.h'), ('S2', 'EMPTY sibling copy of b.h next to a.h'),
                     ('R', "a.h, b.h in the include dir; a.h named with '/' separators"),
                     ('R2', "a.h, b.h in the include dir; a.h named with backslash separators"),
                     ('P', 'b.h again under another spelling of the same file')):
        print('%-3s max $T = %s  (vs Z %+d, vs N %+d)  %s' % (v, got[v], got[v] - z, got[v] - n, label))
