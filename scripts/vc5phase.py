"""VC5 (MSVC 5.0 SP3, engine suite) symbol-counter diagnostics. Diagnostic only: nothing here is ever promoted,
and filler declarations are measurement probes, never source (docs/vc5_phase_model.md).

VC5 numbers front-end symbols (declarations, parameters, locals, source labels) and back-end temporaries (inline-
expansion copies, labels, float constants) from ONE translation-unit-wide counter; the back end starts after the
last front-end number of the whole TU. Tie-breaks (register choice, SIB base/index, commutative x87 operands) depend
on bits of these absolute numbers, so a function's code can move when anything else in the TU changes.

Candidate files are compiled the way the gate builds them. The scratch tree carries the source and manifests at their
canonical paths, and the TU is compiled from its directory by base name with the
tree's include directories (build_engine.py / build_drivers.py command). VC5 counts one TU-counter id per distinct include
path SPELLING it opens, not per content or file identity: a copy of a header beside a redirected header, or a second
spelling of the same file (slashes for backslashes, a path relative to the TU directory), costs one id more than the
canonical layout, even when the copy is empty. A candidate header must therefore sit at its canonical path to be measured
faithfully. --overlay REL=PATH puts PATH at its repository-relative location in the scratch source tree.
--pkg DIR puts every source/header file of DIR at the
unique canonical file of the same name; --patch replays a scripts/agent/mkpatch.py JSON patch (what search.py --patch
gets). --src is the candidate text of the TU itself. Never redirect a header by an absolute-path #include (warned about).

subcommands
  scan MODULE TU [--src FILE] [--overlay REL=PATH ...] [--pkg DIR ...] [--patch PATCH.json ...]
       --at top|late|end|before:TEXT|line:N --range A:B[:STEP] (or A..B) [--jobs N] [--json OUT]
      Insert K `extern int` declarations at the position (top = forced include before everything, late = after the
      last #include, end = after all source, before:TEXT = before the first occurrence of TEXT, line:N = before
      source line N) and verify the object alone against the image. Prints, per function whose status changes, the K
      values where it is strict. end shifts only back-end numbers (and template instances, numbered after all
      source); before:F shifts F's own front-end numbers and everything after it; top/late shift everything.
  bisect TU FUNC [--src FILE] [--overlay REL=PATH ...] [--pkg DIR ...] [--patch PATCH.json ...] [--modules M,M]
       [--range A:B] [--step N] [--jobs N]
      Anchor bisection (VC5-CTX-03): scan before every N-th top-level declaration line of the TU, for each module;
      per anchor print the K where FUNC is strict and the K keeping every K=first-strict function strict. A K window
      that holds from the top down to some line localises where genuine declarations are missing (or surplus).
  listing MODULE TU [--src FILE] [--overlay REL=PATH ...] [--pkg DIR ...] [--patch PATCH.json ...] [--out DIR]
                                                  compile with /FAs and print the listing path
  countermap LISTING [LISTING2]                   per function (compile order): lowest/highest $L/$T number; with two
                                                  listings, the shift of each function's numbers
  calib                                           counter cost of common constructs (micro TU)
  inline-budget                                   reproduce VC5 /O2 per-caller inline budget and wrapper order
  wrapmap TU                                      per site: the typed wrapper implied by the Shogo debug body (source
                                                  order) or the Server.dll object, with an explicit-cast check
  maccalls NAME                                   Shogo Mac call list (inline members are calls there: accessor /
                                                  wrapper use of client-side functions)
  callcmp MODULE [--top N]                        non-strict rows whose native call list differs from ours (inline-pattern
                                                  and wrapper-signature candidates; uses build/engine objects)
"""
import struct, argparse, contextlib, json, os, posixpath, queue, re, shutil, subprocess, sys, tempfile, threading
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import suites
from build import compile_slot, toolchain_env, tool, run_compiler
from compiler_process import compile as compile_process

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
STRICT = ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')


def _tu(mod, key):
    man = next((m for suite in suites.SUITES for m in [suites.manifest(suite, ROOT)] if mod in m['modules']), None)
    if man is None:
        raise SystemExit('Unknown module: ' + mod)
    exact = [t for t in man['translation_units'] if mod in t['modules'] and
             key.lower() in (suites.object_name(t).lower(), (t['source'] + '@' + suites.object_name(t)).lower())]
    tus = exact or [t for t in man['translation_units'] if mod in t['modules'] and key.lower() in t['source'].lower()]
    if len(tus) != 1:
        raise SystemExit('TU %r for %s: %d matches %s' % (key, mod, len(tus), [t['source'] for t in tus][:5]))
    return man, tus[0]


def _cmdline(man, tu, mod, extra_flags='', root=None, exact=False):
    """(toolchain env, compiler command up to the include dirs). ROOT: the tree whose include directories are used
    (default: this checkout; a scratch root for compiles in the gate layout). EXACT: compose the command as
    build_engine.py / build_drivers.py / build_renderer.py do -- no extra /I of the TU's own directory, because the gate compiles the TU
    from that directory by base name (see _compile_tu). The default keeps the diagnostic form used by c2trace/vc5mine."""
    root = root or ROOT
    cfg = man['modules'][mod]
    if mod.split('@', 1)[0].lower().endswith('.ren') or cfg.get('compiler', '').lower() == 'icl.exe':
        # Mirror build_renderer.compile_module without changing its protected compile recipe.
        # test_renderer_tooling records every real build command to prevent drift.
        tc = tu.get('toolchain', {}).get(mod)
        env = toolchain_env(tc or cfg['toolchain'], cfg.get('dx'))
        cc = tu.get('compiler', {}).get(mod, 'cl.exe') if tc else cfg.get('compiler', 'icl.exe')
        dirs = tu.get('include_dirs', man['include_dirs']) + cfg.get('include_dirs', [])
        incs = [x for d in dirs for x in ('/I', suites.include_path(root, d) if tc else suites.relative_include(root, d, tu['source']))]
        cflags = tu.get('cflags', {}).get(mod, cfg['cflags']) + ' ' + extra_flags
        defs = ['/D' + d for d in cfg.get('defines', []) + tu.get('defines', {}).get(mod, [])]
        # One source per invocation preserves the manifest's -Qip compilation unit.
        return env, [tool(env, cc)] + cflags.split() + defs + incs
    # as build_drivers.py: module-level include dirs and the DirectX SDK environment (drivers manifests), then the
    # TU's dirs, with a library's own dirs first; engine/renderer modules have neither module field
    env = toolchain_env(cfg['toolchain'], cfg.get('dx'))
    dirs = cfg.get('include_dirs', []) + tu.get('include_dirs', man.get('include_dirs', []))
    incs = [x for d in dirs for x in ('/I', suites.include_path(root, d))]
    lib = man.get('libraries', {}).get(tu.get('lib'), {})
    for d in lib.get('include_dirs', []):
        incs = ['/I', os.path.join(root, d)] + incs
    cflags = tu.get('cflags', {}).get(mod, lib.get('cflags', cfg['cflags'])) + ' ' + extra_flags
    defs = [x for d in tu.get('defines', {}).get(mod, []) for x in ('/D', d)]
    if not exact:
        incs = ['/I', os.path.dirname(os.path.join(root, tu['source']))] + incs
    return env, [tool(env, 'cl')] + cflags.split() + defs + incs


# ------------------------------------------------------------------------------------------------
# gate layout: scratch trees, canonical-path overlays, one compile exactly as the build scripts make it

SOURCE_EXT = ('.h', '.hpp', '.inl', '.c', '.cpp')
_TREE_SKIP = ('experiments', 'results', 'knowledge', 'LOG.md')          # not carried by scratch.populate
_ABS_INCLUDE = re.compile(rb'^[ \t]*#[ \t]*include[ \t]*["<]((?:[A-Za-z]:)?[\\/][^">\r\n]*)[">]', re.M)


def _read(path):
    with open(path, 'rb') as f:
        return f.read()


def _agent():
    """scripts/agent modules (agentlib, scratch); imported on demand, the counter diagnostics need neither."""
    p = os.path.join(ROOT, 'scripts', 'agent')
    if p not in sys.path:
        sys.path.insert(0, p)
    import agentlib, scratch
    return agentlib, scratch


def abs_includes(data):
    """Absolute-path #include targets in candidate text (bytes). They bypass the canonical header layout."""
    return [m.group(1).decode('latin-1') for m in _ABS_INCLUDE.finditer(data)]


def layout_warnings(files):
    """files: {label: bytes} of candidate texts -> one warning per absolute-path include."""
    return ['%s: absolute #include "%s" bypasses the canonical header layout (VC5 counts one TU-counter id per include '
            'path spelling opened, so ids differ from the gate); put the header at its canonical path with --overlay '
            'REL=PATH or --pkg DIR' % (label, p) for label, data in sorted(files.items()) for p in abs_includes(data)]


def _canonical_files(root=None):
    """{lower-case base name: [path relative to ROOT]} of files carried in the scratch source tree."""
    root = root or ROOT
    out = {}
    base = os.path.join(root, suites.SOURCE_DIR if (suites.source_prefixes(root) == (suites.SOURCE_DIR + '/',)) else 'recon')
    for dirpath, dirs, files in os.walk(base):
        dirs[:] = [d for d in dirs if d not in _TREE_SKIP]
        for f in files:
            if f not in _TREE_SKIP:
                out.setdefault(f.lower(), []).append(os.path.relpath(os.path.join(dirpath, f), root).replace(os.sep, '/'))
    return out


def _overlay_rel(rel, root):
    norm = posixpath.normpath(rel.replace('\\', '/'))
    norm = suites.migrated_path(norm, root)
    if not suites.local_include(norm) or '..' in norm.split('/'):
        raise SystemExit('--overlay %s: the target must be a canonical path relative to the checkout' % rel)
    return norm


def overlay_map(specs=(), pkgs=(), root=None, patches=()):
    """Candidate files at their canonical locations: {path under ROOT: bytes}.
    specs: 'REL=PATH' strings (REL is the canonical source path); pkgs: directories whose
    source/header files each replace the one canonical file of the same name (a name with no or several canonical files is
    an error: use REL=PATH); patches: hash-checked JSON edit patches (mkpatch.py output, the artifact search.py / promote.py
    --patch consume), replayed on the checkout with agentlib.apply_edits."""
    root = root or ROOT
    out = {}

    def put(rel, data, what):
        if rel in out and out[rel] != data:
            raise SystemExit('overlay: two different candidates for %s (%s)' % (rel, what))
        out[rel] = data

    def add(rel, path):
        try:
            put(rel, _read(path), path)
        except OSError as e:
            raise SystemExit('overlay %s: %s' % (path, e))
    for spec in specs:
        rel, sep, path = spec.partition('=')
        if not sep or not rel or not path:
            raise SystemExit('--overlay %r: expected REL=PATH' % spec)
        add(_overlay_rel(rel, root), path)
    index = None
    for d in pkgs:
        if not os.path.isdir(d):
            raise SystemExit('--pkg %s: not a directory' % d)
        index = index if index is not None else _canonical_files(root)
        for name in sorted(os.listdir(d)):
            path = os.path.join(d, name)
            if not os.path.isfile(path) or not name.lower().endswith(SOURCE_EXT):
                continue
            hits = index.get(name.lower(), [])
            exact = [h for h in hits if posixpath.basename(h) == name]
            hits = exact if len(exact) == 1 else hits           # a case-exact name wins over case-variant twins
            if len(hits) != 1:
                raise SystemExit('--pkg %s: %s %s; use --overlay REL=PATH' % (
                    d, name, 'has no canonical file of that name' if not hits else 'is ambiguous: ' + ', '.join(hits)))
            add(hits[0], path)
    for p in patches:
        A, _ = _agent()
        try:
            edits = A.load_patch(p)['edits']
            # every edited file is authorised here: the gate's scope rules are search.py's business, the bytes are what counts
            files, _ = A.apply_edits(root, edits, {e['file'].replace('\\', '/') for e in edits}, allow_dormant=True)
        except (ValueError, OSError) as e:
            raise SystemExit('--patch %s: %s' % (p, e))
        for rel, data in files.items():
            put(_overlay_rel(rel, root), data, p)
    return out


def overlay_report(overlays, root=None):
    """Compact, reproducible description of the overlays: path, sha256 prefix, whether the file is new."""
    import hashlib
    root = root or ROOT
    return [{'path': rel, 'sha256': hashlib.sha256(data).hexdigest()[:16],
             'new_file': not os.path.exists(os.path.join(root, rel))} for rel, data in sorted(overlays.items())]


def _tu_text(tu, src, overlays):
    """(TU text bytes, overlays without the TU itself): --src, else an overlay of the TU's own source, else the
    canonical text. Naming the TU text twice is an error."""
    rest = dict(overlays or {})
    own = rest.pop(tu['source'].replace('\\', '/'), None)
    if src and own is not None:
        raise SystemExit('--src and an overlay of %s both name the TU text' % tu['source'])
    if src:
        return _read(src), rest
    if own is not None:
        return own, rest
    return _read(os.path.join(ROOT, tu['source'])), rest


class _Trees:
    """Scratch roots in the gate layout (canonical sources and manifests, external include directories,
    equal-length root paths), leased one per concurrent compile and reused. OVERLAYS ({path: bytes}) are applied when a
    tree is created, so every lease sees the candidate headers at their canonical paths."""

    def __init__(self, overlays=None, label='vc5phase'):
        self.overlays, self.label = dict(overlays or {}), label
        self._free, self._lock = queue.LifoQueue(), threading.Lock()
        self._stack = contextlib.ExitStack()

    def _create(self):
        _, S = _agent()
        cm = S.tree(overrides=self.overlays, label=self.label)
        root = str(cm.__enter__())                  # the copy runs outside the lock; cleanup is registered below
        with self._lock:
            self._stack.push(cm)
        return root

    @contextlib.contextmanager
    def lease(self):
        try:
            root = self._free.get_nowait()
        except queue.Empty:
            root = self._create()
        try:
            yield root
        finally:
            self._free.put(root)

    def close(self):
        self._stack.close()

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()


def _compile_tu(man, tu, mod, root, obj, text=None, flags='', extra=()):
    """Compile TU inside scratch ROOT exactly as build_engine.py / build_drivers.py do: the same command, cwd = the TU's
    directory in ROOT, the source named by its base name, the include directories of ROOT. TEXT (bytes) replaces the TU
    source first. Returns (obj, None), or (None, tail of the compiler output)."""
    env, cmd = _cmdline(man, tu, mod, flags, root, exact=True)
    src = os.path.join(root, tu['source'])
    if text is not None:
        with open(src, 'wb') as f:
            f.write(text)
    os.makedirs(os.path.dirname(obj), exist_ok=True)
    if os.path.exists(obj):
        os.remove(obj)
    made = obj
    if os.path.basename(cmd[0]).lower() == 'icl.exe':       # its code depends on the length of this path: use the one of the build
        made = os.path.join(root, 'build', 'renderer', mod, suites.object_name(tu))
        os.makedirs(os.path.dirname(made), exist_ok=True)
        if os.path.exists(made):
            os.remove(made)
    with compile_slot():                # icl.exe gets the fixed memory layout, as in build_renderer.py
        cmd += suites.fresh_pch(cmd, obj) + list(extra)
        r = compile_process(cmd + ['/c', '/Fo' + (obj if made == obj else suites.relative_object(made, os.path.dirname(src))), os.path.basename(src)], env=env, cwd=os.path.dirname(src),
                            capture_output=True, text=True, errors='replace')
    if r.returncode or not os.path.exists(made):
        return None, ((r.stdout or '') + (r.stderr or ''))[-1200:]
    if made != obj:
        shutil.move(made, obj)
    return obj, None


def _filler(k):
    return ''.join('extern int vc5phase_fill_%d;\n' % i for i in range(k))


def _place(raw, at, k):
    """raw: bytes of the TU source; returns (text bytes, forced-include text or None)."""
    f = _filler(k).encode()
    if at == 'top':
        # The forced include file costs one id itself, so K ids are the file and K-1 declarations.
        return raw, _filler(max(k - 1, 0)).encode()
    if at == 'end':
        return raw + b'\r\n' + f, None
    if at == 'late':
        lines = raw.split(b'\n')
        last = max(i for i, l in enumerate(lines) if l.lstrip().startswith(b'#include'))
        lines.insert(last + 1, f.rstrip(b'\n'))
        return b'\n'.join(lines), None
    if at.startswith('before:'):
        anchor = at[7:].encode()
        i = raw.find(anchor)
        if i < 0:
            raise SystemExit('--at before: text not found in the source: %r (use line:N for a line number)' % at[7:])
        return raw[:i] + f + raw[i:], None
    if at.startswith('line:'):
        n = int(at[5:])
        lines = raw.split(b'\n')
        if not 1 <= n <= len(lines):
            raise SystemExit('--at line:%d outside 1..%d' % (n, len(lines)))
        return b'\n'.join(lines[:n - 1]) + (b'\n' if n > 1 else b'') + f + b'\n'.join(lines[n - 1:]), None
    raise SystemExit('bad --at %r' % at)


def _ks(spec):
    """K range: A:B[:STEP] or A..B."""
    parts = spec.replace('..', ':').split(':')
    try:
        r0, r1, step = (list(map(int, parts)) + [1])[:3]
    except ValueError:
        raise SystemExit('bad --range %r (A:B[:STEP] or A..B)' % spec)
    return list(range(r0, r1 + 1, step))


def _scan(module, tu_key, src, at, ks, jobs, overlays=None, trees=None):
    """Compile the TU with K filler declarations at AT for each K and verify the object alone against the image.
    The TU is compiled in a gate-layout scratch tree (see _compile_tu); OVERLAYS ({path: bytes}) are candidate files at
    their canonical paths; TREES: an open _Trees to reuse (bisect), else one is made for this scan.
    Returns {K: {func: (strict, size)} or None when the compile failed}."""
    import engverify
    engverify.ROOT = str(suites.oracle_root())
    man, tu = _tu(module, tu_key)
    raw, rest = _tu_text(tu, src, overlays)
    _place(raw, at, 0)                                  # fail fast on a bad anchor
    stem = os.path.splitext(suites.object_name(tu))[0]
    image = suites.input_path(man['modules'][module]['image'])
    expected0 = {fn: int(rv, 16) for fn, rv in tu.get('functions', {}).get(module, {}).items()}
    absent0 = set(tu.get('not_linked', {}).get(module, []))
    ignore0 = set(tu.get('ignore', {}).get(module, []))
    suite = next(s for s in suites.SUITES if module in suites.manifest(s, ROOT)['modules'])
    work = tempfile.mkdtemp(prefix='vc5phase_')
    own_trees = trees is None
    trees = _Trees(rest, 'vc5phase-scan') if own_trees else trees
    failed = []

    def run(k):
        text, fi = _place(raw, at, k if k is not None else 0)
        extra = []
        if fi is not None and k:
            d = os.path.join(work, 'k%s' % k); os.makedirs(d, exist_ok=True)
            fip = os.path.join(d, 'fill.h')
            with open(fip, 'wb') as f: f.write(fi)
            extra = ['/FI' + fip]
        with trees.lease() as root:
            obj, err = _compile_tu(man, tu, module, root, os.path.join(root, 'build', suite, module, stem + '.obj'),
                                   text, extra=extra)
            if obj is None:
                failed.append((k, err))
                return k, None
            ob = os.path.basename(obj)
            if suite == 'renderer':
                from build_renderer import expectations
                expected, absent, _ = expectations(module, [(tu, obj)])
            else:
                expected, absent = {(ob, f): v for f, v in expected0.items()}, {(ob, f) for f in absent0}
            res, _, _ = engverify.verify(image, module, [obj], expected, absent, {(ob, f) for f in ignore0})
        out = {x['func']: (x['status'] in STRICT, x['size']) for x in res if x['func'] not in ignore0}
        return k, out

    try:
        with ThreadPoolExecutor(jobs) as ex:
            res = dict(ex.map(run, ks))
    finally:
        if own_trees: trees.close()
        shutil.rmtree(work, ignore_errors=True)
    if failed:                                          # a failed compile used to vanish into an empty row
        k, err = min(failed, key=lambda x: (x[0] is None, x[0]))
        print('warning: %d of %d compiles failed (first: K=%s):\n%s' % (len(failed), len(ks), k, err), file=sys.stderr)
    return res


def _intervals(ks, row):
    out, start = [], None
    for i, ok in enumerate(row):
        if ok and start is None: start = ks[i]
        if not ok and start is not None: out.append((start, ks[i - 1])); start = None
    if start is not None: out.append((start, ks[-1]))
    return ' '.join('%d..%d' % iv if iv[0] != iv[1] else '%d' % iv[0] for iv in out) or '-'


def _joint(ks, res):
    """K values keeping every function strict at the first K strict."""
    base = res.get(ks[0])
    strict0 = {f for f, (s, z) in base.items() if s} if base else set()
    return [k for k in ks if res[k] and strict0 <= {f for f, (s, z) in res[k].items() if s}]


def _overlays(a):
    """Overlays of the command line ({path: bytes}); absolute-path includes in any candidate file are warned about (stderr)."""
    ov = overlay_map(a.overlay, a.pkg, patches=a.patch)
    cand = dict(ov)
    if a.src:
        cand['--src'] = _read(a.src)
    for w in layout_warnings(cand):
        print('warning: ' + w, file=sys.stderr)
    return ov


def cmd_scan(a):
    man, tu = _tu(a.module, a.tu)
    ks = _ks(a.range)
    r0, r1, step = ks[0], ks[-1], (ks[1] - ks[0] if len(ks) > 1 else 1)
    res = _scan(a.module, a.tu, a.src, a.at, ks, a.jobs, overlays=_overlays(a))
    base = res.get(0) or res[ks[0]]
    funcs = sorted({f for r in res.values() if r for f in r})
    changing = {}
    for f in funcs:
        row = [bool(res[k] and res[k].get(f, (False,))[0]) for k in ks]
        if len(set(row)) > 1: changing[f] = row
    print('%s %s at=%s K=%d..%d step %d; %d functions, %d change status' % (a.tu, a.module, a.at, r0, r1, step, len(funcs), len(changing)))
    for f, row in sorted(changing.items(), key=lambda kv: -max(z for r in res.values() if r for (s, z) in [r.get(kv[0], (0, 0))])):
        size = max(r[f][1] for r in res.values() if r and f in r)
        print('  %5d %-60s strict at %s' % (size, f[:60], _intervals(ks, row)))
    joint = _joint(ks, res)
    print('  K keeping every K=%d-strict function strict: %s' % (ks[0], ' '.join(map(str, joint[:60])) + (' ...' if len(joint) > 60 else '')))
    if a.json:
        json.dump({'tu': tu['source'], 'module': a.module, 'at': a.at, 'ks': ks,
                   'status': {f: [bool(res[k] and res[k].get(f, (False,))[0]) for k in ks] for f in funcs}}, open(a.json, 'w'))


def _anchor_lines(raw):
    """1-based numbers of top-level declaration lines (brace depth 0, not comments/preprocessor/braces)."""
    out, depth = [], 0
    for n, l in enumerate(raw.decode('latin-1').split('\n'), 1):
        t = l.strip()
        if depth == 0 and t and not t.startswith(('//', '/*', '*', '{', '}', '#')):
            out.append((n, t))
        depth += l.count('{') - l.count('}')
    return out


def cmd_bisect(a):
    mans = [suites.manifest(suite, ROOT) for suite in suites.SUITES]
    man = next((m for m in mans if (not a.modules or a.modules.split(',')[0] in m['modules']) and
                any(a.tu.lower() in t['source'].lower() or a.tu.lower() == suites.object_name(t).lower()
                    for t in m['translation_units'])), mans[0])
    tus = [t for t in man['translation_units'] if a.tu.lower() in t['source'].lower() or
           a.tu.lower() == suites.object_name(t).lower()]
    if not tus:
        raise SystemExit('no TU matches %r' % a.tu)
    modules = a.modules.split(',') if a.modules else list(tus[0]['modules'])
    overlays = _overlays(a)
    raw, rest = _tu_text(tus[0], a.src, overlays)
    anchors = _anchor_lines(raw)[::a.step]
    ks = _ks(a.range)
    print('%s: %d anchors, K %d..%d, modules %s; T = K where %s is strict, keep = K keeping every K=%d-strict '
          'function strict' % (tus[0]['source'], len(anchors), ks[0], ks[-1], ','.join(modules), a.func, ks[0]), flush=True)
    with _Trees(rest, 'vc5phase-bisect') as trees:      # the scratch trees are reused by every anchor and module
        for n, text in anchors:
            cols = []
            for m in modules:
                res = _scan(m, a.tu, a.src, 'line:%d' % n, ks, a.jobs, overlays=overlays, trees=trees)
                hit = [f for f in {f for r in res.values() if r for f in r} if a.func in f]
                t = _intervals(ks, [bool(res[k] and res[k].get(hit[0], (False,))[0]) for k in ks]) if hit else 'n/a'
                cols.append('%s T[%s] keep[%s]' % (m[:1], t, ' '.join(map(str, _joint(ks, res)))))
            print('%5d %-44s %s' % (n, text[:44], ' | '.join(cols)), flush=True)


def cmd_listing(a):
    man, tu = _tu(a.module, a.tu)
    raw, rest = _tu_text(tu, a.src, _overlays(a))
    out = os.path.abspath(a.out or tempfile.mkdtemp(prefix='vc5list_'))
    os.makedirs(out, exist_ok=True)
    stem = os.path.splitext(os.path.basename(tu['source']))[0]
    with _Trees(rest, 'vc5phase-listing') as trees, trees.lease() as root:
        obj, err = _compile_tu(man, tu, a.module, root, os.path.join(out, stem + '.obj'), raw, '/FAs',
                               ['/Fa' + out + os.sep])
    if obj is None: raise SystemExit(err)
    print(os.path.join(out, stem + '.asm'))


def _parse_listing(p):
    funcs, cur = [], None
    for l in open(p, encoding='latin-1'):
        m = re.match(r'^(\S+)\s+PROC NEAR', l)
        if m: cur = [m.group(1), []]; funcs.append(cur); continue
        if re.match(r'^\S+\s+ENDP', l): cur = None; continue
        if cur is not None: cur[1].extend(int(x) for x in re.findall(r'\$[LT](\d+)', l))
    return [(n, min(v), max(v)) for n, v in funcs if v]


def cmd_countermap(a):
    A = _parse_listing(a.listing)
    if not a.listing2:
        for n, lo, hi in A: print('%7d %7d  %s' % (lo, hi, n[:100]))
        return
    B = {n: lo for n, lo, hi in _parse_listing(a.listing2)}
    for n, lo, hi in A:
        if n in B: print('%7d %+6d  %s' % (lo, B[n] - lo, n[:100]))


def _micro(text, flags='/nologo /O2'):
    man = suites.manifest('engine', ROOT)
    env = toolchain_env(man['modules']['Client.exe']['toolchain'], None)
    d = tempfile.mkdtemp(prefix='vc5micro_')
    s = os.path.join(d, 'm.cpp'); open(s, 'w').write(text)
    obj = os.path.join(d, 'm.obj')
    r = run_compiler([tool(env, 'cl')] + flags.split() + ['/c', '/Fo' + obj, s], env=env, cwd=d, capture_output=True, text=True)
    if r.returncode: raise RuntimeError(r.stdout[-1500:])
    out = subprocess.run([sys.executable, os.path.join(ROOT, 'scripts', 'objdis.py'), '--no-data', '--no-debug', obj],
                         capture_output=True, text=True).stdout
    tnums = [int(x) for x in re.findall(r'\$T(\d+)', open(obj, 'rb').read().decode('latin-1'))]
    shutil.rmtree(d, ignore_errors=True)
    return out, tnums


def cmd_calib(a):
    probe = '\nfloat zz_probe(float x) { return x * 1.25f; }\n'
    def counter(t): return max(_micro('int g0;\n' + t + probe)[1])
    C = [('extern int', 'extern int c_x;\n'), ('typedef', 'typedef int c_t;\n'), ('prototype f(int,int)', 'int c_f(int a, int b);\n'),
         ('struct (any members)', 'struct c_S { int a, b, c; };\n'), ('enum 3', 'enum c_E { c_A, c_B, c_C };\n'),
         ('fn(int){return}', 'int c_fn(int a) { return a; }\n'), ('fn + 1 local', 'int c_fn(int a) { int l = a; return l; }\n'),
         ('fn + if', 'int c_fn(int a) { if(a) a = 3; return a; }\n'), ('fn + float const', 'float c_fn(float a) { return a * 3.5f; }\n'),
         ('fn + 1 inline expansion', 'inline int c_i(int a) { int t = a * 3; return t + 1; }\nint c_fn(int a) { return c_i(a); }\n'),
         ('fn + 2 inline expansions', 'inline int c_i(int a) { int t = a * 3; return t + 1; }\nint c_fn(int a) { return c_i(c_i(a)); }\n')]
    b = counter('')
    for name, t in C: print('%-26s %+d' % (name, counter(t) - b))


_BUDGET_HDR = '''extern void ext(int); extern void *alloc(unsigned); extern int g_dbg; extern char *g_err;
extern void dprint(char *, char *, ...);
template<class T> class Arr { public: T *m_p; unsigned m_n, m_cache;
  int Append(const T &v) { return Insert(m_n, v); } int Insert(unsigned idx, const T &v); };
template<class T> int Arr<T>::Insert(unsigned idx, const T &v) { T *pNew; unsigned i;
  if(m_cache == 0) { pNew = (T*)alloc(m_n + 8); if(!pNew) return 0; for(i = 0; i < idx; i++) pNew[i] = m_p[i];
    for(i = idx; i < m_n; i++) pNew[i+1] = m_p[i]; m_p = pNew; m_cache = 8; }
  else { for(i = m_n; i > idx; i--) m_p[i] = m_p[i-1]; m_cache--; } ++m_n; m_p[idx] = v; return 1; }
struct P { unsigned short len, pos, dlen; unsigned err; Arr<unsigned char> data;
  void WB(unsigned char v) { W(v); }
  template<class T> void W(T v) { if(pos + sizeof(T) < len) { while(dlen + sizeof(T) >= data.m_n) data.Append(0);
      *((T*)&data.m_p[pos]) = v; pos += sizeof(T); dlen += sizeof(T); }
    else { ext(1); if(g_dbg >= 1) dprint(g_err, "%s %s", "W", "overrun"); err |= 2; } } };
'''


def cmd_inline_budget(a):
    def seq(body):
        out, _ = _micro(_BUDGET_HDR + 'void C(P *p, int n)\n{\n    int i;\n' + body + '}\n')
        s, cur = '', None
        for l in out.splitlines():
            m = re.match(r'^  (\S+):$', l)
            if m: cur = m.group(1); continue
            if cur and cur.startswith('?C@') and ' call ' in l:
                t = l.split(' call ')[-1]
                s += 'W' if '?W@' in t else 'I' if 'Insert' in t else 'x' if 'ext' in t else 'd' if 'dprint' in t else 'a' if 'alloc' in t else '?'
        return s
    print('legend: W = call to the inline W<T> (refused), I = call to Insert inside an inlined W, a = inlined Insert, x/d = W\'s error path')
    print('8 direct W sites          ', seq(''.join('    p->W((unsigned char)%d);\n' % i for i in range(8))))
    print('8 wrapper WB sites        ', seq(''.join('    p->WB(%d);\n' % i for i in range(8))))
    print('6 wrapper + 2 direct loop ', seq(''.join('    p->WB(%d);\n' % i for i in range(6)) + '    for(i = 0; i < n; i++) p->W((unsigned long)i);\n    for(i = 1; i < n; i++) p->W((unsigned long)i);\n'))


def cmd_callcmp(a):
    """For every non-strict row with a known RVA: calls native makes that our object inlines, and the reverse."""
    import struct, collections, pefile
    from capstone import Cs, CS_ARCH_X86, CS_MODE_32
    st = json.load(open(os.path.join(ROOT, 'analysis', 'engine_recon_status.json')))[a.module]['results']
    man = suites.manifest('engine', ROOT)
    pe = pefile.PE(suites.input_path(man['modules'][a.module]['image']), fast_load=True)
    names = {}
    for l in open(os.path.join(ROOT, 'recon', 'state', a.module + '.tsv')):
        p_ = l.rstrip('\n').split('\t')
        if len(p_) > 3 and p_[2].startswith('0x'): names.setdefault(int(p_[2], 16), p_[1])
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    objcache = {}
    def ours(obj, func):
        if obj not in objcache:
            path = os.path.join(ROOT, 'build', 'engine', a.module, obj)
            out = subprocess.run([sys.executable, os.path.join(ROOT, 'scripts', 'objdis.py'), '--no-data', '--no-debug', path],
                                 capture_output=True, text=True).stdout if os.path.exists(path) else ''
            d, cur = collections.defaultdict(list), None
            for l in out.splitlines():
                m = re.match(r'^  (\S+):$', l)
                if m: cur = m.group(1); continue
                if cur and ' call ' in l: d[cur].append(l.split(' call ')[-1].strip())
            objcache[obj] = d
        return objcache[obj].get(func, [])
    rows = [r for r in st if r['status'] not in STRICT and (r.get('rva') or r.get('expected'))]
    report = []
    for r in rows:
        rva = int(r.get('rva') or r.get('expected'), 16)
        nat = collections.Counter()
        for i in md.disasm(pe.get_data(rva, r['size']), rva):
            if i.mnemonic == 'call' and i.bytes[0] == 0xE8:
                t = i.address + 5 + struct.unpack_from('<i', i.bytes, 1)[0]
                nat[names.get(t, '0x%x' % t)] += 1
        our = collections.Counter(x for x in ours(r['obj'], r['func']) if x.startswith('?'))  # C/CRT names are often unnamed natively
        only_n = {k: v - our.get(k, 0) for k, v in nat.items() if v > our.get(k, 0) and not k.startswith('0x')}
        only_o = {k: v - nat.get(k, 0) for k, v in our.items() if v > nat.get(k, 0)}
        if only_n or only_o:
            report.append((r['size'], r['func'], only_n, only_o))
    inl = re.compile(r'WriteType@CPacket|ReadType@CPacket|Insert@\?\$CMoArray')
    wrap = [x for x in report if any(inl.search(k) for k in x[2])]
    print('wrapper/budget signature (native calls an inline packet/array helper that ours inlines): %d rows, %d B'
          % (len(wrap), sum(x[0] for x in wrap)))
    for size, f, n_, o_ in sorted(wrap, key=lambda x: -x[0]): print('   %5d %s' % (size, f[:90]))
    print()
    for size, f, n_, o_ in sorted(report, key=lambda x: -x[0])[:a.top]:
        print('%5d %s' % (size, f[:80]))
        if n_: print('        native calls, ours inlines/omits: %s' % ', '.join('%s x%d' % (k[:50], v) for k, v in n_.items()))
        if o_: print('        ours calls, native inlines/omits: %s' % ', '.join('%s x%d' % (k[:50], v) for k, v in o_.items()))
    print('%d of %d non-strict located rows differ in their call lists' % (len(report), len(rows)))


_DBG_WRAP = {'0x28df0': 'WriteByte', '0x1d600': 'WriteWord', '0x1d620': 'WriteDWord', '0x28e10': 'WriteFloat',
             '0x28d90': 'ReadByte', '0x1d7c0': 'ReadWord', '0x28db0': 'ReadDWord'}   # Shogo 2.2 debug server.dll


def _dbg(args):
    return subprocess.run([sys.executable, os.path.join(ROOT, 'scripts', 'debug_sibling.py')] + args,
                          capture_output=True, text=True).stdout


def _dbg_calls(addr):
    lines = _dbg(['--raw', addr]).splitlines()
    out, cache = [], {}
    for l in lines[1:]:
        if re.match(r'\s*\S+ push ebp$', l) and out: break
        m = re.search(r' call (0x[0-9a-f]+)$', l)
        if m:
            t = m.group(1)
            if t not in cache:
                j = _dbg(['--raw', t]).splitlines()
                mm = re.match(r'\s*\S+ jmp (0x[0-9a-f]+)', j[0]) if j else None
                cache[t] = mm.group(1) if mm else t
            out.append(cache[t])
        if re.search(r' ret( |$)', l): break
    return out


def _dbg_for(server_rva):
    out = _dbg([server_rva])
    m = re.search(r'debug sibling (0x[0-9a-f]+)', out)
    if m: return m.group(1)
    out = _dbg(['--range', server_rva])
    rel = re.findall(r'release (0x[0-9a-f]+) size', out); dbg = re.findall(r'^debug ([0-9a-f]+) size', out, re.M)
    return '0x' + dbg[rel.index(server_rva)] if len(rel) == len(dbg) and server_rva in rel else None


def cmd_wrapmap(a):
    """Per function of an engine TU: each direct CPacket WriteType/ReadType site, the typed wrapper the Shogo debug body
    (source order) or the Server.dll object (layout order, fallback) implies, and an explicit-cast check."""
    man, tu = _tu('Server.dll', a.tu)
    src = os.path.join(ROOT, tu['source'])
    obj = os.path.join(ROOT, 'build', 'engine', 'Server.dll', os.path.splitext(os.path.basename(src))[0] + '.obj')
    out = subprocess.run([sys.executable, os.path.join(ROOT, 'scripts', 'objdis.py'), '--no-data', '--no-debug', obj],
                         capture_output=True, text=True).stdout
    objseq, cur = {}, None
    for l in out.splitlines():
        m = re.match(r'^  (\S+):$', l)
        if m: cur = re.match(r'\?(\w+)@', m.group(1)); cur = cur.group(1) if cur else None; continue
        mm = re.search(r' call \?(Write|Read)Type@CPacket@@QAE(.)(.)', l) if cur else None
        if mm:
            T = mm.group(3) if mm.group(1) == 'Write' else mm.group(2)
            objseq.setdefault(cur, []).append(mm.group(1) + {'E': 'Byte', 'G': 'Word', 'K': 'DWord', 'M': 'Float'}.get(T, '?' + T))
    rvas = {}
    for l in open(os.path.join(ROOT, 'recon', 'state', 'Server.dll.tsv')):
        p_ = l.split('\t')
        m = re.match(r'\?(\w+)@', p_[1]) if len(p_) > 3 else None
        if m: rvas.setdefault(m.group(1), p_[2])
    text = open(src, 'rb').read().decode('latin-1').split('\n')
    fn, sites = None, {}
    for i, l in enumerate(text, 1):
        m = re.match(r'^(?:inline\s+|static\s+)*[A-Za-z][\w \t\*&]*?\b(\w+)\s*\([^;{]*\)\s*\r?$', l)
        if m: fn = m.group(1)
        if fn and re.search(r'->(WriteType|ReadType)\(', l): sites.setdefault(fn, []).append((i, l.strip()))
    CAST = {'DBYTE': 'Byte', 'D_WORD': 'Word', 'DDWORD': 'DWord', 'float': 'Float'}
    for f, ss in sites.items():
        seq, origin = objseq.get(f, []), 'obj'
        d = _dbg_for(rvas[f]) if f in rvas else None
        if d:
            ds = [_DBG_WRAP[t] for t in _dbg_calls(d) if t in _DBG_WRAP]
            if len(ds) == len(ss): seq, origin = ds, 'debug ' + d
        ok = len(seq) == len(ss)
        print('%s: %d sites, %s sequence %d%s' % (f, len(ss), origin, len(seq), '' if ok else '  (count differs: map by hand)'))
        for k, (n, l) in enumerate(ss):
            w = seq[k] if ok else '?'
            mc = re.search(r'(?:Write|Read)Type\(\((DBYTE|D_WORD|DDWORD|float)\)', l)
            bad = mc and ok and not w.endswith(CAST[mc.group(1)])
            print('   %5d %-11s %s%s' % (n, w, l[:90], '   <-- cast disagrees' if bad else ''))


_MAC_PEF = os.path.join(ROOT, 'build', 'candidates', 'shogo_mac', 'engine', 'retail10_2000-11_Shogo.pef')
_MAC_TB = os.path.join(ROOT, 'build', 'candidates', 'shogo_mac', 'symbols', 'retail10_Shogo.tbnames.txt')


def cmd_maccalls(a):
    """Shogo Mac (CodeWarrior PPC, retail 1.0) call list of every function whose traceback name contains NAME. The Mac
    build calls header inline members out of line (an emitted copy follows the first user), so its bl list shows
    which accessors/wrappers the source called -- the client-side counterpart of the Shogo debug server.dll."""
    import bisect
    from capstone import Cs, CS_ARCH_PPC, CS_MODE_32, CS_MODE_BIG_ENDIAN
    d = open(_MAC_PEF, 'rb').read()
    off = None
    for i in range(struct.unpack_from('>H', d, 32)[0]):
        f = struct.unpack_from('>iIIIIIB', d, 40 + 28 * i)
        if f[6] == 0 and off is None: off, size = f[5], f[4]
    code = d[off:off + size]
    L = sorted((int(x, 16), int(z), n.strip().lstrip('.')) for x, z, n in (l.split(None, 2) for l in open(_MAC_TB) if l.strip()))
    starts = [x[0] for x in L]
    def name(t):
        i = bisect.bisect_right(starts, t) - 1
        return (L[i][2] + ('' if L[i][0] == t else '+0x%x' % (t - L[i][0]))) if i >= 0 else hex(t)
    md = Cs(CS_ARCH_PPC, CS_MODE_32 | CS_MODE_BIG_ENDIAN)
    for x, z, n in L:
        if a.name in n:
            print('%x %d %s' % (x, z, n))
            for ins in md.disasm(code[x:x + z], x):
                if ins.mnemonic == 'bl': print('   %x bl %s' % (ins.address, name(int(ins.op_str, 16))))
                elif ins.mnemonic == 'bctrl': print('   %x bctrl (indirect)' % ins.address)


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest='cmd', required=True)
    def layout_args(s):
        s.add_argument('--overlay', action='append', default=[], metavar='REL=PATH',
                       help='candidate file PATH placed at canonical path REL in the scratch tree (repeatable)')
        s.add_argument('--pkg', action='append', default=[], metavar='DIR',
                       help='every source/header file of DIR placed at the unique canonical file of the same name')
        s.add_argument('--patch', action='append', default=[], metavar='PATCH.json',
                       help='hash-checked edit patch (scripts/agent/mkpatch.py output, as search.py --patch) replayed in the tree')
    s = sp.add_parser('scan'); s.add_argument('module'); s.add_argument('tu'); s.add_argument('--src'); s.add_argument('--at', default='top')
    s.add_argument('--range', default='0:64'); s.add_argument('--jobs', type=int, default=6); s.add_argument('--json')
    layout_args(s)
    s = sp.add_parser('bisect'); s.add_argument('tu'); s.add_argument('func'); s.add_argument('--src')
    s.add_argument('--modules'); s.add_argument('--range', default='0:8'); s.add_argument('--step', type=int, default=4)
    s.add_argument('--jobs', type=int, default=8)
    layout_args(s)
    s = sp.add_parser('listing'); s.add_argument('module'); s.add_argument('tu'); s.add_argument('--src'); s.add_argument('--out')
    layout_args(s)
    s = sp.add_parser('countermap'); s.add_argument('listing'); s.add_argument('listing2', nargs='?')
    sp.add_parser('calib'); sp.add_parser('inline-budget')
    s = sp.add_parser('wrapmap'); s.add_argument('tu')
    s = sp.add_parser('maccalls'); s.add_argument('name')
    s = sp.add_parser('callcmp'); s.add_argument('module'); s.add_argument('--top', type=int, default=40)
    a = ap.parse_args(argv)
    {'scan': cmd_scan, 'bisect': cmd_bisect, 'listing': cmd_listing, 'countermap': cmd_countermap, 'calib': cmd_calib,
     'inline-budget': cmd_inline_budget, 'callcmp': cmd_callcmp, 'wrapmap': cmd_wrapmap, 'maccalls': cmd_maccalls}[a.cmd](a)


if __name__ == '__main__':
    main(sys.argv[1:])
