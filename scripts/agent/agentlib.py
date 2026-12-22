"""Shared primitives of the agent workflow (context -> scratch search -> strict promotion).

Ported from the icytower_rerecon tools (common.py, scratch.py, transaction.py): atomic writes,
exclusive lock files, canonical-input identities, function resolution, C++ body spans, body overlays
and compact one-TU replacement patches. Nothing here writes canonical state; promote.py alone does,
through transaction.py.
"""
import collections, contextlib, ctypes, difflib, functools, hashlib, json, os, re, secrets, sys, tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SCRIPTS = ROOT / 'scripts'
if str(SCRIPTS) not in sys.path:
    sys.path.insert(0, str(SCRIPTS))
# Sibling agent modules (syntax_gate) must also resolve when this file is imported as agent.agentlib.
if str(Path(__file__).resolve().parent) not in sys.path:
    sys.path.insert(1, str(Path(__file__).resolve().parent))
AGENT = ROOT / 'build' / 'agent'                   # ignored: scratch trees, caches, locks, journal
TMP = AGENT / 'tmp'
EXPERIMENTS = ROOT / 'recon' / 'experiments'       # tracked compact reasoning and winning source
RESULTS = ROOT / 'recon' / 'results'
KNOWLEDGE = ROOT / 'recon' / 'knowledge'
LANE_DIR = None                                    # search-only output override
STATUS = ROOT / 'analysis' / 'engine_recon_status.json'
import suites, ledgercheck, syntax_gate
SUITE = 'engine'
MANIFEST = suites.manifest_path(SUITE, ROOT)
STATE = ROOT / 'recon' / 'state'

def configure(suite):
    global SUITE, MANIFEST, STATUS
    SUITE = suite
    MANIFEST = suites.manifest_path(suite, ROOT)
    STATUS = ROOT / 'analysis' / (suite + '_recon_status.json')
LOCK = AGENT / 'promotion.lock'
JOURNAL = AGENT / 'promotion.json'
RECOVERY_LOCK = AGENT / 'promotion-recovery.lock'

STRICT = ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')
# evidence order of engverify statuses (higher = stronger); NOT_LINKED / IGNORED are separate facts
RANK = {'EXACT_MATCH': 5, 'FUNCTION_MATCH_STRICT': 4, 'CODEGEN_EQUIVALENT': 3,
        'CONTENT_EQUIVALENT_AMBIGUOUS': 2, 'UNPROVEN': 1, 'MISSING': 0}
# scripts whose behaviour defines a build/verification result (part of the environment identity)
PROOF_SCRIPTS = ['build_engine.py', 'build_renderer.py', 'compiler_process.py', 'build_drivers.py', 'engverify.py', 'suites.py', 'ledgercheck.py', 'coff.py', 'objmatch.py', 'build.py',
                 'agent/agentlib.py', 'agent/scratch.py', 'agent/search.py', 'agent/promote.py', 'agent/correction.py',
                 'coff_alias.py', 'agent/discarded.py', 'build_all.py',
                 'agent/transaction.py', 'agent/syntax_gate.py', 'agent/expansion.py', 'vc5phase.py', 'build_barelist.py', 'build_ltguimgr.py', 'measure.py',
                 'mktree.py', 'pecompare.py', 'objcompare.py', 'agent/library_gate.py', 'agent/resource_gate.py', 'agent/message_resource_gate.py']


# ------------------------------------------------------------------------------------------------
# bytes, json, locks

def sha(data):
    return hashlib.sha256(data).hexdigest()


def _source_lines(data):
    """Split bytes into (content, terminator) pairs without decoding or normalizing source text."""
    lines, start = [], 0
    for match in re.finditer(rb'\r\n|\r|\n', data):
        lines.append((data[start:match.start()], match.group()))
        start = match.end()
    if start < len(data):
        lines.append((data[start:], b''))
    return lines


def _ending_changes_in_region(old, new):
    old_content = [line[0] for line in old]
    new_content = [line[0] for line in new]
    if old_content == new_content:
        return sum(a[1] != b[1] for a, b in zip(old, new))
    matcher = difflib.SequenceMatcher(None, old_content, new_content, autojunk=False)
    return sum(old[i + offset][1] != new[j + offset][1]
               for i, j, size in matcher.get_matching_blocks()
               for offset in range(size))


def preserve_line_endings(original, candidate, rel):
    """Refuse an existing-file candidate when unchanged line content changed its terminator."""
    old, new = _source_lines(original), _source_lines(candidate)
    if [line[0] for line in old] == [line[0] for line in new]:
        converted = sum(a[1] != b[1] for a, b in zip(old, new))
    else:
        # Match exact lines first so duplicate text that was added can remain an addition. Within
        # changed regions, match by content to find unchanged lines whose terminators were altered.
        matcher = difflib.SequenceMatcher(None, old, new, autojunk=False)
        converted = 0
        oi = nj = 0
        for i, j, size in matcher.get_matching_blocks():
            converted += _ending_changes_in_region(old[oi:i], new[nj:j])
            oi, nj = i + size, j + size
    if converted:
        raise ValueError('Line-ending churn refused for %s: %d unchanged line%s changed line endings; '
                         'keep the original endings and edit bytes-wise' %
                         (rel, converted, '' if converted == 1 else 's'))


def json_bytes(value):
    return (json.dumps(value, sort_keys=True, separators=(',', ':')) + '\n').encode()


def digest(value):
    return sha(json_bytes(value))


def read_json(path):
    return json.loads(Path(path).read_text(encoding='utf-8'))


def atomic_bytes(path, data, exclusive=False):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    # Bounded exclusive create instead of tempfile.mkstemp: on Windows mkstemp retries forever when the
    # directory denies file creation (e.g. a sandboxed worker), which hung search.py for over an hour (2026-12-01).
    for _ in range(100):
        name = str(path.parent / ('.%s.%s.tmp' % (path.name, secrets.token_hex(6))))
        try:
            fd = os.open(name, os.O_CREAT | os.O_EXCL | os.O_WRONLY | getattr(os, 'O_BINARY', 0), 0o600)
            break
        except FileExistsError:
            continue
        except PermissionError as e:
            raise PermissionError('Cannot create a file in %s (access denied): %s' % (path.parent, e)) from e
    else:
        raise FileExistsError('No free temporary name in %s' % path.parent)
    try:
        with os.fdopen(fd, 'wb') as f:
            f.write(data)
            f.flush()
            os.fsync(f.fileno())
        if exclusive:
            os.link(name, path)
        else:
            os.replace(name, path)
    finally:
        Path(name).unlink(missing_ok=True)


def write_json(path, value):
    atomic_bytes(path, json_bytes(value))


@contextlib.contextmanager
def exclusive(path):
    """Create-exclusive lock file holding our PID; refuses (LockHeld) when held. A lock whose recorded PID no
    longer runs (a killed or cancelled worker) is reclaimed once; a lock without a PID yet stays held."""
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    try:
        fd = os.open(path, os.O_CREAT | os.O_EXCL | os.O_WRONLY)
    except FileExistsError:
        pid = _read_pid(path)
        if not (pid.isdigit() and not running(int(pid))):
            raise LockHeld('Lock held: %s (pid %s)' % (path, pid))
        try:
            path.unlink()                                  # stale: owner process is gone
            fd = os.open(path, os.O_CREAT | os.O_EXCL | os.O_WRONLY)
        except (FileExistsError, FileNotFoundError):
            raise LockHeld('Lock held: %s (pid %s)' % (path, _read_pid(path)))
    try:
        os.write(fd, str(os.getpid()).encode())
        os.close(fd)
        yield
    finally:
        path.unlink(missing_ok=True)


class LockHeld(RuntimeError):
    pass


def _read_pid(path):
    try:
        return Path(path).read_text().strip()
    except OSError:
        return '?'


def running(pid):
    """True while a process with this PID runs (access denied counts as running: never reclaim on doubt)."""
    if os.name == 'nt':
        import ctypes
        kernel = ctypes.WinDLL('kernel32', use_last_error=True)
        kernel.OpenProcess.restype = ctypes.c_void_p
        handle = kernel.OpenProcess(0x00100000, False, pid)        # SYNCHRONIZE only, never terminate
        if not handle:
            return ctypes.get_last_error() == 5                    # access denied: conservatively live
        kernel.WaitForSingleObject.argtypes = [ctypes.c_void_p, ctypes.c_uint32]
        kernel.CloseHandle.argtypes = [ctypes.c_void_p]
        try:
            return kernel.WaitForSingleObject(handle, 0) != 0
        finally:
            kernel.CloseHandle(handle)
    try:
        os.kill(pid, 0)
        return True
    except ProcessLookupError:
        return False
    except PermissionError:
        return True


def ensure_consistent():
    """Fail closed while a promotion journal is pending (readers must not see half-published state)."""
    if JOURNAL.exists():
        raise RuntimeError('Interrupted promotion; run python scripts/agent/promote.py --recover first')


# ------------------------------------------------------------------------------------------------
# manifest, canonical inputs

def manifest(path=None):
    return suites.manifest(SUITE) if path is None else read_json(path)

def module_config(module):
    for suite in suites.SUITES:
        man=suites.manifest(suite)
        if module in man['modules']: return man['modules'][module]
    raise ValueError('Unknown image: '+module)

def tu_obj(tu): return suites.object_name(tu)
def tu_key(tu): return tu['source'] + ('@' + tu_obj(tu) if tu.get('object') or tu.get('obj') else '')
def tu_text_path(tu): return tu['source'].replace(chr(92), '/')

def migrate_tu_key(key, root=None):
    path, sep, obj = key.partition('@')
    return suites.migrated_path(path, root or ROOT) + sep + obj


def find_tu(man, key):
    key = migrate_tu_key(key)
    hits = [t for t in man['translation_units'] if key in (tu_key(t), t['source'], tu_obj(t), tu_text_path(t))
            or tu_obj(t).lower() == key.lower() or os.path.basename(t['source']).lower() == key.lower()]
    if not hits and '/' not in key and '\\' not in key:
        hits = [t for t in man['translation_units']
                if key.lower() in (Path(tu_text_path(t)).stem.lower(), Path(tu_obj(t)).stem.lower())]
    exact = [t for t in hits if tu_key(t) == key]  # the spelling the ambiguity error offers must select one entry
    if len(exact) == 1: hits = exact
    if len(hits) > 1:
        raise ValueError('TU %r: %d manifest entries match; choose %s' %
                         (key, len(hits), ', '.join('%s (%s)' % (tu_key(t), tu_obj(t)) for t in hits)))
    if len(hits) != 1:
        raise ValueError('TU %r: %d manifest entries match' % (key, len(hits)))
    return hits[0]


def external_include_dirs(man): return suites.external_dirs(man)

def _files(base):
    base = Path(base)
    if not base.exists():
        return []
    return [p for p in sorted(base.rglob('*')) if p.is_file() and '__pycache__' not in p.parts]


def canonical_inputs(pin_rev=None):
    """Identity of everything a scratch build or a promotion reads: engine sources + manifest, seeded
    units, external include dirs, the oracle images and the proof scripts. Any change while a search
    or promotion runs makes it refuse (concurrent canonical edits are never mixed into a result)."""
    out = {}
    # Walk only the trees whose files can qualify (source suites, state rows, provenance), not all of recon/:
    # results/, experiments/ and knowledge/ hold ~55k receipts that never enter this identity.
    recon = ROOT / 'recon'
    source_dirs = tuple(dict.fromkeys((*SOURCE_TREES, suites.source_component('ltguimgr', ROOT) + '/')))
    candidates = [p for d in source_dirs for p in _files(ROOT / d)]
    candidates += [p for p in _files(ROOT / suites.MANIFEST_DIR)]
    candidates += [p for p in _files(STATE) if p.parent == STATE]
    candidates += [p for p in (recon / 'provenance.json', ROOT / suites.PATH_MIGRATIONS) if p.is_file()]
    for p in candidates:
        rel = p.relative_to(ROOT).as_posix()
        if ((rel.startswith(source_dirs) and p.suffix.lower() in ('.cpp', '.c', '.h', '.hpp', '.inl', '.rc'))
                or p.name.startswith('manifest') or p.parent in (STATE, ROOT / suites.MANIFEST_DIR)
                or rel in ('recon/provenance.json', suites.PATH_MIGRATIONS)):
            out[rel] = sha(p.read_bytes())
    for suite in suites.SUITES:
        man = suites.manifest(suite)
        for d in external_include_dirs(man):
            for p in _files(suites.input_path(d)):
                out[d + '/' + p.relative_to(suites.input_path(d)).as_posix()] = sha(p.read_bytes())
        for cfg in man['modules'].values():
            out[cfg['image']] = image_identity(suites.input_path(cfg['image']))
    inventory = Path(suites.input_path('analysis/engine_functions.json'))
    if inventory.exists(): out['analysis/engine_functions.json'] = sha(inventory.read_bytes())
    migrations = ROOT / 'recon' / 'ledger_identity_migrations.tsv'      # strict-row identity corrections (ledgercheck)
    if migrations.exists(): out['recon/ledger_identity_migrations.tsv'] = sha(migrations.read_bytes())
    discarded_copies = ROOT / 'recon' / 'discarded_copies.tsv'         # duplicates that may differ (discarded.py)
    if discarded_copies.exists(): out['recon/discarded_copies.tsv'] = sha(discarded_copies.read_bytes())
    register = ROOT / syntax_gate.REGISTER
    if register.exists(): out[syntax_gate.REGISTER] = sha(register.read_bytes())
    for s in PROOF_SCRIPTS:
        if pin_rev and s in ('build_engine.py', 'engverify.py'):
            out['scripts/' + s] = 'pinned:' + pin_rev     # the build reads the committed copy
            continue
        p = SCRIPTS / s
        if p.exists():
            out['scripts/' + s] = sha(p.read_bytes())
    for p in sorted((SCRIPTS / 'env').glob('*.cmd')):
        out[p.relative_to(ROOT).as_posix()] = sha(p.read_bytes())
    out.update(installed_inputs())
    return out


def compiler_dependencies(exe):
    """Compiler passes/runtime beside the actual executable, not just cl.exe/icl.exe.
    Content hashes may be memoized by the same stat witness used for oracle images.
    Gate builds themselves remain uncached.
    """
    directory = Path(exe).resolve().parent
    return {str(p):image_identity(p) for p in sorted(directory.iterdir())
            if p.is_file() and p.suffix.lower() in ('.exe','.dll')}


def installed_inputs():
    """Installed headers, compiler passes and CRT libraries read by historical builds.
    Removing accepted/history metadata from cache identity does not remove build inputs.
    """
    from build import toolchain_env, tool
    specs=set()
    for suite in suites.SUITES:
        man=suites.manifest(suite)
        for module,cfg in man['modules'].items():
            specs.add((cfg['toolchain'],cfg.get('dx'),cfg.get('compiler','cl.exe')))
            for tu in man['translation_units']:
                if module in tu['modules']:
                    specs.add((tu.get('toolchain',{}).get(module,cfg['toolchain']),cfg.get('dx'),
                               tu.get('compiler',{}).get(module,cfg.get('compiler','cl.exe'))))
    files={}
    for tc,dx,cc in sorted(specs,key=str):
        env=toolchain_env(tc,dx)
        files.update(compiler_dependencies(tool(env,cc)))
        for field,suffixes in (('INCLUDE',('.h','.hpp','.inl')),('LIB',('.lib',))):
            for directory in env.get(field,'').split(';'):
                if not directory: continue
                for p in _files(Path(directory)):
                    if p.suffix.lower() in suffixes: files[str(p)]=image_identity(p)
    return {'installed/'+p.replace('\\','/'):h for p,h in sorted(files.items())}


def build_inputs(pin_rev=None):
    """Deterministic build facts exclude accepted claims and ancestry metadata.
    canonical_inputs still guards both against concurrent changes during acceptance."""
    return {k:v for k,v in canonical_inputs(pin_rev).items()
            if not k.startswith('recon/state/') and k != 'recon/provenance.json'}


_IMG = {}


def image_identity(path):
    st = os.stat(path)
    key = (str(path), st.st_size, st.st_mtime_ns)
    if key not in _IMG:
        _IMG[key] = sha(Path(path).read_bytes())
    return _IMG[key]


def inputs_digest(inputs=None):
    return digest(inputs if inputs is not None else canonical_inputs())


def changed_inputs(before, after):
    return sorted(k for k in set(before) | set(after) if before.get(k) != after.get(k))


# ------------------------------------------------------------------------------------------------
# names

def undecorate(sym, name_only=False):
    """MSVC undecoration through dbghelp (Windows); falls back to the symbol itself."""
    if not sym.startswith('?'):
        return sym
    try:
        dbg = ctypes.windll.dbghelp
        buf = ctypes.create_string_buffer(4096)
        n = dbg.UnDecorateSymbolName(sym.encode('latin-1'), buf, 4096, 0x1000 if name_only else 0)
        if n:
            return buf.value.decode('latin-1')
    except (AttributeError, OSError):
        pass
    return sym


def name_key(n):
    import deltaclass
    return deltaclass.name_key(n)


def slug(sym):
    base = re.sub(r'[^A-Za-z0-9_]+', '_', undecorate(sym, True).replace('::', '__'))[:60].strip('_') or 'fn'
    return '%s__%s' % (base, sha(sym.encode('latin-1'))[:10])


def symbol_matches(locator, symbol):
    """Diagnostic lookup only: renderer locators are exact symbols, plain names, or re: patterns."""
    if locator == symbol:
        return True
    if locator.startswith('re:'):
        return re.match(locator[3:], symbol) is not None
    return not locator.startswith('?') and name_key(locator) == name_key(symbol)


def resolve_symbol(locator, symbols):
    """Unique emitted symbol for a manifest locator; ambiguous names never pick an overload."""
    if locator in symbols:
        return locator
    hits = {s for s in symbols if symbol_matches(locator, s)}
    return next(iter(hits)) if len(hits) == 1 else None


def locator_rva(tu, mod, symbol):
    fns = tu.get('functions', {}).get(mod, {})
    if symbol in fns:
        return int(fns[symbol], 16)
    hits = {int(rv, 16) for name, rv in fns.items() if symbol_matches(name, symbol)}
    if len(hits) > 1:
        raise ValueError('Ambiguous native locators for %s!%s in %s' % (tu_obj(tu), symbol, mod))
    return next(iter(hits)) if hits else None


def configure_query(suite=None, module=None, func=None, tu_hint=None):
    """CLI suite inference: explicit suite wins; module/RVA selects its suite; engine remains the default.
    Unqualified renderer/driver names are considered only when engine has no match."""
    if suite:
        configure(suite)
        return
    mod = module or (func.split(':', 1)[0] if func and re.fullmatch(r'[\w.@]+:0x[0-9a-fA-F]+', func) else None)
    if mod:
        hits = [q for q in suites.SUITES if mod in suites.manifest(q)['modules']]
        if len(hits) != 1:
            raise ValueError('Unknown or ambiguous module: ' + mod)
        configure(hits[0])
        return
    configure('engine')
    if func:
        fn = resolve(func, tu_hint=tu_hint)
        for q in suites.SUITES:
            if any(t['source'] == fn['tu']['source'] and tu_obj(t) == fn['obj']
                   for t in suites.manifest(q)['translation_units']):
                configure(q)
                return


def resolve(func, module=None, tu_hint=None, man=None):
    """FUNC -> {'symbol', 'tu', 'obj', 'modules': {module: {'expected': rva|None, 'not_linked': bool}}}.
    Decorated symbol, unique plain name, obj!name, Module:0xRVA; renderer re: locators resolve via emitted names.
    Other suites are consulted only when the selected suite has no match; explicit MAN stays scoped."""
    supplied = man is not None
    man = man or manifest()
    status = read_status()
    for suite in suites.SUITES:
        if suite != SUITE and set(man['modules']) & set(suites.manifest(suite)['modules']):
            status = dict(status, **read_status(ROOT/'analysis'/(suite+'_recon_status.json')))
    rows = []
    objs = {tu_obj(t): t for t in man['translation_units']}
    for t in man['translation_units']:
        for mod in t['modules']:
            emitted = [r['func'] for r in status.get(mod, {}).get('results', []) if r['obj'] == tu_obj(t)]
            for s, rv in t.get('functions', {}).get(mod, {}).items():
                rows.append((t, s if s.startswith('re:') else resolve_symbol(s, emitted) or s, mod, int(rv, 16), False))
            for s in t.get('not_linked', {}).get(mod, []):
                rows.append((t, s if s.startswith('re:') else resolve_symbol(s, emitted) or s, mod, None, True))
    for mod, st in status.items():
        for r in st.get('results', []):
            t = objs.get(r['obj'])
            if t is not None and mod in t['modules']:
                rows.append((t, r['func'], mod, None, False))
    m = re.fullmatch(r'([\w.@]+):(0x[0-9a-fA-F]+)', func)
    if m:
        mod, rva = m.group(1), int(m.group(2), 16)
        sel = [r for r in rows if r[2] == mod and r[3] == rva]
        if not sel:
            for r in status.get(mod, {}).get('results', []):
                if r.get('rva') and int(r['rva'], 16) == rva:
                    sel += [x for x in rows if x[1] == r['func'] and x[2] == mod]
    else:
        ob, s = func.split('!', 1) if '!' in func and not func.startswith('?') else (None, func)
        pool = [r for r in rows if (not ob or tu_obj(r[0]).lower() == ob.lower()) and
                (not module or r[2] == module)]
        sel = [r for r in pool if r[1] == s]
        if not sel:
            sel = [r for r in pool if symbol_matches(r[1], s) or symbol_matches(s, r[1]) or
                   undecorate(r[1], True) == s]
    if tu_hint:
        try:
            t = find_tu(man, tu_hint)
        except ValueError:
            t = None
        sel = [r for r in sel if r[0] is t]
    if module:
        sel = [r for r in sel if r[2] == module]
    pairs = sorted({(tu_key(r[0]), r[1]) for r in sel})
    declared = sorted({(tu_key(r[0]), r[1]) for r in sel if r[3] is not None})
    if len(pairs) > 1 and len(declared) == 1:
        pairs = declared
        sel = [r for r in sel if (tu_key(r[0]), r[1]) == declared[0]]
    if not pairs and not supplied:
        hits = []
        for suite in suites.SUITES:
            if suite == SUITE:
                continue
            try:
                hits.append(resolve(func, module, tu_hint, suites.manifest(suite)))
            except ValueError as e:
                if not str(e).startswith('No reconstructed function matches'):
                    raise
        if len(hits) == 1:
            return hits[0]
        if hits:
            raise ValueError('Ambiguous %r across suites; specify --suite or --module' % func)
    if not pairs:
        raise ValueError('No reconstructed function matches %r (use a decorated symbol, obj!symbol or Module:0xRVA; '
                         'a function not yet in the manifest needs --tu)' % func)
    if len(pairs) > 1:
        raise ValueError('Ambiguous %r; candidates:\n  ' % func + '\n  '.join('%s  %s' % p for p in pairs[:30]))
    key, sym = pairs[0]
    t = next(r[0] for r in sel)
    # Generated initializer spellings differ across compiler versions and scratch paths.
    # Keep the manifest pattern as identity; each compiled object resolves it independently.
    patterns = {n for fs in t.get('functions', {}).values() for n in fs
                if n.startswith('re:') and symbol_matches(n, sym)}
    if len(patterns) == 1:
        sym = next(iter(patterns))
    mods = {mod: {'expected': locator_rva(t, mod, sym),
                  'not_linked': any(symbol_matches(n, sym) for n in t.get('not_linked', {}).get(mod, []))}
            for mod in t['modules']}
    # Keep explicit/candidate manifest facts primary, as before; only add other images of shared TUs.
    for suite in suites.SUITES:
        for peer in suites.manifest(suite)['translation_units']:
            if peer['source'] != t['source'] or tu_obj(peer) != tu_obj(t):
                continue
            for mod in peer['modules']:
                mods.setdefault(mod, {'expected': locator_rva(peer, mod, sym),
                                      'not_linked': any(symbol_matches(n, sym) for n in peer.get('not_linked', {}).get(mod, []))})
    return {'symbol': sym, 'tu': t, 'obj': tu_obj(t), 'modules': mods}


def read_status(path=None):
    path = path or STATUS
    try:
        return json.loads(Path(path).read_text())
    except (OSError, ValueError):
        return {}


def resolve_scope(func=None, tu_hint=None, cluster=None):
    """A coherent source scope, including every image of shared TUs. No size quota.
    Clusters must resolve to actual owning TUs before they can be compiled/published.
    """
    if func:
        fn = resolve(func, tu_hint=tu_hint)
        return {'id':tu_key(fn['tu']), 'kind':'function', 'tus':[fn['tu']],
                'functions':[fn], 'obj':fn['obj'], 'symbol':fn['symbol'], 'tu':fn['tu'], 'modules':fn['modules']}
    if cluster:
        import knowledge as K
        idx = K.index()
        c = idx['clusters'].get(cluster) or idx['targets'].get(cluster)
        if not c: raise ValueError('Unknown cluster: '+cluster)
        sources = {idx['targets'][m['target']]['tu'].split('@')[0] for m in c.get('members',[])
                   if isinstance(m,dict) and m.get('target') in idx['targets']}
        sources.update(c.get('sources',[]))
        sources = {suites.migrated_path(src, ROOT) for src in sources}
        if not sources:
            raise ValueError('Cluster has no confirmed source ownership; record sources or use --tu')
        tus = [t for t in manifest()['translation_units'] if t['source'] in sources]
        if not tus: raise ValueError('Cluster TUs are not in selected suite')
    elif tu_hint:
        # A comma-separated TU set claims one coherent cross-TU region (e.g. a header layer plus its consumers).
        tus = []
        for k in [k.strip() for k in tu_hint.split(',') if k.strip()]:
            t = find_tu(manifest(),k)
            if all(tu_key(t) != tu_key(u) for u in tus): tus.append(t)
    else:
        raise ValueError('Supply FUNC, --tu NAME or --cluster ID')
    modules, functions = {}, []
    for t in tus:
        syms = {s for ff in t.get('functions',{}).values() for s in ff}
        # Include emitted unresolved functions from the last full generated status.
        for suite in suites.SUITES:
            for m,st in read_status(ROOT/'analysis'/(suite+'_recon_status.json')).items():
                if any(p['source']==t['source'] and tu_obj(p)==tu_obj(t) and m in p['modules']
                       for p in suites.manifest(suite)['translation_units']):
                    syms.update(r['func'] for r in st['results'] if r['obj']==tu_obj(t))
        peers = [p for suite in suites.SUITES for p in suites.manifest(suite)['translation_units']
                 if p['source']==t['source'] and tu_obj(p)==tu_obj(t)]
        for sym in sorted(syms):
            mods = {}
            for p in peers:
                for m in p['modules']:
                    rv = p.get('functions',{}).get(m,{}).get(sym)
                    mods[m] = {'expected':int(rv,16) if rv else None,
                               'not_linked':sym in p.get('not_linked',{}).get(m,[])}
            functions.append({'symbol':sym,'tu':t,'obj':tu_obj(t),'modules':mods})
            modules.update(mods)
        # Source context must include all peer images even for an empty/unwritten TU.
        for suite in suites.SUITES:
            for p in suites.manifest(suite)['translation_units']:
                if p['source']==t['source'] and tu_obj(p)==tu_obj(t):
                    for m in p['modules']: modules.setdefault(m,{})
    sid = cluster or (tu_key(tus[0]) if len(tus) == 1 else 'tuset-' + digest(sorted(tu_key(t) for t in tus))[:12])
    return {'id':sid, 'kind':'cluster' if cluster else 'TU',
            'tus':tus,'functions':functions,'modules':modules}


def status_complete(status, man=None):
    """Is the (canonical, generated) status file a full build of every manifest TU of each module?
    build_engine.py --tu overwrites a module's results with a partial set."""
    man = man or manifest()
    out = {}
    for mod in man['modules']:
        want = {tu_obj(t) for t in man['translation_units'] if mod in t['modules']}
        have = {r['obj'] for r in status.get(mod, {}).get('results', [])}
        out[mod] = want <= have
    return out


# ------------------------------------------------------------------------------------------------
# C++ source scopes

@functools.lru_cache(maxsize=16)
def sanitized(text):
    """Comments, string/char literals and preprocessor lines blanked (offsets preserved)."""
    out = list(text)
    i, n = 0, len(text)
    line_start = True
    while i < n:
        c = text[i]
        if line_start:
            j = i
            while j < n and text[j] in ' \t':
                j += 1
            if j < n and text[j] == '#':
                # directive incl. backslash continuations
                k = j
                while k < n:
                    if text[k] == '\n' and not (k > 0 and text[k - 1] == '\\') and not (
                            k > 1 and text[k - 1] == '\r' and text[k - 2] == '\\'):
                        break
                    k += 1
                for q in range(j, k):
                    if out[q] not in '\r\n':
                        out[q] = ' '
                i = k
                continue
        line_start = False
        if c == '\n':
            line_start = True
            i += 1
        elif text.startswith('//', i):
            k = text.find('\n', i)
            k = n if k < 0 else k
            for q in range(i, k):
                out[q] = ' '
            i = k
        elif text.startswith('/*', i):
            k = text.find('*/', i + 2)
            k = n if k < 0 else k + 2
            for q in range(i, k):
                if out[q] not in '\r\n':
                    out[q] = ' '
            i = k
        elif c in '"\'':
            k = i + 1
            while k < n and text[k] != c and text[k] != '\n':
                k += 2 if text[k] == '\\' else 1
            k = min(k + 1, n)
            for q in range(i + 1, k - 1):
                out[q] = ' '
            i = k
        else:
            i += 1
    return ''.join(out)


def _match(s, i, o, c):
    depth = 0
    for k in range(i, len(s)):
        if s[k] == o:
            depth += 1
        elif s[k] == c:
            depth -= 1
            if depth == 0:
                return k
    return -1


def _params(full):
    """Top-level parameter count of an undecorated signature ('...Foo(int,char *)const')."""
    i = full.rfind(')')
    if i < 0:
        return None
    depth, j = 0, i
    while j >= 0:
        depth += full[j] == ')'
        depth -= full[j] == '('
        if depth == 0:
            break
        j -= 1
    inner = full[j + 1:i].strip()
    if inner in ('', 'void'):
        return 0
    d, n = 0, 1
    for ch in inner:
        d += ch in '<('
        d -= ch in '>)'
        n += ch == ',' and d == 0
    return n


def _arg_count(s, lo, hi):
    inner = s[lo + 1:hi].strip()
    if inner in ('', 'void'):
        return 0
    d, n = 0, 1
    for ch in inner:
        d += ch in '<('
        d -= ch in '>)'
        n += ch == ',' and d == 0
    return n


_TARGS = r'(?:\s*<(?:[^<>;{}()]|<(?:[^<>;{}()]|<[^<>;{}()]*>)*>)*>)?'    # an optional template-argument list (nested three deep)


def _bare(name):
    """NAME, an undecorated qualified name, without its template-argument lists: 'NS::g<NS::A>' -> 'NS::g',
    'B<int>::f<T>' -> 'B::f'. Operator names keep their '<' and '>' (they are not brackets)."""
    if '<' not in name or 'operator' in name:
        return name
    out, depth = [], 0
    for ch in name:
        if ch == '<':
            depth += 1
        elif ch == '>' and depth:
            depth -= 1
        elif not depth:
            out.append(ch)
    return ''.join(out).strip()


def function_spans(text, sym):
    """[(lo, hi)] of the braced body of each definition of decorated symbol SYM in TEXT (C++). Definitions are found by
    qualified base name (template arguments ignored, on both sides) and parameter count: a function-template instance is
    defined by a template of that name, whether ICL mangles it like a plain function ('?DoClip@@YAH...', then a plain
    function of that signature counts too) or VC5 spells its arguments ('??$DoClip@VA@@@@YAH...', then only a definition
    under a `template<...>` header counts). A different base name or parameter count never matches."""
    qual = undecorate(sym, True)
    full = undecorate(sym)
    if qual == sym:                                   # not a decorated name: plain C identifier
        qual = sym.lstrip('_')
    parts = [p for p in re.split(r'\s*::\s*', _bare(qual)) if p]
    if not parts:
        return []
    pat = r'\s*::\s*'.join(re.escape(p) + _TARGS for p in parts)
    lead = r'(?<![\w~:.>])' if len(parts) == 1 else r'(?<![\w:])'
    s = sanitized(text)
    want = _params(full) if full != sym else None
    instance = sym.startswith('??$')                  # a VC5 function-template instance: its definition is a template
    out = []
    for m in re.finditer(lead + pat + r'\s*\(', s):
        if instance and not re.search(r'\btemplate\s*<', s[max(s.rfind(c, 0, m.start()) for c in ';{}') + 1:m.start()]):
            continue
        po = m.end() - 1
        pc = _match(s, po, '(', ')')
        if pc < 0:
            continue
        k = pc + 1
        # trailing qualifiers / exception spec / constructor initializer list
        while True:
            while k < len(s) and s[k].isspace():
                k += 1
            mm = re.match(r'const\b|throw\s*\(', s[k:])
            if mm:
                if mm.group(0).startswith('throw'):
                    k = _match(s, k + mm.end() - 1, '(', ')') + 1
                else:
                    k += mm.end()
                continue
            break
        if k < len(s) and s[k] == ':' and not s.startswith('::', k):
            d = 0
            while k < len(s):
                if s[k] in '(':
                    d += 1
                elif s[k] == ')':
                    d -= 1
                elif s[k] == '{' and d == 0:
                    break
                elif s[k] == ';' and d == 0:
                    k = -1
                    break
                k += 1
        if k < 0 or k >= len(s) or s[k] != '{':
            continue
        if want is not None and _arg_count(s, po, pc) != want:
            continue
        hi = _match(s, k, '{', '}')
        if hi > 0:
            out.append((k, hi + 1))
    return out


def body_span(text, sym):
    spans = function_spans(text, sym)
    if len(spans) != 1:
        raise ValueError('%d definitions of %s found in the TU text; use a JSON TU patch' % (len(spans), sym))
    return spans[0]


def fragment(path):
    """A candidate body file: exactly one braced body (latin-1 text, no signature)."""
    text = Path(path).read_bytes().decode('latin-1')
    s = sanitized(text)
    if not s.strip().startswith('{'):
        raise ValueError('Candidate %s must be one braced function body; the signature stays in its TU' % path)
    lo = s.index('{')
    hi = _match(s, lo, '{', '}')
    if hi < 0 or s[hi + 1:].strip():
        raise ValueError('Expected exactly one braced body in %s' % path)
    return text[lo:hi + 1]


def acceptance_syntax(changes, *, configurations, macro_dirs=(), bodies=(), related_sources=None,
                      new_configurations=None, reconfigured=False, binding_proof=None, ordinary_code=None, absent_code=None,
                      retired=None):
    return syntax_gate.compare(changes, root=ROOT, oracle_root=suites.oracle_root(),
                               register=ROOT / syntax_gate.REGISTER, configurations=configurations,
                               macro_sources=syntax_gate.source_syntax(macro_dirs), bodies=bodies,
                               related_sources=related_sources, new_configurations=new_configurations,
                               reconfigured=reconfigured, binding_proof=binding_proof, ordinary_code=ordinary_code, absent_code=absent_code,
                               retired=retired)


def syntax_include_dirs(specs):
    from build import toolchain_env
    for tc, dx in sorted(set(specs), key=str):
        yield from (Path(d) for d in toolchain_env(tc, dx).get('INCLUDE', '').split(';') if d)


def core_source_syntax(changes, root=None, bodies=(), reconfigured=False):
    """Find evidence obligations across the build consumers, including shared headers."""
    if not changes and not reconfigured:
        return acceptance_syntax({}, configurations=lambda _: {}, bodies=bodies)
    root = Path(ROOT if root is None else root)
    manifests = {s: suites.manifest(s, root) for s in suites.SUITES}
    modules = {m: cfg for man in manifests.values() for m, cfg in man['modules'].items()}
    by_tu = {(suite, tu_key(t)): t for suite, man in manifests.items() for t in man['translation_units']}

    @functools.lru_cache(maxsize=2)
    def graph(final):
        tree = root if final else ROOT
        # Source search can compare an in-memory final TU before writing it.
        overrides = {rel: after for rel, (_, after) in changes.items()} if final and tree == ROOT else None
        return dependency_graph(tree, overrides) if overrides else dependency_graph(tree)

    def configurations(path):
        out = {}
        for t in graph(True).get(path, ()):
            for m in by_tu[t]['modules']:
                flags = by_tu[t].get('cflags', {}).get(m, modules[m].get('cflags'))
                image = syntax_gate.NativeImage(suites.input_path(modules[m]['image']))
                image.cflags = flags if m not in out or out[m].cflags == flags else None      # two builds of one file: no single setting
                out[m] = image
        return out

    def related_sources(path):
        related = set()
        for final in (False, True):
            dependencies = graph(final)
            peers = dependencies.get(path, set())
            related.update(rel for rel, consumers in dependencies.items() if rel.startswith(SOURCE_TREES) and consumers & peers)
        for rel in sorted(related):
            if (root / rel).is_file():
                yield rel, (root / rel).read_bytes()

    def new_configurations():
        previous = {(suite, tu_key(t)): set(t['modules']) for suite in suites.SUITES
                    for t in suites.manifest(suite, ROOT)['translation_units']}
        old_graph = graph(False)
        for rel in graph(True):
            if not rel.startswith(SOURCE_TREES):
                continue
            old_modules = {m for t in old_graph.get(rel, ()) for m in previous[t]}
            added = {m: path for m, path in configurations(rel).items() if m not in old_modules}
            if added:
                yield rel, (root / rel).read_bytes(), added

    def binding_proof(path, pair, risky):
        import expansion
        return expansion.proof(path, *pair, risky, ROOT, root, graph(True).get(path, ()))

    @functools.lru_cache(maxsize=None)
    def measured(path, final, names):
        import expansion
        return expansion.ordinary(path, final, names, syntax_gate.SPECIAL, root, graph(True).get(path, ()))

    def ordinary_code(path, final, names):
        return measured(path, final, frozenset(names))

    @functools.lru_cache(maxsize=None)
    def unreached(path, data, word, images):
        import expansion
        return expansion.absent(path, data, word, root, graph(True).get(path, ()), images)

    def absent_code(path, data, word, images):
        return unreached(path, data, word, frozenset(images))

    def retired(path):
        # Another unit that contained the file could have used its macros, so its own unit must have been the only one.
        return (root != Path(ROOT) and not (root / path).exists() and path not in graph(True) and
                all(tu_text_path(by_old_tu[t]) == path for t in graph(False).get(path, ())) and
                all(not (root / p).exists() or p in deleted for p in named_by(root, path)))

    by_old_tu = {(s, tu_key(t)): t for s in suites.SUITES for t in suites.manifest(s, ROOT)['translation_units']}
    deleted = {rel for rel, (_, after) in changes.items() if not after}

    dirs = {ROOT / tree for tree in SOURCE_TREES}
    dirs.update(Path(suites.input_path(d)) for man in manifests.values() for d in external_include_dirs(man))
    specs = {(cfg['toolchain'], cfg.get('dx')) for cfg in modules.values() if 'toolchain' in cfg}
    specs.update((tc, modules[m].get('dx')) for tu in by_tu.values() for m, tc in tu.get('toolchain', {}).items())
    dirs.update(syntax_include_dirs(specs))
    return acceptance_syntax(changes, configurations=configurations, macro_dirs=dirs, bodies=bodies,
                             related_sources=related_sources, new_configurations=new_configurations,
                             reconfigured=reconfigured, binding_proof=binding_proof if root != Path(ROOT) else None,
                             ordinary_code=ordinary_code if root != Path(ROOT) else None,
                             absent_code=absent_code if root != Path(ROOT) else None, retired=retired)


# ------------------------------------------------------------------------------------------------
# includes (private-header rule)

INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*([<"])([^>"]+)[>"]', re.M)


def include_closure(root, src, incdirs, cache=None):
    """Files under ROOT reachable through #include from SRC (resolution: including file's directory for
    "..." includes, then the include directories in order). Files outside ROOT are not followed."""
    return include_closure_many(root, [src], incdirs, cache)


def include_closure_many(root, sources, incdirs, cache=None):
    """Union of include closures for sources using the same include search directories. CACHE belongs to one caller and
    one unchanged tree: it keeps the include names of each file and, per include path, the files they resolve to."""
    root = Path(root).resolve()
    seen, todo = set(), [Path(src).resolve() for src in sources]
    cache = {} if cache is None else cache
    dirs = [Path(d) for d in incdirs]
    path_key = tuple(map(str, dirs))
    while todo:
        p = todo.pop()
        if p in seen:
            continue
        seen.add(p)
        found = cache.get((root, path_key, p))
        if found is not None:
            todo += found
            continue
        found = cache[root, path_key, p] = []
        if p not in cache:
            try:
                cache[p] = syntax_gate.include_names(p.read_bytes().decode('latin-1'))
            except OSError:
                cache[p] = []
        for kind, name in cache[p]:
            cands = ([p.parent] if kind == '"' else []) + dirs
            for d in cands:
                q = (d / name)
                if q.is_file():
                    q = q.resolve()
                    try:
                        q.relative_to(root)
                    except ValueError:
                        break
                    found.append(q)
                    break
        todo += found
    return {q.relative_to(root).as_posix() for q in seen if _under(q, root)}


def _under(p, root):
    try:
        p.relative_to(root)
        return True
    except ValueError:
        return False


def tu_include_dirs(root, man, tu):
    dirs=list(tu.get('include_dirs',man['include_dirs']))
    for module in tu['modules']:
        dirs += man['modules'][module].get('include_dirs',[])
    for d in man.get('libraries',{}).get(tu.get('lib'),{}).get('include_dirs',[]): dirs.insert(0,d)
    return [Path(root) / d for d in dict.fromkeys(dirs)]

def private_files(root, man, tu):
    """Files of the scratch tree included by TU and by no other TU (its source + private headers)."""
    return private_files_many(root, man, [tu])


def private_files_many(root, man, tus):
    """Union of private_files over TUS; every include closure is computed once, not once per TU."""
    root, cache = Path(root), {}
    users, peers = collections.defaultdict(set), collections.defaultdict(set)      # file -> TU keys of MAN, peer sources
    own = {}
    for t in man['translation_units']:
        own[tu_key(t)] = include_closure(root, root / tu_text_path(t), tu_include_dirs(root, man, t), cache)
        for f in own[tu_key(t)]: users[f].add(tu_key(t))
    for suite in suites.SUITES:
        peer_man = suites.manifest(suite, root)
        for peer in peer_man['translation_units']:
            for f in include_closure(root, root / peer['source'], tu_include_dirs(root, peer_man, peer), cache):
                peers[f].add(peer['source'])
    out = set()
    for tu in tus:
        out |= {f for f in own[tu_key(tu)] if users[f] == {tu_key(tu)} and peers.get(f, set()) <= {tu['source']}} | {tu_text_path(tu)}
    return out


SOURCE_TREES = suites.source_prefixes(ROOT)
HEADER_SUFFIXES = ('.h', '.hpp', '.inl')


def dependency_graph(root, overrides=None):
    """{relpath: {(suite, TU key)}}: every file under ROOT reachable through #include from a manifest TU of any
    suite (TU texts included). The same include resolution as private_files."""
    root = Path(root)
    out = {}
    cache = {(root / rel).resolve(): syntax_gate.include_names(data.decode('latin-1'))
             for rel, data in (overrides or {}).items()}
    for suite in suites.SUITES:
        m = suites.manifest(suite, root)
        for t in m['translation_units']:
            for f in include_closure(root, root / tu_text_path(t), tu_include_dirs(root, m, t), cache):
                out.setdefault(f, set()).add((suite, tu_key(t)))
    return out


def shared_headers(root, graph=None):
    """{header relpath: consumers} of the dependency graph: headers in the reconstructed source trees that some
    manifest TU includes, excluding every TU's own text."""
    graph = dependency_graph(root) if graph is None else graph
    texts = {tu_text_path(t) for s in suites.SUITES for t in suites.manifest(s, root)['translation_units']}
    prefixes = suites.source_prefixes(root)
    return {f: v for f, v in graph.items() if f not in texts and f.startswith(prefixes)
            and f.endswith(HEADER_SUFFIXES)}


def affected_tus(root, rels, graph=None):
    """[TU dict] of every suite whose include closure contains one of RELS (the consumers of shared edits)."""
    graph = dependency_graph(root) if graph is None else graph
    keys = {sk for r in rels for sk in graph.get(r, ())}
    out = []
    for suite in suites.SUITES:
        for t in suites.manifest(suite, root)['translation_units']:
            if (suite, tu_key(t)) in keys and t not in out:
                out.append(t)
    return out


# ------------------------------------------------------------------------------------------------
# candidates

def load_patch(path):
    return patch_value(Path(path).read_bytes())


def patch_value(data, allow_empty=False):
    """A patch document. ALLOW_EMPTY: a manifest delta carries the whole change, so there may be no text edits."""
    p = json.loads(data.decode('utf-8'))
    if not isinstance(p, dict) or not isinstance(p.get('edits'), list) or not (p['edits'] or allow_empty):
        raise ValueError('Empty TU patch')
    for e in p['edits']:
        if not isinstance(e, dict) or not all(isinstance(e.get(k), str) for k in ('file', 'old', 'new')):
            raise ValueError('Each patch edit needs file/old/new strings (and base_sha256)')
    return p


def apply_edits(root, edits, private, allow_dormant=False, new_files=()):
    """Hash-checked replacement edits on ROOT. Authorised files: PRIVATE (claimed TU texts and their private
    headers), shared headers of the dependency graph (consequences are verified image-wide by the gate), and new
    headers under the source trees (`create: true`, absent before; they must be included by a manifest TU after the
    patch, see verify_created). With ALLOW_DORMANT (region candidates) an existing header of the source trees that no
    manifest TU includes yet may be edited too: like a created header it is returned in the second list and must
    become reachable through the same patch. Every other file is refused.
    NEW_FILES are paths introduced by a manifest delta and have no prior line endings to preserve.
    Returns ({relpath: new bytes}, [created or newly reachable relpaths])."""
    root = Path(root)
    prefixes = suites.source_prefixes(root)
    new_files = {f.replace('\\', '/') for f in new_files}
    shared = None
    texts, originals, created, reachable = {}, {}, [], []
    for e in edits:
        rel = suites.migrated_path(e['file'].replace('\\', '/'), root)
        if not rel or ':' in rel or Path(rel).is_absolute() or '..' in Path(rel).parts:
            raise ValueError('Patch path must be relative to the source tree: %s' % rel)
        if rel not in texts:
            if e.get('create'):
                if (root / rel).exists() or e['old'] or e.get('base_sha256') or not (
                        rel.startswith(prefixes) and rel.endswith(HEADER_SUFFIXES)):
                    raise ValueError('Patch may create only absent headers in the reconstructed source trees '
                                     '(empty old, no base_sha256): %s' % rel)
                texts[rel] = e['new']
                created.append(rel)
                continue
            if rel not in private:
                shared = shared_headers(root) if shared is None else shared
                if rel not in shared:
                    dormant = allow_dormant and rel.startswith(prefixes) and rel.endswith(HEADER_SUFFIXES) \
                        and (root / rel).is_file() and rel not in dependency_graph(root)
                    if not dormant:
                        raise ValueError('Patch outside claimed sources, private headers and the shared headers of '
                                         'the dependency graph: %s' % rel)
                    reachable.append(rel)           # authorised only if the patch makes it reachable
            data = (root / rel).read_bytes()
            want = e.get('base_sha256')
            if want != sha(data):
                raise ValueError('Patch base_sha256 of %s does not identify the current text (%s)' % (rel, sha(data)))
            texts[rel] = data.decode('latin-1')
            originals[rel] = data
        elif rel in created:
            raise ValueError('A created header takes exactly one edit: %s' % rel)
        matches = texts[rel].count(e['old']) if e['old'] else 0
        if matches != 1:
            raise ValueError('Patch old text must occur exactly once in %s (found %d)' % (rel, matches))
        texts[rel] = texts[rel].replace(e['old'], e['new'], 1)
    files = {rel: t.encode('latin-1') for rel, t in texts.items()}
    for rel, data in files.items():
        if rel in originals and rel not in new_files:
            preserve_line_endings(originals[rel], data, rel)
    return files, created + reachable


def verify_created(root, created):
    """After the candidate is written: every created (or newly reachable) header must be included by some manifest TU."""
    if created:
        graph = dependency_graph(root)
        orphan = [c for c in created if c not in graph]
        if orphan:
            raise ValueError('Created headers not included by any manifest TU: %s' % orphan)


def apply_patch(root, man, tu, patch, new_files=()):
    """Apply a replacement patch owned by TU to scratch ROOT (see apply_edits for the authorised files: the TU's
    text and private headers, shared headers of the dependency graph, created headers); each file's base_sha256
    must identify the current text; each 'old' occurs once. Returns {relpath: new bytes}."""
    root = Path(root)
    if patch.get('tu') and find_tu(man, patch['tu']) is not tu:
        raise ValueError('Patch names TU %s, not the owning TU %s' % (patch['tu'], tu_key(tu)))
    files, _ = apply_edits(root, patch['edits'], private_files(root, man, tu), new_files=new_files)
    return files


def locate_body(root, man, tu, sym):
    """(relpath, lo, hi) of SYM's braced body: the TU text first, then its private headers."""
    root = Path(root)
    main = tu_text_path(tu)
    text = (root / main).read_bytes().decode('latin-1')
    spans = function_spans(text, sym)
    if len(spans) == 1:
        return main, spans[0][0], spans[0][1]
    found = []
    if not spans:
        for rel in sorted(private_files(root, man, tu) - {main}):
            t = (root / rel).read_bytes().decode('latin-1')
            found += [(rel, lo, hi) for lo, hi in function_spans(t, sym)]
    if len(found) == 1:
        return found[0]
    raise ValueError('%d definitions of %s found (TU text and private headers); use a JSON TU patch'
                     % (len(spans) or len(found), sym))


def overlay_body(root, man, tu, sym, body):
    rel, lo, hi = locate_body(root, man, tu, sym)
    original = (Path(root) / rel).read_bytes()
    text = original.decode('latin-1')
    candidate = (text[:lo] + body + text[hi:]).encode('latin-1')
    preserve_line_endings(original, candidate, rel)
    return {rel: candidate}


# ------------------------------------------------------------------------------------------------
# manifest deltas: reviewed translation-unit structure changes (split, merge, one TU's flags, identity renames, new locators)

DELTA_OPS = ('set_flags', 'set_defines', 'set_include_dirs', 'set_default_include_dirs', 'add_tu', 'move_functions', 'remove_tu', 'delete_header', 'delete_file', 'rename_functions', 'locate_functions', 'add_modules', 'drop_modules',
             'declare_not_linked', 'declare_alias')
CLASS_PATTERN = r're:^\?\?_G'                            # ICL's scalar deleting destructor of a named class
IMAGE_SETTINGS = ('cflags', 'defines', 'toolchain', 'compiler')    # per-image build settings of a TU entry (dropped with an image)
PROTECTED = ('NOT_LINKED', 'IGNORED')                       # non-strict facts the gate keeps (promote.protect)
TU_FACTS = ('functions', 'not_linked', 'ignore')           # per-module symbol facts, each owned by one TU
TU_FIELDS = ('source', 'modules', 'functions', 'not_linked', 'ignore', 'include_dirs', 'defines', 'cflags',
             'object', 'obj', 'original', 'notes', '_doc', 'library', 'tu_confidence')
SOURCE_SUFFIXES = ('.cpp', '.c')


def manifest_identity(root=None):
    """{relpath: sha256} of the selected suite's manifest*.json files: the base a manifest delta names."""
    root = Path(root or ROOT)
    return {p.relative_to(root).as_posix(): sha(p.read_bytes())
            for p in suites.manifest_paths(SUITE, root)}


def _delta_fields(value, allowed, what):
    extra = sorted(set(value) - set(allowed))
    if extra:
        raise ValueError('Manifest delta %s: unknown fields %s' % (what, extra))


def _delta_tu(man, ref, what):
    if isinstance(ref, str):
        ref = migrate_tu_key(ref)
    """The one TU of MAN whose key, else whose source path, is REF (exact; a reviewed delta uses no basename lookup)."""
    tus = man['translation_units']
    hits = [t for t in tus if tu_key(t) == ref] or [t for t in tus if t['source'] == ref]
    if len(hits) != 1:
        raise ValueError('Manifest delta %s: TU %r matches %d manifest entries' % (what, ref, len(hits)))
    return hits[0]


def _named(symbol, name):
    """Does a row SYMBOL carry the listed NAME (the decorated symbol itself, or a plain manifest name)?"""
    return symbol == name or not name.startswith('?') and undecorate(symbol, True) == name


@functools.lru_cache(maxsize=None)
def _plain(symbol):
    """A manifest name without its decoration: the name of a decorated symbol, else the name itself."""
    return undecorate(symbol, True) if symbol.startswith('?') else symbol


def locator_key(fs, symbol):
    """The key under which SYMBOL's locator belongs in FS (one module's {name: rva} of a TU): a function keyed by its
    plain name (renderer manifests) keeps that single key and is never shadowed by a decorated twin, unless an overload
    (another decorated key of that plain name) makes the plain name ambiguous; else the symbol itself. search.with_rvas
    and the locate_functions delta op share this rule."""
    plain = _plain(symbol)
    if plain != symbol and plain in fs and not any(k.startswith('?') and k != symbol and _plain(k) == plain for k in fs):
        return plain
    return symbol


def _twins(names, symbol):
    """The NAMES that stand for SYMBOL's function: the symbol itself, its plain name, or a decorated symbol of that
    plain name (two decorated symbols of one plain name are overloads, not twins)."""
    decorated = symbol.startswith('?')
    return [k for k in names if k == symbol or k.startswith('?') != decorated and _plain(k) == _plain(symbol)]


def _twin_in(names, plains, symbol):
    """_twins() against a set of NAMES whose decorated members have the plain names PLAINS (O(1) for long batches)."""
    return symbol in names or (_plain(symbol) in names if symbol.startswith('?') else symbol in plains)


def _placed_in(placed, tu, symbol, modules=None):
    """Did the delta already locate SYMBOL's function (any spelling) in some module (of MODULES, when given) of the TU
    keyed TU? PLACED: {(TU key, module): (keys located, their decorated keys' plain names)}."""
    return any(_twin_in(names, plains, symbol) for (u, m), (names, plains) in placed.items()
               if u == tu and (modules is None or m in modules))


def _delta_modules(op, man, tus, what):
    """The optional `modules` filter of a move_functions / rename_functions op: None (every image), else the distinct images
    it lists, which must be images of the suite MAN and built into each TU of TUS (the facts and the accepted rows of the
    other images are left where they are)."""
    if 'modules' not in op:
        return None
    mods = op['modules']
    if not (isinstance(mods, list) and mods and all(isinstance(m, str) and m for m in mods) and len(set(mods)) == len(mods)):
        raise ValueError('Manifest delta %s: modules lists distinct images' % what)
    unknown = [m for m in mods if m not in man['modules']]
    if unknown:
        raise ValueError('Manifest delta %s: modules names unknown images %s (the suite builds %s)'
                         % (what, unknown, ', '.join(man['modules'])))
    for t in tus:
        missing = [m for m in mods if m not in t['modules']]
        if missing:
            raise ValueError('Manifest delta %s: modules %s are not built into %s' % (what, missing, tu_key(t)))
    return mods


def _tu_facts(tus):
    """Counter of (fact, module, symbol, locator or None) over TUS."""
    out = collections.Counter()
    for t in tus:
        for fact in TU_FACTS:
            for mod, v in t.get(fact, {}).items():
                out.update((fact, mod, s, v[s] if isinstance(v, dict) else None) for s in v)
    return out


def _check_new_tu(man, t, what):
    """An added TU entry carries the ordinary manifest fields only, keyed by its own modules."""
    if not isinstance(t, dict) or set(t) - set(TU_FIELDS):
        raise ValueError('Manifest delta %s: the TU entry may use only %s' % (what, ', '.join(TU_FIELDS)))
    src, mods = t.get('source'), t.get('modules')
    legacy = tuple(d + '/' for d in suites.LEGACY_SOURCE_DIRS[:-1])
    prefixes = (legacy if any(unit['source'].startswith(legacy) for unit in man['translation_units'])
                else SOURCE_TREES)
    if not (isinstance(src, str) and src.startswith(prefixes) and src.endswith(SOURCE_SUFFIXES) and
            '\\' not in src and '..' not in src.split('/')):
        raise ValueError('Manifest delta %s: the source must be a .cpp/.c path under %s' % (what, ', '.join(SOURCE_TREES)))
    if not (isinstance(mods, list) and mods and len(set(mods)) == len(mods) and all(m in man['modules'] for m in mods)):
        raise ValueError('Manifest delta %s: modules must be distinct images of the suite' % what)
    keyed = all(isinstance(t.get(f, {}), dict) and set(t.get(f, {})) <= set(mods) for f in ('cflags', 'defines') + TU_FACTS)
    names = lambda ss: all(isinstance(s, str) and s for s in ss)
    shaped = keyed and (
        all(isinstance(f, str) and f.strip() for f in t.get('cflags', {}).values()) and
        all(isinstance(d, list) and names(d) for d in t.get('defines', {}).values()) and
        all(isinstance(fs, dict) and names(fs) and all(isinstance(r, str) and re.fullmatch(r'0x[0-9a-fA-F]+', r) for r in fs.values())
            for fs in t.get('functions', {}).values()) and
        all(isinstance(ss, list) and names(ss) and len(set(ss)) == len(ss) for f in ('not_linked', 'ignore')
            for ss in t.get(f, {}).values()) and
        isinstance(t.get('include_dirs', []), list) and names(t.get('include_dirs', [])) and
        not ('obj' in t and 'object' in t) and all(isinstance(t[k], str) and t[k] for k in ('obj', 'object') if k in t))
    if not shaped:
        raise ValueError('Manifest delta %s: malformed TU entry (cflags/defines/facts keyed by its modules, hex locators)' % what)
    generated = [s for f in TU_FACTS for v in t.get(f, {}).values() for s in v if s.startswith('re:')]
    if generated:
        raise ValueError('Manifest delta %s: generated-name patterns name their own TU; use a reviewed migration: %s'
                         % (what, generated[:3]))
    outside = [d for d in t.get('include_dirs', []) if not suites.local_include(d) and d not in suites.external_dirs(man)]
    if outside:
        raise ValueError('Manifest delta %s: include dirs outside recon/ must be existing external dirs of the suite: %s'
                         % (what, outside))


def _locate(tus, t, mod, fns, folded, what, placed, gone, solo):
    """The locate_functions op on TU T of the manifest TUS: add the locators FNS ({symbol: '0xRVA'}) of its module MOD as
    new facts (refusals: see apply_delta). FOLDED: the symbols of FNS declared folded (they may share their RVA);
    PLACED: what this delta located so far (_placed_in); GONE: the (TU key, symbol, images the op was limited to or None)
    it moved or renamed away from a TU; SOLO: {(module, rva): label} of its locators that are alone at their address (a
    fold must list every new symbol there). Returns {key: normalized RVA} of the added locators."""
    me, added = tu_key(t), {}
    if not (isinstance(mod, str) and mod in t['modules']):
        raise ValueError('Manifest delta %s: module must be an image %s is built into: %s' % (what, me, t['modules']))
    if not (isinstance(fns, dict) and fns and all(isinstance(s, str) and s and s == s.strip() and isinstance(r, str) and
                                                  re.fullmatch(r'0x[0-9a-fA-F]+', r) for s, r in fns.items())):
        raise ValueError('Manifest delta %s: functions maps symbols to hex RVAs ("0x...")' % what)
    if any(s.startswith('re:') for s in fns):
        raise ValueError('Manifest delta %s: generated-name pattern %s names its own TU; use a reviewed migration'
                         % (what, [s for s in fns if s.startswith('re:')][0]))
    if not (isinstance(folded, list) and all(isinstance(s, str) for s in folded) and len(set(folded)) == len(folded) and
            set(folded) <= set(fns)):
        raise ValueError('Manifest delta %s: folded lists distinct symbols of functions, spelled as there' % what)
    folded = set(folded)
    by_plain = collections.defaultdict(list)
    for s in fns:
        by_plain[_plain(s)].append(s)
    twice = [s for p, g in by_plain.items() if p in fns and len(g) > 1 for s in g]
    if twice:
        raise ValueError('Manifest delta %s: %s names one function twice (a plain name and its decorated symbol)' % (what, twice[:3]))
    fs = t.setdefault('functions', {}).setdefault(mod, {})
    taken = {int(v, 16): '%s (%s)' % (k, tu_key(u)) for u in tus for k, v in u.get('functions', {}).get(mod, {}).items()}
    plains = {_plain(k) for k in fs if k.startswith('?')}           # the decorated keys' plain names: a plain symbol's twins
    patterns = [k for k in fs if k.startswith('re:')]
    mine = placed.setdefault((me, mod), (set(), set()))
    for s, r in fns.items():
        rva = int(r, 16)
        if _twin_in(*mine, s):
            raise ValueError('Manifest delta %s: locates %s of %s in %s a second time; state one locator' % (what, s, mod, me))
        if any(g[0] == me and (g[2] is None or mod in g[2]) and _twins([g[1]], s) for g in gone):
            raise ValueError('Manifest delta %s: %s moves or is renamed away from %s in this delta; locate it in the receiving '
                             'TU (or under its new name) after that op' % (what, s, me))
        for fact in ('not_linked', 'ignore'):
            names = t.get(fact, {}).get(mod, [])
            if _twins(names, s) or any(k.startswith('re:') and re.match(k[3:], s) for k in names):
                raise ValueError('Manifest delta %s: %s is in the %s facts of %s in %s; protected NOT_LINKED/IGNORED rows are '
                                 'never located' % (what, s, fact, mod, me))
        key = locator_key(fs, s)
        if key in fs:
            have = key
        elif not s.startswith('?') and s in plains:
            have = next(k for k in fs if k.startswith('?') and _plain(k) == s)
        else:
            have = next((k for k in patterns if re.match(k[3:], s)), None)
        if have is not None:
            raise ValueError('Manifest delta %s: %s of %s in %s already has the locator %s = %s; changing a locator is a '
                             'protected RVA change' % (what, s, mod, me, have, fs[have]))
        if not 0 < rva < 1 << 32:
            raise ValueError('Manifest delta %s: RVA %s of %s is not an image address' % (what, r, s))
        if rva in taken and s not in folded:
            raise ValueError('Manifest delta %s: RVA 0x%x of %s is already the locator of %s in %s; if the linker folded identical '
                             'bodies there, list the symbol in folded' % (what, rva, s, taken[rva], mod))
        if rva in taken and (mod, rva) in solo:
            raise ValueError('Manifest delta %s: RVA 0x%x of %s is shared with %s, which this delta locates without listing it in '
                             'folded; list it too' % (what, rva, s, solo[mod, rva]))
        if rva not in taken and s not in folded:
            solo[mod, rva] = '%s (%s)' % (key, me)
        fs[key] = added[key] = '0x%x' % rva
        taken.setdefault(rva, '%s (%s)' % (key, me))                # the first holder of an address is the one a refusal names
        mine[0].add(key)
        if key.startswith('?'):
            plains.add(_plain(key))
            mine[1].add(_plain(key))
    return added


def apply_delta(man, value, exists=lambda rel: False, others=(), *, correction=False):
    """Apply a manifest delta's ordered ops to a copy of the suite manifest MAN (pure; load_delta reads the files).
    EXISTS(rel): that source exists in the canonical tree; OTHERS: the sources of the other suites' TUs.

    ops: set_flags {tu, cflags: {module: flags | null for the module default}};
         set_defines {tu, defines: {module: [macro] | null for none beyond the module's}};
         set_include_dirs {tu, include_dirs: [directory] | null}: the TU's complete ordered project include path, or null to
             use the suite's default. New entries must be directories of the source tree; toolchain and SDK directories
             stay as they are listed;
         set_default_include_dirs {include_dirs: [directory], library: name (optional)}: the default of the suite or of
             one of its libraries, same rules; every TU that uses that default before the change must be claimed;
         add_tu {tu: manifest entry, after | before: existing TU} (manifest order is link order);
         move_functions {from, to, functions: [symbol], modules: [image]}: the listed functions' locators, not_linked and
             ignore facts move verbatim; a listed function without facts is an emitted strict claim (delta_moves);
         remove_tu {tu, delete_source: bool} once the TU owns no facts;
         delete_header {file}: retires a header that no TU of any suite includes any more (delta_retire refuses it otherwise);
         delete_file {file}: the same for a .c, .cpp, .h or .inl file that is no TU's source any more;
         add_modules {tu, modules: [image], cflags: {image: flags} (optional)}: the TU is also built for those images of the
             suite (the inverse of drop_modules). It owns no fact there yet; locate_functions adds the locators;
         drop_modules {tu, modules: [image]}: the TU stops building for those images once it owns no fact (locator,
             not_linked, ignore) there (move them first); its per-image build settings go with them (reported in
             `dropped`). The images must be built into the TU and may not be all of them (use remove_tu). The accepted and
             protected rows of its object in those images must move to another object in the same delta (delta_moves,
             delta_kept); its other rows there (a stray duplicate copy, say) just disappear;
         rename_functions {tu, renames: {old symbol: new symbol}, modules: [image]}: identity corrections of accepted rows
             of that TU's object (delta_moves); facts keyed by the old symbol (or its plain name) take the new one (plain
             name). The optional `modules` of a move or rename limits it to those images, which must be built into both TUs
             (a move) or into the TU (a rename): only their facts and accepted rows move or are relabeled, the other images'
             stay where they are. Without it the op acts on every image;
         locate_functions {tu, module, functions: {symbol: "0xRVA"}, folded: [symbol]}: new locators (declared native
             addresses) for functions of that TU's object that have none, keyed like search.with_rvas (locator_key). Refused:
             a symbol that already has a locator in that TU and module (a plain name and its decorated symbol are one
             function; changing a locator is a protected RVA change), a not_linked or ignore fact, a re: pattern, an RVA that
             any function of the module already locates (earlier ops included), a symbol located twice, a symbol the delta
             also moves or renames away from that TU (locate it in the receiving TU, after the move). The locators are declared
             facts. `folded` (opt-in, symbols of `functions`) is the one relaxation: the linker folded identical COMDAT
             bodies, so those symbols' RVAs may coincide with existing locators or with each other; every new symbol at a
             shared address must be listed. Folded locators are reported apart (`folded`, with the functions they share with).
    files {published source: candidate path} holds exactly the sources of added TUs that do not exist yet.
          declare_not_linked {tu, module, functions: {symbol: {reason, evidence: [string]}}}: add audited absence facts for
              exact emitted status symbols. Refused for an image the TU does not build, an existing locator/ignore/not_linked
              fact, a generated-name pattern, or empty evidence. Accepted strict rows cannot be declared absent; after each
              candidate build every declaration must be an emitted row reported NOT_LINKED (NOT_LINKED_UNCONFIRMED means
              the masked pattern occurs somewhere and refuses the candidate).
          declare_alias {tu, module, alias, replaces}: the local initialized-data alias of a TU (renderer only; fields as in
              docs/CORRECTIONS.md). A changed source or option can rename the pool of a published TU: `replaces` then lists the
              two names of its current entry, and section, place, size and content must stay. An accepted row changes only by a
              correction. The verifier proves the alias in every build, and delta_inert requires that proof with both names
              bound and free of conflicts.
    TUs are named by TU key or source path. Returns (applied manifest, report)."""
    if not isinstance(value, dict) or value.get('version') != 1 or not isinstance(value.get('ops'), list) or not value['ops']:
        raise ValueError('Manifest delta needs version 1 and a non-empty ops list')
    _delta_fields(value, ('version', 'suite', 'description', 'base', 'ops') +
                  (('candidate_sha256', 'source_sha256') if correction else ('files',)), 'header')
    files = value.get('files', {})
    if not (isinstance(files, dict) and all(isinstance(k, str) and isinstance(v, str) and v for k, v in files.items())):
        raise ValueError('Manifest delta files must map published source paths to candidate file paths')
    out = json.loads(json.dumps(man))
    tus = out['translation_units']
    before, declared, listed, relabeled = _tu_facts(tus), collections.Counter(), set(), []
    located_facts, placed, gone, solo = collections.Counter(), {}, [], {}   # located: declared like add_tu's facts, not key-checked across TUs
    report = {'created': [], 'touched': [], 'removed': [], 'deleted': [], 'moved': [], 'renamed': [], 'located': [], 'folded': [],
              'added': [], 'dropped': [], 'not_linked_declared': [], 'aliases': []}
    not_linked_seen = collections.defaultdict(list)

    def touch(t):
        if tu_key(t) not in report['created'] + report['touched']:
            report['touched'].append(tu_key(t))

    # Outside directories whose headers are in the tree now: src/engine/public and src/drivers/audio/devpack.
    retired = ('build/src/b2_21/AppHeaders', 'build/engine_evidence/os_ltdev/image/appheaders')

    def include_dirs_change(now, dirs, what):
        if not (isinstance(dirs, list) and dirs and all(isinstance(d, str) for d in dirs) and len(set(dirs)) == len(dirs)):
            raise ValueError('Manifest delta %s: include_dirs is a non-empty list of distinct directories' % what)
        foreign = [d for d in dirs if d not in now and not (
            d == suites.SOURCE_DIR or d.startswith(suites.SOURCE_DIR + '/') and '..' not in d.split('/') and '\\' not in d)]
        dropped = [d for d in now if d not in dirs and not suites.local_include(d) and d not in retired]
        if foreign or dropped:
            raise ValueError('Manifest delta %s: only source-tree directories may change (added %s, dropped %s)' % (what, foreign, dropped))

    for n, op in enumerate(value['ops'], 1):
        kind = op.get('op') if isinstance(op, dict) else None
        what = 'op %d (%s)' % (n, kind)
        if correction:
            # Only promote --correction enters this branch. No mixed ops, flags or new TUs.
            import correction as corrections
            src, dst = corrections.apply_op(out, op, report, n)
            touch(src)
            touch(dst)
            continue
        if kind not in DELTA_OPS:
            raise ValueError('Manifest delta op %d: unknown op %r (%s)' % (n, kind, ', '.join(DELTA_OPS)))
        if kind == 'set_flags':
            _delta_fields(op, ('op', 'tu', 'cflags'), what)
            t = _delta_tu(out, op.get('tu'), what)
            flags = op.get('cflags')
            if not (isinstance(flags, dict) and flags and all(m in t['modules'] and (f is None or isinstance(f, str) and f.strip())
                                                              for m, f in flags.items())):
                raise ValueError('Manifest delta %s: cflags maps modules of %s to flags (null: module default)' % (what, tu_key(t)))
            merged = dict(t.get('cflags', {}))
            merged.update(flags)
            merged = {m: f for m, f in merged.items() if f is not None}
            if merged:
                t['cflags'] = merged
            else:
                t.pop('cflags', None)
            touch(t)
        elif kind == 'set_defines':
            _delta_fields(op, ('op', 'tu', 'defines'), what)
            t = _delta_tu(out, op.get('tu'), what)
            defines = op.get('defines')
            if not (isinstance(defines, dict) and defines and all(
                    m in t['modules'] and (d is None or isinstance(d, list) and d and len(set(d)) == len(d) and
                                           all(isinstance(x, str) and re.fullmatch(r'[A-Za-z_]\w*(=\w+)?', x) for x in d))
                    for m, d in defines.items())):
                raise ValueError('Manifest delta %s: defines maps modules of %s to macro lists (null: none)' % (what, tu_key(t)))
            merged = {m: d for m, d in dict(t.get('defines', {}), **defines).items() if d is not None}
            if merged:
                t['defines'] = merged
            else:
                t.pop('defines', None)
            touch(t)
        elif kind == 'set_include_dirs':
            _delta_fields(op, ('op', 'tu', 'include_dirs'), what)
            t = _delta_tu(out, op.get('tu'), what)
            default = out.get('include_dirs', [])
            dirs = default if op.get('include_dirs', ()) is None else op.get('include_dirs')
            include_dirs_change(t.get('include_dirs', default), dirs, what)
            if op['include_dirs'] is None:
                t.pop('include_dirs', None)
            else:
                t['include_dirs'] = list(dirs)
            touch(t)
        elif kind == 'set_default_include_dirs':
            _delta_fields(op, ('op', 'include_dirs', 'library'), what)
            library = op.get('library')
            holder = out if library is None else out.get('libraries', {}).get(library)
            if holder is None:
                raise ValueError('Manifest delta %s: unknown library %r' % (what, library))
            include_dirs_change(holder.get('include_dirs', []), op.get('include_dirs'), what)
            holder['include_dirs'] = list(op['include_dirs'])
            for t in tus:
                if 'include_dirs' not in t if library is None else t.get('lib') == library:
                    touch(t)
        elif kind == 'add_tu':
            _delta_fields(op, ('op', 'tu', 'after', 'before'), what)
            if ('after' in op) == ('before' in op):
                raise ValueError('Manifest delta %s: give exactly one link position, after or before an existing TU' % what)
            t = json.loads(json.dumps(op.get('tu')))
            _check_new_tu(out, t, what)
            if any(tu_key(u) == tu_key(t) for u in tus):
                raise ValueError('Manifest delta %s: TU %s already exists' % (what, tu_key(t)))
            anchor = _delta_tu(out, op.get('after', op.get('before')), what)
            tus.insert(next(i for i, u in enumerate(tus) if u is anchor) + ('after' in op), t)
            report['created'].append(tu_key(t))
            declared.update(_tu_facts([t]))
        elif kind == 'move_functions':
            _delta_fields(op, ('op', 'from', 'to', 'functions', 'modules'), what)
            src, dst, syms = _delta_tu(out, op.get('from'), what), _delta_tu(out, op.get('to'), what), op.get('functions')
            if src is dst or not (isinstance(syms, list) and syms and len(set(syms)) == len(syms) and
                                  all(isinstance(s, str) and s for s in syms)):
                raise ValueError('Manifest delta %s: needs distinct from/to TUs and distinct function symbols' % what)
            only = _delta_modules(op, out, (src, dst), what)            # None: the facts and rows of every image move
            # Two units may each give up their own copy of a symbol. The same copy moves only once.
            twice = sorted(s for s in syms if (tu_key(src), s) in listed)
            if twice:
                raise ValueError('Manifest delta %s: moves %s a second time; state one move' % (what, twice))
            listed.update((tu_key(u), s) for u in (src, dst) for s in syms)
            away = [s for s in syms if _placed_in(placed, tu_key(src), s, only)]
            if away:
                raise ValueError('Manifest delta %s: moves %s, which this delta locates in %s; locate it in the receiving TU '
                                 'after the move' % (what, away, tu_key(src)))
            emitted = []
            for s in syms:
                if s.startswith('re:') and not s.startswith(CLASS_PATTERN):     # a '??_G' pattern names a class, not a TU
                    raise ValueError('Manifest delta %s: generated-name pattern %s names its own TU; use a reviewed migration'
                                     % (what, s))
                found = False
                for fact in TU_FACTS:
                    for mod, v in list(src.get(fact, {}).items()):
                        if s not in v or only is not None and mod not in only:
                            continue
                        found = True
                        if mod not in dst['modules']:
                            raise ValueError('Manifest delta %s: %s %s of %s would be lost; %s is not built into it'
                                             % (what, fact, s, mod, tu_key(dst)))
                        target = dst.setdefault(fact, {}).setdefault(mod, {} if isinstance(v, dict) else [])
                        if s in target:
                            raise ValueError('Manifest delta %s: %s %s of %s is already in %s' % (what, fact, s, mod, tu_key(dst)))
                        if isinstance(v, dict):
                            target[s] = v.pop(s)
                        else:
                            v.remove(s)
                            target.append(s)
                        if not v:
                            del src[fact][mod]
                    if fact != 'functions' and fact in src and not src[fact]:
                        del src[fact]
                if not found:
                    emitted.append(s)
            report['moved'].append({'op': n, 'from': tu_key(src), 'to': tu_key(dst), 'from_obj': tu_obj(src), 'to_obj': tu_obj(dst),
                                    'to_modules': list(dst['modules']), 'functions': list(syms), 'emitted_only': emitted,
                                    **({'modules': list(only)} if only is not None else {})})
            gone.extend((tu_key(src), s, only) for s in syms)
            touch(src)
            touch(dst)
        elif kind == 'rename_functions':
            _delta_fields(op, ('op', 'tu', 'renames', 'modules'), what)
            t, renames = _delta_tu(out, op.get('tu'), what), op.get('renames')
            if not (isinstance(renames, dict) and renames and len(set(renames.values())) == len(renames) and
                    not set(renames) & set(renames.values()) and
                    all(isinstance(o, str) and isinstance(s, str) and o and s and not o.startswith('re:') and
                        not s.startswith('re:') for o, s in renames.items())):
                raise ValueError('Manifest delta %s: renames maps distinct symbols to distinct new ones (no chains, no re:)' % what)
            only = _delta_modules(op, out, (t,), what)                  # None: the facts and rows of every image are relabeled
            if any(r['tu'] == tu_key(t) and set(r['renames']) & set(renames) for r in report['renamed']):
                raise ValueError('Manifest delta %s: renames a symbol of %s a second time' % (what, tu_key(t)))
            away = [o for o in renames if _placed_in(placed, tu_key(t), o, only)]
            if away:
                raise ValueError('Manifest delta %s: renames %s, which this delta locates in %s; locate the new symbol after '
                                 'the rename' % (what, away, tu_key(t)))
            plain = lambda s: undecorate(s, True) if s.startswith('?') else s
            # new symbols of this op that share a plain name are overloads: their facts keep the decorated key (the
            # locator_key rule), as do new names whose plain name a decorated key of the module already overloads
            overloads = {p for p, c in collections.Counter(plain(s) for s in renames.values()).items() if c > 1}
            for old, new in renames.items():
                for fact in TU_FACTS:
                    for mod, v in list(t.get(fact, {}).items()):
                        if only is not None and mod not in only:
                            continue
                        for k in [k for k in v if k == old or not k.startswith('?') and k == plain(old)]:
                            shared = plain(new) in overloads or any(x.startswith('?') and x != new and plain(x) == plain(new)
                                                                    for x in v)
                            # Another TU of the image locates that plain name: the new key stays decorated, and delta_moves
                            # demands an accepted row there that proves the two are overloads.
                            twins = [u for u in out['translation_units'] if u is not t and new.startswith('?') and
                                     fact == 'functions' and plain(new) in u.get(fact, {}).get(mod, {})]
                            nk = new if k == old or shared or twins else plain(new)
                            report.setdefault('overloaded', []).extend((mod, new, tu_obj(u)) for u in twins)
                            if nk == k:
                                continue        # signature-only rename of a plain-keyed fact: the key names both
                            if nk in v:
                                raise ValueError('Manifest delta %s: %s %s of %s is already in %s' % (what, fact, nk, mod, tu_key(t)))
                            if isinstance(v, dict):
                                t[fact][mod] = v = {(nk if x == k else x): y for x, y in v.items()}
                            else:
                                v[v.index(k)] = nk
                            relabeled.append((fact, mod, k, nk, v[nk] if isinstance(v, dict) else None))
            report['renamed'].append({'op': n, 'tu': tu_key(t), 'obj': tu_obj(t), 'renames': dict(renames),
                                      **({'modules': list(only)} if only is not None else {})})
            gone.extend((tu_key(t), o, only) for o in renames)
            touch(t)
        elif kind == 'locate_functions':
            _delta_fields(op, ('op', 'tu', 'module', 'functions', 'folded'), what)
            t = _delta_tu(out, op.get('tu'), what)
            added = _locate(tus, t, op.get('module'), op.get('functions'), op.get('folded', []), what, placed, gone, solo)
            located_facts.update(('functions', op['module'], k, v) for k, v in added.items())
            fold = set(op.get('folded', []))
            for field, folds in (('located', False), ('folded', True)):
                part = {k: v for k, v in added.items() if (k in fold) == folds}
                if part:
                    report[field].append({'op': n, 'tu': tu_key(t), 'obj': tu_obj(t), 'module': op['module'], 'functions': part})
            touch(t)
        elif kind == 'declare_not_linked':
            _delta_fields(op, ('op', 'tu', 'module', 'functions'), what)
            t = _delta_tu(out, op.get('tu'), what)
            mod, fns = op.get('module'), op.get('functions')
            me = tu_key(t)
            if not (isinstance(mod, str) and mod in t['modules']):
                raise ValueError('Manifest delta %s: module must be an image %s is built into: %s'
                                 % (what, me, t['modules']))
            if not (isinstance(fns, dict) and fns):
                raise ValueError('Manifest delta %s: functions maps status symbols to {reason, evidence}' % what)
            added, functions = [], {}
            for symbol, detail in fns.items():
                if not (isinstance(symbol, str) and symbol and symbol == symbol.strip()):
                    raise ValueError('Manifest delta %s: functions keys are exact non-empty status symbols' % what)
                if symbol.startswith('re:'):
                    raise ValueError('Manifest delta %s: generated-name pattern %s cannot be declared not_linked'
                                     % (what, symbol))
                if not isinstance(detail, dict):
                    raise ValueError('Manifest delta %s: %s needs a reason and evidence list' % (what, symbol))
                _delta_fields(detail, ('reason', 'evidence'), '%s function %s' % (what, symbol))
                reason, evidence = detail.get('reason'), detail.get('evidence')
                if not (isinstance(reason, str) and reason.strip() and isinstance(evidence, list) and evidence and
                        all(isinstance(item, str) and item.strip() for item in evidence)):
                    raise ValueError('Manifest delta %s: %s needs a non-empty reason and non-empty evidence strings'
                                     % (what, symbol))
                seen = not_linked_seen[me, mod]
                if _twins(seen, symbol):
                    raise ValueError('Manifest delta %s: %s is declared not_linked twice in %s and %s'
                                     % (what, symbol, me, mod))
                for fact in ('functions', 'not_linked', 'ignore'):
                    names = t.get(fact, {}).get(mod, {})
                    names = names if isinstance(names, list) else names.keys()
                    if _twins(names, symbol) or any(k.startswith('re:') and re.match(k[3:], symbol) for k in names):
                        raise ValueError('Manifest delta %s: %s already has a %s fact in %s in %s; a declared absent row '
                                         'cannot also be located, ignored or not_linked' % (what, symbol, fact, me, mod))
                seen.append(symbol)
                added.append(symbol)
                functions[symbol] = {'reason': reason, 'evidence': list(evidence)}
            target = t.setdefault('not_linked', {}).setdefault(mod, [])
            target.extend(added)
            declared.update(('not_linked', mod, symbol, None) for symbol in added)
            report['not_linked_declared'].append({'op': n, 'tu': me, 'obj': tu_obj(t), 'module': mod,
                                                  'functions': functions})
            touch(t)
        elif kind == 'declare_alias':
            _delta_fields(op, ('op', 'tu', 'module', 'alias', 'replaces'), what)
            t, mod = _delta_tu(out, op.get('tu'), what), op.get('module')
            if SUITE != 'renderer' or mod not in t['modules']:
                raise ValueError('Manifest delta %s: only a renderer TU can declare an alias, for an image it is built into'
                                 % what)
            import correction as corrections
            corrections.add_alias(out['modules'][mod], tu_obj(t), json.loads(json.dumps(op.get('alias'))), op.get('replaces'))
            report['aliases'].append({'op': n, 'tu': tu_key(t), 'obj': tu_obj(t), 'module': mod, 'alias': op['alias'],
                                      **({'replaces': op['replaces']} if 'replaces' in op else {})})
            touch(t)
        elif kind == 'add_modules':
            _delta_fields(op, ('op', 'tu', 'modules', 'cflags'), what)
            t = _delta_tu(out, op.get('tu'), what)
            if 'modules' not in op:
                raise ValueError('Manifest delta %s: modules lists the images to add to %s' % (what, tu_key(t)))
            mods, flags = _delta_modules(op, out, (), what), op.get('cflags', {})
            built = [m for m in mods if m in t['modules']]
            if built:
                raise ValueError('Manifest delta %s: %s is already built for %s' % (what, tu_key(t), built))
            if not (isinstance(flags, dict) and all(m in mods and isinstance(f, str) and f.strip() for m, f in flags.items())):
                raise ValueError('Manifest delta %s: cflags maps the added images to flags' % what)
            t['modules'] = t['modules'] + mods
            if flags:
                t['cflags'] = dict(t.get('cflags', {}), **flags)
            report['added'].append({'op': n, 'tu': tu_key(t), 'obj': tu_obj(t), 'modules': list(mods), 'settings': {'cflags': dict(flags)}})
            touch(t)
        elif kind == 'drop_modules':
            _delta_fields(op, ('op', 'tu', 'modules'), what)
            t = _delta_tu(out, op.get('tu'), what)
            if 'modules' not in op:
                raise ValueError('Manifest delta %s: modules lists the images to drop from %s' % (what, tu_key(t)))
            mods = _delta_modules(op, out, (t,), what)
            if not set(t['modules']) - set(mods):
                raise ValueError('Manifest delta %s: %s would be built into no image; use remove_tu' % (what, tu_key(t)))
            owned = sorted('%s %s %s' % (f, m, s) for f in TU_FACTS for m in mods for s in t.get(f, {}).get(m, ()))
            if owned:
                raise ValueError('Manifest delta %s: %s still owns %s; move them first' % (what, tu_key(t), owned[:6]))
            settings = {}
            for field in IMAGE_SETTINGS + TU_FACTS:                 # the per-image entries go with the images
                per = t.get(field)
                if isinstance(per, dict):
                    cut = {m: per.pop(m) for m in mods if m in per}
                    if cut and field in IMAGE_SETTINGS:
                        settings[field] = cut
                    if not per and field != 'functions':
                        del t[field]
            t['modules'] = [m for m in t['modules'] if m not in mods]
            report['dropped'].append({'op': n, 'tu': tu_key(t), 'obj': tu_obj(t), 'modules': list(mods),
                                      'remaining': list(t['modules']), 'settings': settings})
            touch(t)
        elif kind in ('delete_header', 'delete_file'):
            _delta_fields(op, ('op', 'file'), what)
            rel, suffixes = op.get('file'), ('.h',) if kind == 'delete_header' else ('.c', '.cpp', '.h', '.inl')
            if not (isinstance(rel, str) and rel.lower().endswith(suffixes) and rel.startswith(SOURCE_TREES)):
                raise ValueError('Manifest delta %s: file names one %s of the source tree' % (
                    what, 'header' if kind == 'delete_header' else 'source file'))
            report['deleted'].append(rel)
        else:
            _delta_fields(op, ('op', 'tu', 'delete_source'), what)
            t = _delta_tu(out, op.get('tu'), what)
            owned = sorted('%s %s %s' % (f, m, s) for f in TU_FACTS for m, v in t.get(f, {}).items() for s in v)
            if owned:
                raise ValueError('Manifest delta %s: %s still owns %s; move them first' % (what, tu_key(t), owned[:6]))
            if tu_key(t) in report['created'] or op.get('delete_source', False) not in (True, False):
                raise ValueError('Manifest delta %s: removes a TU that existed before the delta; delete_source is true '
                                 'or false' % what)
            touch(t)
            del tus[next(i for i, u in enumerate(tus) if u is t)]
            report['removed'].append(tu_key(t))
            if op.get('delete_source'):
                report['deleted'].append(t['source'])
    after, expected = _tu_facts(tus), before + declared + located_facts
    for edit in report.get('corrections', []):
        for side, sign in (('old', -1), ('new', 1)):
            fact = edit[side]['fact']
            if fact:
                field, name, addr = fact
                expected[field, edit['module'], name, addr] += sign
    for fact, mod, k, nk, value in relabeled:
        expected[(fact, mod, k, value)] -= 1
        expected[(fact, mod, nk, value)] += 1
    expected = +expected
    if after != expected:
        raise ValueError('Manifest delta loses or duplicates TU facts: lost %s, duplicated %s'
                         % (sorted(expected - after, key=str)[:6], sorted(after - expected, key=str)[:6]))
    rvas = lambda c: collections.Counter((k[1], k[3]) for k, n in c.items() if k[0] == 'functions' for _ in range(n))
    new_keys = {k[:3] for k in declared} | {(fact, mod, nk) for fact, mod, _, nk, _ in relabeled}
    dup = sorted({'%s %s %s' % k for k in new_keys if any(o[:3] == k for o in before)})
    had = rvas(before) + collections.Counter((e['module'], v) for e in report['folded'] for v in e['functions'].values())
    dup += sorted('%s %s' % k for k, n in rvas(after).items() if n > max(1, had[k]))      # folded locators count as already there
    names = collections.Counter(tu_obj(t).lower() for t in tus) + collections.Counter(tu_key(t) for t in tus)
    dup += sorted(k for k, n in names.items() if n > 1)
    if dup:
        raise ValueError('Manifest delta duplicates locators, RVAs, TUs or object names: %s' % dup[:6])
    if report['folded']:
        at = collections.defaultdict(list)                  # (module, rva) -> the functions located there: 'key (TU key)'
        for u in tus:
            for m, fs in u.get('functions', {}).items():
                for k, v in fs.items():
                    at[m, int(v, 16)].append('%s (%s)' % (k, tu_key(u)))
        for e in report['folded']:
            e['shared'] = {k: [x for x in at[e['module'], int(v, 16)] if x != '%s (%s)' % (k, e['tu'])]
                           for k, v in e['functions'].items()}
    new = {t['source'] for t in tus if tu_key(t) in report['created'] and not exists(t['source'])}
    if set(files) != new:
        raise ValueError('Manifest delta files must be exactly the new TU sources: missing %s, unexpected %s'
                         % (sorted(new - set(files)), sorted(set(files) - new)))
    for rel in report['deleted']:
        if not exists(rel) or any(t['source'] == rel for t in tus) or rel in others:
            raise ValueError('Manifest delta cannot delete %s: absent or still the source of a TU' % rel)
    homeless = [tu_key(t) for t in tus if not (exists(t['source']) or t['source'] in files)]
    if homeless:
        raise ValueError('Manifest delta leaves TUs without source: %s' % homeless)
    return out, report


def _once(pairs):
    """json object_pairs_hook: a key stated twice is refused (json.loads would silently keep the last value, e.g. a
    second RVA for one symbol of a locate_functions batch)."""
    twice = sorted(k for k, n in collections.Counter(k for k, _ in pairs).items() if n > 1)
    if twice:
        raise ValueError('Manifest delta states %s twice' % twice[:4])
    return dict(pairs)


def load_delta(path, root=None, *, correction=False):
    """Read and validate a reviewed manifest delta (apply_delta) of the selected suite against the current canonical
    manifest files. Only a correction can be restaged on a different base, subject to the full Review. Candidate files are
    read relative to the repository root. Returns the apply_delta report plus 'sha256' (of the delta file), 'value',
    'manifest' (applied), 'files' {published source: bytes} and 'identity' (delta and file contents)."""
    root = Path(root or ROOT)
    raw = Path(path).read_bytes()
    value = json.loads(raw.decode('utf-8-sig'), object_pairs_hook=_once)
    if not isinstance(value, dict) or value.get('suite') != SUITE:
        raise ValueError('Manifest delta names suite %r; the selected suite is %s (--suite)'
                         % (value.get('suite') if isinstance(value, dict) else None, SUITE))
    current = manifest_identity(root)
    submitted = value.get('base')
    if submitted != current:
        # Only the parent changes. apply_op compares every old fact with the live
        # manifest, then Review checks the old ledger, clean rows and native inputs.
        mapped = {suites.migrated_path(rel, root) for rel in submitted} if isinstance(submitted, dict) else set()
        primary = suites.manifest_path(SUITE, root).relative_to(root).as_posix()
        if not (correction and current and primary in mapped and
                all((suites.migrated_path(rel, root) in current or
                     re.fullmatch(r'recon/%s/manifest[\w.-]*\.json' % re.escape(SUITE), rel))
                    and isinstance(h, str) and re.fullmatch('[0-9a-f]{64}', h) and h != '0'*64
                    for rel, h in submitted.items())):
            raise ValueError('Stale manifest delta: base %s, current %s' % (submitted, current))
        value = dict(value, base=current)
    others = {t['source'] for s in suites.SUITES if s != SUITE for t in suites.manifest(s, root)['translation_units']}
    applied, report = apply_delta(suites.manifest(SUITE, root), value, lambda rel: (root / rel).is_file(), others,
                                  correction=correction)
    if submitted != current:
        report['revalidation'] = dict(submitted_base=submitted, current_base=current,
                                      submitted_identity=digest({'delta': dict(value, base=submitted), 'files': {}}))
    files = {}
    for rel, cand in sorted(value.get('files', {}).items()):
        p = Path(cand) if Path(cand).is_absolute() else root / cand
        if not p.is_file():
            raise ValueError('Manifest delta file %s: candidate %s not found' % (rel, cand))
        files[rel] = p.read_bytes()
    identity = digest({'delta': value, 'files': {rel: sha(b) for rel, b in files.items()}})
    return dict(report, sha256=sha(raw), value=value, manifest=applied, files=files, identity=identity)


def _delta_follow(info, keys):
    """Follow row identities KEYS ((image, object, symbol)) through the delta's ordered moves and renames; a step with
    a `modules` filter follows only the rows of those images. Returns ({key: final identity} for the keys that change,
    {(op number, listed name) that matched a row})."""
    current, matched = {k: k for k in keys}, set()
    for step in sorted(info['moved'] + info.get('renamed', []), key=lambda s: s.get('op', 0)):
        only = step.get('modules')                                  # None: every image
        if 'renames' in step:
            for old, new in step['renames'].items():
                for k, cur in current.items():
                    if cur[1] == step['obj'] and cur[2] == old and (only is None or cur[0] in only):
                        current[k] = (cur[0], cur[1], new)
                        matched.add((step['op'], old))
            continue
        for s in step['functions']:
            hits = [k for k, cur in current.items() if cur[1] == step['from_obj'] and _named(cur[2], s) and
                    (only is None or cur[0] in only)]
            if len({current[k][0] for k in hits}) != len(hits):
                raise ValueError('Manifest delta: %s names several rows of %s in one image; use the decorated symbol'
                                 % (s, step['from_obj']))
            for k in hits:
                image, _, sym = current[k]
                if image not in step['to_modules']:
                    raise ValueError('Manifest delta: %s!%s in %s would be lost; %s is not built into it'
                                     % (step['from_obj'], sym, image, step['to']))
                current[k] = (image, step['to_obj'], sym)
                matched.add((step.get('op', 0), s))
    return {k: v for k, v in current.items() if v != k}, matched


def delta_moves(info, ledger):
    """Identity moves of a delta's moved and renamed functions, in the form of recon/ledger_identity_migrations.tsv
    rows: {(image, old object, old symbol): ((image, new object, new symbol), rva, size)} for each accepted strict row
    (LEDGER: ledgercheck.load) of the selected suite's images. ledgercheck.reviewed_moves applies them to one gate run
    under the migration rule. A listed function that moved no manifest fact, and every renamed symbol, must name such
    an accepted row (of the images in the op's `modules` filter, when it has one: the other images' rows stay)."""
    rows = {(image, r[0], r[1]): r for image, rr in sorted(ledger['images'].items())
            if image in info['manifest']['modules'] for r in rr}
    for step in info.get('not_linked_declared', []):
        for symbol in step['functions']:
            stable = ledgercheck.stable_symbol(step['module'], step['obj'], symbol)
            if (step['module'], step['obj'], stable) in rows:
                raise ValueError('Manifest delta declare_not_linked: %s!%s is an accepted strict row of %s; it cannot be '
                                 'declared absent' % (step['module'], step['obj'], symbol))
    moved, matched = _delta_follow(info, rows)
    for mv in info['moved']:
        unknown = [s for s in mv['emitted_only'] if (mv.get('op', 0), s) not in matched]
        if unknown:
            raise ValueError('Manifest delta: %s is neither a manifest fact of %s nor an accepted row of %s%s'
                             % (unknown, mv['from'], mv['from_obj'], ' in %s' % mv['modules'] if 'modules' in mv else ''))
    info['kept_only'] = []
    for rn in info.get('renamed', []):
        t = next((u for u in info['manifest'].get('translation_units', []) if tu_key(u) == rn['tu']), {})
        absent = {n for fact in ('not_linked', 'ignore') for m, v in t.get(fact, {}).items()
                  if m in rn.get('modules', t['modules']) for n in v}
        unknown = [s for s in rn['renames'] if (rn['op'], s) not in matched]
        # A symbol that only a not_linked / ignore fact names (now under its new name) has no accepted row: delta_kept
        # must find its protected baseline row instead. A plain name does not identify that row.
        # An exception handler has no name but its section number, which is exact, and no manifest fact.
        handler = re.compile(r'\.text\$x#\d+').fullmatch
        kept = [s for s in unknown if handler(s) and handler(rn['renames'][s]) or
                s.startswith('?') and {rn['renames'][s], undecorate(rn['renames'][s], True)} & absent]
        info['kept_only'] += [(rn['op'], rn['obj'], s) for s in kept]
        unknown = [s for s in unknown if s not in kept]
        if unknown:
            raise ValueError('Manifest delta: renamed %s names no accepted row of %s%s'
                             % (unknown, rn['obj'], ' in %s' % rn['modules'] if 'modules' in rn else ''))
    after = [moved.get(k, k) for k in rows]
    for image, new, obj in info.get('overloaded', []):
        there = {s for i, o, s in after if (i, o) == (image, obj) and undecorate(s, True) == undecorate(new, True)}
        if not there or new in there:
            raise ValueError('Manifest delta: renaming to %s duplicates the name that %s locates in %s, and its accepted rows do '
                             'not show another overload (%s)' % (new, obj, image, ', '.join(sorted(there)) or 'none'))
    _delta_dropped(info, rows, moved, 'accepted')
    return {k: (v, rows[k][2], rows[k][3]) for k, v in moved.items()}


def _delta_dropped(info, rows, moved, what):
    """A drop_modules step takes its object out of the listed images' links: every row of ROWS ((image, object, symbol),
    the WHAT = accepted / protected ones) of that object there must end in another object (MOVED: _delta_follow), else it
    would vanish without an identity move. Rows of other statuses (a stray duplicate copy, an ambiguous copy) need none."""
    for dr in info.get('dropped', []):
        stay = sorted('%s %s' % (k[0], k[2]) for k in rows
                      if k[1] == dr['obj'] and k[0] in dr['modules'] and moved.get(k, k)[1] == dr['obj'])
        if stay:
            raise ValueError('Manifest delta: dropping %s from %s would remove %s rows of %s without an identity move (move or '
                             'rename them to another object first): %s' % (dr['modules'], dr['tu'], what, dr['obj'], stay[:6]))


def delta_kept(info, status):
    """The protected non-strict rows of the functions a delta moves or renames: {(image, old object, old symbol):
    ((image, new object, new symbol), status, rva, size)} for each NOT_LINKED or IGNORED row of the baseline STATUS in
    the selected suite's images (only those of the op's `modules` filter, when it has one). They carry no ledger claim;
    ledgercheck.kept_key lets protect() and target_gate find them under the new identity only with exactly the same
    status, RVA and size."""
    rows = {(image, r['obj'], ledgercheck.stable_symbol(image, r['obj'], r['func'])): r
            for image, detail in sorted(status.items()) if image in info['manifest']['modules']
            for r in detail.get('results', []) if r['status'] in PROTECTED}
    moved, matched = _delta_follow(info, rows)
    lost = [(obj, s) for n, obj, s in info.get('kept_only', ()) if (n, s) not in matched]
    if lost:
        raise ValueError('Manifest delta: renames of %s name neither an accepted nor a protected NOT_LINKED/IGNORED row' % lost)
    _delta_dropped(info, rows, moved, 'protected NOT_LINKED/IGNORED')
    return {k: (v, rows[k]['status'], rows[k].get('rva'), rows[k].get('size')) for k, v in moved.items()}


def delta_defined(root, info):
    """After the candidate is written into scratch ROOT: each new symbol of a rename has a braced definition in its TU's
    text or in a file of that TU's include closure (a rename corrects the identity of what the source defines). A
    function-template instance counts as defined by a template of the same base name and parameter count (function_spans:
    ICL's plain-looking '?DoClip@@...' or VC5's '??$DoClip@...'); a different base name or parameter count refuses.
    The text scan is blind to a compiler-generated constructor, a member defined inside a class template and a header split
    by #if. When it does not find the OLD symbol in the current sources either, it proves nothing about the new one: the
    accepted (or protected) row must then come out of the candidate build under the new name, at the same RVA and size."""
    root, man = Path(root), info['manifest']
    def texts_of(base, t):
        return [(base / f).read_bytes().decode('latin-1')
                for f in sorted(include_closure(base, base / tu_text_path(t), tu_include_dirs(base, man, t)))]
    for rn in info.get('renamed', []):
        t = next((u for u in man['translation_units'] if tu_key(u) == rn['tu']), None)
        if t is None:
            raise ValueError('Manifest delta renames symbols of %s, which it removes' % rn['tu'])
        texts = texts_of(root, t)
        missing = [s for s in rn['renames'].values() if not any(function_spans(x, s) for x in texts)]
        if missing and (ROOT / tu_text_path(t)).is_file():
            now = texts_of(ROOT, t)
            missing = [s for o, s in rn['renames'].items() if s in missing and any(function_spans(x, o) for x in now)]
        if missing:
            raise ValueError('Manifest delta renames to %s, which the sources of %s do not define' % (missing, rn['tu']))


def delta_inert(info, *statuses):
    """After candidate builds, every located symbol must be a row of its TU's object, and every declared not_linked
    symbol must be such a row reported NOT_LINKED (not NOT_LINKED_UNCONFIRMED). STATUSES are build results
    ({image: {'results': [...]}}). A manifest key names an emitted symbol: the engine and drivers builds match it exactly,
    while the renderer build also resolves a plain name that is unique among the object's rows by name_key
    (build_renderer.expectations)."""
    rows, status_rows = collections.defaultdict(list), collections.defaultdict(list)
    for status in statuses:
        for image, detail in status.items():
            for r in detail.get('results', []):
                rows[image, r['obj']].append(r['func'])
                status_rows[image, r['obj']].append(r)
    index, bad = {}, []
    for step in info.get('located', []) + info.get('folded', []):
        at = step['module'], step['obj']
        have = rows[at]
        exact, by_key = index.setdefault(at, (set(have), collections.Counter(name_key(s) for s in have)))
        for key in step['functions']:
            if key in exact or SUITE == 'renderer' and by_key[name_key(key)] == 1:
                continue
            nk = name_key(key)
            near = [s for s in have if _plain(s) == _plain(key) or nk and name_key(s) == nk][:3]
            bad.append('%s %s!%s%s' % (step['module'], step['obj'], key, ' (rows of that name: %s)' % ', '.join(near) if near else
                                       '' if have else ' (that object has no rows)'))
    if bad:
        raise ValueError('Manifest delta locates functions that are not rows of their object in the candidate build; such a '
                         'locator would do nothing (write the symbol as the status row names it): %s%s'
                         % ('; '.join(bad[:6]), '; ... (%d in all)' % len(bad) if len(bad) > 6 else ''))
    for step in info.get('aliases', []):
        spec, found = step['alias'], [s[step['module']] for s in statuses if step['module'] in s]
        names = [step['obj'] + '!' + n for n in spec['names']]
        for detail in found:
            bound = detail.get('bindings', {})
            proof = bound.get('_coff_aliases', {}).get(spec['rva'])
            if not (proof and proof.get('contribution') == spec and any(r[6] for r in proof.get('readers', [])) and
                    all(bound.get(n) == spec['rva'] and n not in detail.get('conflicts', {}) for n in names)):
                raise ValueError('Manifest delta alias of %s %s is not proven by the candidate build' % (step['module'], step['obj']))
        if not found:
            raise ValueError('Manifest delta alias of %s %s: that image was not built' % (step['module'], step['obj']))
    missing, unconfirmed, wrong = [], [], []
    for step in info.get('not_linked_declared', []):
        at = step['module'], step['obj']
        have = status_rows[at]
        by_key = collections.Counter(name_key(r['func']) for r in have)
        for symbol in step['functions']:
            matches = [r for r in have if r['func'] == symbol]
            if not matches and SUITE == 'renderer' and by_key[name_key(symbol)] == 1:
                matches = [r for r in have if name_key(r['func']) == name_key(symbol)]
            label = '%s %s!%s' % (step['module'], step['obj'], symbol)
            if not matches:
                nk = name_key(symbol)
                near = [r['func'] for r in have if _plain(r['func']) == _plain(symbol) or nk and name_key(r['func']) == nk][:3]
                missing.append(label + (' (rows of that name: %s)' % ', '.join(near) if near else
                                        '' if have else ' (that object has no rows)'))
                continue
            found = {r.get('status') for r in matches}
            if 'NOT_LINKED_UNCONFIRMED' in found:
                unconfirmed.append(label)
            elif found != {'NOT_LINKED'}:
                wrong.append('%s (%s)' % (label, ', '.join(sorted(str(s) for s in found))))
    if missing:
        raise ValueError('Manifest delta declares not_linked functions that are not rows of their object in the candidate build '
                         '(write the symbol as the status row names it): %s%s'
                         % ('; '.join(missing[:6]), '; ... (%d in all)' % len(missing) if len(missing) > 6 else ''))
    if unconfirmed:
        raise ValueError('Manifest delta declares NOT_LINKED_UNCONFIRMED functions whose masked pattern occurs in the image; '
                         'absence is not confirmed: %s%s'
                         % ('; '.join(unconfirmed[:6]), '; ... (%d in all)' % len(unconfirmed) if len(unconfirmed) > 6 else ''))
    if wrong:
        raise ValueError('Manifest delta declare_not_linked did not verify as NOT_LINKED: %s%s'
                         % ('; '.join(wrong[:6]), '; ... (%d in all)' % len(wrong) if len(wrong) > 6 else ''))


def delta_scope(scope, info):
    """SCOPE (resolve_scope) as the delta builds it: the claimed TUs as the delta leaves them (removed ones drop out),
    then the TUs it adds ('created'; their text comes with the delta). Every existing TU the delta changes must be
    claimed. The images stay in the scope's modules when a TU stops building for one ('dropped': the (image, object)
    pairs that leave a link), so their rows are still checked."""
    claimed = [tu_key(t) for t in scope['tus']]
    outside = [k for k in info['touched'] if k not in claimed]
    if outside:
        raise ValueError('Manifest delta changes TUs outside the claimed scope (claim them with --tu): %s' % outside)
    applied = {tu_key(t): t for t in info['manifest']['translation_units']}
    tus = [applied[k] for k in claimed if k in applied]
    if not tus:
        raise ValueError('Manifest delta removes every claimed TU; claim the TU that receives the candidate')
    tus += [applied[k] for k in info['created']]
    modules = dict(scope['modules'])
    for t in tus:
        for m in t['modules']:
            modules.setdefault(m, {})
    return dict(scope, tus=tus, modules=modules, created=list(info['created']),
                dropped=[(m, d['obj']) for d in info.get('dropped', []) for m in d['modules']])


COMPILED = ('.c', '.cpp', '.cxx', '.h', '.hpp', '.inl', '.rc', '.rh')
BUILD_FILES = ('.dsp', '.dsw', '.mak', '.vcxproj', '.cmd', '.bat', '.rsp')


@functools.lru_cache(maxsize=None)
def _named_files(path, size, mtime_ns, build_file):
    text = Path(path).read_bytes().decode('latin-1')
    if build_file:
        return frozenset(re.findall(r'[\w.+-]+', text.lower())), False
    names = frozenset(re.split(r'[\\/]', name)[-1].lower() for _, name in syntax_gate.include_names(text))
    return names, bool(re.search(r'(?m)^[ \t]*#[ \t]*include[ \t]+[A-Za-z_]', syntax_gate.without_comments(text)))


def named_by(root, rel):
    """Files that could still bring REL into a build, whether or not a manifest describes that build: an #include of its
    file name on any branch of any source, a mention in a project or command file, or an #include whose name is a macro.
    ROOT is the candidate tree; build tools that it does not hold are read from the main tree."""
    root, name, out = Path(root), Path(rel).name.lower(), []
    for top in ('src', 'tools', 'scripts'):
        base = root if (root / top).is_dir() else Path(ROOT)
        for p in sorted((base / top).rglob('*')):
            suffix = p.suffix.lower()
            here = p.relative_to(base).as_posix()
            if suffix not in COMPILED + BUILD_FILES or here == rel or not p.is_file():
                continue
            st = p.stat()
            names, computed = _named_files(str(p), st.st_size, st.st_mtime_ns, suffix in BUILD_FILES)
            if name in names or computed:
                out.append(here)
    return out


def delta_retire(root, info):
    """Delete the files a delta retires from the scratch tree ROOT, which already holds the candidate's edits. Refused
    while a manifest TU still includes one."""
    root = Path(root)
    if info['deleted']:
        graph = dependency_graph(root)
        used = sorted(rel for rel in info['deleted'] if rel in graph)
        if used:
            raise ValueError('Manifest delta deletes sources that manifest TUs still include: %s' % used)
        for rel in info['deleted']:
            named = [p for p in named_by(root, rel) if p not in info['deleted']]
            if named:
                raise ValueError('Manifest delta deletes %s, which these files can still bring into a build: %s' % (rel, named[:6]))
        for rel in info['deleted']:
            (root / rel).unlink()


def delta_tree(root, info):
    """Require every TU's source in a scratch tree populated with a delta's manifest and new sources (scratch.tree(man=,
    overrides=))."""
    root = Path(root)
    missing = [tu_key(t) for s in suites.SUITES for t in suites.manifest(s, root)['translation_units']
               if not (root / tu_text_path(t)).is_file()]
    if missing:
        raise ValueError('TUs without source: %s' % missing[:8])


def delta_record(info, moves, kept=None):
    """Receipt form of an applied delta: its hashes and content, the new sources' hashes, the moves and renames it states
    ('moved' / 'renamed' steps, with the `modules` filter of a step that has one), the images it drops from TUs
    ('dropped': {op, tu, obj, modules, remaining, settings: the per-image build settings that went with them}), the
    locators it declares
    ('located': {op, tu, obj, module, functions: {key: rva}} per locate_functions op; 'folded': the same for the symbols
    declared folded, plus 'shared': {key: the functions located at its address}), the audited absent rows
    ('not_linked_declared': {op, tu, obj, module, functions: {symbol: {reason, evidence}}}), the identity moves of accepted
    rows [image, old object, old symbol, new object, new symbol, rva, size] and of protected rows [..., new symbol,
    status, rva, size]."""
    return {'sha256': info['sha256'], 'identity': info['identity'], 'content': info['value'],
            **({'revalidation': info['revalidation']} if 'revalidation' in info else {}),
            'manifest_sha256': sha((json.dumps(info['manifest'], indent=1) + '\n').encode()),
            'files': {rel: sha(b) for rel, b in info['files'].items()},
            **{k: info[k] for k in ('created', 'touched', 'removed', 'deleted')},
            'moved': info.get('moved', []), 'renamed': info.get('renamed', []), 'dropped': info.get('dropped', []),
            'located': info.get('located', []), 'folded': info.get('folded', []),
            'not_linked_declared': info.get('not_linked_declared', []), 'aliases': info.get('aliases', []),
            'identity_moves': [[*k, *v[0][1:], v[1], v[2]] for k, v in sorted(moves.items())],
            'kept_moves': [[*k, *v[0][1:], *v[1:]] for k, v in sorted((kept or {}).items())]}
