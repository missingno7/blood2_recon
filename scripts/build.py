"""Command-line rebuild of the released Blood II projects with a historical toolchain.

Usage:
  python scripts/build.py PROJECT CONFIG [--tc msvc5_sp3] [--dx dx6sdk] [--src DIR] [--jobs N]
                          [--only NAME.cpp] [--no-link] [--stock-link-host] [--map]

  PROJECT: cshell | object | cres | serv
  CONFIG:  dsp configuration short name, e.g. "Release", "Release AddOn"

Mimics what Developer Studio 5.0 does for the configuration:
  * each translation unit compiled with the .dsp CPP flags, cwd = project dir
  * /YX projects (default --pch ide): serial compilation in .dsp order with msdev's
    /Fp"<objdir>/<project>.pch" /YX /Fd"<objdir>/" /FD, i.e. every TU creates the shared automatic PCH
    (no two TUs share a header prefix, so each recreates it -- as in an IDE Rebuild All)
  * rc with the .dsp RSC flags
  * link with the .dsp LINK32 flags + IDE-implied /incremental:no and /implib, objects in .dsp order
/YX is NOT codegen-neutral: VC5 code generation depends on the TU's symbol count (declarations +
one per distinct source file), and compiling while creating an automatic PCH shifts that count
(docs/object_residue.md). --pch drop reproduces the old parallel build without /YX /FD (diagnostics).
/Fo, /Fp redirect into build/.
Outputs go to build/<tc>/<project>/<config>/ ; nothing is written under assets/.
"""
import argparse, concurrent.futures as cf, contextlib, hashlib, os, re, shutil, subprocess, sys, tempfile, time
from pathlib import Path

sys.path.insert(0, os.path.dirname(__file__))
import dsp as dspmod

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
PROJECTS = {
    'cshell': 'ClientShellDLL/ClientShellDLL.dsp',
    'object': 'ObjectDLL/ObjectDLL.dsp',
    'cres':   'ClientRes/ClientRes.dsp',
    'serv':   'Blood2Serv/CoolServ.dsp',
}
# Use the same VC5 SP3 host across game projects. Keep --stock-link-host as a control.
GAME_LINK_HOSTS = {'cshell': 'vc5-sp3', 'object': 'vc5-sp3', 'cres': 'vc5-sp3', 'serv': 'vc5-sp3'}
VC5_SP3_LINK_SHA256 = '04c892989f4cc8076ef45e033215eb7aefbdf1459cbee9b13a81f8ddb718b579'
VC5_SP3_HOST_CRT_SHA256 = 'e390b0529fb9ee1214bb68302a4658b578134d92ab76bc5eb48f3badd843d210'
_env_cache = {}


def compile_slot():
    """Machine-wide cap on concurrent compiler processes (all workers, scans and builds of this checkout share
    it): byte-range locks on build/locks/compile-N.lock, BLOOD2_COMPILE_SLOTS (default half the CPUs, >= 2).
    Windows releases a lock when its process exits, so a killed compile never leaks a slot. Too many parallel
    compiles froze a sibling project's host twice (blupi_recon, 2026-10-17)."""
    slots = max(1, int(os.environ.get('BLOOD2_COMPILE_SLOTS') or max(2, (os.cpu_count() or 4) // 2)))
    lock_dir = os.path.join(ROOT, 'build', 'locks')
    os.makedirs(lock_dir, exist_ok=True)

    @contextlib.contextmanager
    def held():
        if os.name != 'nt':
            yield
            return
        import msvcrt
        while True:
            for index in range(slots):
                handle = open(os.path.join(lock_dir, 'compile-%d.lock' % index), 'a+b')
                try:
                    msvcrt.locking(handle.fileno(), msvcrt.LK_NBLCK, 1)
                except OSError:
                    handle.close()
                    continue
                try:
                    yield
                finally:
                    handle.seek(0)
                    msvcrt.locking(handle.fileno(), msvcrt.LK_UNLCK, 1)
                    handle.close()
                return
            time.sleep(0.05)
    return held()


def run_compiler(cmd, **kw):
    """subprocess.run for a compiler process, inside a machine-wide compile slot."""
    with compile_slot():
        return subprocess.run(cmd, **kw)


def toolchain_env(tc, dx):
    base = dict(os.environ)
    key = (tc, dx, tuple(sorted(base.items())))
    if key in _env_cache:
        return _env_cache[key]
    script = os.path.join(ROOT, 'scripts', 'env', tc + '.cmd')
    cmd = 'call "%s" >nul && ' % script
    base['B2_DXSDK'] = dx or ''        # env scripts prepend C:\tools\<dx>\{INCLUDE,LIB} when set
    out = subprocess.run('cmd /d /c "%s set"' % cmd, capture_output=True, text=True, shell=False, env=base)
    if out.returncode:
        raise SystemExit('env script failed: %s\n%s' % (cmd, out.stderr))
    env = dict(line.split('=', 1) for line in out.stdout.splitlines() if '=' in line and not line.startswith('='))
    _env_cache[key] = env
    return env


def tool(env, name):
    """Resolve a tool against the toolchain PATH (subprocess would use the parent PATH)."""
    p = shutil.which(name, path=env['PATH'])
    if not p:
        raise SystemExit('%s not found on toolchain PATH' % name)
    return p


def game_link_host(project, linker_tc, env, stock=False):
    # Keep explicit alternative linker experiments on their selected PATH.
    if stock or linker_tc != 'msvc5_sp3' or env.get('B2_LINK_DIR'):
        return 'stock'
    return GAME_LINK_HOSTS[project]


@contextlib.contextmanager
def game_link_executable(env, host):
    linker = tool(env, 'link')
    if host == 'stock':
        yield linker
        return

    crt = Path(env['MSVC_ROOT']) / 'VC' / 'REDIST' / 'msvcrt.dll'
    files = ((Path(linker), 'link.exe', VC5_SP3_LINK_SHA256),
             (crt, 'msvcrt.dll', VC5_SP3_HOST_CRT_SHA256))
    stage_root = Path(ROOT) / 'build' / 'link-host'
    stage_root.mkdir(parents=True, exist_ok=True)
    # Each link gets a fresh directory, so concurrent builds cannot replace one
    # another's files. Copy the very bytes that passed the hash check.
    with tempfile.TemporaryDirectory(dir=stage_root, prefix='vc5-') as directory:
        stage = Path(directory)
        for source, name, expected in files:
            data = source.read_bytes()
            actual = hashlib.sha256(data).hexdigest()
            if actual != expected:
                raise ValueError(f'VC5 SP3 link host SHA-256 mismatch for {source}: expected {expected}, got {actual}')
            (stage / name).write_bytes(data)
        (stage / 'link.exe.local').touch()
        yield str(stage / 'link.exe')


def unq(s):
    return s[1:-1] if len(s) >= 2 and s[0] == s[-1] == '"' else s


def build_gamespy(out, log):
    source = Path(ROOT) / 'src/libraries/gamespy'
    release = out / 'Release'
    release.mkdir(parents=True, exist_ok=True)
    pch = release / 'GameSpyMgr.pch'
    pch.unlink(missing_ok=True)
    env = toolchain_env('msvc5_sp3', None)
    # VC5's automatic PCH creation emits the inline getters after the main methods.
    manager_flags = ['/W3', '/GX', '/Gy', '/Gf', '/DWIN32', '/DNDEBUG', '/D_WINDOWS', '/YX', '/Fp' + str(pch)]
    for name, flags in [('gsutils', []), ('GameSpyMgr', manager_flags)]:
        args = [tool(env, 'cl'), '/nologo', '/O2', '/MT', '/c', *flags,
                '/Fo' + str(release / (name + '.obj')), str(source / (name + '.cpp'))]
        result = run_compiler(args, cwd=out, env=env, capture_output=True, text=True, errors='replace')
        log.write(f'== GameSpy {name} rc={result.returncode}\n'
                  f'{subprocess.list2cmdline(args)}\n{result.stdout}{result.stderr}')
        if result.returncode:
            return result.returncode
    # LIB 5.10 stores these two members in reverse argument order.
    args = [tool(env, 'lib'), '/nologo', '/out:GameSpyMgr.lib',
            r'.\Release\GameSpyMgr.obj', r'.\Release\gsutils.obj']
    result = subprocess.run(args, cwd=out, env=env, capture_output=True, text=True, errors='replace')
    log.write(f'== GameSpy LIB rc={result.returncode}\n'
              f'{subprocess.list2cmdline(args)}\n{result.stdout}{result.stderr}')
    return result.returncode


def compile_tu(src, flags, objdir, cwd, env, pchfile, keep_yx=False):
    name = os.path.splitext(os.path.basename(src))[0]
    obj = os.path.join(objdir, name + '.obj')
    args = [tool(env, 'cl')]
    for f in flags:
        if keep_yx and (f == '/FD' or f.startswith('/YX')):
            # msdev form: /Fp"$(IntDir)/<project>.pch" /YX /Fo"$(IntDir)/" /Fd"$(IntDir)/" /FD
            args += [f.replace('"', '')] + (['/Fp' + pchfile] if f.startswith('/YX') else ['/Fd' + objdir + os.sep])
            continue
        if f in ('/YX', '/FD') or f.startswith('/YX'):
            continue
        if f.startswith(('/Yc', '/Yu')):
            args += [f.replace('"', ''), '/Fp' + pchfile]
            continue
        args.append(unq(f) if not f.startswith('/') else f.replace('"', ''))
    args += ['/Fo' + obj, os.path.relpath(src, cwd)]
    t = time.time()
    p = subprocess.run(args, cwd=cwd, env=env, capture_output=True, text=True, errors='replace')
    return src, obj, p.returncode, p.stdout + p.stderr, time.time() - t, args


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('project', choices=PROJECTS)
    ap.add_argument('config')
    ap.add_argument('--tc', default='msvc5_sp3')
    ap.add_argument('--dx', default='dx6sdk')
    ap.add_argument('--link-tc', default=None, help='toolchain for rc/link (default: same as --tc)')
    ap.add_argument('--stock-link-host', action='store_true', help='use the linker on toolchain PATH without staging')
    ap.add_argument('--src', default=os.path.join(ROOT, 'build', 'src', 'game'),
                    help='assembled source tree (default: build/src/game, made by scripts/mktree.py)')
    ap.add_argument('--out', default=None)
    ap.add_argument('--jobs', type=int, default=os.cpu_count())
    ap.add_argument('--only', action='append')
    ap.add_argument('--no-link', action='store_true')
    ap.add_argument('--map', action='store_true', help='also emit a .map (does not alter the image)')
    ap.add_argument('--extra-cflags', default='')
    ap.add_argument('--lib-first', action='append', default=[],
                    help='directory searched before the .dsp libpaths (e.g. a rebuilt LTGUIMgr.lib)')
    ap.add_argument('--drop-cflags', default='', help='space-separated flags to remove (flag-matrix testing)')
    ap.add_argument('--pch', choices=['drop', 'ide'], default='ide',
                    help="ide (default): keep /YX /FD and compile serially in .dsp order sharing one automatic PCH, "
                         "as msdev does; drop: remove /YX and /FD and compile in parallel (pre-2026-10 procedure). "
                         "/YX is NOT codegen-neutral (docs/object_residue.md)")
    a = ap.parse_args(argv)

    a.src = os.path.abspath(a.src)
    d = dspmod.Dsp(os.path.join(a.src, PROJECTS[a.project]))
    cfg = d.configs[a.config]
    slug = a.config.replace(' ', '_')
    out = os.path.abspath(a.out) if a.out else os.path.join(ROOT, 'build', a.tc, a.project, slug)
    objdir = os.path.join(out, 'obj')
    os.makedirs(objdir, exist_ok=True)
    env = dict(toolchain_env(a.tc, a.dx))
    lenv = dict(toolchain_env(a.link_tc, a.dx)) if a.link_tc else env
    pchfile = os.path.join(objdir, d.name + '.pch')

    srcs = d.sources(a.config)
    drop = set(a.drop_cflags.split())
    cpps = [(p, [x for x in f if x not in drop] + a.extra_cflags.split()) for p, k, f in srcs if k == 'cpp']
    if a.only:
        cpps = [(p, f) for p, f in cpps if os.path.basename(p).lower() in [x.lower() for x in a.only]]
    log = open(os.path.join(out, 'build.log'), 'w')
    commands = []
    fails = []
    # PCH creators first (serially), then everything else in parallel
    first = [c for c in cpps if any(x.startswith('/Yc') for x in c[1])]
    rest = [c for c in cpps if c not in first]
    if a.pch == 'ide':
        # one shared auto-PCH, serial, .dsp order (each TU reuses or recreates it, as in an IDE "Rebuild All")
        if os.path.exists(pchfile):
            os.remove(pchfile)
        first, rest = first + rest, []
    for p, f in first:
        r = compile_tu(p, f, objdir, d.dir, env, pchfile, keep_yx=a.pch == 'ide')
        commands.append(r[5])
        log.write('== %s rc=%d %.1fs\n%s\n' % (r[0], r[2], r[4], r[3]))
        if r[2]: fails.append(r[0])
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        for r in ex.map(lambda c: compile_tu(c[0], c[1], objdir, d.dir, env, pchfile), rest):
            commands.append(r[5])
            log.write('== %s rc=%d %.1fs\n%s\n' % (r[0], r[2], r[4], r[3]))
            if r[2]: fails.append(r[0])
    objs = []
    for p, k, f in srcs:
        base = os.path.splitext(os.path.basename(p))[0]
        if k == 'cpp':
            objs.append(os.path.join(objdir, base + '.obj'))
        elif k == 'rc':
            res = os.path.join(objdir, base + '.res')
            args = [tool(env, 'rc')] + [x.replace('"', '') for x in f] + ['/fo' + res, os.path.relpath(p, d.dir)]
            args[0] = tool(lenv, 'rc')
            commands.append(args)
            r = subprocess.run(args, cwd=d.dir, env=lenv, capture_output=True, text=True, errors='replace')
            log.write('== %s rc=%d\n%s%s\n' % (p, r.returncode, r.stdout, r.stderr))
            if r.returncode: fails.append(p)
            objs.append(res)
        elif k == 'lib':
            objs.append(p)
    import json
    with open(os.path.join(out, 'compile_commands.json'), 'w', encoding='utf-8') as stream:
        json.dump(commands, stream)
    print('%s %s [%s]: compiled %d TUs, %d failures' % (a.project, a.config, a.tc, len(cpps), len(fails)))
    for f in fails:
        print('  FAIL', os.path.relpath(f, a.src))
    if a.no_link or a.only or fails:
        return 1 if fails else 0

    lflags = ['/libpath:' + os.path.abspath(x) for x in a.lib_first]
    if a.project == 'serv':
        gamespy = Path(out) / 'gamespy'
        if build_gamespy(gamespy, log):
            print('GameSpyMgr source build failed, see', log.name, file=sys.stderr)
            return 1
        lflags.insert(0, '/libpath:' + str(gamespy))
    outname = None
    for x in cfg['link']:
        if x.startswith('/out:'):
            outname = os.path.basename(unq(x[5:]))
            continue
        if x.startswith('/libpath:'):
            lflags.append('/libpath:' + os.path.normpath(os.path.join(d.dir, unq(x[9:]))))
            continue
        lflags.append(x.replace('"', ''))
    lflags = [x for x in lflags if x not in cfg['link_sub']]
    if a.project == 'cshell' and a.config in ('Release', 'Release AddOn'):
        # The released header names this archive, but the release links use none of it.
        lflags.append('/nodefaultlib:StdLith.lib')
    target = os.path.join(out, outname)
    if '/debug' not in lflags:
        lflags.append('/incremental:no')
    if '/pdb:none' not in lflags:
        lflags.append('/pdb:' + os.path.join(out, os.path.splitext(outname)[0] + '.pdb'))
    if '/dll' in lflags:
        lflags.append('/implib:' + os.path.join(objdir, os.path.splitext(outname)[0] + '.lib'))
    if a.map:
        lflags.append('/map:' + os.path.join(out, os.path.splitext(outname)[0] + '.map'))
    # The original server and CShell Rich records put unmarked input before CVTRES.
    # Group resources last at link time only. Preserve relative order within both groups.
    objs.sort(key=lambda path: path.lower().endswith('.res'))
    rsp = os.path.join(out, 'link.rsp')
    with open(rsp, 'w') as g:
        g.write(' '.join(lflags + ['/out:"%s"' % target]) + '\n')
        g.write('\n'.join('"%s"' % o for o in objs) + '\n')
    host = game_link_host(a.project, a.link_tc or a.tc, lenv, stock=a.stock_link_host)
    try:
        with game_link_executable(lenv, host) as linker:
            r = subprocess.run([linker, '@' + rsp], cwd=d.dir, env=lenv, capture_output=True, text=True,
                               errors='replace')
    except (OSError, ValueError) as exc:
        log.write(f'== LINK host={host}: {exc}\n')
        print(f'LINK host={host}: {exc}', file=sys.stderr)
        return 1
    log.write('== LINK host=%s rc=%d\n%s%s\n' % (host, r.returncode, r.stdout, r.stderr))
    print('link rc=%d -> %s' % (r.returncode, target))
    if r.returncode:
        print(r.stdout[-3000:], r.stderr[-2000:])
    return r.returncode


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
