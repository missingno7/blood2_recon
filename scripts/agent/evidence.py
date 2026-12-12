"""Read-only evidence for the agent tools: fresh scratch baseline of the canonical tree (cached per
canonical-input digest), atlas / leverage / seed-sweep rows, call graph, experiment history."""
import collections, glob, json, os, re, shutil, sys, tempfile, time
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agentlib as A
import scratch as S
import progress as G

OBJCACHE = A.AGENT / 'objcache'
BASELINES = A.AGENT / 'baseline'
SHARED_BASELINES = ()


# ------------------------------------------------------------------------------------------------
# canonical baseline (scratch build of the canonical tree)

def pinned_identity(rev):
    import subprocess
    out = {}
    for f in S.PINNED:
        r = subprocess.run(['git', '-C', str(A.ROOT), 'show', '%s:scripts/%s' % (rev, f)], capture_output=True)
        if r.returncode:
            raise RuntimeError('cannot read scripts/%s at %s' % (f, rev))
        out[f] = A.sha(r.stdout)
    return out


def baseline(inputs=None, build=True, pin_rev=None):
    """Canonical-tree baseline; when called without INPUTS, retries a few times while another agent is
    editing the canonical tree (a baseline is only ever stored for one consistent input snapshot)."""
    if inputs is not None:
        return _baseline(inputs, build, pin_rev)
    for attempt in range(4):
        try:
            return _baseline(A.canonical_inputs(pin_rev), build, pin_rev)
        except InputsChanged:
            if attempt == 3:
                raise


class InputsChanged(RuntimeError):
    pass


def _baseline(inputs, build, pin_rev):
    """{'digest', 'status', 'rc', 'objects': {module: {obj: path}}} of the canonical tree as it is now.
    Built in scratch with the object cache; kept under build/agent/baseline/<digest>/."""
    d = baseline_digest(inputs, pin_rev)
    if SHARED_BASELINES:
        shared = _shared_baseline(d, pin_rev, inputs)
        if shared is not None:
            return shared
    context = baseline_context(inputs, pin_rev, lane=True) if A.LANE_DIR else None
    key = A.digest([d, context]) if context else d
    lock = A.AGENT / 'locks' / ('baseline-' + key + '.lock')
    if not build:
        return _baseline_locked(inputs, build, pin_rev, d, key, context)
    deadline = time.monotonic() + 600
    while True:
        try:
            with A.exclusive(lock):
                return _baseline_locked(inputs, build, pin_rev, d, key, context)
        except A.LockHeld:
            if time.monotonic() >= deadline:
                raise RuntimeError('Baseline producer lock did not clear: ' + str(lock))
            time.sleep(0.1)


def baseline_digest(inputs, pin_rev):
    build_inputs = {k:v for k,v in inputs.items() if not k.startswith('recon/state/') and k != 'recon/provenance.json'}
    return A.digest([A.inputs_digest(build_inputs), pinned_identity(pin_rev) if pin_rev else None])


def baseline_context(inputs, pin_rev, lane=False):
    """Witness the producer's actual compiler settings in addition to the build digest."""
    from build import tool, toolchain_env
    import capstone, pefile

    oracle = A.suites.oracle_root().resolve()
    specs, extra = set(), {}
    for suite in A.suites.SUITES:
        man = A.suites.manifest(suite)
        for module, cfg in man['modules'].items():
            for entry in cfg.get('crt_objects', ()):
                lib = Path(A.suites.input_path(entry.rsplit(':', 1)[0]))
                extra[str(lib)] = A.sha(lib.read_bytes())
            for tu in man['translation_units']:
                if module in tu['modules']:
                    tc = tu.get('toolchain', {}).get(module) or cfg['toolchain']
                    compiler = tu.get('compiler', {}).get(module, cfg.get('compiler', 'cl.exe'))
                    specs.add((tc, cfg.get('dx'), compiler))
    extra['scripts/agent/evidence.py'] = A.sha(Path(__file__).read_bytes())
    executable = Path(sys.executable)
    if os.name == 'nt':
        # Microsoft Store Python reports its execution alias in sys.executable.
        # Fingerprint the installed interpreter and its DLL, not the reparse stub.
        installed = Path(sys.base_prefix) / executable.name
        if installed.is_file():
            executable = installed
    paths = [executable, Path(pefile.__file__), Path(capstone.__file__)]
    python_dll = Path(sys.base_prefix) / ('python%d%d.dll' % sys.version_info[:2])
    if os.name == 'nt' and python_dll.is_file():
        paths.append(python_dll)
    native_capstone = getattr(getattr(capstone, '_cs', None), '_name', None)
    if native_capstone and Path(native_capstone).is_file():
        paths.append(Path(native_capstone))
    for p in paths:
        extra[str(p.resolve())] = A.sha(p.read_bytes())
    envs = []
    for tc, dx, compiler in sorted(specs, key=str):
        env = toolchain_env(tc, dx)
        exe = tool(env, compiler)
        envs.append([tc, dx, exe, dict(env, BLOOD2_ORACLE_ROOT=str(oracle))])
    return A.digest({'inputs': baseline_digest(inputs, pin_rev), 'oracle': str(oracle),
                     'environment': dict(os.environ, BLOOD2_ORACLE_ROOT=str(oracle)), 'toolchain_envs': envs,
                     'extra': extra, 'python': sys.version, 'private_temp': lane})


def _ledger_check(status):
    bad = A.ledgercheck.compare(A.ledgercheck.expand(A.ledgercheck.load()), status)
    if bad:
        raise RuntimeError('Cached baseline does not reproduce accepted claims:\n' + '\n'.join(bad[:20]))


def _shared_baseline(d, pin_rev, inputs):
    """Read only complete, witnessed seeds. Snapshot checked bytes into the lane before use."""
    if os.environ.get('CL') or os.environ.get('_CL_'):
        return None  # injected flags may introduce inputs outside the historical manifests
    context = None
    for parent in SHARED_BASELINES:
        folder = parent / d
        meta = folder / 'baseline.json'
        journal = parent.parent / 'promotion.json'
        if journal.exists() or not meta.is_file():
            continue
        if context is None:
            context = baseline_context(inputs, pin_rev)
        try:
            raw = meta.read_bytes()
            b = json.loads(raw)
            witness = b['witness']
            if (b['digest'] != d or b['rc'] or b['pin_rev'] != pin_rev or
                witness['context'] != context or b['tools'] !=
                    (pinned_identity(pin_rev) if pin_rev else S.tool_identity())):
                continue
            if not isinstance(witness.get('build_root'), str) or not Path(witness['build_root']).is_absolute():
                continue
            status_bytes = (folder / 'status.json').read_bytes()
            if A.sha(status_bytes) != witness['status']:
                continue
            status = json.loads(status_bytes)
            inventory = witness['objects']
            modules = {m for s in A.suites.SUITES for m in A.suites.manifest(s)['modules']}
            if set(status) != modules or set(inventory) != modules or set(b['objects']) != modules:
                continue
            files = {}
            for mod, objects in inventory.items():
                if (Path(mod).name != mod or set(objects) != set(b['objects'][mod]) or
                    set(objects) != {p.name for p in (folder / mod).glob('*.obj')}):
                    raise ValueError('Baseline object inventory differs')
                for name, digest in objects.items():
                    if Path(name).name != name or not name.lower().endswith('.obj'):
                        raise ValueError('Invalid baseline object name')
                    data = (folder / mod / name).read_bytes()
                    if A.sha(data) != digest:
                        raise ValueError('Baseline object content differs')
                    files[mod, name] = data
            if journal.exists() or meta.read_bytes() != raw:
                continue
            _ledger_check(status)
        except (OSError, KeyError, TypeError, ValueError, RuntimeError):
            continue
        artifact = A.digest([witness['status'], inventory])
        with A.exclusive(A.AGENT / 'locks' / ('shared-baseline-' + artifact + '.lock')):
            snapshot = BASELINES / 'shared' / artifact
            for (mod, name), data in files.items():
                p = snapshot / mod / name
                if not p.exists() or p.read_bytes() != data:
                    A.atomic_bytes(p, data)
        b['objects'] = {m: {n: str(snapshot / m / n) for n in oo} for m, oo in inventory.items()}
        b.update(status=status, artifact=artifact, source='shared')
        return b
    return None


def _baseline_locked(inputs, build, pin_rev, d, key, context):
    folder = BASELINES / key
    meta = folder / 'baseline.json'
    if not meta.exists():
        if not build:
            return None
        witness_context = context or baseline_context(inputs, pin_rev)
        with S.tree(label='baseline') as root:
            r = S.build(root, cache=OBJCACHE, pin_rev=pin_rev)
            if r['rc']:
                raise RuntimeError('Baseline build failed; failure is not cached:\n' + r['log'][-4000:])
            changed = A.changed_inputs(inputs, A.canonical_inputs(pin_rev))
            if changed:
                raise InputsChanged('Canonical inputs changed while building the baseline: %s' % changed[:8])
            if baseline_context(inputs, pin_rev, lane=bool(A.LANE_DIR)) != witness_context:
                raise InputsChanged('Build environment changed while building the baseline')
            _store(folder, d, r, pin_rev, witness_context)
    b = json.loads(meta.read_text())
    if b['rc']:
        raise RuntimeError('Old failed baseline cache; discard this derived folder: ' + str(folder))
    status_bytes = (folder / 'status.json').read_bytes()
    b['status'] = json.loads(status_bytes)
    _ledger_check(b['status'])
    # Key feedback on actual inputs even for legacy local baselines.
    status_hash = A.sha(status_bytes)
    inventory = {m: {n: A.sha(Path(p).read_bytes()) for n, p in oo.items()} for m, oo in b['objects'].items()}
    if context:
        witness = b.get('witness', {})
        if (witness.get('context'), witness.get('status'), witness.get('objects')) != (context, status_hash, inventory):
            raise RuntimeError('Private baseline failed its build input or artifact check: ' + str(folder))
    b['artifact'] = A.digest([status_hash, inventory])
    b['source'] = 'local'
    return b


def _store(folder, d, r, pin_rev, context):
    """Write one clean build result R as the baseline folder for input digest D (atomic; first writer wins)."""
    tmp = Path(tempfile.mkdtemp(prefix='.b-', dir=BASELINES.mkdir(parents=True, exist_ok=True) or BASELINES))
    objs, hashes = {}, {}
    for mod, files in r['objects'].items():
        (tmp / mod).mkdir()
        objs[mod] = {}
        hashes[mod] = {}
        for n, p in files.items():
            data = Path(p).read_bytes()
            (tmp / mod / n).write_bytes(data)
            objs[mod][n] = str(folder / mod / n)
            hashes[mod][n] = A.sha(data)
    status = json.dumps(r['status']).encode()
    (tmp / 'status.json').write_bytes(status)
    (tmp / 'baseline.json').write_text(json.dumps({'digest': d, 'rc': r['rc'], 'objects': objs, 'tools': r['tools'],
                                                   'pin_rev': pin_rev,
                                                   'witness': {'context': context, 'status': A.sha(status),
                                                               'objects': hashes, 'build_root': r.get('build_root')},
                                                   'log_tail': r['log'][-4000:]}))
    try:
        os.replace(tmp, folder)
    except OSError:                       # a concurrent reader built the same baseline
        shutil.rmtree(tmp, ignore_errors=True)


def seed(r, inputs, pin_rev=None):
    """After publication: store the gate's clean build of the published tree R as the baseline for INPUTS (the
    canonical inputs it was built from), so rankings and searches see current emitted bodies without a rebuild.
    Read-back still checks it against the accepted ledger (_baseline_locked)."""
    if r['rc']:
        raise ValueError('Only a clean build can seed the baseline cache')
    d = baseline_digest(inputs, pin_rev)
    folder = BASELINES / d
    with A.exclusive(A.AGENT / 'locks' / ('baseline-' + d + '.lock')):
        if not (folder / 'baseline.json').exists():
            _store(folder, d, r, pin_rev, baseline_context(inputs, pin_rev))
    return d


def result_row(status, module, obj, sym):
    for r in status.get(module, {}).get('results', []):
        if r['obj'] == obj and A.ledgercheck.stable_symbol(module,obj,r['func']) == A.ledgercheck.stable_symbol(module,obj,sym):
            return r
    return None


def module_counts(status, module, obj=None):
    c = collections.Counter()
    for r in status.get(module, {}).get('results', []):
        if obj is None or r['obj'] == obj:
            c[r['status']] += 1
    return dict(c)


# ------------------------------------------------------------------------------------------------
# analysis files

_CACHE = {}


def _load(rel):
    if rel not in _CACHE:
        p = A.ROOT / rel
        try:
            _CACHE[rel] = json.loads(p.read_text(encoding='utf-8'))
        except (OSError, ValueError):
            _CACHE[rel] = None
    return _CACHE[rel]


def atlas_row(module, rva):
    a = _load('analysis/atlas.json')
    if not a or rva is None:
        return None
    key = ('_atlas_idx',)
    if key not in _CACHE:
        _CACHE[key] = {(f['module'], int(f['rva'], 16)): f for f in a['functions']}
    f = _CACHE[key].get((module, rva))
    if not f:
        return None
    keep = ['class', 'status', 'name', 'name_evidence', 'name_confidence', 'name_is_original_symbol', 'tu',
            'tu_confidence', 'subsystem', 'role', 'ancestry_depth', 'primary_seed', 'debug_sibling',
            'source_descendant', 'jupiter_name', 'layout_known', 'size', 'reconstruction']
    out = {k: f.get(k) for k in keep if f.get(k) not in (None, [], False)}
    sib = f.get('sibling_symbol')
    if sib:
        out['shogo_sibling'] = {k: sib.get(k) for k in ('source', 'sibling_module', 'name', 'demangled', 'confidence',
                                                        'method', 'sibling_addr', 'sibling_size')}
    return out


def leverage_row(module, rva):
    l = _load('analysis/leverage.json')
    if not l or rva is None:
        return None
    for f in l['functions']:
        if f['module'] == module and int(f['rva'], 16) == rva:
            return {k: f.get(k) for k in ('route', 'dual', 'cluster', 'seed', 'name', 'tu')}
    return None


def seed_rows(module, rva):
    """Best pairing per seed from analysis/seedsweep/<seed>__<module>.json."""
    out = []
    if rva is None:
        return out
    for p in sorted(glob.glob(str(A.ROOT / 'analysis' / 'seedsweep' / ('*__%s.json' % module)))):
        try:
            s = json.load(open(p))
        except ValueError:
            continue
        f = s.get('functions', {}).get(hex(rva))
        if f:
            out.append({'seed': s.get('seed'), 'seed_unit': f.get('seed_unit'), 'seed_func': f.get('seed_func'),
                        'pairing': f.get('pairing'), 'class': f.get('class'), 'flags': f.get('flags'),
                        'ratio_events': f.get('ratio_events')})
    order = ['STRICT_EXACT_CANDIDATE', 'NEAR_CODEGEN_ONLY', 'NEAR_LAYOUT_DELTA', 'NEAR_INLINE_OUTLINE', 'NEAR_LOCAL_DELTA',
             'STRUCTURALLY_RELATED', 'MAJOR_SOURCE_DELTA', 'NO_USEFUL_CORRESPONDENCE']
    out.sort(key=lambda r: (order.index(r['class']) if r['class'] in order else 99, -(r.get('ratio_events') or 0)))
    return out


def seed_object(seed, module, unit, func):
    """Best-effort path of the seed-sweep object holding FUNC (build/seedsweep/<seed...>/obj)."""
    import coff
    legacy = unit.endswith('@legacy_headers')
    unit = unit.split('@', 1)[0]
    stem = os.path.splitext(os.path.basename(unit))[0].lower()
    variant = {'Client.exe': 'client', 'Server.dll': 'server'}.get(module, '')
    cands = []
    for p in glob.glob(str(A.ROOT / 'build' / 'seedsweep' / '*' / 'obj' / '*.obj')):
        d = os.path.basename(os.path.dirname(os.path.dirname(p))).lower()
        n = os.path.basename(p)[:-4].lower()
        if not (n == stem or n.endswith('__' + stem)):
            continue
        if not d.startswith(seed.split('_')[0]):
            continue
        score = (d.startswith(seed), variant in d if variant else True, d.endswith('_lh') == legacy)
        cands.append((score, p))
    for score, p in sorted(cands, reverse=True):
        try:
            o = coff.CoffObj(open(p, 'rb').read())
        except Exception:
            continue
        if any(s['name'] == func for s in o.symbols):
            return p
    return None


# ------------------------------------------------------------------------------------------------
# call graph of an oracle image (direct calls inside inventory function extents)

def callgraph(module, image):
    inventory = A.ROOT / 'analysis/engine_functions.json'
    ident = A.digest([A.image_identity(image), A.sha(inventory.read_bytes()) if inventory.exists() else None,
                      A.sha(Path(__file__).read_bytes())])[:16]
    path = A.AGENT / ('callgraph_%s_%s.json' % (module, ident))
    if path.exists():
        return json.loads(path.read_text())
    from capstone import Cs, CS_ARCH_X86, CS_MODE_32
    import pefile
    inv = _load('analysis/engine_functions.json') or {'functions': []}
    funcs = sorted((int(f['rva'], 16), f['size']) for f in inv['functions'] if f['module'] == module)
    pe = pefile.PE(str(image), fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    callees = {}
    for rva, size in funcs:
        try:
            code = pe.get_data(rva, size)
        except Exception:
            continue
        out = []
        for insn in md.disasm(code, base + rva):
            if insn.mnemonic == 'call' and insn.op_str.startswith('0x'):
                out.append(int(insn.op_str, 16) - base)
            elif insn.mnemonic == 'jmp' and insn.op_str.startswith('0x'):
                t = int(insn.op_str, 16) - base
                if not (rva <= t < rva + size):
                    out.append(t)                 # tail call
        if out:
            callees[hex(rva)] = sorted(set(out))
    callers = collections.defaultdict(list)
    for f, ts in callees.items():
        for t in ts:
            callers[hex(t)].append(f)
    g = {'callees': {k: [hex(x) for x in v] for k, v in callees.items()}, 'callers': dict(callers)}
    A.atomic_bytes(path, json.dumps(g).encode())
    return g


def describe(module, rva_hex):
    r = atlas_row(module, int(rva_hex, 16)) or {}
    return {'rva': rva_hex, 'name': r.get('name'), 'status': r.get('status'), 'class': r.get('class')}


# ------------------------------------------------------------------------------------------------
# experiment history (content-addressed, per function)

def history(sym, obj=None):
    import knowledge as K
    return K.history(sym, obj)


def negative_history(sym, short_name=None, max_lines=40, **kwargs):
    import knowledge as K
    fn = A.resolve(sym)
    k = K.record(fn)
    lines = ['Active knowledge: ' + k['id']]
    for name, family in list(k.get('families', {}).items())[:8]:
        lines.append('%s: %s; %s' % (name, family['verdict'], family.get('conclusion', family.get('falsifier', ''))))
    lines.extend(k.get('insights', [])[-4:])
    lines.extend(k.get('shared_insights', []))
    return lines[:max_lines]


def put(kind, data, suffix):
    key = A.sha(data)
    path = A.EXPERIMENTS / kind / (key + suffix)
    if path.exists() and path.read_bytes() != data:
        raise RuntimeError('Content-address collision: %s' % path)
    if not path.exists():
        A.atomic_bytes(path, data)
    return key
