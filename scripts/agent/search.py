"""Isolated scratch experiments on one engine function, with content-addressed per-function history.

Usage:
  python scripts/agent/search.py FUNC CAND [CAND ...] [--patch] [--tu TU] [--meta round.json]
                                 [--insight TEXT] [--rva MODULE=0xRVA ...] [--keep] [--pin-rev REV]

CAND: a file holding ONE braced function body (no signature; overlaid on FUNC's definition in the owning
TU text or a private header), or with --patch a compact JSON replacement patch for the owning TU:
  {"tu": "managers:S_Net.cpp",
   "edits": [{"file": "build/seeded/managers/S_Net.cpp", "base_sha256": "<sha of current text>",
              "old": "exact text, occurring once", "new": "replacement"}]}
'file' is the scratch-relative text path printed by context.py (tu_text / private_files); only the TU's
own text and headers included by no other TU may be edited. A directory CAND expands to its *.cpp
(bodies) or *.json (patches).

Every variant: a private scratch tree (recon/engine copy, seeded units materialized from recon/seeded,
include dirs), the candidate applied there, build_engine.py run for each module the TU belongs to (only
the owning TU recompiles; other objects come from the content-keyed object cache) and full-module
engverify verification. Reported per module: strict status of FUNC, differing bytes / first difference /
islands against the expected RVA, deltaclass class, peer gains/losses (module-wide strict set vs the
canonical baseline). Canonical files are never written; the search refuses if canonical inputs change
while it runs. One lock per function; other functions can be searched concurrently.

--meta JSON: {"round", "parent", "family", "description", "prediction", "falsifier"} for the round.
--insight: new reasoning evidence even when outputs repeat (marks the round productive).
--rva MODULE=0xRVA: add/override FUNC's expected RVA in the scratch manifest (promote.py --rva publishes it).
History: experiments/functions/<slug>.jsonl (+ bodies/, patches/, environments/), git-ignored.
"""
import argparse, json, os, sys
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agentlib as A
import scratch as S
import evidence as E


def parse_rvas(items, fn):
    out = {}
    for it in items or []:
        mod, _, rv = it.partition('=')
        if mod not in fn['modules']:
            raise ValueError('--rva module %s: the TU is not compiled into it' % mod)
        out[mod] = int(rv, 16)
    return out


def with_rvas(man, tu, sym, rvas):
    """Manifest copy with FUNC's expected RVAs added/overridden for the given modules."""
    man = json.loads(json.dumps(man))
    t = next(x for x in man['translation_units'] if A.tu_key(x) == A.tu_key(tu))
    for mod, rva in rvas.items():
        t.setdefault('functions', {}).setdefault(mod, {})[sym] = '0x%x' % rva
    return man, t


def candidate_tree(root, man, tu, sym, path, patch):
    """Apply a candidate to populated scratch ROOT; returns ({relpath: new bytes}, candidate bytes, kind)."""
    if patch:
        p = A.load_patch(path)
        files = A.apply_patch(root, man, tu, p)
        data, kind = Path(path).read_bytes(), 'tu_patch'
    else:
        body = A.fragment(path)
        files = A.overlay_body(root, man, tu, sym, body)
        data, kind = body.encode('latin-1'), 'body'
    files = {rel: b for rel, b in files.items() if (Path(root) / rel).read_bytes() != b}   # no-op edits dropped
    for rel, b in files.items():
        (Path(root) / rel).write_bytes(b)
    return files, data, kind


def respond(build, base, fn, man, sym, scratch_man):
    """Per-module response of FUNC in a scratch build."""
    tu = fn['tu']
    out = {}
    for mod in fn['modules']:
        exp = next(x for x in scratch_man['translation_units'] if A.tu_key(x) == A.tu_key(tu)).get('functions', {}).get(mod, {}).get(sym)
        row = E.result_row(build['status'], mod, fn['obj'], sym)
        brow = E.result_row(base['status'], mod, fn['obj'], sym)
        rva = int(exp, 16) if exp else (int(row['rva'], 16) if row and row.get('rva') else None)
        m = {'status': row['status'] if row else 'MISSING', 'baseline_status': brow['status'] if brow else 'MISSING',
             'expected_rva': exp, 'problems': (row or {}).get('problems', [])[:6]}
        objpath = build['objects'].get(mod, {}).get(fn['obj'])
        if objpath and rva is not None:
            m.update(S.compare(mod, str(A.ROOT / man['modules'][mod]['image']), objpath, sym, rva))
        gains, losses = S.peer_delta(base['status'], build['status'], mod)
        me = '%s!%s' % (fn['obj'], sym)
        m['peer_gains'] = [g for g in gains if g != me]
        m['peer_losses'] = [l for l in losses if l != me]
        m['tu_strict'] = '%d -> %d' % (len({k for k in S.strict_set(base['status'], mod) if k[0] == fn['obj']}),
                                       len({k for k in S.strict_set(build['status'], mod) if k[0] == fn['obj']}))
        m['strict'] = m['status'] in A.STRICT
        out[mod] = m
    return out


def pareto(records):
    valid = [r for r in records if r.get('modules')]

    def costs(r):
        ms = r['modules'].values()
        return (sum(not m['strict'] for m in ms), sum(len(m['peer_losses']) for m in ms),
                sum(m.get('differing_bytes') or 0 for m in ms),
                sum(abs((m.get('candidate_size') or 0) - (m.get('original_size') or m.get('candidate_size') or 0)) for m in ms),
                sum(m.get('mismatch_island_count') or 0 for m in ms))
    return [r['variant'] for r in valid
            if not any(all(x <= y for x, y in zip(costs(q), costs(r))) and costs(q) != costs(r) for q in valid)]


def search(func, paths, patch=False, tu_hint=None, meta=None, insight=None, rvas=None, keep=False, pin_rev=None,
           quiet=False):
    A.ensure_consistent()
    man = A.manifest()
    fn = A.resolve(func, None, tu_hint, man)
    sym, tu = fn['symbol'], fn['tu']
    rv = parse_rvas(rvas, fn)
    scratch_man, _ = with_rvas(man, tu, sym, rv)
    inputs = A.canonical_inputs(pin_rev)
    base = E.baseline(inputs, pin_rev=pin_rev)
    meta = meta or {}
    prior = E.history(sym)
    round_id = meta.get('round', max([r.get('round', 0) for r in prior] + [0]) + 1)
    if not isinstance(round_id, int) or round_id < 1:
        raise ValueError('Round must be a positive integer')
    environment = {'function': sym, 'tu': A.tu_key(tu), 'tu_entry': A.digest(tu), 'canonical_inputs': A.inputs_digest(inputs),
                   'baseline': base['digest'], 'tools': base.get('tools'), 'pin_rev': pin_rev, 'rvas': {k: hex(v) for k, v in rv.items()},
                   'search_tools': {n: A.sha((A.SCRIPTS / 'agent' / n).read_bytes()) for n in ('search.py', 'scratch.py', 'agentlib.py')}}
    env_id = E.put('environments', A.json_bytes(environment), '.json')
    observed = {r.get('effective_output_id') for r in prior} - {None}
    records = []
    log = E.history_path(sym)
    with A.exclusive(A.AGENT / 'locks' / ('search-%s.lock' % A.slug(sym))):
        if E.history(sym) != prior:
            raise RuntimeError('History changed; retry the round')
        for path in paths:
            record = {'function': sym, 'tu': A.tu_key(tu), 'round': round_id, 'variant': Path(path).stem,
                      'parent': meta.get('parent'), 'family': meta.get('family', 'unspecified'),
                      'description': meta.get('description', Path(path).name), 'prediction': meta.get('prediction'),
                      'falsifier': meta.get('falsifier'), 'environment': env_id}
            try:
                with S.tree(man=scratch_man, keep=keep, label='search') as root:
                    files, data, kind = candidate_tree(root, man, tu, sym, path, patch)
                    record['candidate_kind'] = kind
                    record['candidate_sha256'] = E.put('patches' if patch else 'bodies', data, '.json' if patch else '.cpp')
                    record['files'] = sorted(files)
                    b = S.build(root, modules=list(fn['modules']), cache=E.OBJCACHE, pin_rev=pin_rev)
                    if keep:
                        record['scratch'] = str(root)
                    if not all(b['objects'].get(m, {}).get(fn['obj']) for m in fn['modules']):
                        record.update(outcome='compile_error', compiler_error=b['log'][-2500:])
                    else:
                        record['modules'] = respond(b, base, fn, man, sym, scratch_man)
                        ids = [m.get('effective_output_id') for m in record['modules'].values()]
                        record['effective_output_id'] = A.digest(ids)
                        record['outcome'] = 'observed'
                        record['build'] = {'rc': b['rc'], 'seconds': b['seconds'], 'cache': b['cache']}
                        record['new_effective_output'] = record['effective_output_id'] not in observed
                        observed.add(record['effective_output_id'])
            except ValueError as e:                 # candidate does not apply (span, patch base, private rule)
                record.update(outcome='rejected', error=str(e)[:1000])
            changed = A.changed_inputs(inputs, A.canonical_inputs(pin_rev))
            if changed:
                raise RuntimeError('Canonical inputs changed during scratch search: %s' % changed[:8])
            records.append(record)
            if not quiet:
                parts = [record['variant'], record['outcome']]
                for mod, m in (record.get('modules') or {}).items():
                    parts.append('%s:%s diff=%s first=%s losses=%d gains=%d' % (
                        mod, m['status'], m.get('differing_bytes'), m.get('first_difference'), len(m['peer_losses']),
                        len(m['peer_gains'])))
                if record.get('error'):
                    parts.append(record['error'][:200])
                print('  '.join(str(p) for p in parts), flush=True)
        productive = bool(insight) or any(
            r.get('new_effective_output') or any(m['peer_gains'] or (m['strict'] and m['baseline_status'] not in A.STRICT)
                                                 for m in (r.get('modules') or {}).values()) for r in records)
        # stagnation: consecutive earlier reasoning rounds without a new output (guidance, never a quota)
        last = {}
        for r in prior:
            last[r['round']] = r.get('productive_round', False)
        stagnant = 0
        for _, v in sorted(last.items(), reverse=True):
            if v:
                break
            stagnant += 1
        stagnant = 0 if productive else stagnant + 1
        for r in records:
            r.update(productive_round=productive, insight=insight, stagnant_rounds=stagnant)
        previous = log.read_bytes() if log.exists() else b''
        A.atomic_bytes(log, previous + b''.join((json.dumps(r, separators=(',', ':')) + '\n').encode() for r in records))
    result = {'function': sym, 'round': round_id, 'variants': len(records),
              'effective_groups': len({r.get('effective_output_id') for r in records if r.get('effective_output_id')}),
              'pareto_variants': pareto(records), 'productive': productive, 'stagnant_rounds': stagnant,
              'strict_in_all_modules': [r['variant'] for r in records if r.get('modules') and all(m['strict'] for m in r['modules'].values())],
              'guidance': 'Demonstrated stagnation: consider a new hypothesis family or meta-analysis (no enforced stop).'
              if stagnant >= 10 else 'Continue while experiments yield useful information.'}
    if not quiet:
        print(json.dumps(result, indent=1))
    return records, result


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('function')
    ap.add_argument('candidates', nargs='+', type=Path)
    ap.add_argument('--patch', action='store_true')
    ap.add_argument('--tu')
    ap.add_argument('--meta', type=Path)
    ap.add_argument('--insight')
    ap.add_argument('--rva', action='append')
    ap.add_argument('--keep', action='store_true', help='keep the scratch trees (paths in the history record)')
    ap.add_argument('--pin-rev', help='use build_engine.py/engverify.py as committed at this git revision')
    a = ap.parse_args(argv)
    paths = []
    for p in a.candidates:
        paths.extend(sorted(p.glob('*.json' if a.patch else '*.cpp')) if p.is_dir() else [p])
    if not paths:
        ap.error('No candidates found')
    search(a.function, paths, a.patch, a.tu, A.read_json(a.meta) if a.meta else None, a.insight, a.rva, a.keep, a.pin_rev)


if __name__ == '__main__':
    main(sys.argv[1:])
