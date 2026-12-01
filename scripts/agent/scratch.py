"""Private copies of ordinary sources; guarded historical compilation and whole-module verification."""
import argparse, contextlib, io, json, os, re, shutil, subprocess, sys, tempfile, time
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agentlib as A


@contextlib.contextmanager
def tree(overrides=None, man=None, keep=False, label='scratch'):
    """Yield a populated scratch root. overrides: {scratch-relative path: bytes} applied last;
    man: manifest dict replacing the selected suite's canonical manifests."""
    A.TMP.mkdir(parents=True, exist_ok=True)
    # Every scratch root has the same path length: VC5's symbol-table order (not its code) depends on the
    # length of the include paths it probes (recon/engine/LOG.md; observed: vtable relocation symbol
    # indices of Packet.obj / serverde_impl.obj). Equal length is not a reproducibility guarantee:
    # ICL can vary code even at one fixed path; clean strict verification remains mandatory.
    folder = tempfile.mkdtemp(prefix='s-', dir=A.TMP)
    root = Path(folder)
    try:
        (root / '.label').write_text(label)
        populate(root, overrides, man)
        yield root
    finally:
        if not keep:
            shutil.rmtree(folder, ignore_errors=True)


def populate(root, overrides=None, man=None):
    root = Path(root)
    shutil.copytree(A.ROOT / 'recon', root / 'recon', ignore=shutil.ignore_patterns('experiments', 'results', 'knowledge', 'LOG.md'))
    # The selected suite can override its manifest (e.g. an evidence-supported RVA).
    if man is not None:
        for p in (root / 'recon' / A.SUITE).glob('manifest*.json'): p.unlink()
        (root / 'recon' / A.SUITE / 'manifest.json').write_text(json.dumps(man, indent=1))
    dirs = set()
    for suite in A.suites.SUITES:
        dirs.update(A.external_include_dirs(A.suites.manifest(suite, root)))
    for d in sorted(dirs, key=len):
        if not (root / d).exists():
            shutil.copytree(A.suites.input_path(d), root / d, dirs_exist_ok=True)
    (root / 'analysis').mkdir(exist_ok=True)
    for rel, data in (overrides or {}).items():
        p = root / rel
        if not p.resolve().is_relative_to(root.resolve()):
            raise ValueError('override outside scratch root: %s' % rel)
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)
    return root


PINNED = ('build_engine.py', 'build_renderer.py', 'build_drivers.py', 'engverify.py', 'suites.py', 'ledgercheck.py')


def pin_tools(root, rev):
    """Copy build_engine.py / engverify.py as committed at git REV into ROOT/_pinned (the worker imports
    them first). Returns {file: sha256}."""
    d = Path(root) / '_pinned'
    d.mkdir(exist_ok=True)
    out = {}
    for f in PINNED:
        r = subprocess.run(['git', '-c', 'safe.directory=' + str(A.ROOT), '-C', str(A.ROOT), 'show', '%s:scripts/%s' % (rev, f)], capture_output=True)
        if r.returncode:
            raise RuntimeError('cannot pin scripts/%s at %s: %s' % (f, rev, r.stderr.decode(errors='replace')))
        (d / f).write_bytes(r.stdout)
        out[f] = A.sha(r.stdout)
    return out


def tool_identity(root=None):
    """sha256 of the build_engine.py / engverify.py a build of ROOT uses (pinned copy or working tree)."""
    out = {}
    for f in PINNED:
        p = Path(root) / '_pinned' / f if root and (Path(root) / '_pinned' / f).exists() else A.SCRIPTS / f
        out[f] = A.sha(p.read_bytes())
    return out


def build(root, modules=None, cache=None, timeout=3600, pin_rev=None, tu_filter=None):
    """Run build_engine.py on scratch ROOT in a worker process. Returns {'rc', 'status', 'log', 'cache',
    'objects': {module: {obj: path}}, 'seconds', 'tools'}. pin_rev: use build_engine.py/engverify.py as
    committed at that git revision instead of the working tree."""
    out = Path(root) / 'agent_build.json'
    cmd = [sys.executable, os.path.abspath(__file__), '--worker', str(root), str(out)]
    if pin_rev:
        pin_tools(root, pin_rev)
        cmd += ['--pin', str(Path(root) / '_pinned')]
    if cache:
        cmd += ['--cache', str(cache)]
    for m in modules or []:
        cmd += ['--module', m]
    if tu_filter:
        cmd += ['--tu', tu_filter]
    t0 = time.time()
    r = subprocess.run(cmd, capture_output=True, text=True, errors='replace', timeout=timeout)
    if r.returncode or not out.exists():
        raise RuntimeError('scratch build worker failed (%d): %s %s' % (r.returncode, r.stdout[-3000:], r.stderr[-3000:]))
    res = json.loads(out.read_text())
    res['seconds'] = round(time.time() - t0, 1)
    res['tools'] = tool_identity(root)
    res['status'] = {}
    for suite in A.suites.SUITES:
        res['status'].update(A.read_status(Path(root) / 'analysis' / (suite + '_recon_status.json')))
    res['objects'] = {}
    for mod in res['status']:
        suite = next(k for k in A.suites.SUITES if mod in A.suites.manifest(k, root)['modules'])
        d = Path(root) / 'build' / suite / mod
        res['objects'][mod] = {p.name: str(p) for p in sorted(d.glob('*.obj'))} if d.exists() else {}
    return res


# ------------------------------------------------------------------------------------------------
# worker

def _include_dirs(cmd, env):
    """Read compiler include paths from the actual command and environment."""
    out = []
    i = 1
    while i < len(cmd):
        arg = str(cmd[i])
        if arg.lower() == '/i' and i + 1 < len(cmd):
            out.append(Path(cmd[i + 1])); i += 2; continue
        if arg.lower().startswith('/i') and len(arg) > 2:
            out.append(Path(arg[2:])); i += 1; continue
        if arg.startswith('-I') and len(arg) > 2:
            out.append(Path(arg[2:])); i += 1; continue
        i += 1
    out.extend(Path(p) for p in (env.get('INCLUDE') or '').split(os.pathsep) if p)
    # Windows environment paths are semicolon-delimited even if a test runs on another host.
    if os.pathsep != ';':
        out.extend(Path(p) for p in (env.get('INCLUDE') or '').split(';') if p)
    return list(dict.fromkeys(out))


def _tree_key(root, src, cmd, env=None, toolchain_ids=()):
    """Hash one compile's source/include closure and effective compile identity.

    The command carries the effective flags, defines, and include directories. The compiler executable
    and toolchain labels are added by _Guard; file hashing follows includes from this TU only, including
    headers outside the scratch root (for example SDK headers selected from INCLUDE).
    """
    root = Path(root).resolve()
    src = Path(src).resolve()
    env = env or {}
    incdirs = _include_dirs(cmd, env)
    seen, todo = set(), [src]
    while todo:
        p = todo.pop().resolve()
        if p in seen:
            continue
        seen.add(p)
        try:
            text = p.read_text(encoding='latin-1')
        except OSError:
            continue
        literal_includes = A.INCLUDE.findall(text)
        directives = re.findall(r'^[ \t]*#[ \t]*include\b[^\r\n]*', text, re.M)
        # A macro-expanded include cannot be resolved without preprocessing. Keep this compile out of
        # the object cache rather than guessing at its dependencies.
        if len(literal_includes) != len(directives):
            return None
        for kind, name in literal_includes:
            dirs = ([p.parent] if kind == '"' else []) + incdirs
            resolved = False
            for directory in dirs:
                q = (directory / name).resolve()
                if q.is_file():
                    todo.append(q)
                    resolved = True
                    break
            # An implicit compiler include directory may be absent from INCLUDE. Without a resolved
            # path, fail closed on caching this TU.
            if not resolved:
                return None
    rows = {}
    for p in sorted(seen, key=lambda x: str(x).lower()):
        try:
            rel = p.relative_to(root).as_posix()
        except ValueError:
            rel = str(p).replace('\\', '/')
        rows[rel] = A.sha(p.read_bytes())
    return A.digest({'files': rows, 'toolchains': sorted(set(toolchain_ids))})


def _toolchain_lookup_key(exe, include):
    return os.path.normcase(os.path.abspath(str(exe))).lower() + '|' + str(include or '').casefold()


class _Guard:
    """Stands in for build_engine's subprocess module: only cl.exe/icl.exe may run; optional object cache."""
    CompletedProcess = subprocess.CompletedProcess

    def __init__(self, root, cache, toolchain_ids=None):
        self.root, self.cache = str(root), cache
        self.toolchain_ids = toolchain_ids or {}
        self.hits = self.misses = 0
        self.compiled = []
        self._tool = {}

    def _norm(self, s):
        s = str(s)
        # Source/include/output path spelling is a compiler input, including __FILE__.
        return s

    def run(self, cmd, **kw):
        exe = os.path.basename(str(cmd[0])).lower()
        if exe not in ('cl.exe', 'icl.exe'):
            raise RuntimeError('agent scratch build refuses to run %s (only cl.exe/icl.exe)' % cmd[0])
        cwd = kw.get('cwd') or os.getcwd()
        fo = next(a for a in cmd if str(a).startswith('/Fo'))[3:]
        src = os.path.join(cwd, str(cmd[-1]))
        self.compiled.append(os.path.basename(src))
        key = None
        # ICL can emit different code for identical commands, paths and input bytes.
        # Cache reuse must not hide that variability from exploratory verification.
        if self.cache and exe != 'icl.exe':
            if cmd[0] not in self._tool:
                self._tool[cmd[0]] = A.sha(open(cmd[0], 'rb').read())
            env = kw.get('env') or {}
            tool_key = _toolchain_lookup_key(cmd[0], env.get('INCLUDE', ''))
            tc = self.toolchain_ids.get(tool_key, ())
            tree = _tree_key(self.root, src, cmd, env, tc)
            if tree is not None:
                key = A.digest({'cmd': [self._norm(a) for a in cmd[1:]], 'cwd': self._norm(cwd),
                                'compiler': self._norm(cmd[0]), 'cl': self._tool[cmd[0]],
                                'compiler_passes': {self._norm(p):h for p,h in A.compiler_dependencies(cmd[0]).items()},
                                'INCLUDE': self._norm(env.get('INCLUDE', '')),
                                'compile_environment': {k: env.get(k, '') for k in
                                    ('CL', '_CL_', 'TEMP', 'TMP', '__COMPAT_LAYER', '_NO_DEBUG_HEAP')},
                                'src': A.sha(open(src, 'rb').read()),
                                'tree': tree})
            hit = Path(self.cache) / (key + '.obj') if key else None
            if hit and hit.exists():
                shutil.copyfile(hit, fo)
                self.hits += 1
                return subprocess.CompletedProcess(cmd, 0, json.loads(hit.with_suffix('.json').read_text())['stdout'], '')
        r = subprocess.run(cmd, **kw)
        self.misses += 1
        if key and r.returncode == 0 and os.path.exists(fo):
            A.atomic_bytes(Path(self.cache) / (key + '.json'), json.dumps({'stdout': r.stdout}).encode())
            A.atomic_bytes(Path(self.cache) / (key + '.obj'), open(fo, 'rb').read())
        return r


def worker(root, out, cache=None, modules=None, pin=None, tu_filter=None):
    if pin:
        sys.path.insert(0, os.path.abspath(pin))
    import importlib, engverify
    engverify.ROOT = A.suites.input_path('.')
    root = os.path.abspath(root)
    combined = {'translation_units': [], 'include_dirs': []}
    toolchain_ids = {}
    from build import toolchain_env, tool
    for suite in A.suites.SUITES:
        man = A.suites.manifest(suite, root)
        combined['translation_units'] += man['translation_units']
        combined['include_dirs'] += A.external_include_dirs(man)
        for mod, cfg in man['modules'].items():
            if modules and mod not in modules:
                continue
            for tu in man['translation_units']:
                if mod not in tu.get('modules', []):
                    continue
                tc = tu.get('toolchain', {}).get(mod) or cfg['toolchain']
                cc = tu.get('compiler', {}).get(mod, cfg.get('compiler', 'cl.exe'))
                env = toolchain_env(tc, cfg.get('dx'))
                exe = tool(env, cc)
                key = _toolchain_lookup_key(exe, env.get('INCLUDE', ''))
                toolchain_ids.setdefault(key, set()).add(tc)
    guard = _Guard(root, cache, {k: sorted(v) for k, v in toolchain_ids.items()})
    buf = io.StringIO(); rc = 0
    with contextlib.redirect_stdout(buf):
        for suite in A.suites.SUITES:
            man = A.suites.manifest(suite, root)
            selected = [m for m in (modules or []) if m in man['modules']]
            if modules and not selected: continue
            be = importlib.import_module('build_' + suite)
            be.subprocess = guard
            argv = ['--root', root] + [x for m in selected for x in ('--module', m)]
            if tu_filter:
                argv += ['--tu', tu_filter]
            try:
                rc |= be.main(argv) or 0
            except Exception as e:
                rc = 1; print('worker exception: %r' % (e,))
    if not guard.compiled and not rc:
        rc = 1; buf.write('No guarded historical compiler calls made.\n')
    Path(out).write_text(json.dumps({'rc': rc or 0, 'log': buf.getvalue(), 'cache': {'hits': guard.hits, 'misses': guard.misses},
                                     'compiled': guard.compiled}))


# ------------------------------------------------------------------------------------------------
# comparison of one function against the oracle

_PE = {}


def image_text(path):
    path = str(path)
    if path not in _PE:
        import pefile
        pe = pefile.PE(path, fast_load=True)
        ts = next(s for s in pe.sections if s.Characteristics & 0x20)
        _PE[path] = (ts.VirtualAddress, ts.get_data()[:ts.Misc_VirtualSize])
    return _PE[path]


def islands(offsets):
    out = []
    for i in offsets:
        if out and i == out[-1][1]:
            out[-1][1] += 1
        else:
            out.append([i, i + 1])
    return out


def obj_function(objpath, sym):
    """Return the named COMDAT or exact anonymous section identity used by engverify."""
    import coff
    from objmatch import patterns
    o = coff.CoffObj(Path(objpath).read_bytes())
    by = {s['index']: s for s in o.symbols}
    for i, sname, funcs, data, mask in patterns(o):
        fname = funcs[0][0] if funcs else '%s#%d' % (sname, i + 1)
        if fname == sym or A.ledgercheck.stable_symbol(Path(objpath).parent.name,Path(objpath).name,fname) == A.ledgercheck.stable_symbol(Path(objpath).parent.name,Path(objpath).name,sym):
            rel = [(va, by.get(si, {'name': '?'})['name']) for va, si, typ in o.relocs(i)]
            return o, i, data, mask, rel
    return None


def original_size(module, rva):
    p = A.ROOT / 'analysis' / 'engine_functions.json'
    key = ('_sizes', module)
    if key not in _PE:
        sizes = {}
        try:
            for f in json.loads(p.read_text())['functions']:
                if f['module'] == module:
                    sizes[int(f['rva'], 16)] = f['size']
        except (OSError, ValueError):
            pass
        _PE[key] = sizes
    return _PE[key].get(rva)


def compare(module, image, objpath, sym, rva, with_delta=True, expected_size=None):
    """Byte/instruction response of SYM in OBJPATH against the image at RVA (masked comparison like
    engverify: relocation fields are wildcards). Guidance only -- never a status."""
    got = obj_function(objpath, sym)
    if got is None:
        return {'present': False}
    o, secidx, data, mask, rel = got
    res = {'present': True, 'candidate_size': len(data), 'relocations': len(rel)}
    if rva is None:
        res['note'] = 'no expected RVA (manifest) for this module'
        return res
    trva, text = image_text(image)
    off = rva - trva
    # Accepted claims have independently verified COMDAT extents. Inventory extents
    # may coalesce an initializer stub with the following ret/body; they remain
    # useful exploratory guidance but cannot extend an existing proof's boundary.
    osize = expected_size if expected_size is not None else original_size(module, rva)
    res['original_size'] = osize
    diffs = [k for k in range(len(data)) if mask[k] and not (0 <= off + k < len(text) and text[off + k] == data[k])]
    if osize is not None and osize > len(data):
        # trailing original bytes the candidate does not cover (alignment padding excluded: int3/nop runs)
        tail = text[off + len(data):off + osize]
        pad = len(tail) - len(tail.rstrip(b'\xcc\x90'))
        diffs += list(range(len(data), osize - pad))
    prefix = 0
    for k in range(len(data)):
        if mask[k] and not (0 <= off + k < len(text) and text[off + k] == data[k]):
            break
        prefix += 1
    suffix = 0
    for k in range(len(data) - 1, -1, -1):
        if mask[k] and not (0 <= off + k < len(text) and text[off + k] == data[k]):
            break
        suffix += 1
    isl = islands(diffs)
    masked = bytes(b if m else 0 for b, m in zip(data, mask))
    res.update({'differing_bytes': len(diffs), 'first_difference': diffs[0] if diffs else None,
                'exact_prefix': prefix, 'exact_suffix': suffix, 'mismatch_island_count': len(isl),
                'mismatch_islands': isl[:24],
                'effective_output_id': A.digest([masked.hex(), [[va, s] for va, s in rel]])})
    if with_delta:
        try:
            import deltaclass as D
            size = osize or len(data)
            pa = D.insns_pe(image, rva, size, D.atlas_names(module))
            pb = D.insns_obj(o, secidx, 0, len(data))
            r = D.classify(pa, pb, asserted=True)
            res['deltaclass'] = {'class': r.get('class'), 'flags': r.get('flags')}
            from knowledge import residual
            first = diffs[0] if diffs else None
            def window(insns):
                if first is None: return []
                pos = next((i for i,x in enumerate(insns) if x.off + x.size > first), len(insns) - 1)
                return [x.l1 for x in insns[max(0,pos-2):pos+3]]
            res['residual'] = residual(res, [window(pa), window(pb)] if diffs else None)
        except Exception as e:                       # exploratory layer only
            res['deltaclass'] = {'error': repr(e)[:200]}
    if 'residual' not in res:
        from knowledge import residual
        res['residual'] = residual(res)
    return res


def delta_show(module, image, objpath, sym, rva):
    """deltaclass --show text of oracle function vs candidate object function."""
    import deltaclass as D
    got = obj_function(objpath, sym)
    if got is None or rva is None:
        return None
    o, secidx, data, mask, rel = got
    pa = D.insns_pe(image, rva, original_size(module, rva) or len(data), D.atlas_names(module))
    pb = D.insns_obj(o, secidx, 0, len(data))
    r = D.classify(pa, pb, asserted=True)
    buf = io.StringIO()
    D.show(pa, pb, r, buf)
    return {'class': r.get('class'), 'flags': r.get('flags'), 'diff': buf.getvalue()}


# ------------------------------------------------------------------------------------------------
# status helpers

def rows(status, module):
    return {(r['obj'], A.ledgercheck.stable_symbol(module,r['obj'],r['func'])): r for r in status.get(module, {}).get('results', [])}


def strict_set(status, module):
    return {k for k, r in rows(status, module).items() if r['status'] in A.STRICT}


def peer_delta(before, after, module, obj=None):
    """Strict gains / losses between two statuses of MODULE (optionally only one object)."""
    a, b = strict_set(before, module), strict_set(after, module)
    prior, current = A.ledgercheck.rows(before), A.ledgercheck.rows(after)
    for key, row in prior.items():
        if key[0] != module or row['status'] not in A.STRICT: continue
        corrected = A.ledgercheck.proof_key(key, row, current)
        if corrected != key:
            a.discard(key[1:]); a.add(corrected[1:])
    if obj:
        a = {k for k in a if k[0] == obj}
        b = {k for k in b if k[0] == obj}
    return sorted('%s!%s' % k for k in b - a), sorted('%s!%s' % k for k in a - b)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--worker', nargs=2, metavar=('ROOT', 'OUT'), required=True)
    ap.add_argument('--cache')
    ap.add_argument('--module', action='append')
    ap.add_argument('--pin')
    ap.add_argument('--tu')
    a = ap.parse_args(argv)
    worker(a.worker[0], a.worker[1], a.cache, a.module, a.pin, a.tu)


if __name__ == '__main__':
    main(sys.argv[1:])
