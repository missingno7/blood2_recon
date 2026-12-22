"""Compact strict ledger, per-function migration checks and gate regression checks.

python scripts/ledgercheck.py --baseline build/refactor_baseline
Full successful builds update their suite's ledger rows; partial/ranking builds never do.
"""
import argparse, contextlib, json, re
from functools import lru_cache
from pathlib import Path
import suites

STRICT = ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')
RANK = {'EXACT_MATCH': 2, 'FUNCTION_MATCH_STRICT': 1}

@lru_cache(maxsize=None)
def generated_patterns():
    out = {}
    for suite in suites.SUITES:
        for t in suites.manifest(suite)['translation_units']:
            for m,fns in t.get('functions', {}).items():
                for n in fns:
                    if n.startswith('re:'): out.setdefault((m,suites.object_name(t)),set()).add(n)
    return out

def stable_symbol(module, obj, symbol):
    # Intel's initializer/destructor names have compiler-generated hashes. The manifest
    # already resolves these by a unique regex; use that declared identity, without
    # changing verification, bytes, RVAs, or accepting an unmatched generated symbol.
    # A reviewed delta move of a class pattern declares it for the receiving object as well.
    moved = {new[2] for new, _, _ in _SCOPED_MOVES.values() if new[:2] == (module, obj) and new[2].startswith('re:')}
    names = [n for n in moved.union(generated_patterns().get((module,obj),())) if re.match(n[3:],symbol)]
    if len(names) == 1: return names[0]
    return symbol

def rows(status):
    out = {}
    for m,s in status.items():
        for r in s.get('results', []):
            key=(m,r['obj'],stable_symbol(m,r['obj'],r['func']))
            if key in out: raise RuntimeError('Ambiguous function identity: %r' % (key,))
            out[key]=r
    return out

def canonical_status(status):
    """Compare full details modulo only uniquely declared compiler-generated symbol names.
    Addresses, relocation-check results, conflict sets and every other field are preserved.
    """
    out = {}
    for module, detail in status.items():
        replacements = {}
        for r in detail.get('results', []):
            alias = stable_symbol(module,r['obj'],r['func'])
            if alias == r['func']: continue
            for old,new in [(r['func'],alias),(r['obj']+'!'+r['func'],r['obj']+'!'+alias)]:
                if old in replacements and replacements[old] != new:
                    raise RuntimeError('Ambiguous generated status identity: '+old)
                replacements[old]=new
        def walk(value):
            if isinstance(value,str): return replacements.get(value,value)
            if isinstance(value,list): return [walk(v) for v in value]
            if isinstance(value,dict):
                d={walk(k):walk(v) for k,v in value.items()}
                if len(d)!=len(value): raise RuntimeError('Generated-name normalization collision')
                return d
            return value
        out[module]=walk(detail)
    return out

MIGRATIONS = Path(__file__).resolve().parent.parent / 'recon' / 'ledger_identity_migrations.tsv'
MIGRATION_COLUMNS = ['image', 'old_object', 'old_symbol', 'new_object', 'new_symbol', 'rva', 'size', 'evidence']
_SCOPED_MOVES, _SCOPED_KEPT = {}, {}


def identity_migrations(path=MIGRATIONS):
    """Reviewed strict-row identity corrections (name or owning object): the recorded rows plus the moves of a
    reviewed manifest delta while its search/gate runs (reviewed_moves). A migration only renames the key under
    which an existing strict claim is checked: the old row must carry exactly the recorded RVA and size, and the
    new identity must be strict again in the same build at that RVA and size (compare() below)."""
    recorded = recorded_migrations(path)
    return {**recorded, **_SCOPED_MOVES} if _SCOPED_MOVES else recorded


@contextlib.contextmanager
def reviewed_moves(moves, kept=None):
    """Scope a reviewed manifest delta's identity moves (agentlib.delta_moves: accepted rows of the functions it moves
    to another object or renames) to one search or gate run, as migrations under exactly the rule above, and its KEPT
    moves (agentlib.delta_kept: NOT_LINKED/IGNORED rows of the same functions) for kept_key(). A move of an identity
    that already has a different recorded or scoped move is refused. Nothing is written."""
    global _SCOPED_MOVES, _SCOPED_KEPT
    known = {**recorded_migrations(), **_SCOPED_MOVES}
    clash = sorted(k for k, v in moves.items() if known.get(k, v) != v)
    clash += sorted(k for k, v in (kept or {}).items() if _SCOPED_KEPT.get(k, v) != v)
    if clash:
        raise RuntimeError('Identity moves collide with existing migrations: %r' % (clash[:4],))
    prior = _SCOPED_MOVES, _SCOPED_KEPT
    _SCOPED_MOVES, _SCOPED_KEPT = {**prior[0], **moves}, {**prior[1], **(kept or {})}
    try:
        yield
    finally:
        _SCOPED_MOVES, _SCOPED_KEPT = prior


def kept_key(key, row, current):
    """The identity under which a protected non-strict row (NOT_LINKED / IGNORED) of the baseline is checked: KEY, or
    the identity a scoped delta move gave it, only when KEY is gone from CURRENT and both the baseline row and the
    moved row carry exactly the recorded status, RVA and size. Anything else keeps KEY, so callers refuse."""
    move = _SCOPED_KEPT.get(key)
    if not move or key in current:
        return key
    new, status, rva, size = move
    fact = lambda r: (r.get('status'), r.get('rva'), r.get('size'))
    return new if fact(row) == (status, rva, size) == fact(current.get(new, {})) else key


@lru_cache(maxsize=None)
def recorded_migrations(path=MIGRATIONS):
    """The reviewed rows of recon/ledger_identity_migrations.tsv."""
    out = {}
    if not Path(path).exists():
        return out
    lines = Path(path).read_text(encoding='utf-8').splitlines()
    if not lines or lines[0].split('\t') != MIGRATION_COLUMNS:
        raise RuntimeError('Invalid identity migration header: ' + str(path))
    for line in lines[1:]:
        if not line.strip():
            continue
        r = line.split('\t')
        if len(r) != len(MIGRATION_COLUMNS) or not re.fullmatch(r'0x[0-9a-f]+', r[5]) or not r[7].strip():
            raise RuntimeError('Invalid identity migration row: ' + line)
        old = (r[0], r[1], r[2])
        if old in out:
            raise RuntimeError('Duplicate identity migration: %r' % (old,))
        out[old] = ((r[0], r[3], r[4]), r[5], int(r[6]))
    return out


def identity_target(key, row):
    """Return a reviewed replacement only for the recorded accepted extent."""
    move = identity_migrations().get(key)
    if move and row.get('status') in STRICT and (row.get('rva'), row.get('size')) == move[1:]:
        return move[0]
    return key


def proof_key(key, row, current):
    """Resolve a reviewed correction only after the replacement is proven again.

    A still-strict old identity is checked directly. Missing, weaker or moved
    replacement proofs leave the old key unresolved, so callers refuse them.
    """
    if current.get(key, {}).get('status') in STRICT:
        return key
    new = identity_target(key, row)
    candidate = current.get(new, {})
    if (new != key and RANK.get(candidate.get('status'), 0) >= RANK[row['status']] and
            (candidate.get('rva'), candidate.get('size')) == (row.get('rva'), row.get('size'))):
        return new
    return key


def compare(before, after, exact=False):
    a, b = rows(before), rows(after)
    bad = []
    moves = {} if exact else identity_migrations()
    for key, r in a.items():
        c = b.get(key, {})
        # A reviewed migration also covers an old identity that is still emitted but no longer
        # strict (e.g. a COMDAT copy now IGNORED because another object's copy is the kept one);
        # the new identity must still be strict at the same RVA/size. Only a strict old row carries a
        # claim to move: a non-strict baseline row (e.g. an unlocated duplicate copy, rva None) has none.
        if key in moves and r.get('status') in STRICT and (not c or c.get('status') not in STRICT):
            new, rva, size = moves[key]
            if r.get('rva') != rva or r['size'] != size:
                bad.append('%s %s!%s: identity migration does not match the accepted row %s' % (*key, [r.get('rva'), r['size']]))
                continue
            c = b.get(new, {})
        if exact:
            fields = ('status', 'rva', 'size')
            mismatch = any(r.get(f) != c.get(f) for f in fields)
        else:
            mismatch = r['status'] in STRICT and (RANK.get(c.get('status'), 0) < RANK[r['status']] or
                       r.get('rva') != c.get('rva') or r['size'] != c.get('size'))
        if mismatch: bad.append('%s %s!%s: %s -> %s' % (*key, [r.get(f) for f in ('status','rva','size')], [c.get(f) for f in ('status','rva','size')]))
    if exact:
        bad += ['new row: %s %s!%s' % k for k in b.keys() - a.keys()]
    return bad

def compact(status, suite, root):
    man = suites.manifest(suite, root)
    owners = {suites.object_name(t): t['source'] for t in man['translation_units']}
    return {m: [[r['obj'], stable_symbol(m,r['obj'],r['func']), r.get('rva'), r['size'], r['status'], owners.get(r['obj'], 'ORIGINAL_BINARY_LIBRARY')]
                for r in sorted(s['results'], key=lambda r:(r['obj'],r['func'])) if r['status'] in STRICT]
            for m,s in status.items() if m in man['modules']}

def expand(ledger):
    return {m: {'results':[dict(obj=r[0],func=r[1],rva=r[2],size=r[3],status=r[4],tu=r[5]) for r in rr]}
            for m,rr in ledger.get('images',{}).items()}

def updated(ledger, status, suite, root):
    ledger = json.loads(json.dumps(ledger))
    ledger.setdefault('version',1)
    ledger.setdefault('columns',['object','symbol','rva','size','status','tu'])
    ledger.setdefault('images',{}).update(compact(status,suite,root))
    return ledger

STATE_COLUMNS = ('object', 'symbol', 'rva', 'size', 'status', 'tu')


def state_files(ledger):
    """Deterministic, one-function-per-line accepted claims; no derived counters."""
    out = {}
    for image, rr in sorted(ledger.get('images', {}).items()):
        if not image or any(x in image for x in '/\\\t\r\n'):
            raise ValueError('Unsafe image identity: ' + image)
        lines = ['\t'.join(STATE_COLUMNS)]
        for row in sorted(rr, key=lambda r: (r[0], r[1])):
            values = ['' if x is None else str(x) for x in row]
            if len(values) != 6 or any(any(c in x for c in '\t\r\n') for x in values):
                raise ValueError('Non-line-mergeable state row')
            if row[4] not in STRICT:
                raise ValueError('Accepted state may contain only strict claims')
            lines.append('\t'.join(values))
        out['recon/state/' + image + '.tsv'] = ('\n'.join(lines) + '\n').encode()
    return out


def load(root=suites.ROOT):
    """Fail closed on incomplete/corrupt state; the migration has no legacy fallback."""
    root = Path(root)
    if (root / 'build/agent/promotion.json').exists():
        raise RuntimeError('Pending publication journal; recover before reading state')
    images, snapshot = {}, {}
    expected = {m for s in suites.SUITES for m in suites.manifest(s, root)['modules']}
    for p in sorted((root / 'recon/state').glob('*.tsv')):
        image = p.stem
        if image not in expected:
            raise RuntimeError('Unknown accepted-state image: ' + image)
        raw = p.read_bytes(); snapshot[p] = raw
        lines = raw.decode('utf-8').splitlines()
        if not lines or lines[0].split('\t') != list(STATE_COLUMNS):
            raise RuntimeError('Invalid state header: ' + str(p))
        rr, seen = [], set()
        for line in lines[1:]:
            r = line.split('\t')
            if len(r) != 6 or r[4] not in STRICT or (r[0], r[1]) in seen:
                raise RuntimeError('Invalid/duplicate state row: ' + str(p))
            seen.add((r[0], r[1]))
            r[2] = r[2] or None
            if r[2] is None or not re.fullmatch(r'0x[0-9a-fA-F]+',r[2]):
                raise RuntimeError('Invalid strict function RVA: ' + str(p))
            r[3] = int(r[3])
            if r[3] < 0:
                raise RuntimeError('Negative function size: ' + str(p))
            rr.append(r)
        if rr != sorted(rr, key=lambda r: (r[0], r[1])):
            raise RuntimeError('Unsorted accepted state: ' + str(p))
        images[image] = rr
    if set(images) != expected:
        raise RuntimeError('Incomplete accepted state: missing ' + str(sorted(expected - set(images))))
    if (root/'build/agent/promotion.json').exists() or any(p.read_bytes()!=raw for p,raw in snapshot.items()):
        raise RuntimeError('Accepted state changed while reading; retry after publication/recovery')
    return {'version': 1, 'columns': list(STATE_COLUMNS), 'images': images}


def write_build(root, suite, status):
    # Direct full builds use the same lock/journal protocol as promotion. Scratch roots
    # have private locks; workers never publish to the main checkout through this path.
    import sys
    sys.path.insert(0, str(Path(__file__).parent / 'agent'))
    import agentlib as A, transaction as T
    root = Path(root)
    with A.exclusive(root / 'build/agent/promotion.lock'):
        ledger = load(root)
        _write_build(root, suite, status, ledger, T)


def _write_build(root, suite, status, ledger, transaction):
    # A build must not silently erase an existing strict claim.
    subset = {m:s for m,s in expand(ledger).items() if m in status and m in suites.manifest(suite,root)['modules']}
    bad = compare(subset,status)
    if bad: raise RuntimeError('Ledger regression; ledger unchanged:\n'+'\n'.join(bad[:20]))
    data = updated(ledger,status,suite,root)
    changes = [(rel, (root/rel).read_bytes(), new) for rel,new in state_files(data).items()
               if (root/rel).read_bytes() != new]
    if changes:
        transaction.publish(changes, root=root, journal=root/'build/agent/promotion.json')
    status_report(root,apply=True)


def status_report(root=suites.ROOT, apply=False):
    """Quantitative status is derived only from accepted rows; narrative docs carry no counters."""
    root = Path(root)
    ledger = load(root)
    counts = {m:{'strict_functions':len(rr),'strict_bytes':sum(r[3] for r in rr),
                 'statuses':{s:sum(r[4]==s for r in rr) for s in STRICT}}
              for m,rr in sorted(ledger['images'].items())}
    if apply:
        lines = ['# Accepted strict state (generated)', '',
                 'Generated by `python scripts/agent/context.py status --apply` from `recon/state/*.tsv`.',
                 'Rows include emitted COMDAT/library copies; they are not a native coverage percentage.', '',
                 '| image | strict functions | strict bytes | EXACT_MATCH | FUNCTION_MATCH_STRICT |',
                 '|---|---:|---:|---:|---:|']
        lines += ['| %s | %d | %d | %d | %d |' % (m,c['strict_functions'],c['strict_bytes'],
                    c['statuses']['EXACT_MATCH'],c['statuses']['FUNCTION_MATCH_STRICT']) for m,c in counts.items()]
        table = root / 'recon/discarded_copies.tsv'
        if table.exists():
            strict = {(m, r[0], r[1]) for m, rr in ledger['images'].items() for r in rr}
            rows_ = [l.split('\t') for l in table.read_text(encoding='utf-8').splitlines() if l and not l.startswith('#')][1:]
            open_ = [r for r in rows_ if tuple(r[:3]) not in strict]
            lines += ['', '## Discarded copies that differ', '',
                      'Not counted above. The linker drops these duplicates of a function, and the copy that it keeps is exact.',
                      'See [CORRECTIONS.md](CORRECTIONS.md) and `recon/discarded_copies.tsv`.', '',
                      '| image | object | function | address of the kept copy | kept copy from |', '|---|---|---|---|---|']
            lines += ['| %s | %s | `%s` | %s | %s |' % (r[0], r[1], r[2], r[3], r[6]) for r in open_]
        (root/'docs').mkdir(exist_ok=True)
        (root/'docs/STRICT_STATUS.md').write_text('\n'.join(lines)+'\n',encoding='utf-8',newline='\n')
    return counts

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--baseline',type=Path,required=True)
    ap.add_argument('--root',type=Path,default=suites.ROOT)
    a=ap.parse_args(); failures=[]
    for suite in suites.SUITES:
        b=json.loads((a.baseline/(suite+'.json')).read_text())
        c=json.loads((a.root/'analysis'/f'{suite}_recon_status.json').read_text())
        bad=compare(b,c,exact=True); failures+=bad
        print('%s: %d per-function differences'% (suite,len(bad)))
        for m,s in c.items():
            rr=[r for r in s['results'] if r['status'] in STRICT]
            print('  %s: %d / %d B strict'%(m,len(rr),sum(r['size'] for r in rr)))
    for x in failures[:30]: print(x)
    raise SystemExit(bool(failures))

if __name__=='__main__': main()
