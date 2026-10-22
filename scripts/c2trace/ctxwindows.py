"""OURS: declaration-context windows of every function of one captured TU (diagnostic only).

  python -B scripts/c2trace/ctxwindows.py NAME [--module M] [--function SUBSTR] [--radius 512] [--json OUT]
  python -B scripts/c2trace/ctxwindows.py NAME --plan EVENT:a-first|b-first [--at-id P | --at-function F] [--json OUT]

Model (vc5.json VC5-RA-06, CTX-10, DIA-03; idea from blupi_recon tools/c2trace/ctxwindows.py): a genuine source
change of cost N front-end ids inserted before front-end id P shifts every front-end symbol id >= P by N and every
back-end (c2-generated) id by N, because the back-end counter continues from the front-end total. Each recorded
key comparison (`c2trace.py keys NAME FUNC` writes cap/NAME/keys.json) is re-evaluated with counter.recipe/evaluate.

* survey: per function, the shift range around 0 that keeps every one of its decisions (insertion just before the
  function: P = its lowest local/parameter id). Functions whose windows are [0, 0] in many independent decisions
  say the entity count in front of them is already right.
* --plan EVENT:DIR: shifts N (with insertion point P) for which that comparison takes DIR while every STRICT
  function of the image (analysis/*_recon_status.json) keeps all of its decisions.

Limits (bounded, conditional): fixed expression topology, costs and allocation history; a changed comparison can
change later topology; inline-walk renumbering (VC5-CTX-12) is not modelled. Never a strict claim, never filler.
"""
import argparse
import json
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE))
import counter  # noqa: E402

STRICT = ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')


def label(event):
    return (event.get('function') or {}).get('strings', {}).get('0x18', '')


def is_local(term):
    name = term.get('name') or ''
    return term['domain'] == 'front_end' and name and name[0] not in '?<$' and '@' not in name


def compile_rows(events, seed):
    rows = []
    for index, event in enumerate(events):
        if event.get('event') != 'compare':
            continue
        try:
            a, b = counter.recipe(event['a'], seed), counter.recipe(event['b'], seed)
        except (ValueError, KeyError):
            continue
        if a['high'] != b['high'] or (not a['terms'] and not b['terms']):
            continue  # decided by cost (high half) or constant only: no context can flip it
        rows.append(dict(event=index, function=label(event), a=a, b=b,
                         base=counter.sign(counter.evaluate(a, 0, 0), counter.evaluate(b, 0, 0))))
    return rows


def shifted(row, n, at, edits=()):
    """Edits: (front-end id P, cost N) pairs; a term id moves by the sum of N with P <= id, back-end ids by the total."""
    edits = list(edits) + [(at, n)]
    total = sum(d for _, d in edits)
    def value(rec):
        low = rec['constant']
        for term in rec['terms']:
            move = total if term['domain'] == 'back_end' else sum(d for p, d in edits if term['id'] >= p)
            low ^= counter.fold(term['id'] + move)
        return rec['high'] | low
    return counter.sign(value(row['a']), value(row['b']))


def window(row, at, radius):
    lo = hi = 0
    while lo > -radius and shifted(row, lo - 1, at) == row['base']:
        lo -= 1
    while hi < radius and shifted(row, hi + 1, at) == row['base']:
        hi += 1
    return lo, hi


def function_start(rows, name, events=None):
    ids = [t['id'] for r in rows if r['function'] == name for side in ('a', 'b') for t in r[side]['terms'] if is_local(t)]
    if ids:
        return min(ids)
    own = [e['function']['id'] for e in (events or []) if e.get('event') == 'compare' and label(e) == name
           and (e.get('function') or {}).get('id')]
    return own[0] if own else 0


def statuses(module):
    if not module:
        return {}
    out = {}
    for f in ('engine', 'renderer', 'drivers'):
        path = ROOT / 'analysis' / ('%s_recon_status.json' % f)
        if path.is_file():
            data = json.loads(path.read_text(encoding='utf-8')).get(module, {})
            for row in data.get('results', []):
                out[row['func']] = row['status']
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('name')
    ap.add_argument('--module', choices=('Client.exe', 'Server.dll'))
    ap.add_argument('--function', default='')
    ap.add_argument('--radius', type=int, default=512)
    ap.add_argument('--plan', help='EVENT:a-first|b-first (global keys.json event index)')
    ap.add_argument('--at-id', type=int)
    ap.add_argument('--at-function')
    ap.add_argument('--edit', action='append', default=[], help='fixed extra genuine edit P:N (front-end id, cost)')
    ap.add_argument('--confine', action='store_true', help='plan: compensate -N before the next context-sensitive STRICT function after the target')
    ap.add_argument('--check', action='append', default=[], help='edit FUNCSUBSTR:N placed just before that function (repeatable); report every decision that flips')
    ap.add_argument('--json', type=Path)
    a = ap.parse_args()
    cap = ROOT / 'build' / 'c2trace' / 'cap' / a.name
    meta = json.loads((cap / 'capture.json').read_text(encoding='utf-8'))
    module = a.module or meta.get('module')
    events = counter.keys(cap)
    seed = counter._header_seed(cap)
    rows = compile_rows(events, seed)
    status = statuses(module)
    names = sorted({r['function'] for r in rows}, key=lambda n: function_start(rows, n, events))
    result = dict(capture=a.name, module=module, front_end_next_id=seed, context_comparisons=len(rows), functions={})
    for name in names:
        if a.function not in name:
            continue
        at = function_start(rows, name, events)
        mine = [r for r in rows if r['function'] == name]
        ws = [window(r, at if at is not None else 0, a.radius) for r in mine]
        sensitive = [(w, r['event']) for w, r in zip(ws, mine) if w != (-a.radius, a.radius)]
        lo = max([w[0] for w, _ in sensitive], default=-a.radius)
        hi = min([w[1] for w, _ in sensitive], default=a.radius)
        result['functions'][name] = dict(start_id=at, status=status.get(name, '?'), decisions=len(mine),
                                         sensitive=len(sensitive), lo=lo, hi=hi,
                                         tightest=[e for w, e in sensitive if w[0] == lo or w[1] == hi][:4])
    if a.plan:
        event, direction = a.plan.split(':')
        target = next(r for r in rows if r['event'] == int(event))
        want = -1 if direction == 'a-first' else 1
        at = a.at_id if a.at_id is not None else (function_start(rows, a.at_function, events) if a.at_function
                                                   else function_start(rows, target['function'], events))
        guard = [r for r in rows if status.get(r['function']) in STRICT]
        fixed = [tuple(int(v) for v in e.split(':')) for e in a.edit]
        later = sorted(function_start(rows, f, events) for f in {r['function'] for r in guard}
                       if function_start(rows, f, events) > at)
        stop = later[0] if (a.confine and later) else None
        ok = []
        for n in range(-a.radius, a.radius + 1):
            edits = fixed + ([(stop, -n)] if stop is not None else [])
            if n == 0 or shifted(target, n, at, edits) != want:
                continue
            broken = sorted({r['function'] for r in guard if shifted(r, n, at, edits) != r['base']})
            ok.append(dict(shift=n, broken_strict=broken))
        clean = [x['shift'] for x in ok if not x['broken_strict']]
        result['plan'] = dict(event=int(event), function=target['function'], direction=direction, insertion_id=at,
                              compensation_id=stop, fixed_edits=fixed,
                              target_shifts=[x['shift'] for x in ok][:64], clean_shifts=clean[:64],
                              least_broken=sorted(ok, key=lambda x: (len(x['broken_strict']), abs(x['shift'])))[:8])
    if a.check:
        edits = []
        for item in a.check:
            fn, n = item.rsplit(':', 1)
            match = [f for f in names if fn in f]
            if len(match) != 1:
                raise SystemExit('--check %r matches %d functions' % (fn, len(match)))
            edits.append((function_start(rows, match[0], events), int(n)))
        flips = [r for r in rows if shifted(r, 0, 0, edits) != r['base']]
        byfn = {}
        for r in flips:
            byfn.setdefault(r['function'], []).append(r['event'])
        result['check'] = dict(edits=edits, flipped={f: dict(status=status.get(f, '?'), events=e) for f, e in byfn.items()})
        print('CHECK edits %s' % edits)
        for f, e in byfn.items():
            print('  flips %-12s %-60s events %s' % (status.get(f, '?')[:12], f[:60], e[:6]))
        if not byfn:
            print('  no decision flips')
    if a.json:
        a.json.write_text(json.dumps(result, indent=1) + '\n', encoding='utf-8')
    print('%s %s: %d context-sensitive comparisons, FE next id %d' % (a.name, module, len(rows), seed))
    for name, f in result['functions'].items():
        if f['sensitive']:
            print('%6s [%5d,%5d] %3d/%3d %-22s %s' % (f['start_id'], f['lo'], f['hi'], f['sensitive'], f['decisions'],
                                                     f['status'][:22], name[:70]))
    if a.plan:
        p = result['plan']
        print('PLAN event %d %s in %s, insertion before id %s, compensation at %s' % (
            p['event'], p['direction'], p['function'][:60], p['insertion_id'], p['compensation_id']))
        print('  clean shifts (no STRICT decision flips):', p['clean_shifts'][:24])
        for x in p['least_broken'][:6]:
            print('  shift %+d breaks %d: %s' % (x['shift'], len(x['broken_strict']),
                                                 ', '.join(b[:40] for b in x['broken_strict'][:4])))


if __name__ == '__main__':
    main()
