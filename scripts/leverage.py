"""Leverage view: reconstruction *potential*, not only status (exploratory; NOT a proof metric).

Usage: python scripts/leverage.py [--top 40]
Inputs (generated): analysis/atlas.json (scripts/atlas.py), analysis/seedsweep/*.json (scripts/seedsweep.py),
analysis/engine_recon_status.json (scripts/build_engine.py).
Outputs (generated, git-ignored): analysis/leverage.json, docs/leverage.md

Per runtime function the best practical *route* to strict source (first that applies):
  STRICT                     already EXACT_MATCH / FUNCTION_MATCH_STRICT
  SEED_NEAR                  a compiled descendant-source function paired by NAME is near (deltaclass:
                             exact-candidate / codegen-only / layout / inline-outline / local delta) --
                             back-evolve it
  SEED_NEAR_UNCONFIRMED      a near seed function paired by features only (identity unconfirmed: ~50 %
                             precision on strict functions -- often a sibling method of the same class/TU)
  SEED_RELATED               a name-paired seed function exists but the delta is structural/major --
                             rewrite guided by the seed
  BINARY_GUIDED              near-identical function in a sibling/debug binary (atlas DEBUG_GUIDED,
                             KNOWN_NEAR_EXACT_ANCESTOR or a unique near sibling) -- decompile guided by it
  NAMED                      name (>= medium) or type/signature known, no implementation guidance
  NO_PRACTICAL_ROUTE         nothing usable yet

Clusters approximate translation units: consecutive functions (link order = source order) labelled by
their recovered TU (>= medium) or by the seed unit of their name-paired seed function; unlabelled runs
between two equal labels join that cluster. Cluster leverage = sum over non-strict bytes of a route weight,
x product-route priority of the module (docs/GOALS.md: Client.exe runtime first; Server.dll is an oracle),
x 1.3 when the cluster is also present in the other engine image (two independent compile oracles),
+ a closure bonus when the cluster is already partly strict (finishing a TU fixes its context/layout).
"""
import argparse, collections, glob, json, os, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import deltaclass as D
import ledgercheck

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
NEAR = ('STRICT_EXACT_CANDIDATE', 'NEAR_CODEGEN_ONLY', 'NEAR_LAYOUT_DELTA', 'NEAR_INLINE_OUTLINE', 'NEAR_LOCAL_DELTA')
CLASS_ORDER = list(NEAR) + ['STRUCTURALLY_RELATED', 'MAJOR_SOURCE_DELTA', 'NO_USEFUL_CORRESPONDENCE']
ROUTES = ['STRICT', 'SEED_NEAR', 'SEED_NEAR_UNCONFIRMED', 'SEED_RELATED', 'BINARY_GUIDED', 'NAMED',
          'NO_PRACTICAL_ROUTE', 'RESIDUE_PLATEAU']
WEIGHT = {'STRICT': 0.0, 'SEED_NEAR': 1.0, 'SEED_NEAR_UNCONFIRMED': 0.6, 'SEED_RELATED': 0.35, 'BINARY_GUIDED': 0.3,
          'NAMED': 0.12, 'NO_PRACTICAL_ROUTE': 0.0, 'RESIDUE_PLATEAU': 0.0}
# product route (docs/GOALS.md, owner 2026-10): singleplayer runtime first
PRIORITY = {'Client.exe': 1.0, 'd3d.ren': 0.8, 'soft.ren': 0.3, 'ima.dll': 0.5, 'Server.dll': 0.5, 'DE_Msg.dll': 0.2,
            'softsnd.dll': 0.1}
NOTE = {'soft.ren': 'optional software renderer (launcher fallback); not needed to play or for the SDL3 port -- low priority except code shared with d3d.ren', 'softsnd.dll': 'not loaded by Blood II 2.x Client.exe (imports mss32.dll; no softsnd string) -- 1.0 leftover'}


def tu_label(path):
    """'C:\proj\DE\MiniServ\s_client.cpp' / 'S_CLIENT.CPP' / 'src/server/s_client.cpp' -> 's_client'."""
    if not path:
        return None
    return re.split(r'[\\/]', path)[-1].rsplit('.', 1)[0].lower()


def route(f, sw):
    if f['class'] == 'STRICT_RECONSTRUCTED':
        return 'STRICT', None
    s = sw.get((f['module'], f['rva']))
    if s:
        if s['class'] in NEAR and s['pairing'] in ('name', 'short_name'):
            return 'SEED_NEAR', s
        if s['class'] in NEAR:
            return 'SEED_NEAR_UNCONFIRMED', s
        if s['pairing'] in ('name', 'short_name'):
            return 'SEED_RELATED', s
    if f['class'] in ('DEBUG_GUIDED', 'KNOWN_NEAR_EXACT_ANCESTOR') or \
            any(n.get('class') == 'NEAR_UNIQUE' for n in f.get('near_siblings') or []):
        return 'BINARY_GUIDED', s
    if f.get('name_confidence') in ('medium', 'high') or f.get('layout_known'):
        return 'NAMED', s
    return 'NO_PRACTICAL_ROUTE', s


def plateau_histories():
    """Map (module, RVA) to histories with ten consecutive non-productive rounds."""
    sys.path.insert(0, os.path.join(ROOT, 'scripts', 'agent'))
    import agentlib as A
    import progress as G
    import knowledge as K
    A.configure('engine')
    manifest = A.manifest()
    symbol_rvas = {(module, symbol): rva
                   for tu in manifest['translation_units']
                   for module, functions in tu.get('functions', {}).items()
                   for symbol, rva in functions.items()}
    out = {}
    # Compact immutable receipts replace the retired shared JSONL journals. Folded
    # legacy rounds are expanded by the derived index, preserving audit stagnation.
    for target, rows in sorted(K.index()['histories'].items()):
        if not rows or rows[-1].get('suite') != 'engine':
            continue
        if not rows:
            continue
        stagnant = G.stagnant_tail(rows)
        if stagnant < 10:
            continue
        sym = next((r.get('function') for r in rows if r.get('function')), None)
        best = G.best_shapes(rows)
        for row in rows:
            for module, result in (row.get('modules') or {}).items():
                rva = result.get('expected_rva') or symbol_rvas.get((module, sym))
                if rva is None:
                    continue
                key = (module, '%#x' % int(rva, 16) if isinstance(rva, str) else '%#x' % int(rva))
                info = {'stagnant_rounds': stagnant, 'best': best.get(module),
                        'history_function': A.undecorate(sym, name_only=True) if sym else None,
                        'history': target, 'result_refs': list(dict.fromkeys(r.get('ref') for r in rows if r.get('ref')))[-3:]}
                if key not in out or stagnant > out[key]['stagnant_rounds']:
                    out[key] = info
    return out


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--top', type=int, default=40)
    ap.add_argument('--no-write', action='store_true', help='print the report without updating generated analysis/docs files')
    a = ap.parse_args(argv)
    atlas = [f for f in json.load(open(os.path.join(ROOT, 'analysis', 'atlas.json')))['functions']
             if f['scope'] == 'RUNTIME' and f['class'] != 'THIRD_PARTY']
    sw = {}
    for p in sorted(glob.glob(os.path.join(ROOT, 'analysis', 'seedsweep', '*__*.json'))):
        d = json.load(open(p))
        for rva, v in d['functions'].items():
            v = dict(v, seed=d['seed'])
            k = (d['module'], rva)
            # best seed per function across seeds (AVP2, Jupiter, ...): near first, then name-paired, then the
            # closer class, then the higher event ratio (ties keep the earlier seed file)
            def pref(x):
                return (x['class'] in NEAR, x['pairing'] != 'features', -CLASS_ORDER.index(x['class']), x.get('ratio_events') or 0)
            if k not in sw or pref(v) > pref(sw[k]):
                sw[k] = v
    # name keys per module (dual-oracle detection)
    keys = collections.defaultdict(lambda: collections.defaultdict(set))
    for mod in ('Client.exe', 'Server.dll'):
        for rva, n in D.atlas_names(mod).items():
            for k in n.split('|'):
                if k and len(D.short_key(k)) > 5:
                    keys[mod][k].add(rva)
    plateaus = plateau_histories()
    # Atlas is derived and may predate the latest accepted build. Canonical claims
    # decide closure; stale atlas coverage must never reschedule already strict RVAs.
    accepted = {(m,int(r[2],16)) for m,rr in ledgercheck.load()['images'].items() for r in rr}
    funcs = []
    for f in atlas:
        r, s = route(f, sw)
        if (f['module'],int(f['rva'],16)) in accepted: r,s='STRICT',None
        plateau = plateaus.get((f['module'], f['rva']))
        if plateau and r != 'STRICT':
            r = 'RESIDUE_PLATEAU'
        other = {'Client.exe': 'Server.dll', 'Server.dll': 'Client.exe'}.get(f['module'])
        dual = False
        if other:
            mine = [k for k in D.atlas_names(f['module']).get(int(f['rva'], 16), '').split('|') if k and len(D.short_key(k)) > 5]
            dual = any(k in keys[other] for k in mine)
            if not dual and s and s['pairing'] != 'features':
                o = sw.get((other, None))
        funcs.append({'module': f['module'], 'rva': f['rva'], 'size': f['size'], 'route': r, 'dual': dual,
                      'name': f.get('name'), 'tu': f['tu'] if f.get('tu_confidence') in ('medium', 'high') else None,
                      'residue_plateau': plateau if r == 'RESIDUE_PLATEAU' else None,
                      'seed': s and {k: s[k] for k in ('seed', 'seed_unit', 'seed_func', 'pairing', 'class', 'flags', 'ratio_events')}})
    # dual via the same seed function paired by name in both images
    seedmap = collections.defaultdict(set)
    for g in funcs:
        if g['seed'] and g['seed']['pairing'] != 'features':
            seedmap[(g['seed']['seed'], g['seed']['seed_func'])].add(g['module'])
    for g in funcs:
        if g['seed'] and len(seedmap.get((g['seed']['seed'], g['seed']['seed_func']), ())) > 1:
            g['dual'] = True
    # clusters
    clusters = []
    for mod in sorted({g['module'] for g in funcs}):
        F = sorted((g for g in funcs if g['module'] == mod), key=lambda g: int(g['rva'], 16))
        lab = [tu_label(g['tu']) or (tu_label(g['seed']['seed_unit']) if g['seed'] and g['seed']['pairing'] != 'features' else None)
               for g in F]
        # fill gaps between equal labels
        last = {}
        for k, l in enumerate(lab):
            if l:
                if l in last and all(lab[j] is None for j in range(last[l] + 1, k)) and k - last[l] <= 12:
                    for j in range(last[l] + 1, k):
                        lab[j] = l
                last[l] = k
        cur = None
        for g, l in zip(F, lab):
            if l is None:
                l = '(unlabelled %s 0x%05x)' % (mod, int(g['rva'], 16) & ~0xfff)
            if cur is None or cur['label'] != l:
                cur = {'module': mod, 'label': l, 'start': g['rva'], 'funcs': []}
                clusters.append(cur)
            cur['funcs'].append(g)
            g['cluster'] = l
    # merge same-label clusters per module (a TU label can be interrupted)
    merged = collections.OrderedDict()
    for c in clusters:
        k = (c['module'], c['label'])
        if k in merged:
            merged[k]['funcs'] += c['funcs']
        else:
            merged[k] = c
    out = []
    for (mod, label), c in merged.items():
        active = [g for g in c['funcs'] if g['route'] != 'RESIDUE_PLATEAU']
        if not active:
            continue
        by = collections.Counter()
        for g in active:
            by[g['route']] += g['size']
        total = sum(by.values())
        nonstrict = total - by['STRICT']
        dual = sum(g['size'] for g in active if g['dual'])
        lev = sum(WEIGHT[g['route']] * g['size'] for g in active)
        lev *= PRIORITY.get(mod, 0.3)
        if dual > 0.4 * total:
            lev *= 1.3
        if by['STRICT'] and nonstrict:
            lev += 0.25 * min(by['STRICT'], nonstrict) * PRIORITY.get(mod, 0.3)
        out.append({'module': mod, 'label': label, 'functions': len(active), 'bytes': total, 'routes': dict(by),
                    'dual_bytes': dual, 'leverage': round(lev), 'note': NOTE.get(mod)})
    out.sort(key=lambda c: -c['leverage'])
    residue_rows = [g for g in funcs if g['residue_plateau']]
    if not a.no_write:
        json.dump({'_doc': __doc__, 'functions': funcs, 'clusters': out, 'residue_plateaus': residue_rows},
                  open(os.path.join(ROOT, 'analysis', 'leverage.json'), 'w'), indent=0)
    # report
    L = ['# Reconstruction leverage (generated by `scripts/leverage.py`; exploratory, not a proof metric)', '',
         'Route definitions and weights: see the script docstring. Strict status comes only from the verifiers.', '',
         '## Runtime bytes by best practical route', '',
         '| module | ' + ' | '.join(ROUTES) + ' | total |', '|---' * (len(ROUTES) + 2) + '|']
    tot = collections.Counter()
    for mod in sorted({g['module'] for g in funcs}, key=lambda m: -PRIORITY.get(m, 0)):
        by = collections.Counter()
        for g in funcs:
            if g['module'] == mod:
                by[g['route']] += g['size']
        t = sum(by.values())
        tot.update(by)
        L.append('| %s%s | ' % (mod, ' *' if mod in NOTE else '') + ' | '.join('%d (%d%%)' % (by[r], round(100 * by[r] / t)) for r in ROUTES) + ' | %d |' % t)
    t = sum(tot.values())
    L.append('| **all** | ' + ' | '.join('%d (%d%%)' % (tot[r], round(100 * tot[r] / t)) for r in ROUTES) + ' | %d |' % t)
    for m, n in NOTE.items():
        L.append('')
        L.append('\\* %s: %s' % (m, n))
    L += ['', '"No practical route" is the honest measure of blind work left; "unmatched" bytes overstate it.', '',
          '## RESIDUE_PLATEAU (excluded from top-cluster ranking)', '',
          '| module | function | cluster | best distance / first difference | stagnant rounds | history |',
          '|---|---|---|---|---:|---|']
    for g in residue_rows:
        info = g['residue_plateau']
        best = info.get('best') or {}
        function = info.get('history_function') or g.get('name') or g['rva']
        if g.get('name') and D.name_key(g['name']) != D.name_key(function):
            function += ' (atlas: %s)' % g['name']
        shape = '%s bytes / %s' % (best.get('differing_bytes', '?'),
                                  ('+' + str(best['first_difference'])) if best.get('first_difference') is not None else 'unknown')
        L.append('| %s | `%s` | `%s` | %s | %d | `%s` |' %
                 (g['module'], function, g.get('tu') or '-', shape,
                  info['stagnant_rounds'], info['history']))
    L += ['', '## Top clusters by leverage', '',
          '| # | module | cluster (TU / seed unit) | funcs | bytes | strict | seed near | near unconf. | seed related | binary | named | none | plateau | dual | leverage |',
          '|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|']
    for k, c in enumerate(out[:a.top], 1):
        r = c['routes']
        L.append('| %d | %s | `%s` | %d | %d | %d | %d | %d | %d | %d | %d | %d | %d | %d | %d |' % (
            k, c['module'], c['label'], c['functions'], c['bytes'], r.get('STRICT', 0), r.get('SEED_NEAR', 0),
            r.get('SEED_NEAR_UNCONFIRMED', 0), r.get('SEED_RELATED', 0), r.get('BINARY_GUIDED', 0), r.get('NAMED', 0),
            r.get('NO_PRACTICAL_ROUTE', 0), r.get('RESIDUE_PLATEAU', 0), c['dual_bytes'], c['leverage']))
    if not a.no_write:
        open(os.path.join(ROOT, 'docs', 'leverage.md'), 'w', encoding='utf-8', newline='\n').write('\n'.join(L) + '\n')
    print('\n'.join(L[:16 + len(PRIORITY)]))
    print('\n'.join(L[-a.top - 2:][:25]))
    print('RESIDUE_PLATEAU entries: %d' % len(residue_rows))
    for g in residue_rows:
        info, best = g['residue_plateau'], g['residue_plateau'].get('best') or {}
        function = info.get('history_function') or g.get('name') or g['rva']
        if g.get('name') and D.name_key(g['name']) != D.name_key(function):
            function += ' (atlas: %s)' % g['name']
        first = ('+%d' % best['first_difference']) if best.get('first_difference') is not None else 'unknown'
        print('  %s %s: %s bytes, first %s; %d stagnant rounds [%s]' %
              (g['module'], function, best.get('differing_bytes', '?'), first,
               info['stagnant_rounds'], info['history']))


if __name__ == '__main__':
    main(sys.argv[1:])
