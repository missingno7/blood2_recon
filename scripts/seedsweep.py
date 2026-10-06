"""Seed sweep: compile a descendant/sibling source tree and characterize, for every Blood II function,
how close the best seed function is (exploratory leverage layer; NOT a proof metric).

Usage:
  python scripts/seedsweep.py --seed avp2 [--module Client.exe] [--module Server.dll] [--recompile]

Seeds (SEEDS below): a source tree, how to compile it natively (its own headers), and the toolchain.
AVP2-Reconstructed (LT2.2 "Talon", byte-matching VC6 decomp) compiles with Blood II's own VC5 SP3 /O2
against the official Talon SDK/lithshared headers (extracted from the official AVP2 source release into
build/seedpass/util/shim/avp2rel; workspace layout recreated with junctions under build/seedsweep/ws).

Pairing per Blood II function (first-party functions of analysis/engine_functions.json):
  1. by name: seed symbol name key == a name key of the Blood II address (strict bindings, our
     reconstruction symbols, atlas names incl. Shogo sibling symbols / RETURN_ERROR names); falls back to
     the unqualified method name when it is unique on both sides
  2. by features: semantic-event 4-grams (scripts/deltaclass.py events, callees as 'C'); the top
     candidates are classified and the best near one kept
Every pair is classified by scripts/deltaclass.py (calibrated on 552 known same-source pairs:
88 % of bytes near/exact; negative control 0.9 % of bytes).

Output (generated, git-ignored): analysis/seedsweep/<seed>__<module>.json
"""
import argparse, collections, concurrent.futures as cf, glob, json, os, subprocess, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import coff
import deltaclass as D

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))

SEEDS = {
    'avp2': {
        'desc': 'AVP2-Reconstructed (LT2.2 Talon engine, byte-matching VC6 decomp), native headers',
        'workspace': {'avp2': 'assets/external/gh_avp2_recon', 'build': 'build/seedpass/util/shim/avp2rel/build'},
        'root': 'build/seedsweep/ws/avp2',
        'srcs': 'src/**/*.cpp',
        'exclude': ['d3dren'],
        'include': ['build/seedpass/util/shim/avp2rel/build/proj/LT2/sdk/inc', 'build/seedsweep/ws/avp2/include',
                    'build/seedpass/util/shim/avp2rel/build/proj/LT2/lithshared/*'],
        'toolchain': 'msvc5_sp3',
        'flags': ['/c', '/nologo', '/MT', '/W3', '/DWIN32', '/DNDEBUG', '/D__forceinline=__inline', '/O2'],
    },
}

RANK = {c: k for k, c in enumerate(['STRICT_EXACT_CANDIDATE', 'NEAR_CODEGEN_ONLY', 'NEAR_LAYOUT_DELTA', 'NEAR_INLINE_OUTLINE',
                                    'NEAR_LOCAL_DELTA', 'STRUCTURALLY_RELATED', 'MAJOR_SOURCE_DELTA', 'NO_USEFUL_CORRESPONDENCE'])}


def ensure_workspace(cfg):
    for name, target in cfg['workspace'].items():
        link = os.path.join(ROOT, 'build', 'seedsweep', 'ws', name)
        if not os.path.exists(link):
            os.makedirs(os.path.dirname(link), exist_ok=True)
            subprocess.run(['cmd', '/d', '/c', 'mklink', '/J', link, os.path.join(ROOT, target)], capture_output=True)


def compile_seed(seed, cfg, recompile):
    from build import toolchain_env, tool
    ensure_workspace(cfg)
    env = dict(toolchain_env(cfg['toolchain'], 'dx6'))
    inc = []
    for d in cfg['include']:
        inc += [p for p in glob.glob(os.path.join(ROOT, d)) if os.path.isdir(p)]
    env['INCLUDE'] = ';'.join(inc + [env['INCLUDE']])
    cl = tool(env, 'cl.exe')
    root = os.path.join(ROOT, cfg['root'])
    srcs = [p for p in glob.glob(os.path.join(root, cfg['srcs']), recursive=True)
            if not any(x in p.replace('\\', '/') for x in cfg['exclude'])]
    outdir = os.path.join(ROOT, 'build', 'seedsweep', seed, 'obj')
    os.makedirs(outdir, exist_ok=True)

    def one(p):
        rel = os.path.relpath(p, root).replace(os.sep, '/')
        out = os.path.join(outdir, rel.replace('/', '__')[:-4] + '.obj')
        if os.path.exists(out) and not recompile:
            return rel, out, 0
        r = subprocess.run([cl] + cfg['flags'] + ['/Fo' + out, p], capture_output=True, text=True, env=env, cwd=root)
        return rel, out, r.returncode
    res = list(cf.ThreadPoolExecutor(8).map(one, srcs))
    ok = [(rel, out) for rel, out, rc in res if rc == 0 and os.path.exists(out)]
    print('%s: %d of %d units compiled' % (seed, len(ok), len(res)))
    return ok


def seed_functions(objs):
    out = []
    for rel, path in objs:
        o = coff.CoffObj(open(path, 'rb').read())
        for fname, i, s0, e0 in D.obj_functions(o):
            if e0 - s0 < 6:
                continue
            ins = D.insns_obj(o, i, s0, e0)
            out.append({'unit': rel, 'name': fname, 'key': D.name_key(fname), 'size': e0 - s0, 'ins': ins})
    return out


def grams(ins, k=4):
    ev = ['C' if e.startswith('C:') else e for i in ins for e in i.events]
    return {'\n'.join(ev[j:j + k]) for j in range(max(len(ev) - k + 1, 1))} if ev else set()


def sweep(seed, module, sfuncs):
    img = os.path.join(ROOT, 'assets', 'b2.1', module)
    names = D.atlas_names(module)
    inv = [f for f in json.load(open(os.path.join(ROOT, 'analysis', 'engine_functions.json')))['functions']
           if f['module'] == module and f['state'] not in ('THIRD_PARTY_EXTERNAL',) and f['size'] >= 8]
    # name index of seed functions
    by_key = collections.defaultdict(list)
    by_short = collections.defaultdict(list)
    for k, s in enumerate(sfuncs):
        if s['key']:
            by_key[s['key']].append(k)
            by_short[D.short_key(s['key'])].append(k)
    # feature index
    sg = [grams(s['ins']) for s in sfuncs]
    df = collections.Counter(g for G in sg for g in G)
    index = collections.defaultdict(list)
    for k, G in enumerate(sg):
        for g in G:
            if df[g] <= 40:
                index[g].append(k)
    tshort = collections.Counter(D.short_key(x) for v in names.values() for x in v.split('|') if x)
    res = {}
    for f in inv:
        rva = int(f['rva'], 16)
        try:
            T = D.insns_pe(img, rva, f['size'], names)
        except Exception:
            continue
        cands = {}
        keys = [x for x in names.get(rva, '').split('|') if x]
        for key in keys:
            for k in by_key.get(key, []):
                cands[k] = 'name'
            sk = D.short_key(key)
            if len(by_short.get(sk, [])) == 1 and tshort[sk] == 1 and len(sk) > 4:
                cands.setdefault(by_short[sk][0], 'short_name')
        G = grams(T)
        votes = collections.Counter()
        for g in G:
            for k in index.get(g, ()):
                votes[k] += 1
        for k, v in votes.most_common(4):
            if v >= max(2, 0.2 * len(G)):
                cands.setdefault(k, 'features')
        best = None
        for k, how in cands.items():
            r = D.classify(T, sfuncs[k]['ins'], asserted=how != 'features')
            score = (RANK[r['class']], -r['ratio_events'], how == 'features')
            if best is None or score < best[0]:
                best = (score, k, how, r)
        if best is None:
            continue
        _, k, how, r = best
        if how == 'features' and RANK[r['class']] > RANK['NEAR_LOCAL_DELTA']:
            continue                    # feature hits are only kept when near
        res[f['rva']] = {'size': f['size'], 'seed_unit': sfuncs[k]['unit'], 'seed_func': sfuncs[k]['name'],
                         'pairing': how, 'class': r['class'], 'flags': r['flags'],
                         'ratio_events': r['ratio_events'], 'aligned_events_of_shorter': r['aligned_events_of_shorter'],
                         'unexplained_edit_size': r['unexplained_edit_size'], 'aligned_callees': r['aligned_callees'],
                         'offset_map': r.get('offset_map')}
    return inv, res


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--seed', default='avp2', choices=sorted(SEEDS))
    ap.add_argument('--module', action='append')
    ap.add_argument('--recompile', action='store_true')
    a = ap.parse_args(argv)
    cfg = SEEDS[a.seed]
    objs = compile_seed(a.seed, cfg, a.recompile)
    sfuncs = seed_functions(objs)
    print('%d seed functions' % len(sfuncs))
    os.makedirs(os.path.join(ROOT, 'analysis', 'seedsweep'), exist_ok=True)
    for module in a.module or ['Client.exe', 'Server.dll']:
        inv, res = sweep(a.seed, module, sfuncs)
        out = os.path.join(ROOT, 'analysis', 'seedsweep', '%s__%s.json' % (a.seed, module))
        json.dump({'seed': a.seed, 'desc': cfg['desc'], 'module': module, 'functions': res}, open(out, 'w'), indent=0)
        tot = sum(f['size'] for f in inv)
        byc = collections.Counter()
        for v in res.values():
            byc[v['class']] += v['size']
        print('%s vs %s: %d first-party bytes' % (a.seed, module, tot))
        for c in sorted(byc, key=RANK.get):
            print('  %-26s %8d B  %5.1f %%' % (c, byc[c], 100.0 * byc[c] / tot))


if __name__ == '__main__':
    main(sys.argv[1:])
