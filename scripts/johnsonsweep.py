"""Triage sweep: compile Sudden Attack "Johnson" engine units natively (Blood II's VC5 SP3 /O2, VC6 fallback)
and classify each Blood II function against the best Johnson function with scripts/deltaclass.py, then
compare with the AVP2 sweep (analysis/seedsweep/avp2__<module>.json).

Usage:
  python scripts/johnsonsweep.py compile [--variant client|server] [--recompile] [--limit N]
  python scripts/johnsonsweep.py sweep   [--variant client|server]
  python scripts/johnsonsweep.py compare [--variant client|server]

Evidence tool, not a proof metric. Reuses scripts/seedsweep.py (compile_seed / seed_functions / sweep) without
modifying it: a Johnson seed entry is registered at run time. Outputs go to build/seedsweep/johnson_<variant>
(objects) and analysis/suddenattack/ (JSON: paths, names, classes and numbers only -- no source text).
The Johnson tree is of unclear provenance; nothing it contains is copied into the repository.
"""
import argparse, collections, glob, json, os, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import seedsweep as S
import deltaclass as D

ROOT = S.ROOT
SA = 'assets/external/gh_suddenattack/code'
RT = SA + '/Johnson_Engine/Runtime'
INC = ['build/johnson_shim']   # patched scratch copy of physics/math_phys.h (VC5 inline asm lacks rdtsc)
INC += [RT + '/' + p for p in (
    'client/src', 'kernel/mem/src', 'kernel/io/src', 'kernel/src', 'kernel/src/sys/win', 'kernel/net/src', 'model/src',
    'sound/src', 'server/src', 'shared/src/sys/win', 'shared/src', 'world/src', 'physics/src', 'ui/src', 'info/src',
    'esd/src', 'render_b/src', 'render_a/src/sys/d3d', 'lithtemplate', 'controlfilemgr', '.')]
INC += [SA + '/Johnson_Engine/SDK/Inc', SA + '/Johnson_Engine/SDK/Inc/compat', SA + '/Johnson_Engine/SDK/Inc/physics',
        SA + '/Johnson_Engine/SDK/Inc/state_mgr', SA + '/Johnson_Engine/Libs/rezmgr', SA + '/Johnson_Libs/StdLith',
        SA + '/Johnson_Libs/Lith', SA + '/Johnson_Libs/MFCStub', SA + '/directx']
STL = SA + '/Johnson_Libs/STLPort-4.0/stlport'
COMMON = ['/c', '/nologo', '/MT', '/W3', '/GX', '/O2', '/Ob2', '/DWIN32', '/D_WINDOWS', '/DNDEBUG', '/D_MBCS',
          '/DDIRECTENGINE_COMPILE', '/DDSNDMGR_NO_MFC', '/DNO_PROFILE', '/DMODEL_SUPPORT_ABC', '/D__D3D', '/D__D3DREND',
          '/DSTDLITH_ALLOC_OVERRIDE', '/DLT15_COMPAT', '/DNO_PRAGMA_LIBS',
          '/FI' + os.path.join(S.ROOT, 'build', 'johnson_shim', 'dx_fi.h')]
VARIANTS = {
    'client': {'defs': ['/DDE_CLIENT_COMPILE', '/DDE_LOCAL_SERVERBIND'], 'module': 'Client.exe',
               'srcs': 'client/src/**/*.cpp'},
    'server': {'defs': ['/DDE_SERVER_COMPILE'], 'module': 'Server.dll', 'srcs': 'server/src/**/*.cpp'},
}
# translation units compiled for the variant: engine runtime minus renderers/tools/sound-driver variants
DIRS = ['client', 'kernel', 'model', 'sound', 'server', 'shared', 'world', 'physics', 'ui', 'info', 'esd',
        'controlfilemgr', 'lithtemplate']
EXCLUDE = ['render_a', 'sys/d3d', '/winbuild/', 's_dx8', 's_nul', 'RealFileSystem', 'nulldib', 'Tools', 'ExternalESD',
           'sys/dx8', 'binkvideomgrimpl']


JUP_RT = 'assets/external/jupiter_jsj2008/runtime'
JUP_INC = ['build/johnson_shim'] + [JUP_RT + '/' + p for p in (
    'client/src', 'kernel/mem/src', 'kernel/io/src', 'kernel/src', 'kernel/src/sys/win', 'kernel/net/src', 'model/src',
    'sound/src', 'server/src', 'shared/src/sys/win', 'shared/src', 'world/src', 'physics/src', 'ui/src', 'info/src',
    'esd/src', 'render_b/src', 'render_a/src/sys/d3d', 'lithtemplate', 'controlfilemgr', '.')]
JUP_INC += ['assets/external/jupiter_jsj2008/sdk/inc', 'assets/external/jupiter_jsj2008/sdk/inc/compat',
            'assets/external/jupiter_jsj2008/sdk/inc/physics', 'assets/external/jupiter_jsj2008/sdk/inc/state_mgr',
            'assets/external/jupiter_jsj2008/libs/rezmgr', 'assets/external/jupiter_jsj2008/libs/stdlith',
            'assets/external/jupiter_jsj2008/libs/lith', 'assets/external/jupiter_jsj2008/libs/MFCStub', SA + '/directx']


AVP_INC = ['build/seedpass/util/shim/avp2rel/build/proj/LT2/sdk/inc', 'build/seedsweep/ws/avp2/include',
           'build/seedpass/util/shim/avp2rel/build/proj/LT2/lithshared/*']
LIBS_WS = 'build/johnson_libs_ws'   # junctions: Lith, StdLith, rezmgr, ltmem, ButeMgr (scratch)
LIBS_INC = [LIBS_WS + '/' + d for d in ('Lith', 'StdLith', 'rezmgr', 'ltmem', 'ButeMgr')] + INC
JLIBS = 'assets/external/jupiter_jsj2008/libs'
JLIBS_INC = [JLIBS + '/' + d for d in ('lith', 'stdlith', 'rezmgr', 'ltmem', 'ButeMgr')] + JUP_INC
TOOLS_SHARED = SA + '/Johnson_Engine/Tools/shared'
TOOLS_INC = [TOOLS_SHARED + '/' + p for p in ('engine', 'engine/sys/win', 'model', 'world')]


def cfg_for(variant, tree='johnson'):
    v = VARIANTS[variant]
    inc = [STL] + (JLIBS_INC if tree == 'jupiterlibs' else LIBS_INC if tree == 'johnsonlibs' else TOOLS_INC + INC + AVP_INC if tree == 'johnsontools' else INC if tree == 'johnson' else JUP_INC)
    fl = COMMON + v['defs']
    return {
        'desc': '%s engine (%s variant), VC5 SP3 /O2 /GX (VC6 fallback)' % ({'johnson': 'Sudden Attack Johnson', 'jupiter': 'Jupiter (jsj2008)', 'johnsontools': 'Sudden Attack Johnson Tools/shared (older engine copy)', 'johnsonlibs': 'Sudden Attack Johnson libs', 'jupiterlibs': 'Jupiter (jsj2008) libs'}[tree], variant),
        'workspace': {}, 'root': {'johnson': RT, 'jupiter': JUP_RT, 'johnsontools': TOOLS_SHARED, 'johnsonlibs': LIBS_WS, 'jupiterlibs': JLIBS}[tree], 'srcs': '**/*.cpp', 'exclude': EXCLUDE + (['WONAPI', 'zlib', 'dibmgr', 'genregmgr', 'RegMgr', 'CryptMgr', 'LTGUIMgr', 'Lib_DShow', 'StackTracer', 'ServerDir', 'dtxmgr', 'ltamgr', 'MFCStub'] if tree == 'jupiterlibs' else []),
        'include': inc, 'dx': 'dx7sdk', 'toolchain': 'msvc5_sp3', 'flags': fl,
        'fallback': {'toolchain': 'msvc6_rtm', 'compiler': 'cl.exe', 'flags': fl},
    }, v


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('cmd', choices=['compile', 'sweep', 'probe', 'failures'])
    ap.add_argument('--tree', default='johnson', choices=['johnson', 'jupiter', 'avp2', 'johnsontools', 'johnsonlibs', 'jupiterlibs'])
    ap.add_argument('--variant', default='client', choices=sorted(VARIANTS))
    ap.add_argument('--recompile', action='store_true')
    ap.add_argument('--file', help='probe: path relative to Runtime')
    a = ap.parse_args(argv)
    if a.tree == 'avp2':
        # re-run the AVP2 pairing against the CURRENT atlas names with the already compiled objects, so that the
        # three-way comparison is made under identical naming data (output: analysis/suddenattack/avp2rerun__*.json;
        # analysis/seedsweep/ is not touched)
        cfg = S.SEEDS['avp2']
        od = os.path.join(ROOT, 'build', 'seedsweep', 'avp2', 'obj')
        objs = [(f[:-4].replace('__', '/') + '.cpp', os.path.join(od, f)) for f in sorted(os.listdir(od)) if f.endswith('.obj')]
        sfuncs = S.seed_functions(objs, cfg)
        outdir = os.path.join(ROOT, 'analysis', 'suddenattack')
        os.makedirs(outdir, exist_ok=True)
        for module in ('Client.exe', 'Server.dll'):
            inv, res = S.sweep('avp2', module, sfuncs)
            json.dump({'seed': 'avp2', 'module': module, 'desc': 'AVP2 pairing re-run on current atlas names', 'functions': res},
                      open(os.path.join(outdir, 'avp2rerun__%s.json' % module), 'w'), indent=0)
            byc = collections.Counter()
            for r in res.values():
                byc[r['class']] += r['size']
            print(module, {c: byc[c] for c in sorted(byc, key=S.RANK.get)})
        return
    cfg, v = cfg_for(a.variant, a.tree)
    seed = a.tree + '_' + a.variant
    RTX = {'johnson': RT, 'jupiter': JUP_RT, 'johnsontools': TOOLS_SHARED, 'johnsonlibs': LIBS_WS, 'jupiterlibs': JLIBS}[a.tree]
    S.SEEDS[seed] = cfg
    outdir = os.path.join(ROOT, 'analysis', 'suddenattack')
    os.makedirs(outdir, exist_ok=True)
    if a.cmd == 'failures':
        import subprocess
        from build import toolchain_env, tool
        root = os.path.join(ROOT, RTX)
        objs = set(os.listdir(os.path.join(ROOT, 'build', 'seedsweep', seed, 'obj')))
        env = dict(toolchain_env('msvc5_sp3', 'dx7sdk'))
        env['INCLUDE'] = ';'.join([os.path.join(ROOT, d) for d in cfg['include']] + [env['INCLUDE']])
        cnt = collections.Counter()
        for p in sorted(glob.glob(os.path.join(root, '**/*.cpp'), recursive=True)):
            rel = os.path.relpath(p, root).replace(os.sep, '/')
            if any(x in rel for x in cfg['exclude']) or rel.replace('/', '__')[:-4] + '.obj' in objs:
                continue
            r = subprocess.run([tool(env, 'cl.exe')] + cfg['flags'] + ['/Fo' + os.path.join(ROOT, 'build', 'probe.obj'), p],
                               capture_output=True, text=True, env=env, cwd=root)
            errs = [l for l in (r.stdout + r.stderr).splitlines() if ' error ' in l or 'fatal' in l]
            first = errs[0] if errs else '?'
            first = first.replace(ROOT, '').replace('assets/external/gh_suddenattack/code/', '')[-150:]
            cnt[first.split(': ', 1)[-1][:60]] += 1
            print('%-60s %s' % (rel, first))
        print(cnt.most_common(12))
        return
    if a.cmd == 'probe':
        import subprocess
        from build import toolchain_env, tool
        inc = [os.path.join(ROOT, d) for d in cfg['include']]
        for c in [cfg, cfg['fallback']]:
            env = dict(toolchain_env(c['toolchain'], 'dx7sdk'))
            env['INCLUDE'] = ';'.join(inc + [env['INCLUDE']])
            r = subprocess.run([tool(env, 'cl.exe')] + c['flags'] + ['/Fo' + os.path.join(ROOT, 'build', 'probe.obj'), a.file],
                               capture_output=True, text=True, env=env, cwd=os.path.join(ROOT, RTX))
            print(c['toolchain'], r.returncode)
            print((r.stdout + r.stderr)[:3000])
        return
    if a.cmd in ('compile', 'sweep'):
        objs = S.compile_seed(seed, cfg, a.recompile)
        if a.cmd == 'compile':
            return
        sfuncs = S.seed_functions(objs, cfg)
        print('%d seed functions' % len(sfuncs))
        inv, res = S.sweep(seed, v['module'], sfuncs)
        json.dump({'seed': seed, 'module': v['module'], 'desc': cfg['desc'], 'functions': res},
                  open(os.path.join(outdir, '%s__%s.json' % (seed, v['module'])), 'w'), indent=0)
        tot = sum(f['size'] for f in inv)
        byc = collections.Counter()
        for r in res.values():
            byc[r['class']] += r['size']
        print('%s vs %s: %d first-party bytes' % (seed, v['module'], tot))
        for c in sorted(byc, key=S.RANK.get):
            print('  %-26s %8d B  %5.1f %%' % (c, byc[c], 100.0 * byc[c] / tot))


if __name__ == '__main__':
    main(sys.argv[1:])
