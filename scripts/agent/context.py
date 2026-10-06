"""Function-sized context packet for one reconstructed Blood II engine function.

Usage:
  python scripts/agent/context.py FUNC [--module M] [--tu TU] [--asm] [--seed] [--other-module]
                                       [--callers] [--history] [--body] [--diff] [--no-build]

FUNC: decorated symbol ('?bm_BindModule@@YAHPADPAPAVCBindModuleType@@@Z'), 'obj!symbol',
'Module:0xRVA' (e.g. Server.dll:0x13ab), or a unique name ('bm_BindModule', 'CPacket::Init').

Default packet: symbol/undecorated name, owning TU (manifest entry, storage, flags per module, private
files), per module the expected RVA, the FRESH strict status (scratch build of the canonical tree,
cached per canonical-input digest; the generated analysis/engine_recon_status.json is shown only as
'status_file' because build_engine.py --tu runs leave it partial), byte response (differing bytes, first
difference, islands, deltaclass class), atlas row (name, evidence, TU, Shogo sibling symbol/signature),
leverage route and the best seed function per seed sweep.
  --module M        restrict to one engine module (--other-module adds the other one back)
  --asm             oracle disassembly (and the current object's) per module
  --seed            deltaclass --show of the oracle function vs the best seed function (per module)
  --diff            deltaclass --show of the oracle function vs the current canonical object
  --callers         callers / callees in the oracle image (direct calls)
  --history         grouped experiment history (experiments/functions/<slug>.jsonl)
  --body            current text of the function body (materialized TU text)
  --no-build        do not build a baseline; use a cached one if present
  --pin-rev REV     use build_engine.py/engverify.py as committed at REV (e.g. HEAD)
"""
import argparse, json, os, sys
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agentlib as A
import scratch as S
import evidence as E


def flags(man, tu, mod):
    lib = man.get('libraries', {}).get(tu.get('lib'), {})
    return {'cflags': tu.get('cflags', {}).get(mod, lib.get('cflags', man['modules'][mod]['cflags'])),
            'defines': tu.get('defines', {}).get(mod, []), 'seeded_includes': tu.get('seeded_includes', [])}


def storage(tu):
    if tu.get('seeded'):
        meta = json.loads((A.SEEDED / tu['seeded'] / 'seed.json').read_text())
        info = meta['files'].get(tu['source'], {})
        return {'kind': 'seeded', 'unit': tu['seeded'], 'stored_as': 'recon/seeded/%s/edits.json (copy-range ops + our text)'
                % tu['seeded'] if info.get('base') else 'recon/seeded/%s/own/%s' % (tu['seeded'], tu['source']),
                'base_repo': meta['base_repo'], 'base_commit': meta.get('base_commit'), 'base_file': info.get('base'),
                'note': 'seed text is never stored verbatim; promote.py re-derives edits.json'}
    return {'kind': 'plain', 'stored_as': tu['source']}


def packet(func, module=None, tu_hint=None, other=False, build=True, pin_rev=None):
    A.ensure_consistent()
    man = A.manifest()
    fn = A.resolve(func, None, tu_hint, man)
    tu, sym = fn['tu'], fn['symbol']
    mods = list(fn['modules'])
    if module:
        if module not in mods:
            raise ValueError('%s is not compiled into %s (TU modules: %s)' % (sym, module, mods))
        if not other:
            mods = [module]
    inputs = A.canonical_inputs(pin_rev)
    base = E.baseline(inputs, build=build, pin_rev=pin_rev)
    canon = A.read_status()
    complete = A.status_complete(canon, man)
    entry = {k: v for k, v in tu.items() if k not in ('functions', 'not_linked', 'ignore')}
    entry['function_counts'] = {m: len(v) for m, v in tu.get('functions', {}).items()}
    entry['not_linked_counts'] = {m: len(v) for m, v in tu.get('not_linked', {}).items()}
    entry['ignore'] = tu.get('ignore', {})
    res = {'function': sym, 'undecorated': A.undecorate(sym), 'name_key': A.name_key(sym), 'tu': A.tu_key(tu),
           'tu_object': fn['obj'], 'tu_text': A.tu_text_path(tu), 'storage': storage(tu), 'manifest_entry': entry,
           'canonical_inputs': A.inputs_digest(inputs)[:16],
           'baseline': ({'digest': base['digest'][:16], 'build_rc': base['rc'], 'tools': base.get('tools')}
                        if base else 'none cached (run without --no-build)'),
           'modules': {}}
    for mod in mods:
        info = fn['modules'][mod]
        rva = info['expected']
        row = E.result_row(base['status'], mod, fn['obj'], sym) if base else None
        if rva is None and row and row.get('rva'):
            rva = int(row['rva'], 16)
        crow = E.result_row(canon, mod, fn['obj'], sym)
        m = {'expected_rva': hex(info['expected']) if info['expected'] is not None else None,
             'located_rva': row.get('rva') if row else None, 'not_linked_declared': info['not_linked'],
             'flags': flags(man, tu, mod)}
        if row:
            m['status'] = row['status']
            m['size'] = row['size']
            m['problems'] = row.get('problems', [])
        else:
            m['status'] = 'MISSING' if base else None
        m['tu_counts'] = E.module_counts(base['status'], mod, fn['obj']) if base else None
        m['status_file'] = {'status': crow['status'] if crow else None, 'complete': complete.get(mod)}
        image = A.ROOT / man['modules'][mod]['image']
        objpath = base['objects'].get(mod, {}).get(fn['obj']) if base else None
        if objpath and rva is not None:
            m['response'] = S.compare(mod, str(image), objpath, sym, rva)
        m['atlas'] = E.atlas_row(mod, rva)
        m['leverage'] = E.leverage_row(mod, rva)
        m['seeds'] = E.seed_rows(mod, rva)
        res['modules'][mod] = m
    others = [x for x in fn['modules'] if x not in mods]
    if others:
        res['other_modules'] = {x: {'expected_rva': hex(fn['modules'][x]['expected']) if fn['modules'][x]['expected'] is not None else None,
                                    'status': (E.result_row(base['status'], x, fn['obj'], sym) or {}).get('status') if base else None}
                                for x in others}
    res['_fn'] = fn
    res['_base'] = base
    return res


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('function')
    ap.add_argument('--module')
    ap.add_argument('--tu')
    ap.add_argument('--pin-rev', help='baseline with build_engine.py/engverify.py as committed at this revision')
    for f in ['asm', 'seed', 'other-module', 'callers', 'history', 'body', 'diff', 'no-build']:
        ap.add_argument('--' + f, action='store_true')
    a = ap.parse_args(argv)
    res = packet(a.function, a.module, a.tu, a.other_module, not a.no_build, a.pin_rev)
    fn, base = res.pop('_fn'), res.pop('_base')
    man = A.manifest()
    sym = fn['symbol']
    for mod, m in res['modules'].items():
        image = str(A.ROOT / man['modules'][mod]['image'])
        rva = int(m['located_rva'] or m['expected_rva'], 16) if (m['located_rva'] or m['expected_rva']) else None
        objpath = base['objects'].get(mod, {}).get(fn['obj']) if base else None
        if a.asm and rva is not None:
            import deltaclass as D
            size = S.original_size(mod, rva) or m.get('size') or 64
            m['oracle_asm'] = ['%4x  %s' % (x.off, x.text) for x in D.insns_pe(image, rva, size, D.atlas_names(mod))]
            got = S.obj_function(objpath, sym) if objpath else None
            if got:
                o, i, data, mask, rel = got
                m['object_asm'] = ['%4x  %s' % (x.off, x.text) for x in D.insns_obj(o, i, 0, len(data))]
        if a.diff and objpath and rva is not None:
            m['diff'] = S.delta_show(mod, image, objpath, sym, rva)
        if a.seed and rva is not None:
            out = []
            for s in m['seeds'][:3]:
                p = E.seed_object(s['seed'], mod, s['seed_unit'] or '', s['seed_func'] or '')
                row = dict(s, object=os.path.relpath(p, A.ROOT) if p else None)
                if p:
                    import deltaclass as D, io
                    try:
                        name, B = D.obj_function(p, s['seed_func'])
                        Aa = D.insns_pe(image, rva, S.original_size(mod, rva) or 64, D.atlas_names(mod))
                        r = D.classify(Aa, B, asserted=True)
                        buf = io.StringIO()
                        D.show(Aa, B, r, buf)
                        row['deltaclass'] = {'class': r.get('class'), 'flags': r.get('flags'), 'diff': buf.getvalue()}
                    except (SystemExit, Exception) as e:
                        row['deltaclass'] = {'error': repr(e)[:200]}
                out.append(row)
            m['seed_diffs'] = out
        if a.callers and rva is not None:
            g = E.callgraph(mod, image)
            m['callers'] = [E.describe(mod, x) for x in g['callers'].get(hex(rva), [])]
            m['callees'] = [E.describe(mod, x) for x in g['callees'].get(hex(rva), [])]
            m['callers_scope'] = 'direct call/jmp rel32 inside inventory function extents; indirect calls not assigned'
    if a.body:
        with S.tree(label='ctx') as root:
            try:
                rel, lo, hi = A.locate_body(root, man, fn['tu'], sym)
                text = (root / rel).read_bytes().decode('latin-1')
                res['body'] = {'file': rel, 'first_line': text[:lo].count('\n') + 1, 'text': text[lo:hi],
                               'file_sha256': A.sha((root / rel).read_bytes())}
            except ValueError as e:
                res['body'] = {'error': str(e)}
            res['private_files'] = {f: A.sha((root / f).read_bytes()) for f in sorted(A.private_files(root, man, fn['tu']))}
    if a.history:
        rows = E.history(sym)
        groups = {}
        for r in rows:
            key = r.get('effective_output_id') or r.get('outcome')
            g = groups.setdefault(key, {'variants': [], 'rounds': [], 'families': []})
            g['variants'].append(r['variant'])
            g['rounds'].append(r['round'])
            if r.get('family') not in g['families']:
                g['families'].append(r.get('family'))
            g['latest'] = {mod: {k: v.get(k) for k in ('status', 'differing_bytes', 'first_difference', 'peer_losses')}
                           for mod, v in (r.get('modules') or {}).items()}
        res['history'] = {'experiments': len(rows), 'rounds': len({r['round'] for r in rows}),
                          'stagnant_rounds': rows[-1].get('stagnant_rounds') if rows else 0, 'groups': groups}
    print(json.dumps(res, indent=1))


if __name__ == '__main__':
    main(sys.argv[1:])
