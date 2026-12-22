"""Compile and link the whole game from this repository. No original game file is read.

  python scripts/build_all.py              default programs, into build/game
  python scripts/build_all.py d3d.ren      only the named programs

Programs: Client.exe Server.dll d3d.ren soft.ren softsnd.dll ima.dll DE_Msg.dll, and the game modules CShell.dll Object.lto CRes.dll
Blood2Sv.exe with their Nightmare Levels versions (cshell_nm object_nm cres_nm b2nmsrv_nm).
See docs/historical_build.md for tool setup and the separate original-file comparison.
The import libraries use VC5 SP2 (IMA) and VC6 RTM (Miles). See docs/restoration/audits/link_layout.md.

The icon, cursor and bitmaps of Client.exe are artwork of the original game and not part of this repository. Take them from your
own copy with python scripts/link/pictures.py; without them the program is linked without resources.
"""
import argparse, collections, concurrent.futures as cf, os, re, shutil, subprocess, sys, time, types
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build, compiler_process, historical_build, measure, mktree, suites

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'build' / 'game'
SYSTEM = {
    'Client.exe': 'mss32 winmm dplayx dinput kernel32 user32 gdi32 ole32 wsock32 dxguid uuid',
    'Server.dll': 'winmm dplayx kernel32 user32 ole32 wsock32 dxguid uuid',
    'd3d.ren': 'ddraw winmm kernel32 user32 dxguid uuid',
    'soft.ren': 'ddraw kernel32 user32 dxguid uuid',
    'softsnd.dll': 'kernel32 user32 dxguid uuid',
    'ima.dll': 'IMUSIC25 MSYNTH25 kernel32 uuid',
}
# Relative order after the import libraries. The placement of LIBCMT changes
# which undefineds are seen in the first archive search (see link_layout.md).
ARCHIVES = {
    'ima.dll': 'ImaMgr libcmt',                       # manager 1d50, CRT onexit 2cb0
    # WINMM timeGetTime at 14378 follows the first KERNEL32 group. The next pass places
    # RtlUnwind 10c30, log 10c40, baselist 122d0 and DirectSoundCreate 12790.
    'softsnd.dll': 'libcmt lith dsound StdLith dsndmgr winmm',
    'soft.ren': 'StdLith libmmt libcmt',              # 284c0, floor 28630, fpinit 28830
    'd3d.ren': 'StdLith libmmt libcmt',               # 41080, sqrt 411b0, chkstk 41450
    'Server.dll': 'StdLith libcmt rezmgr',            # 2bc70, sqrt 2c2b4, CRezItm 3d3b0
    'Client.exe': 'StdLith rezmgr libcmt',            # 686c0, CRezItm, fpinit 6c2c0
}
# The original export directory keeps the spelling of the DLL name.
DLL_NAMES = {'Server.dll': 'server.DLL', 'softsnd.dll': 'SoftSnd.dll'}
# Unmarked IMA import objects and Miles short imports with three 8168 descriptors.
IMPORT_TOOLS = {'IMUSIC25': 'msvc5_sp2', 'MSYNTH25': 'msvc5_sp2', 'mss32': 'msvc6_rtm'}
SUITE = {'Client.exe': 'engine', 'Server.dll': 'engine', 'd3d.ren': 'renderer', 'soft.ren': 'renderer',
         'softsnd.dll': 'drivers', 'ima.dll': 'drivers'}
RENDERER_EXPORTS = {
    'd3d.ren': 'LIBRARY d3drender.DLL\nEXPORTS\n GetSupportedModes @1\n FreeModeList @2\n RenderDLLSetup @3\n',
    'soft.ren': 'LIBRARY Soft.ren\nEXPORTS\n FreeModeList @1\n GetSupportedModes @2\n RenderDLLSetup @3\n',
}
# Our own file that only makes the compiler emit released inline functions for the function records. Real units define all of them,
# so the programs are linked without it. A function that only this file defined would stop the link.
STAND_INS = ('src/renderer/common/appheaders_inl.cpp',)
PICTURES = ROOT / 'scripts/link/client'
MESSAGE = 'DE_Msg.dll'
RESOURCES = {
    'Client.exe': ('scripts/link/client.rc', 'scripts/link/client_cursors.rc'),
    'Server.dll': ('src/engine/resources/server/server.rc',),
    'd3d.ren': ('scripts/link/d3d.rc',),
    'soft.ren': ('scripts/link/soft.rc',),
}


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
    if '/YX' in flags:
        flags.append('/Fp' + str(Path(obj).with_suffix('.pch')))
    intel = compiler.lower() == 'icl.exe'
    for d in dirs:
        if suites.local_include(d) and not (ROOT / d).is_dir():
            raise SystemExit('Include directory is missing: ' + d)
    return ([build.tool(env, compiler)] + flags + ['/D' + d for d in defines] +
            [x for d in dirs for x in ('/I', suites.relative_include(str(ROOT), d, tu['source']) if intel else suites.include_path(str(ROOT), d))] +
            ['/c', '/Fo' + (suites.relative_object(obj, (ROOT / tu['source']).parent) if intel else str(obj)), Path(tu['source']).name], env)


def import_library(name, out, log):
    """Build a name import library with LIB alone, without defining any middleware functions."""
    env = build.toolchain_env(IMPORT_TOOLS[name], None)
    dll = name + ('.dll' if name == 'mss32' else '.DLL')
    symbols, exports = [], []
    for line in (ROOT / 'scripts/link' / (name + '.txt')).read_text().splitlines():
        if not line or line.startswith('#'):
            continue
        symbol, _, exported = line.partition(' ')
        # With no objects LIB prefixes an underscore. On the second pass it
        # resolves public names against that x86 symbol index, including the
        # undecorated SynthesizerSimpleInit alias. All exports affect hints.
        symbols.append(symbol.removeprefix('_'))
        exports.append(exported or symbol)
    index = name + '_symbols'
    for target, names, inputs in [(index, symbols, []), (name, exports, [index + '.lib'])]:
        definition = target + '.def'
        (out / definition).write_text('LIBRARY %s\nEXPORTS\n %s\n' % (dll, '\n '.join(names)))
        cmd = [build.tool(env, 'link'), '/lib', '/nologo', '/machine:ix86',
               '/def:' + definition, '/out:' + target + '.lib'] + inputs
        if run(cmd, log, cwd=out, env=env).returncode:
            raise SystemExit('Import library failed: %s, see %s' % (name, log))


def combine_resources(paths, result):
    """Keep the RC-generated records from each unit under one RES header."""
    records = [path.read_bytes() for path in paths]
    header = bytes.fromhex('0000000020000000ffff0000ffff000000000000000000000000000000000000')
    if any(len(part) % 4 or not part.startswith(header) for part in records):
        raise ValueError('invalid resource compiler output')
    result.write_bytes(header + b''.join(part[len(header):] for part in records))


def order_main(mod, objects):
    """Use recorded input precedence where the shipping contribution order has witnesses."""
    path = ROOT / 'scripts/link' / (mod + '.order')
    objects = sorted(objects)
    if not path.is_file():
        return objects
    names = [line.partition('#')[0].strip().lower() for line in path.read_text().splitlines()]
    names = [name for name in names if name]
    order = {name: index for index, name in enumerate(names)}
    if len(order) != len(names):
        raise ValueError('repeated object in ' + path.name)
    return sorted(objects, key=lambda p: order.get(p.name.lower(), len(order)))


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
        if Path(cmd[0]).name.lower() == 'icl.exe':
            tmp = out / 'tmp' / obj.stem
            tmp.mkdir(parents=True)
            env = dict(env, TEMP=str(tmp), TMP=str(tmp))
        with build.compile_slot():
            r = compiler_process.compile(cmd, env=env, cwd=ROOT / Path(tu['source']).parent,
                                         capture_output=True, text=True, errors='replace')
        return tu['source'], r.returncode == 0 and obj.exists(), r.stdout + r.stderr
    build.toolchain_env(cfg['toolchain'], cfg.get('dx'))
    with cf.ThreadPoolExecutor(6) as pool:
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
        if mod in tu['modules'] and tu['source'] not in STAND_INS:
            group = 'StdLith' if '/libraries/stdlith/' in tu['source'] else tu.get('lib', 'main')
            if '/music/imamgr/' in tu['source']:
                group = 'ImaMgr'
            groups['main' if group == 'softsound' else group].append(Path(objects[suites.object_name(tu)]))
    # DX6.0 dxguid.obj matches the GUID runs in both renderers and engine
    # images. The 6.1 member diverges at +0x920 and adds 0xc0 bytes.
    env = dict(build.toolchain_env('msvc5_sp3', 'dx6sdk'))
    env['LIB'] = str(out) + ';' + env['LIB']
    for name in SYSTEM[mod].split():
        if name in IMPORT_TOOLS:
            import_library(name, out, log)
    libraries = ARCHIVES[mod].split()
    external = {'libmmt', 'libcmt'}
    if mod == 'softsnd.dll':
        external.update(('dsound', 'winmm'))
    if set(groups) - {'main'} != set(libraries) - external:
        raise ValueError('Check archive membership for ' + mod)
    for g in groups:
        if g == 'main':
            continue
        if g == 'ImaMgr':
            groups[g] = order_main(mod, groups[g])
        (out / (g + '.rsp')).write_text('\n'.join('"%s"' % o for o in groups[g]) + '\n')
        if run([build.tool(env, 'link'), '/lib', '/nologo', '/out:%s.lib' % g, '@%s.rsp' % g], log, cwd=out, env=env).returncode:
            return 'library failed: %s (%s)' % (g, log)
    if image.name.lower() == mod.lower():
        image = image.with_name(DLL_NAMES.get(mod, image.name))
    subsystem = 'windows,4.0' if mod == 'soft.ren' else 'windows'
    flags = ['/nologo', '/machine:ix86', '/incremental:no', '/subsystem:' + subsystem,
             '/map:%s.map' % mod, '/out:"%s"' % image]
    if mod != 'Client.exe':
        flags += ['/dll', '/implib:%s.imp.lib' % mod]
    resources = []
    if suite == 'renderer':
        (out / 'renderer.def').write_text(RENDERER_EXPORTS[mod])
        flags.append('/def:renderer.def')
        env['LIB'] += ';' + build.toolchain_env(cfg['toolchain'], cfg.get('dx'))['LIB']
    if mod == 'soft.ren':
        flags += ['/base:0x10000000', '/stack:1048576,4096', '/heap:1048576,4096']
    wanted = RESOURCES.get(mod, ())
    if mod == 'Client.exe' and not all((PICTURES / name).is_file() for name in re.findall(r'"client/(.+?)"', ''.join((ROOT / p).read_text() for p in wanted))):
        print('   Client.exe: artwork incomplete. Linking without resources (icon, cursors, bitmaps and splash). '
              'Run scripts/link/pictures.py with your own Client.exe.')
        wanted = ()
    for path in wanted:
        resource = ROOT / path
        result = out / (resource.stem + '.res')
        if run([build.tool(env, 'rc'), '/fo', result, resource.name], log, cwd=resource.parent, env=env).returncode:
            return 'resource compile failed (%s)' % log
        resources.append(result)
    if len(resources) > 1:
        combined = out / 'resources.res'
        combine_resources(resources, combined)
        resources = [combined]
    (out / 'link.rsp').write_text('\n'.join(
        flags + ['"%s"' % o for o in order_main(mod, groups['main']) + resources] +
        [x + '.lib' for x in SYSTEM[mod].split() + libraries]) + '\n')
    if image.exists():
        image.unlink()
    # Use the same hash-checked VC5 host as the game projects. LINK's
    # unstable qsort determines both equal-sized ICF survivors and IAT order.
    host = 'stock' if env.get('B2_LINK_DIR') else 'vc5-sp3'
    with build.game_link_executable(env, host) as linker:
        r = run([linker, '@link.rsp'], log, cwd=out, env=env)
    if r.returncode or not image.exists():
        errors = [l for l in r.stdout.splitlines() if 'error' in l.lower()]
        shown = errors[:12] + [l for l in errors[12:] if 'fatal error' in l.lower()]
        return 'link failed (%s)\n   %s' % (log, '\n   '.join(shown))


def message_program(out, image):
    out.mkdir(parents=True, exist_ok=True)
    log = out / 'build.log'
    log.write_text('')
    env = build.toolchain_env('msvc5_sp3', None)
    source = ROOT / 'src/engine/resources/de_msg'
    obj, res = out / 'Init.obj', out / 'ltmsg.res'
    commands = [
        (source, [build.tool(env, 'cl'), '/nologo', '/MT', '/W3', '/O2', '/DWIN32',
                  '/DNDEBUG', '/D_WINDOWS', '/D_MBCS', '/c', '/Fo' + str(obj), 'Init.cpp']),
        (source / 'Lang/EN', [build.tool(env, 'rc'), '/l', '0x409', '/d', 'NDEBUG',
                              '/i', source, '/fo', res, 'ltmsg.rc']),
    ]
    for cwd, cmd in commands:
        if run(cmd, log, cwd=cwd, env=env).returncode:
            return 'compile failed (%s)' % log
    flags = ['/nologo', '/dll', '/subsystem:windows', '/machine:I386', '/incremental:no',
             '/opt:ref', '/opt:icf', '/out:"%s"' % image, '/map:DE_Msg.map',
             obj.name, res.name, 'kernel32.lib']
    (out / 'link.rsp').write_text('\n'.join(flags) + '\n')
    with build.game_link_executable(env, 'vc5-sp3') as linker:
        if run([linker, '@link.rsp'], log, cwd=out, env=env).returncode or not image.is_file():
            return 'link failed (%s)' % log


def clear_work(path):
    if path.exists():
        if not path.resolve().is_relative_to(ROOT / 'build' / 'game' / 'work'):
            raise RuntimeError('Work directory is outside build/game/work: %s' % path)
        shutil.rmtree(path)


def main(argv):
    started = time.monotonic()
    os.environ['BLOOD2_COMPILE_SLOTS'] = str(min(6, int(os.environ.get('BLOOD2_COMPILE_SLOTS') or 6)))
    game = {t[0]: t for t in measure.TARGETS}
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('programs', nargs='*', metavar='PROGRAM')
    a = ap.parse_args(argv)
    names = {n.lower(): n for n in [*SUITE, MESSAGE, *game]}
    names.update({t[3].lower(): n for n, t in reversed(list(game.items()))})
    unknown = [p for p in a.programs if p.lower() not in names]
    if unknown:
        ap.error('unknown program: ' + ', '.join(unknown))
    chosen = list(dict.fromkeys(names[p.lower()] for p in a.programs)) or [*SUITE, MESSAGE, *game]
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / 'BUILD.json').unlink(missing_ok=True)
    record = historical_build.BuildRecord(OUT)
    failures = 0

    def report(name, problem, path, work, **settings):
        print('%-14s %s' % (name, 'FAILED: ' + problem if problem else 'ok  ' + os.path.relpath(path, ROOT)), flush=True)
        record.add(name, problem, path, work, **settings)
        return bool(problem)
    for name in chosen:
        work = OUT / 'work' / name
        if name == MESSAGE:
            clear_work(work)
            image = OUT / MESSAGE
            image.unlink(missing_ok=True)
            failures += report(name, message_program(work, image), image, work,
                               dx=None, host='vc5-sp3')
        elif name in SUITE:
            problem = engine_program(name)
            compile_commands = []
            if not problem:
                suite = SUITE[name]
                man = suites.manifest(suite)
                compile_commands = [
                    command(suite, man, man['modules'][name], name, tu,
                            work / 'obj' / suites.object_name(tu))[0]
                    for tu in man['translation_units'] if name in tu['modules']
                ]
            failures += report(name, problem, OUT / name, work, dx='dx6sdk',
                               host='stock' if os.environ.get('B2_LINK_DIR') else 'vc5-sp3',
                               compile_commands=compile_commands)
    modules = [n for n in chosen if n in game]
    if modules:
        options = types.SimpleNamespace(tc='msvc5_sp3', link_tc=None, dx='dx6sdk', rebuild_libraries=False,
                                        released_ltguimgr=False, shared_pch=False, ltguimgr_tc='msvc5_sp3')
        work = OUT / 'work' / 'modules'
        clear_work(work)
        builds = measure.BuildRound(mktree.make(work / 'src', include_released=False), work, options)
        for name in modules:
            _, _, _, file, _ = game[name]
            r = builds.build(game[name], work / name)
            folder = OUT / ('nightmare' if name.endswith('_nm') else 'blood2')
            folder.mkdir(exist_ok=True)
            built = work / name / file
            if r.returncode == 0 and built.exists():
                shutil.copyfile(built, folder / file)
                failures += report(name, None, folder / file, work / name, dx=options.dx,
                                   shared=work, host=build.GAME_LINK_HOSTS[game[name][1]])
            else:
                failures += report(name, (r.stdout + r.stderr)[-1500:], None, work / name)
    record.write(time.monotonic() - started)
    print('%d of %d programs built' % (len(chosen) - failures, len(chosen)))
    return 1 if failures else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
