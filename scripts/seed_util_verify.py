"""Seed pass (utility / math / model / packet strand): compile candidate translation units under
build/seedpass/util/candidate/ and strictly verify them against the Blood II 2.1 engine modules with
scripts/engverify.py -- without touching recon/engine/manifest.json.

Usage: python scripts/seed_util_verify.py [--plan build/seedpass/util/plan.json] [--module M] [--tu NAME]

The plan has the same shape as recon/engine/manifest.json's translation_units, plus per-TU optional
'cflags' {module: flags} (e.g. the /O2 'lith' library linked into the /O1 Server.dll), 'inc' (extra
include dirs) and 'ignore' {module: [names]} (harness by-products verified from another TU). Objects go to build/seedpass/util/obj/<module>/, results to build/seedpass/util/verify.json.
Each TU is verified with its own expected/not_linked names (harness TUs may instantiate the same
template); bindings must then be bijective across all TUs of the module (folded identical FP constants
are accepted only when their bytes are verified in the image).
"""
import argparse, json, os, subprocess, sys

sys.path.insert(0, os.path.dirname(__file__))
from build import toolchain_env, tool
import engverify

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
UTIL = os.path.join(ROOT, 'build', 'seedpass', 'util')


def accept_folded_constants(image, objs, res, conf):
    """The compiler names floating-point literals with object-local symbols ($T...: COMDAT __real@...
    constants), and the linker folds identical ones into one copy. engverify's bijection rule then
    reports two objects' constants bound to one address as a conflict. Accept such a conflict only
    when every symbol involved is an object-local $T constant whose bytes in its object equal the image
    bytes at the bound address; functions whose only problems were these bindings become EXACT_MATCH /
    FUNCTION_MATCH_STRICT again. Returns (results, remaining conflicts, accepted {addr: [symbols]})."""
    import pefile, coff
    pe = pefile.PE(image, fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    byname = {}
    for p in objs:
        byname[os.path.basename(p)] = coff.CoffObj(open(p, 'rb').read())
    ok_syms, accepted, remaining = set(), {}, {}
    for sym, addrs in conf.items():
        good = False
        if '!$T' in sym and len(addrs) == 1:
            objname, local = sym.split('!', 1)
            o = byname.get(objname)
            s = next((x for x in o.symbols if x['name'] == local), None) if o else None
            if s and s['section'] > 0:
                sec = o.section_data(s['section'] - 1)
                nxt = min([x['value'] for x in o.symbols if x['section'] == s['section'] and x['value'] > s['value']]
                          + [len(sec)])
                data = sec[s['value']:nxt]
                if data and len(data) in (4, 8, 10):
                    try:
                        good = pe.get_data(int(addrs[0], 16), len(data)) == data
                    except Exception:
                        good = False
        if good:
            ok_syms.add(sym)
            accepted.setdefault(addrs[0], []).append(sym)
        else:
            remaining[sym] = addrs
    for r in res:
        if r.get('status') == 'CODEGEN_EQUIVALENT' and r.get('problems'):
            rest = [p for p in r['problems'] if p.split(': ')[0] not in ok_syms]
            if not rest:
                r['status'] = 'EXACT_MATCH' if r.get('raw_equal') else 'FUNCTION_MATCH_STRICT'
                r['problems'] = []
                r['note'] = 'folded FP constant(s) verified by content'
    return res, remaining, accepted


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--plan', default=os.path.join(UTIL, 'plan.json'))
    ap.add_argument('--module', action='append')
    ap.add_argument('--tu', action='append')
    ap.add_argument('--quiet', action='store_true')
    a = ap.parse_args(argv)
    man = json.load(open(os.path.join(ROOT, 'recon', 'engine', 'manifest.json')))
    plan = json.load(open(a.plan))
    out_all = {}
    for mod, cfg in man['modules'].items():
        if a.module and mod not in a.module:
            continue
        env = toolchain_env(cfg['toolchain'], None)
        out = os.path.join(UTIL, 'obj', mod.split('.')[0])
        os.makedirs(out, exist_ok=True)
        units = []      # (obj, expected, absent) per TU: names are scoped per harness TU
        for tu in plan['translation_units']:
            if mod not in tu['modules']:
                continue
            if a.tu and not any(t.lower() in tu['source'].lower() for t in a.tu):
                continue
            src = os.path.join(ROOT, tu['source'])
            incs = []
            for d in tu.get('inc', []) + man['include_dirs']:
                incs += ['/I', os.path.join(ROOT, d)]
            obj = os.path.join(out, os.path.splitext(os.path.basename(src))[0] + '.obj')
            flags = tu.get('cflags', {}).get(mod, cfg['cflags'])
            cmd = [tool(env, 'cl')] + flags.split() + incs + ['/c', '/Fo' + obj, src]
            r = subprocess.run(cmd, env=env, capture_output=True, text=True, errors='replace')
            if r.returncode:
                print('COMPILE FAILED', tu['source']); print(r.stdout[-2000:]); continue
            exp = {fn: int(rv, 16) for fn, rv in tu.get('functions', {}).get(mod, {}).items()}
            units.append((obj, exp, set(tu.get('not_linked', {}).get(mod, [])) - set(exp),
                          set(tu.get('ignore', {}).get(mod, []))))
        if not units:
            continue
        image = os.path.join(ROOT, cfg['image'])
        res, conf, binds = [], {}, {}
        for obj, exp, absent, ignore in units:
            r1, b1, c1 = engverify.verify(image, mod, [obj], exp, absent)
            r1 = [r for r in r1 if r['func'] not in ignore]     # harness by-products verified from another TU
            res += r1; conf.update(c1)
            for sym, adr in b1.items():
                if sym != '_folded':
                    binds.setdefault(sym, set()).add(adr)
        # global bijection across the per-TU runs (same rule as engverify inside one run)
        owner = {}
        for sym, adrs in binds.items():
            for adr in adrs:
                owner.setdefault(adr, set()).add(sym)
        for sym, adrs in binds.items():
            if len(adrs) > 1 or any(len(owner[x]) > 1 for x in adrs):
                conf[sym] = sorted(adrs)
        bad = set(conf)
        for r in res:
            if r.get('status') in ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT'):
                hit = [c[0] for c in r.get('checks', []) if c[0] in bad]
                if hit:
                    r['status'] = 'CODEGEN_EQUIVALENT'
                    r['problems'] = r.get('problems', []) + ['%s: binding not bijective' % h for h in hit]
        objs = [u[0] for u in units]
        res, conf, folded_consts = accept_folded_constants(image, objs, res, conf)
        binds = {s: sorted(v) for s, v in binds.items()}
        out_all[mod] = {'results': res, 'bindings': binds, 'conflicts': conf, 'folded_constants': folded_consts}
        by = {}
        for r in res:
            by[r['status']] = by.get(r['status'], 0) + r['size']
        print('%s: %s' % (mod, by))
        for r in res:
            if not a.quiet or r['status'] not in ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT', 'NOT_LINKED'):
                print('   %-28s %-60s %s %s' % (r['status'], r['func'][:60], r.get('rva', r.get('hits')),
                                              '; '.join(r.get('problems', []))[:150]))
        if conf:
            print('   binding conflicts:', conf)
    json.dump(out_all, open(os.path.join(UTIL, 'verify.json'), 'w'), indent=1)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
