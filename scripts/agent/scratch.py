"""Private scratch engine trees and builds; canonical files are never touched.

A scratch tree is a temporary root under build/agent/tmp/ holding a private copy of everything the
engine build reads: recon/engine (sources + manifest), every seeded unit the manifest uses,
materialized from recon/seeded (or from a candidate's re-derived unit) into build/seeded/<unit>, and
the external include directories (AppHeaders, shipping Misc). The oracle images stay where they are
(read-only; the scratch manifest names them by absolute path).

The build itself is scripts/build_engine.py, unmodified, run in a worker process whose build_engine.ROOT
points at the scratch root (--keep-seeded: compile the scratch's materialized units as they are). Its
subprocess module is replaced by a guard that only lets cl.exe run; with an object cache, a cl call whose
command line, compiled file and every non-TU file of the tree (headers) are unchanged reuses the object
of an earlier identical compile. Each TU source is compiled from its own directory by base name, so its
object does not depend on where the tree lives (verified by test_agent_tools.py: scratch objects equal
canonical-tree objects modulo the COFF timestamp). Promotion builds never use the cache.

Usage (worker, internal): python scripts/agent/scratch.py --worker ROOT OUT.json [--cache DIR] [--module M]
"""
import argparse, contextlib, io, json, os, shutil, subprocess, sys, tempfile, time
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agentlib as A


# ------------------------------------------------------------------------------------------------
# seeded units

def materialize_unit(unit, dst, src=None):
    """materialize_seeded.materialize() into DST from unit directory SRC (default recon/seeded/<unit>);
    every base file and every result is hash-checked."""
    import materialize_seeded as ms
    src = Path(src or (A.SEEDED / unit))
    meta = json.loads((src / 'seed.json').read_text())
    base_repo = A.ROOT / meta['base_repo']
    edits = json.loads((src / 'edits.json').read_text(encoding='latin-1'))
    dst = Path(dst)
    dst.mkdir(parents=True, exist_ok=True)
    for f, info in meta['files'].items():
        if not info['base']:
            shutil.copyfile(src / 'own' / f, dst / f)
            continue
        bp = base_repo / info['base']
        if ms.sha(str(bp)) != info['base_sha256']:
            raise RuntimeError('seed base file changed: %s' % bp)
        ex = {}
        for ep, h in info.get('extra_bases', {}).items():
            if ms.sha(str(base_repo / ep)) != h:
                raise RuntimeError('seed base file changed: %s' % (base_repo / ep))
            ex[ep] = ms.lines(str(base_repo / ep))
        out = ms.apply_ops(ms.lines(str(bp)), edits[f], ex)
        with open(dst / f, 'w', encoding='latin-1', newline='') as g:
            g.writelines(out)
    bad = [f for f, info in meta['files'].items() if A.sha((dst / f).read_bytes()) != info['sha256']]
    if bad:
        raise RuntimeError('materialized %s differs from its recorded sha256: %s' % (unit, bad))
    return dst


# ------------------------------------------------------------------------------------------------
# scratch trees

@contextlib.contextmanager
def tree(overrides=None, seeded_dirs=None, man=None, keep=False, label='scratch'):
    """Yield a populated scratch root. overrides: {scratch-relative path: bytes} applied last;
    seeded_dirs: {unit: directory holding seed.json/edits.json/own} replacing recon/seeded/<unit>;
    man: manifest dict replacing the canonical one."""
    A.TMP.mkdir(parents=True, exist_ok=True)
    # Every scratch root has the same path length: VC5's symbol-table order (not its code) depends on the
    # length of the include paths it probes (recon/engine/LOG.md; observed: vtable relocation symbol
    # indices of Packet.obj / serverde_impl.obj), so equal-length roots give identical objects.
    folder = tempfile.mkdtemp(prefix='s-', dir=A.TMP)
    root = Path(folder)
    try:
        (root / '.label').write_text(label)
        populate(root, overrides, seeded_dirs, man)
        yield root
    finally:
        if not keep:
            shutil.rmtree(folder, ignore_errors=True)


def populate(root, overrides=None, seeded_dirs=None, man=None):
    root = Path(root)
    # copies only: no links/junctions to canonical files (a scratch edit can never reach them)
    shutil.copytree(A.ROOT / 'recon' / 'engine', root / 'recon' / 'engine')
    man = json.loads(json.dumps(man)) if man is not None else A.manifest()
    for unit in A.seeded_units(man):
        materialize_unit(unit, root / 'build' / 'seeded' / unit, (seeded_dirs or {}).get(unit))
    for d in A.external_include_dirs(man):
        shutil.copytree(A.ROOT / d, root / d)
    for cfg in man['modules'].values():
        cfg['image'] = str((A.ROOT / cfg['image']).resolve())
    (root / 'recon' / 'engine' / 'manifest.json').write_text(json.dumps(man, indent=1), encoding='utf-8')
    (root / 'analysis').mkdir(exist_ok=True)
    for rel, data in (overrides or {}).items():
        p = root / rel
        if not p.resolve().is_relative_to(root.resolve()):
            raise ValueError('override outside scratch root: %s' % rel)
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)
    return root


PINNED = ('build_engine.py', 'engverify.py')


def pin_tools(root, rev):
    """Copy build_engine.py / engverify.py as committed at git REV into ROOT/_pinned (the worker imports
    them first). Returns {file: sha256}."""
    d = Path(root) / '_pinned'
    d.mkdir(exist_ok=True)
    out = {}
    for f in PINNED:
        r = subprocess.run(['git', '-C', str(A.ROOT), 'show', '%s:scripts/%s' % (rev, f)], capture_output=True)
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


def build(root, modules=None, cache=None, timeout=3600, pin_rev=None):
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
    t0 = time.time()
    r = subprocess.run(cmd, capture_output=True, text=True, errors='replace', timeout=timeout)
    if r.returncode or not out.exists():
        raise RuntimeError('scratch build worker failed (%d): %s %s' % (r.returncode, r.stdout[-3000:], r.stderr[-3000:]))
    res = json.loads(out.read_text())
    res['seconds'] = round(time.time() - t0, 1)
    res['tools'] = tool_identity(root)
    res['status'] = A.read_status(Path(root) / 'analysis' / 'engine_recon_status.json')
    res['objects'] = {}
    for mod in res['status']:
        d = Path(root) / 'build' / 'engine' / mod
        res['objects'][mod] = {p.name: str(p) for p in sorted(d.glob('*.obj'))} if d.exists() else {}
    return res


# ------------------------------------------------------------------------------------------------
# worker

def _tree_key(root, man):
    """Digest of every file a TU compile may read except the TU sources themselves (sources that some
    file #includes stay in), and except the manifest / docs."""
    root = Path(root)
    srcs = {(root / A.tu_text_path(t)).resolve() for t in man['translation_units']}
    files = []
    for base in [root / 'recon', root / 'build' / 'seeded', *[root / d for d in A.external_include_dirs(man)]]:
        files += A._files(base)
    included = set()
    for p in files:
        if p.suffix.lower() in ('.c', '.cpp', '.h', '.hpp', '.inl'):
            for kind, name in A.INCLUDE.findall(p.read_text(encoding='latin-1')):
                included.add(os.path.basename(name).lower())
    rows = {}
    for p in files:
        rp = p.resolve()
        if p.name in ('manifest.json',) or p.suffix.lower() == '.md':
            continue
        if rp in srcs and p.name.lower() not in included:
            continue
        rows[p.relative_to(root).as_posix()] = A.sha(p.read_bytes())
    return A.digest(rows)


class _Guard:
    """Stands in for build_engine's subprocess module: only cl.exe may run; optional object cache."""
    CompletedProcess = subprocess.CompletedProcess

    def __init__(self, root, cache, tree_key):
        self.root, self.cache, self.tree_key = str(root), cache, tree_key
        self.hits = self.misses = 0
        self.compiled = []
        self._tool = {}

    def _norm(self, s):
        s = str(s)
        return s.replace(self.root, '<S>').replace(self.root.replace('\\', '/'), '<S>')

    def run(self, cmd, **kw):
        exe = os.path.basename(str(cmd[0])).lower()
        if exe != 'cl.exe':
            raise RuntimeError('agent scratch build refuses to run %s (only cl.exe)' % cmd[0])
        cwd = kw.get('cwd') or os.getcwd()
        fo = next(a for a in cmd if str(a).startswith('/Fo'))[3:]
        src = os.path.join(cwd, str(cmd[-1]))
        self.compiled.append(os.path.basename(src))
        key = None
        if self.cache:
            if cmd[0] not in self._tool:
                self._tool[cmd[0]] = A.sha(open(cmd[0], 'rb').read())
            env = kw.get('env') or {}
            key = A.digest({'cmd': [self._norm(a) for a in cmd[1:]], 'cwd': self._norm(cwd), 'cl': self._tool[cmd[0]],
                            'INCLUDE': self._norm(env.get('INCLUDE', '')), 'src': A.sha(open(src, 'rb').read()),
                            'tree': self.tree_key})
            hit = Path(self.cache) / (key + '.obj')
            if hit.exists():
                shutil.copyfile(hit, fo)
                self.hits += 1
                return subprocess.CompletedProcess(cmd, 0, json.loads(hit.with_suffix('.json').read_text())['stdout'], '')
        r = subprocess.run(cmd, **kw)
        self.misses += 1
        if key and r.returncode == 0 and os.path.exists(fo):
            A.atomic_bytes(Path(self.cache) / (key + '.json'), json.dumps({'stdout': r.stdout}).encode())
            A.atomic_bytes(Path(self.cache) / (key + '.obj'), open(fo, 'rb').read())
        return r


def worker(root, out, cache=None, modules=None, pin=None):
    if pin:
        sys.path.insert(0, os.path.abspath(pin))
    import build_engine as be
    import engverify
    engverify.ROOT = str(A.ROOT)                     # pinned copy: analysis inputs stay the repository's
    root = os.path.abspath(root)
    man = json.loads(Path(root, 'recon', 'engine', 'manifest.json').read_text(encoding='utf-8'))
    guard = _Guard(root, cache, _tree_key(root, man) if cache else None)
    import inspect
    native_root = "'--root'" in inspect.getsource(be.main)   # build/agent_tools/build_engine.patch applied
    if not native_root:
        be.ROOT = root                               # every path build_engine derives is now in scratch
    be.subprocess = guard
    buf = io.StringIO()
    argv = (['--root', root] if native_root else []) + ['--keep-seeded'] + [x for m in (modules or []) for x in ('--module', m)]
    with contextlib.redirect_stdout(buf):
        try:
            rc = be.main(argv)
        except SystemExit as e:                      # toolchain/env failures inside build.py
            rc = e.code if isinstance(e.code, int) else 1
            print('SystemExit:', e.code)
        except Exception as e:
            rc = 1
            print('worker exception: %r' % (e,))
    if not guard.compiled and not rc:
        # fail closed: build_engine.py no longer compiles through its 'subprocess' module (refactored);
        # objects might then come from somewhere else than this scratch tree
        rc = 1
        buf.write('\nagent worker: build_engine.py made no cl.exe call through the guarded subprocess module; '
                  'update scripts/agent/scratch.py (or apply build/agent_tools/build_engine.patch)\n')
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
    """(section index, data, mask, relocations [(offset, symbol)]) of the COMDAT whose first symbol is SYM."""
    import coff
    from objmatch import patterns
    o = coff.CoffObj(Path(objpath).read_bytes())
    by = {s['index']: s for s in o.symbols}
    for i, sname, funcs, data, mask in patterns(o):
        if funcs and funcs[0][0] == sym:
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


def compare(module, image, objpath, sym, rva, with_delta=True):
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
    osize = original_size(module, rva)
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
        except Exception as e:                       # exploratory layer only
            res['deltaclass'] = {'error': repr(e)[:200]}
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
    return {(r['obj'], r['func']): r for r in status.get(module, {}).get('results', [])}


def strict_set(status, module):
    return {k for k, r in rows(status, module).items() if r['status'] in A.STRICT}


def peer_delta(before, after, module, obj=None):
    """Strict gains / losses between two statuses of MODULE (optionally only one object)."""
    a, b = strict_set(before, module), strict_set(after, module)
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
    a = ap.parse_args(argv)
    worker(a.worker[0], a.worker[1], a.cache, a.module, a.pin)


if __name__ == '__main__':
    main(sys.argv[1:])
