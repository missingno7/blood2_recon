"""Build the reconstructed LTGUIMgr static library against a source tree.

Usage:
  python scripts/build_ltguimgr.py --tree assets/blood2src [--tag pristine] [--tc msvc5_sp3]
  python scripts/build_ltguimgr.py --tree build/src/game  [--tag game]  [--tc msvc5_sp3]
  options: --rev release|b2_21   source revision (default: b2_21 if the tree is build/src/game,
                                 else release); b2_21 defines LTGUIMGR_REV_B2_21
           --flags "..."         override compile flags
           --shared-pch          diagnostic /YX with one cache across TUs
           --only NAME[,NAME]    compile a subset (no PDB reset, no lib)
           --tc a,b              several back ends: one build per toolchain, tag suffixed _<tc>

Output: build/ltguimgr/<tag>/Release/<Name>.obj, build/ltguimgr/<tag>/LTGUIMgr.lib
(the object directory is called "Release", not "obj", so that the S_OBJNAME CodeView record
"Release/<Name>.obj" has the original spelling).

Recovered settings (evidence in the LTGUIMgr source headers and the objcompare results):
  * flags  /nologo /G5 /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /Zi
      - S_COMPILE machine=Pentium (/G5); per-function COMDATs and ??_C string literals in .data
        (/O2 = /Og /Oi /Ot /Oy /Ob1 /Gs /Gf /Gy); __CxxFrameHandler unwind (/GX); .debug$T
        type-server record to Release\\vc50.pdb plus COFF line numbers (/Zi); -defaultlib:LIBCMT (/MT).
      - include path: Misc, AppHeaders, Shared of the tree (the original project had the LTGUI*.h
        headers in its own directory C:\\Proj\\LtGuiMgr and Misc as c:\\proj\\blood2\\source\\misc).
  * objects are compiled one at a time, alphabetically, into ONE vc50.pdb: CodeView type indices are
    PDB-global and the original indices increase in that order (object timestamps agree).
  * /YX creates a fresh automatic PCH per TU by default. The historical cache filenames are unknown.
  * lib.exe gets the objects as .\\Release\\<Name>.obj in reverse alphabetical order (the original
    member order and names).
  * SP3 reproduces the order of all 219 public code symbols in the archive and all
    measured shipping CShell functions with the b2_21 source revision and historical
    linker host. The original compiler service pack is not uniquely identified.
"""
import argparse, os, shutil, subprocess, sys
import suites

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
SRC = os.path.join(ROOT, suites.source_component('ltguimgr', ROOT))
FLAGS = '/nologo /G5 /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /Zi'
ORDER = ['CoolFont', 'LTGUIColumnTextCtrl', 'LTGUICommandHandler', 'LTGUICtrl', 'LTGUIEditCtrl',
         'LTGUIFadeColorCtrl', 'LTGUIFadeItemCtrl', 'LTGUIFont', 'LTGUIListCtrl', 'LTGUIMessageBox',
         'LTGUIMgr', 'LTGUIOnOffCtrl', 'LTGUISliderCtrl', 'LTGUITextItemCtrl']


def run(tc, cmd, cwd):
    env_cmd = os.path.join(ROOT, 'scripts', 'env', tc + '.cmd')
    full = 'cmd /c "call "%s" && %s"' % (env_cmd, cmd)
    r = subprocess.run(full, cwd=cwd, shell=True, capture_output=True, text=True, errors='replace')
    return r.returncode, r.stdout + r.stderr


def build(tree, tag, tc, flags, rev, only=None, quiet=False, shared_pch=False):
    out = os.path.join(ROOT, 'build', 'ltguimgr', tag)
    rel = os.path.join(out, 'Release')
    names = ORDER if not only else [n for n in ORDER if n in only]
    if not only and os.path.isdir(rel):
        shutil.rmtree(rel)
    os.makedirs(rel, exist_ok=True)
    defs = ' /D "LTGUIMGR_REV_B2_21"' if rev == 'b2_21' else ''
    inc = ' '.join('/I "%s"' % os.path.join(tree, d) for d in ('Misc', 'AppHeaders', 'Shared'))
    shared_cache = 'LTGUIMgr-shared.pch'
    if shared_pch and os.path.isfile(os.path.join(rel, shared_cache)):
        os.remove(os.path.join(rel, shared_cache))
    failed = []
    commands = []
    for n in names:
        cache = shared_cache if shared_pch else n + '.pch'
        if not shared_pch and os.path.isfile(os.path.join(rel, cache)):
            os.remove(os.path.join(rel, cache))
        pch = ' /YX /Fp"Release/%s"' % cache
        cmd = 'cl %s%s%s %s /Fo"Release/" /Fd"Release/" /c "%s"' % (
            flags, defs, pch, inc, os.path.join(SRC, n + '.cpp'))
        commands.append(cmd)
        rc, log = run(tc, cmd, out)
        lines = [l for l in log.splitlines() if l.strip() and l.strip() != n + '.cpp']
        if rc:
            failed.append(n)
        if (rc or lines) and not quiet:
            print('[%s] rc=%d\n  %s' % (n, rc, '\n  '.join(lines[:40])))
    if failed:
        print('FAILED:', ' '.join(failed))
        return 1
    if not only:
        objs = ' '.join('.\\Release\\%s.obj' % n for n in reversed(ORDER))
        lib = os.path.join(out, 'LTGUIMgr.lib')
        if os.path.exists(lib):
            os.remove(lib)
        cmd = 'lib /nologo /out:LTGUIMgr.lib %s' % objs
        commands.append(cmd)
        rc, log = run(tc, cmd, out)
        if rc:
            print(log)
            return 1
    with open(os.path.join(out, 'commands.log'), 'w', encoding='utf-8') as stream:
        stream.write('\n'.join(commands) + '\n')
    print('built %d object(s) [%s, rev=%s, pch=%s] into %s' %
          (len(names), tc, rev, 'shared' if shared_pch else 'per-tu', rel))
    return 0


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--tree', required=True)
    ap.add_argument('--tag')
    ap.add_argument('--tc', default='msvc5_sp3')
    ap.add_argument('--rev', choices=('release', 'b2_21'))
    ap.add_argument('--flags', default=FLAGS)
    ap.add_argument('--shared-pch', action='store_true', help='diagnostic automatic PCH reuse across TUs')
    ap.add_argument('--only')
    ap.add_argument('--quiet', action='store_true')
    a = ap.parse_args(argv)
    tree = os.path.abspath(os.path.join(ROOT, a.tree) if not os.path.isabs(a.tree) else a.tree)
    base_tag = a.tag or os.path.basename(tree.rstrip('\\/'))
    rev = a.rev or ('b2_21' if os.path.basename(tree.rstrip('\\/')) == 'game' else 'release')
    tcs = a.tc.split(',')
    rc = 0
    for tc in tcs:
        tag = base_tag if len(tcs) == 1 else '%s_%s' % (base_tag, tc)
        rc |= build(tree, tag, tc, a.flags, rev, a.only.split(',') if a.only else None, a.quiet, a.shared_pch)
    return rc


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
