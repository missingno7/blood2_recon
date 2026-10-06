"""Seed pass (managers): assemble analysis/seed_pass/managers.json from the pass's generated evidence.

Usage:
  python scripts/seed_mgr_report.py
Inputs (run first): scripts/seed_mgr_build.py (build/seedpass/managers/status.json, manifest.json),
  scripts/seed_mgr_map.py (analysis/seed_pass/managers_map.json), scripts/seed_mgr_layouts.py
  (build/seedpass/managers/evidence/layouts.json), scripts/seed_mgr_fntable.py
  (build/seedpass/managers/evidence/fntables.json), analysis/atlas.json.
Output: analysis/seed_pass/managers.json -- strict results per function/TU/module, atlas-class split of
the strictly matched bytes, per-candidate-file counterpart/similarity summary, AVP2-vs-Jupiter
per-function distance, layout tables with per-field provenance, and 'named_functions' (rows: module,
rva, size, name, signature, evidence_class, confidence) for the atlas.
"""
import collections, json, os, re, sys

sys.path.insert(0, os.path.dirname(__file__))
from seed_mgr_map import parse_functions, demangle_plain

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
MGR = os.path.join(ROOT, 'build', 'seedpass', 'managers')

PROVENANCE = {
    'jupiter': {'source': 'github.com/jsj2008/lithtech (Jupiter Ex Build 69 claimed GPL release; no licence file)',
                'commit': '0eab18289bed72879eddb648d3311075b108cf46 (2012-08-27)', 'clone': 'assets/external/jupiter_jsj2008',
                'generation': 'Jupiter Ex (2002-2004), two engine generations after LT1; external_material.json id jupiter_github_jsj2008'},
    'avp2': {'source': 'github.com/lemiur/AVP2-Reconstructed (community byte-matching reconstruction of AVP2 1.0.9.6 lithtech.exe, LT2.2 "Talon", VC6 SP5+PP)',
             'commit': '589e337b99e89de37529e1d7cc41999ea90f3528 (2026-10-06)', 'clone': 'assets/external/gh_avp2_recon',
             'generation': 'LithTech 2.2 (2002), between LT1 and Jupiter; code matches its own binary byte-for-byte (verified by its project, not by us)'},
    'johnson': {'source': 'github.com/robertveloso/suddenattack_legacy (Sudden Attack "Johnson" engine; unclear provenance)',
                'commit': '05ff49cced2ba651c25c18379fed156c58a577d7 (2020-05-07)', 'clone': 'assets/external/gh_suddenattack',
                'generation': 'Jupiter derivative (headers/CREATED lines and most bodies identical to jsj2008): corroborates Jupiter, not independent of it'},
}


def main():
    status = json.load(open(os.path.join(MGR, 'status.json')))
    manifest = json.load(open(os.path.join(MGR, 'manifest.json')))
    atlas = {}
    for f in json.load(open(os.path.join(ROOT, 'analysis', 'atlas.json')))['functions']:
        atlas[(f['module'], int(f['rva'], 16))] = f
    obj2tu = {os.path.splitext(os.path.basename(t['source']))[0]: t for t in manifest['translation_units']}
    # signatures of the reconstructed functions
    sigs = {}
    for f in os.listdir(os.path.join(MGR, 'src')):
        if f.endswith('.cpp'):
            src, funcs = parse_functions(os.path.join(MGR, 'src', f))
            for fn in funcs:
                sigs[fn['name']] = fn['sig']
    strict = []
    per_tu = collections.defaultdict(lambda: collections.Counter())
    cls_bytes = collections.defaultdict(collections.Counter)
    for mod, st in status.items():
        for r in st['results']:
            tu = obj2tu[r['obj'].split('.')[0]]['original']
            per_tu[(mod, tu)][r['status']] += 1
            per_tu[(mod, tu)][r['status'] + '_bytes'] += r['size']
            if r['status'] in ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT'):
                rva = int(r['rva'], 16)
                a = atlas.get((mod, rva), {})
                cls_bytes[mod][a.get('class', 'NOT_IN_ATLAS')] += a.get('size') or r['size']
                plain = demangle_plain(r['func'])
                strict.append({'module': mod, 'rva': r['rva'], 'size': r['size'], 'image_size': a.get('size'),
                               'symbol': r['func'], 'name': plain, 'status': r['status'], 'tu': tu,
                               'atlas_class_before': a.get('class'), 'atlas_name_before': a.get('name')})
    # per-candidate summary from the map
    mp = json.load(open(os.path.join(ROOT, 'analysis', 'seed_pass', 'managers_map.json')))
    files = []
    sim = collections.defaultdict(dict)
    for f in mp['files']:
        if f.get('missing'):
            continue
        fam = f['label'].split(':')[0]
        entry = {'label': f['label'], 'path': f['path'], 'created': f['created'], 'n_functions': f['n_functions'],
                 'provenance': PROVENANCE[fam],
                 'functions_with_strict_reconstruction': f['functions_with_strict_reconstruction'],
                 'mean_source_similarity_to_strict_reconstruction': f['mean_source_similarity_to_strict_reconstruction'],
                 'modules': {}}
        for m, d in f['modules'].items():
            entry['modules'][m] = {k: d[k] for k in d if k != 'functions'}
            for fn in d['functions']:
                if fn.get('source_similarity_to_strict_reconstruction') is not None:
                    sim[fn['reconstruction']][f['label']] = fn['source_similarity_to_strict_reconstruction']
        files.append(entry)
    # AVP2 vs Jupiter distance per reconstructed function
    cmp_rows = []
    for rec, d in sorted(sim.items()):
        av = max([v for k, v in d.items() if k.startswith('avp2')] or [None], key=lambda x: x or 0)
        jp = max([v for k, v in d.items() if k.startswith('jupiter')] or [None], key=lambda x: x or 0)
        jo = max([v for k, v in d.items() if k.startswith('johnson')] or [None], key=lambda x: x or 0)
        cmp_rows.append({'reconstruction': rec, 'avp2': av, 'jupiter': jp, 'johnson': jo})
    both = [r for r in cmp_rows if r['avp2'] is not None and r['jupiter'] is not None]
    cmp_summary = {'functions_in_both': len(both),
                   'avp2_closer': sum(1 for r in both if r['avp2'] > r['jupiter']),
                   'jupiter_closer': sum(1 for r in both if r['jupiter'] > r['avp2']),
                   'equal': sum(1 for r in both if r['jupiter'] == r['avp2']),
                   'mean_avp2': round(sum(r['avp2'] for r in both) / len(both), 3) if both else None,
                   'mean_jupiter': round(sum(r['jupiter'] for r in both) / len(both), 3) if both else None,
                   'only_in_avp2': [r['reconstruction'] for r in cmp_rows if r['avp2'] is not None and r['jupiter'] is None],
                   'only_in_jupiter': [r['reconstruction'] for r in cmp_rows if r['jupiter'] is not None and r['avp2'] is None]}
    # named functions: strict reconstructions + AppHeaders function-table alignment
    named = []
    for s in strict:
        if not s['name']:
            continue
        named.append({'module': s['module'], 'rva': s['rva'], 'size': s['image_size'] or s['size'], 'name': s['name'],
                      'signature': sigs.get(s['name']), 'evidence_class': 'seed_pass_strict_reconstruction',
                      'confidence': 'high',
                      'note': 'code identity proven (EXACT_MATCH, staging build/seedpass/managers); the name itself is '
                              'SIBLING_SYMBOL (Shogo Mac/Linux) / seed / ours as recorded in the source comments'})
    fnt = json.load(open(os.path.join(MGR, 'evidence', 'fntables.json')))
    for r in fnt['named_functions']:
        named.append({'module': r['module'], 'rva': r['rva'], 'size': r['size'], 'name': r['name'],
                      'signature': r['signature'], 'evidence_class': r['evidence_class'], 'confidence': r['confidence'],
                      'slot': r['slot'], 'name_status': r['name_status'], 'atlas_name_before': r['atlas_name']})
    layouts = json.load(open(os.path.join(MGR, 'evidence', 'layouts.json')))
    out = {
        '_doc': __doc__.split('\n\n')[0],
        'strict_summary': {m: {'functions': sum(1 for s in strict if s['module'] == m),
                               'bytes_obj': sum(s['size'] for s in strict if s['module'] == m),
                               'bytes_image': sum((s['image_size'] or s['size']) for s in strict if s['module'] == m),
                               'atlas_class_bytes_before': dict(cls_bytes[m])} for m in status},
        'per_tu': [{'module': m, 'tu': t, **dict(c)} for (m, t), c in sorted(per_tu.items())],
        'strict_functions': strict,
        'candidate_files': files,
        'avp2_vs_jupiter': {'summary': cmp_summary, 'per_function': cmp_rows},
        'function_tables': fnt['tables'],
        'layouts': layouts['structs'],
        'named_functions': named,
    }
    os.makedirs(os.path.join(ROOT, 'analysis', 'seed_pass'), exist_ok=True)
    json.dump(out, open(os.path.join(ROOT, 'analysis', 'seed_pass', 'managers.json'), 'w'), indent=1)
    for m, d in out['strict_summary'].items():
        print(m, d)
    print('AVP2 vs Jupiter:', cmp_summary)
    print('named_functions:', len(named))
    return 0


if __name__ == '__main__':
    sys.exit(main())
