"""Read-only evidence for the agent tools: fresh scratch baseline of the canonical tree (cached per
canonical-input digest), atlas / leverage / seed-sweep rows, call graph, experiment history."""
import collections, glob, json, os, re, shutil, sys, tempfile
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agentlib as A
import scratch as S
import progress as G

OBJCACHE = A.AGENT / 'objcache'
BASELINES = A.AGENT / 'baseline'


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
    d = A.digest([A.inputs_digest(inputs), pinned_identity(pin_rev) if pin_rev else None])
    folder = BASELINES / d
    meta = folder / 'baseline.json'
    if not meta.exists():
        if not build:
            return None
        with S.tree(label='baseline') as root:
            r = S.build(root, cache=OBJCACHE, pin_rev=pin_rev)
            if A.canonical_inputs(pin_rev) != inputs:
                raise InputsChanged('Canonical inputs changed while building the baseline; retry')
            tmp = Path(tempfile.mkdtemp(prefix='.b-', dir=BASELINES.mkdir(parents=True, exist_ok=True) or BASELINES))
            objs = {}
            for mod, files in r['objects'].items():
                (tmp / mod).mkdir()
                objs[mod] = {}
                for n, p in files.items():
                    shutil.copyfile(p, tmp / mod / n)
                    objs[mod][n] = str(folder / mod / n)
            (tmp / 'status.json').write_text(json.dumps(r['status']))
            (tmp / 'baseline.json').write_text(json.dumps({'digest': d, 'rc': r['rc'], 'objects': objs, 'tools': r['tools'],
                                                           'pin_rev': pin_rev,
                                                           'log_tail': r['log'][-4000:]}))
            try:
                os.replace(tmp, folder)
            except OSError:                       # a concurrent reader built the same baseline
                shutil.rmtree(tmp, ignore_errors=True)
    b = json.loads(meta.read_text())
    b['status'] = json.loads((folder / 'status.json').read_text())
    return b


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
    ident = A.image_identity(image)[:16]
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

def history_path(sym):
    return A.EXPERIMENTS / A.SUITE / (A.slug(sym) + '.jsonl')


def history(sym):
    p = history_path(sym)
    if not p.exists():
        return []
    return [json.loads(l) for l in p.read_text(encoding='utf-8').splitlines() if l.strip()]


def _history_files(root):
    exp = root / 'recon' / 'experiments'
    files = [p for p in exp.rglob('*') if p.is_file() and p.suffix.lower() in ('.jsonl', '.json')]
    log = root / 'recon' / 'engine' / 'LOG.md'
    if log.is_file():
        files.append(log)
    return sorted(set(files))


def _history_scan_index(root=None, cache_path=None):
    """Cached source text for history search; file contents are reused while mtime/size are stable."""
    root = Path(root or A.ROOT).resolve()
    cache_path = Path(cache_path) if cache_path else A.AGENT / 'history-scan-index.json'
    try:
        cached = json.loads(cache_path.read_text(encoding='utf-8'))
        old_files = cached.get('files', {})
    except (OSError, ValueError):
        old_files = {}
    files, changed = {}, 0
    for path in _history_files(root):
        rel = path.relative_to(root).as_posix()
        stat = path.stat()
        prior = old_files.get(rel, {})
        if prior.get('mtime_ns') == stat.st_mtime_ns and prior.get('size') == stat.st_size:
            lines = prior.get('lines', [])
        else:
            lines = path.read_text(encoding='utf-8-sig', errors='replace').splitlines()
            changed += 1
        files[rel] = {'mtime_ns': stat.st_mtime_ns, 'size': stat.st_size, 'lines': lines}
    if files != old_files:
        A.write_json(cache_path, {'version': 1, 'files': files})
    return files, changed


def _contains_term(value, terms):
    text = str(value).casefold()
    return any(re.search(r'(?<![a-z0-9_])%s(?![a-z0-9_])' % re.escape(term.casefold()), text)
               for term in terms if term)


def _direct_match(record, terms, short_name=None):
    if not isinstance(record, dict):
        return False
    for key in ('function', 'func', 'symbol', 'name', 'target', 'short_name'):
        value = record.get(key, '')
        if _contains_term(value, terms):
            return True
        if short_name and isinstance(value, str) and value.strip().casefold() == short_name.casefold():
            return True
    return False


def _matching_records(value, terms, short_name=None, path=''):
    """Yield the smallest structured records that identify the requested function."""
    if isinstance(value, dict):
        if _direct_match(value, terms, short_name):
            yield value
        else:
            for key, child in value.items():
                yield from _matching_records(child, terms, short_name, key)
    elif isinstance(value, list):
        for child in value:
            yield from _matching_records(child, terms, short_name, path)


def _record_shapes(record):
    out = []
    def walk(value, module=None):
        if isinstance(value, dict):
            if isinstance(value.get('differing_bytes'), int):
                first = value.get('first_difference')
                if not isinstance(first, int):
                    first = None
                out.append((module, value['differing_bytes'], first))
            for key, child in value.items():
                next_module = key if key in ('Server.dll', 'Client.exe', 'd3d.ren', 'soft.ren',
                                             'd3d.ren@sdk24.2a', 'soft.ren@sdk24.2a', 'ima.dll', 'softsnd.dll') else module
                walk(child, next_module)
        elif isinstance(value, list):
            for child in value:
                walk(child, module)
    walk(record)
    return out


def negative_history(sym, short_name=None, max_lines=40, root=None, cache_path=None):
    """Summarize relevant function records from JSON/JSONL journals and engine LOG.md."""
    root = Path(root or A.ROOT).resolve()
    undecorated = A.undecorate(sym, name_only=True)
    name_key = A.name_key(sym) or ''
    short = short_name or name_key.split('::')[-1] or undecorated.split('::')[-1].split('(')[0]
    full_terms = [sym]
    if '::' in undecorated:
        full_terms.append(undecorated)
    if '::' in name_key:
        full_terms.append(name_key)
    if short_name and '::' in short_name:
        full_terms.append(short_name)
    if not sym.startswith('?') and undecorated:
        full_terms.append(undecorated)
    terms = list(dict.fromkeys(x for x in full_terms if x))
    line_terms = terms + ([short] if len(short) >= 6 else [])
    index, refreshed = _history_scan_index(root, cache_path)
    families, conclusions, tested, references = {}, [], [], []
    best, records = {}, 0

    def add_unique(items, text, limit=32):
        text = ' '.join(str(text).split()).strip()
        if text and text not in items and len(items) < limit:
            items.append(text[:260])

    for rel, entry in index.items():
        lines = entry['lines']
        path = root / rel
        if path.name.lower() == 'log.md':
            for i, line in enumerate(lines):
                if _contains_term(line, line_terms):
                    add_unique(references, '%s:L%d %s' % (rel, i + 1, line))
            continue
        if path.suffix.lower() == '.jsonl':
            objects = []
            for i, line in enumerate(lines):
                if not line.strip():
                    continue
                try:
                    obj = json.loads(line)
                except ValueError:
                    obj = None
                if isinstance(obj, dict) and _direct_match(obj, terms, short):
                    objects.append((obj, i + 1))
                elif _contains_term(line, line_terms):
                    add_unique(references, '%s:L%d' % (rel, i + 1))
        else:
            try:
                objects = [(obj, None) for obj in _matching_records(json.loads('\n'.join(lines)), terms, short)]
            except ValueError:
                objects = []
                for i, line in enumerate(lines):
                    if _contains_term(line, line_terms):
                        add_unique(references, '%s:L%d %s' % (rel, i + 1, line))
        for record, line_no in objects:
            records += 1
            ref = '%s%s' % (rel, (':L%d' % line_no) if line_no else '')
            family = next((record.get(k) for k in ('family', 'hypothesis_family', 'hypothesis', 'approach', 'strategy')
                           if isinstance(record.get(k), str) and record.get(k).strip()), None)
            if family:
                summary = families.setdefault(family, {'count': 0, 'refs': [], 'best': {}})
                summary['count'] += 1
                if len(summary['refs']) < 3 and ref not in summary['refs']:
                    summary['refs'].append(ref)
            prediction, falsifier = record.get('prediction'), record.get('falsifier')
            if prediction or falsifier:
                add_unique(tested, 'prediction: %s; falsifier: %s [%s]' %
                           (prediction or 'unspecified', falsifier or 'unspecified', ref), limit=12)
            for module, distance, first in _record_shapes(record):
                if not module:
                    module = record.get('module') or record.get('image') or 'target'
                old = best.get(module)
                candidate = (distance, first if first is not None else -1, ref)
                if (old is None or distance < old[0] or
                        (distance == old[0] and candidate[1] > old[1]) or
                        (candidate[:2] == old[:2] and ref < old[2])):
                    best[module] = candidate
                if family:
                    family_best = families[family]['best'].get(module)
                    if (family_best is None or distance < family_best[0] or
                            (distance == family_best[0] and candidate[1] > family_best[1])):
                        families[family]['best'][module] = candidate
            for key in ('conclusion', 'conclusions', 'finding', 'diagnosis', 'interpretation', 'summary', 'result_note'):
                value = record.get(key)
                values = value if isinstance(value, list) else [value]
                for item in values:
                    if isinstance(item, str) and item.strip():
                        add_unique(conclusions, '%s [%s]' % (item, ref))
            for key in ('insight', 'error', 'reason'):
                value = record.get(key)
                if isinstance(value, str) and value.strip():
                    add_unique(conclusions, '%s [%s]' % (value, ref))
            add_unique(references, ref)

    lines = ['Scanned %d files (%d reread; %d structured records matched).' % (len(index), refreshed, records)]
    if families:
        lines.append('Hypothesis families and best outcomes:')
        for name, summary in list(families.items())[:8]:
            shapes = '; '.join('%s %d bytes / first %s' %
                               (mod, item[0], ('+%d' % item[1]) if item[1] >= 0 else 'unknown')
                               for mod, item in sorted(summary['best'].items()))
            refs = ', '.join(summary['refs'])
            lines.append('- %s (%d records%s) [%s]' %
                         (name, summary['count'], ('; ' + shapes) if shapes else '', refs))
    if best:
        lines.append('Best observed: ' + '; '.join('%s %d bytes, first %s [%s]' %
                         (mod, item[0], ('+%d' % item[1]) if item[1] >= 0 else 'unknown', item[2])
                         for mod, item in sorted(best.items())))
    if conclusions:
        lines.append('Stated conclusions:')
        lines.extend('- ' + item for item in conclusions[:8])
    else:
        lines.append('Stated conclusions: none recorded.')
    if tested:
        lines.append('Recorded predictions/falsifiers:')
        lines.extend('- ' + item for item in tested[:4])
    if references:
        lines.append('References:')
        lines.extend('- ' + item for item in references[:8])
    return lines[:max(1, max_lines)]


def put(kind, data, suffix):
    key = A.sha(data)
    path = A.EXPERIMENTS / kind / (key + suffix)
    if path.exists() and path.read_bytes() != data:
        raise RuntimeError('Content-address collision: %s' % path)
    if not path.exists():
        A.atomic_bytes(path, data)
    return key
