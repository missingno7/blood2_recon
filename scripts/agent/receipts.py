"""Bounded, lossless WARM JSON; full historical serializations are pinned COLD.

Shared facts are ordinary readable JSON, never compressed payloads or proof. References
are content addressed and verified on read. Only the explicit coordinator compaction
operation replaces an archived receipt; worker writes remain exclusive creates.
"""
import argparse, collections, copy, json, os
from pathlib import Path
import agentlib as A

BUDGET = 8192
REF = '__warm_fact__'
HEADER = '__warm_receipt__'


def fact_dir():
    return A.KNOWLEDGE / 'receipt-facts'


def fact_path(identity):
    if not isinstance(identity, str) or len(identity) != 64 or any(c not in '0123456789abcdef' for c in identity):
        raise ValueError('Invalid WARM fact identity')
    return fact_dir() / identity[:2] / (identity + '.json')


def _store(value):
    data = A.json_bytes({'kind': 'receipt-fact', 'value': value})
    if len(data) > BUDGET:
        raise ValueError('WARM fact exceeds budget')
    identity = A.sha(data)
    p = fact_path(identity)
    p.parent.mkdir(parents=True, exist_ok=True)
    try:
        with p.open('xb') as f:
            f.write(data)
            f.flush()
            os.fsync(f.fileno())
    except FileExistsError:
        if p.read_bytes() != data:
            raise ValueError('WARM fact collision/corruption: ' + str(p))
    return {REF: identity}


def repeated(values):
    """Pool repeated substantial fields, including repeated TU-wide hypotheses."""
    counts = collections.Counter()
    def visit(v):
        raw = A.json_bytes(v)
        if len(raw) >= 160:
            counts[A.sha(raw)] += 1
        if isinstance(v, dict):
            if REF in v or HEADER in v or '__warm_join__' in v:
                raise ValueError('Reserved WARM schema key in input')
            for child in v.values(): visit(child)
        elif isinstance(v, list):
            for child in v: visit(child)
    for v in values: visit(v)
    return {key for key, count in counts.items() if count > 1}


def _encode(v, shared, root=False):
    ident = A.sha(A.json_bytes(v))
    if isinstance(v, dict):
        out = {k: _encode(x, shared) for k, x in v.items()}
    elif isinstance(v, list):
        out = [_encode(x, shared) for x in v]
    else:
        out = v
    # Leave headroom for wrappers and the pinned archive metadata.
    limit = BUDGET - 1024 if root else BUDGET - 128
    if len(A.json_bytes(out)) > limit:
        if isinstance(out, (list, dict)):
            # Split containers on boundaries; no text, rounds or observations truncated.
            items = list(out.items()) if isinstance(out, dict) else out
            parts, chunk = [], []
            for item in items:
                trial = chunk + [item]
                if chunk and len(A.json_bytes(trial)) > 6000:
                    parts.append(_store(chunk)); chunk = []
                chunk.append(item)
            if chunk: parts.append(_store(chunk))
            out = {'__warm_join__': 'dict' if isinstance(out, dict) else 'list', 'parts': parts}
            # A large number of chunks is itself bounded recursively.
            if len(A.json_bytes(out)) > limit:
                out['parts'] = _encode(parts, set())
        elif isinstance(out, str):
            # JSON escapes an astral Unicode character to twelve ASCII bytes.
            out = {'__warm_join__': 'text', 'parts': [_store(out[i:i+400]) for i in range(0, len(out), 400)]}
            if len(A.json_bytes(out)) > limit: out['parts'] = _encode(out['parts'], set())
        else:
            raise ValueError('Unrepresentable WARM value')
        return _store(out)
    if not root and ident in shared:
        return _store(out)
    return out


def pack(value, cold=None, shared=None):
    shared = repeated([value]) if shared is None else shared
    out = _encode(value, shared, root=True)
    if isinstance(out, dict) and REF not in out:
        result = dict(out)
    else:
        result = {'payload': out}
    result[HEADER] = {'version': 1, 'decoded_sha256': A.digest(value),
                      'payload_only': not (isinstance(out, dict) and REF not in out)}
    if cold: result[HEADER]['cold'] = cold
    if len(A.json_bytes(result)) > BUDGET:
        result[HEADER]['payload_only'] = True
        result = {HEADER: result[HEADER], 'payload': _store(out)}
    if len(A.json_bytes(result)) > BUDGET: raise ValueError('WARM receipt exceeds budget')
    return result


def read(path, dependencies=None):
    value = A.read_json(path)
    if HEADER not in value: return value
    header = value.pop(HEADER)
    memo, active = {}, set()
    def expand(v):
        if isinstance(v, dict) and set(v) == {REF}:
            identity = v[REF]
            if identity in active: raise ValueError('Cyclic WARM facts')
            if identity not in memo:
                p = fact_path(identity)
                raw = p.read_bytes()
                if A.sha(raw) != identity: raise ValueError('Corrupt WARM fact: ' + str(p))
                if dependencies is not None: dependencies.add(str(p))
                active.add(identity)
                node = json.loads(raw)
                if node.get('kind') != 'receipt-fact': raise ValueError('Invalid WARM fact kind')
                memo[identity] = expand(node['value'])
                active.remove(identity)
            return copy.deepcopy(memo[identity])
        if isinstance(v, dict):
            out = {k: expand(x) for k, x in v.items()}
            if '__warm_join__' in out:
                parts = out['parts']
                if out['__warm_join__'] == 'text': return ''.join(parts)
                items = [item for part in parts for item in part]
                return dict(items) if out['__warm_join__'] == 'dict' else items
            return out
        if isinstance(v, list): return [expand(x) for x in v]
        return v
    out = expand(value['payload']) if header.get('payload_only') else expand(value)
    if A.digest(out) != header['decoded_sha256']: raise ValueError('WARM decoded identity mismatch: ' + str(path))
    return out


def facts(value, prefix=()):
    """Exact path/value facts, including empty containers and ordered hypothesis history.
    Deliberately broader than a hand-picked durable-field allowlist.
    """
    if isinstance(value, dict) and value:
        for key, child in value.items(): yield from facts(child, prefix + (key,))
    elif isinstance(value, list) and value:
        for n, child in enumerate(value): yield from facts(child, prefix + (n,))
    else:
        yield A.digest([prefix, value])


def compact(apply=False):
    import lifecycle as L
    originals, pins = {}, {}
    for p in sorted(A.RESULTS.glob('*.json')):
        raw = A.read_json(p)
        if HEADER in raw: continue
        originals[p] = raw
        pins[p] = L.archived(p)  # Exact Git blob required before ANY replacement.
        if A.sha(L.git('cat-file', 'blob', pins[p]['blob'])) != pins[p]['worktree_sha256']:
            raise ValueError('Original receipt is not byte-exact in Git: ' + str(p))
    if not apply:
        return {'apply': False, 'receipts': len(originals), 'bytes': sum(p.stat().st_size for p in originals), 'budget': BUDGET}
    shared = repeated(originals.values())
    report = {'kind': 'warm-compaction-check', 'budget': BUDGET, 'files': [], 'missing_facts': 0}
    with A.exclusive(A.AGENT/'consolidation.lock'):
        for p, old in originals.items():
            packed = pack(old, pins[p], shared)
            # Verify via a scratch path before replacing the archived original.
            temp = A.AGENT/'compaction-check.json'
            A.write_json(temp, packed)
            new = read(temp)
            before, after = set(facts(old)), set(facts(new))
            missing = before - after
            if missing or new != old: raise RuntimeError('Fact loss: ' + str(p))
            L.archived(p)  # Refuse a concurrent edit.
            A.write_json(p, packed)
            report['files'].append({'path': p.relative_to(A.ROOT).as_posix(), 'cold': pins[p],
                                    'facts': len(before), 'decoded_sha256': A.digest(old), 'missing': len(missing)})
        temp.unlink(missing_ok=True)
    # Report is also budgeted; its exact per-file facts/pins stay WARM.
    import knowledge as K
    result = K.write_receipt(report)
    return {'receipts': len(originals), 'facts': sum(x['facts'] for x in report['files']),
            'missing_facts': 0, 'report': str(result), 'budget': BUDGET}


def check():
    """Re-extract facts independently from each pinned historical blob."""
    import lifecycle as L
    count = total = 0
    for p in sorted(A.RESULTS.glob('*.json')):
        header = A.read_json(p).get(HEADER, {})
        if not header.get('cold'): continue
        pin = header['cold']
        blob = L.git('rev-parse', pin['git']).decode().strip()
        if blob != pin['blob']: raise ValueError('Pinned blob mismatch')
        raw = L.git('cat-file', 'blob', blob)
        if A.sha(raw) != pin['worktree_sha256']: raise ValueError('Pinned original byte identity mismatch')
        old = json.loads(raw.decode('utf-8-sig'))
        new = read(p)
        before, after = set(facts(old)), set(facts(new))
        if before != after or old != new: raise RuntimeError('Fact mismatch: ' + str(p))
        count += 1; total += len(before)
    return {'receipts': count, 'facts': total, 'missing_facts': 0}


def stage_list(patterns):
    """Coordinator commit helper: repo-relative paths of the uncommitted receipts matching PATTERNS (globs under
    recon/results) plus every uncommitted WARM fact file they reference, so a commit never carries a receipt
    without its facts. One path per line, for `git add --pathspec-from-file=FILE`."""
    import subprocess
    root = A.ROOT
    untracked = set(subprocess.run(['git', 'ls-files', '--others', '--exclude-standard', '--', 'recon/results',
                                    'recon/knowledge/receipt-facts'], cwd=root, capture_output=True, text=True,
                                   check=True).stdout.split())
    receipts = sorted({p.relative_to(root).as_posix() for pat in patterns for p in A.RESULTS.glob(pat)} & untracked)
    deps = set()
    for rel in receipts:
        d = set(); read(root / rel, d)
        deps |= {Path(x).resolve().relative_to(Path(root).resolve()).as_posix() for x in d}
    return receipts + sorted(deps & untracked)


def missing_facts():
    """Uncommitted WARM fact files that COMMITTED receipts reference (a fresh clone or worktree could not read
    those receipts). Same output format as stage_list."""
    import subprocess
    root = A.ROOT
    git = lambda *a: subprocess.run(['git', *a], cwd=root, capture_output=True, text=True, check=True).stdout.split()
    untracked = set(git('ls-files', '--others', '--exclude-standard', '--', 'recon/knowledge/receipt-facts'))
    deps = set()
    for rel in git('ls-files', '--', 'recon/results'):
        d = set(); read(root / rel, d)
        deps |= {Path(x).resolve().relative_to(Path(root).resolve()).as_posix() for x in d}
    return sorted(deps & untracked)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--apply', action='store_true')
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--read', type=Path, help='expand one WARM receipt without reading COLD')
    parser.add_argument('--missing-facts', action='store_true',
                        help='print uncommitted fact files that committed receipts reference')
    parser.add_argument('--stage', nargs='+', metavar='GLOB',
                        help='print uncommitted receipts matching GLOB (e.g. 20261017T*) and the fact files they need')
    args = parser.parse_args()
    if args.missing_facts:
        import sys
        sys.stdout.buffer.write(''.join(x + '\n' for x in missing_facts()).encode())
    elif args.stage:
        import sys
        sys.stdout.buffer.write(''.join(x + '\n' for x in stage_list(args.stage)).encode())   # LF on Windows too
    else:
        print(json.dumps(read(args.read) if args.read else check() if args.check else compact(args.apply), indent=1))
