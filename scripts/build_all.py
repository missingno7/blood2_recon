"""Compile and link the whole game from this repository. No original game file is read.

  python scripts/build_all.py              everything, into build/game
  python scripts/build_all.py d3d.ren      only the named programs

Programs: Client.exe Server.dll d3d.ren softsnd.dll ima.dll, and the game modules CShell.dll Object.lto CRes.dll
Blood2Sv.exe with their Nightmare Levels versions (cshell_nm object_nm cres_nm b2nmsrv_nm).
The compilers and SDKs must be installed (docs/toolchain.md). This command does not compare anything:
build_engine.py, build_renderer.py, build_drivers.py and measure.py do, and they need the original files.

soft.ren is not linked, because its reconstruction is incomplete. The linked engine programs have no
resources (icon, version, dialogs).
"""
import argparse, collections, concurrent.futures as cf, os, re, shutil, subprocess, sys, types
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build, measure, mktree, suites

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'build' / 'game'
SYSTEM = {
    'Client.exe': 'mss32 winmm dplayx dinput kernel32 user32 gdi32 ole32 wsock32 dxguid uuid',
    'Server.dll': 'winmm dplayx kernel32 user32 ole32 wsock32 dxguid uuid',
    'd3d.ren': 'ddraw winmm kernel32 user32 dxguid uuid',
    'softsnd.dll': 'kernel32 winmm user32 dsound dxguid uuid',
    'ima.dll': 'IMUSIC25 MSYNTH25 kernel32 uuid',
}
SUITE = {'Client.exe': 'engine', 'Server.dll': 'engine', 'd3d.ren': 'renderer', 'softsnd.dll': 'drivers', 'ima.dll': 'drivers'}
RENDERER_EXPORTS = 'LIBRARY d3drender.DLL\nEXPORTS\n GetSupportedModes @1\n FreeModeList @2\n RenderDLLSetup @3\n'


def run(cmd, log, **kw):
    r = subprocess.run([str(c) for c in cmd], capture_output=True, text=True, errors='replace', **kw)
    with open(log, 'a', encoding='utf-8') as f:
        f.write('%s\n%s%s\n' % (subprocess.list2cmdline([str(c) for c in cmd]), r.stdout, r.stderr))
    return r


def command(suite, man, cfg, mod, tu, obj):
    """The compiler command of one source file, with the flags that the manifests record."""
    lib = man.get('libraries', {}).get(tu.get('lib'), {})
    own = tu.get('toolchain', {}).get(mod)
    env = build.toolchain_env(own or cfg['toolchain'], cfg.get('dx'))
    flags = tu.get('cflags', {}).get(mod, lib.get('cflags', cfg['cflags'])).split()
    dirs = tu.get('include_dirs', man.get('include_dirs', []))
    defines = tu.get('defines', {}).get(mod, [])
    compiler = 'cl'
    if suite == 'renderer':
        compiler = tu.get('compiler', {}).get(mod, 'cl.exe') if own else cfg['compiler']
        dirs = dirs + cfg.get('include_dirs', [])
        defines = cfg.get('defines', []) + defines
    if suite == 'drivers':
        dirs = list(reversed(lib.get('include_dirs', []))) + cfg.get('include_dirs', []) + dirs
    for d in dirs:
        if suites.local_include(d) and not (ROOT / d).is_dir():
            raise SystemExit('Include directory is missing: ' + d)
    return ([build.tool(env, compiler)] + flags + ['/D' + d for d in defines] +
            [x for d in dirs for x in ('/I', suites.include_path(str(ROOT), d))] +
            ['/c', '/Fo' + str(obj), Path(tu['source']).name], env)


def import_library(name, out, env, log):
    """Make an import library from the list of functions in scripts/link/NAME.txt."""
    source, exports = [], []
    for line in (ROOT / 'scripts/link' / (name + '.txt')).read_text().splitlines():
        if not line or line.startswith('#'):
            continue
        symbol, _, exported = line.partition(' ')
        function, size = re.fullmatch(r'_(\w+)@(\d+)', symbol).groups()
        # A DLL that exports the compiler's own name needs dllexport; another exported name goes to the .def file.
        source.append('%svoid __stdcall %s(%s) {}' % ('' if exported else '__declspec(dllexport) ', function,
                                                      ','.join('int a%d' % i for i in range(int(size) // 4))))
        exports += [exported] if exported else []
    (out / (name + '_stub.c')).write_text('\n'.join(source) + '\n')
    (out / (name + '.def')).write_text('LIBRARY %s.dll\n%s' % (name, 'EXPORTS\n%s\n' % '\n'.join(exports) if exports else ''))
    for cmd in ([build.tool(env, 'cl'), '/nologo', '/Zl', '/c', name + '_stub.c'],
                [build.tool(env, 'link'), '/lib', '/nologo', '/machine:ix86', '/def:' + name + '.def',
                 '/out:' + name + '.lib', name + '_stub.obj']):
        if run(cmd, log, cwd=out, env=env).returncode:
            raise SystemExit('Import library failed: %s, see %s' % (name, log))


def engine_program(mod):
    suite = SUITE[mod]
    man = suites.manifest(suite)
    cfg = man['modules'][mod]
    out = OUT / 'work' / mod
    if out.exists():
        shutil.rmtree(out)
    (out / 'obj').mkdir(parents=True)
    log = out / 'build.log'
    jobs = [(tu, out / 'obj' / suites.object_name(tu)) for tu in man['translation_units'] if mod in tu['modules']]

    def compile_one(job):
        tu, obj = job
        cmd, env = command(suite, man, cfg, mod, tu, obj)
        r = build.run_compiler(cmd, env=env, cwd=ROOT / Path(tu['source']).parent, capture_output=True, text=True, errors='replace')
        return tu['source'], r.returncode == 0 and obj.exists(), r.stdout + r.stderr
    build.toolchain_env(cfg['toolchain'], cfg.get('dx'))
    with cf.ThreadPoolExecutor(8) as pool:
        results = list(pool.map(compile_one, jobs))
    with open(log, 'a', encoding='utf-8') as f:
        f.writelines('== %s\n%s\n' % (s, text) for s, _, text in results)
    failed = [s for s, ok, _ in results if not ok]
    if failed:
        return 'compile failed: %s (%s)' % (', '.join(failed), log)
    return link_program(mod, man, {suites.object_name(tu): obj for tu, obj in jobs}, out, OUT / mod)


def link_program(mod, man, objects, out, image):
    """Link the compiled objects {name: path} of one program to IMAGE. Returns the problem, or None. Writes OUT/MOD.map."""
    suite, cfg, log = SUITE[mod], man['modules'][mod], out / 'build.log'
    groups = collections.defaultdict(list)
    for tu in man['translation_units']:
        if mod in tu['modules']:
            group = 'StdLith' if '/libraries/stdlith/' in tu['source'] else tu.get('lib', 'main')
            groups['main' if group == 'softsound' else group].append(Path(objects[suites.object_name(tu)]))
    env = dict(build.toolchain_env('msvc5_sp3', 'dx61sdk'))
    env['LIB'] = str(out) + ';' + env['LIB']
    for name in SYSTEM[mod].split():
        if (ROOT / 'scripts/link' / (name + '.txt')).is_file():
            import_library(name, out, env, log)
    libraries = sorted(g for g in groups if g != 'main')
    for g in libraries:
        (out / (g + '.rsp')).write_text('\n'.join('"%s"' % o for o in groups[g]) + '\n')
        if run([build.tool(env, 'link'), '/lib', '/nologo', '/out:%s.lib' % g, '@%s.rsp' % g], log, cwd=out, env=env).returncode:
            return 'library failed: %s (%s)' % (g, log)
    flags = ['/nologo', '/machine:ix86', '/incremental:no', '/subsystem:windows', '/map:%s.map' % mod, '/out:"%s"' % image]
    if mod != 'Client.exe':
        flags += ['/dll', '/implib:%s.imp.lib' % mod]
    if suite == 'renderer':
        (out / 'd3d.def').write_text(RENDERER_EXPORTS)
        flags.append('/def:d3d.def')
        env['LIB'] += ';' + build.toolchain_env(cfg['toolchain'], cfg.get('dx'))['LIB']
        libraries += ['libmmt']
    (out / 'link.rsp').write_text('\n'.join(
        flags + ['"%s"' % o for o in sorted(groups['main'])] + [x + '.lib' for x in SYSTEM[mod].split() + libraries + ['libcmt']]) + '\n')
    if image.exists():
        image.unlink()
    r = run([build.tool(env, 'link'), '@link.rsp'], log, cwd=out, env=env)
    if r.returncode or not image.exists():
        errors = [l for l in r.stdout.splitlines() if 'error' in l.lower()]
        return 'link failed (%s)\n   %s' % (log, '\n   '.join(errors[:12]))


def main(argv):
    game = {t[0]: t for t in measure.TARGETS}
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('programs', nargs='*', metavar='PROGRAM')
    a = ap.parse_args(argv)
    names = {n.lower(): n for n in list(SUITE) + list(game)}
    names.update({t[3].lower(): n for n, t in reversed(list(game.items()))})
    unknown = [p for p in a.programs if p.lower() not in names]
    if unknown:
        ap.error('unknown program: ' + ', '.join(unknown))
    chosen = [names[p.lower()] for p in a.programs] or list(SUITE) + list(game)
    OUT.mkdir(parents=True, exist_ok=True)
    failures = 0

    def report(name, problem, path):
        print('%-14s %s' % (name, 'FAILED: ' + problem if problem else 'ok  ' + os.path.relpath(path, ROOT)), flush=True)
        return bool(problem)
    for name in chosen:
        if name in SUITE:
            failures += report(name, engine_program(name), OUT / name)
    modules = [n for n in chosen if n in game]
    if modules:
        options = types.SimpleNamespace(tc='msvc5_sp3', link_tc=None, dx='dx6sdk', rebuild_libraries=False,
                                        released_ltguimgr=False, shared_pch=False, ltguimgr_tc='msvc5_sp3')
        work = OUT / 'work' / 'modules'
        builds = measure.BuildRound(mktree.make(work / 'src'), work, options)
        for name in modules:
            _, _, _, file, _ = game[name]
            r = builds.build(game[name], work / name)
            folder = OUT / ('nightmare' if name.endswith('_nm') else 'blood2')
            folder.mkdir(exist_ok=True)
            built = work / name / file
            if r.returncode == 0 and built.exists():
                shutil.copyfile(built, folder / file)
                failures += report(name, None, folder / file)
            else:
                failures += report(name, (r.stdout + r.stderr)[-1500:], None)
    print('%d of %d programs built' % (len(chosen) - failures, len(chosen)))
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
