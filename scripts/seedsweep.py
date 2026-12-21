"""Seed sweep: compile a descendant/sibling source tree and characterize, for every Blood II function,
how close the best seed function is (exploratory leverage layer; NOT a proof metric).

Usage:
  python scripts/seedsweep.py --seed avp2 [--module Client.exe] [--module Server.dll] [--recompile]
  python scripts/seedsweep.py --seed avp2_d3dren --module d3d.ren --module soft.ren [--features-only]
  python scripts/seedsweep.py --seed jupiter            (per-module variants; objects shared with johnsonsweep.py)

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
import coff, compiler_process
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
    # The AVP2 renderer (d3d.ren, LT2.2 Talon, DirectDraw7/Direct3D7) as a seed for Blood II's renderers.
    # Compiled with Blood II 2.0/2.1's renderer compiler (Intel C/C++ 3.0 P98309 -O2 -Qip, pinned 2026-10,
    # docs/toolchain.md; the sweep before the pin used ICL 2.4 P98012) where it accepts the code; units
    # whose STLport headers its EDG front end rejects fall back to VC5 SP3 /O2 (deltaclass events are
    # largely compiler-insensitive). DirectX 7 SDK headers (C:\tools\dx7sdk,
    # docs/toolchain_acquisition_log.md) precede the VC5 tree, whose d3d.h is DX3.
    'avp2_d3dren': {
        'desc': 'AVP2-Reconstructed d3d.ren (LT2.2 Talon renderer, DX7), ICL 3.0 P98309 -O2 -Qip (VC5 SP3 fallback)',
        'workspace': {'avp2': 'assets/external/gh_avp2_recon', 'build': 'build/seedpass/util/shim/avp2rel/build'},
        'root': 'build/seedsweep/ws/avp2',
        'srcs': 'src/d3dren/**/*.cpp',
        'exclude': [],
        'include': ['build/seedpass/util/shim/avp2rel/build/proj/LT2/sdk/inc', 'build/seedsweep/ws/avp2/include',
                    'build/seedpass/util/shim/avp2rel/build/proj/LT2/lithshared/*'],
        'dx': 'dx7sdk',
        'toolchain': 'intel_cc_3.0', 'compiler': 'icl.exe',
        'flags': ['/c', '/nologo', '-Qvc5', '/DWIN32', '/DNDEBUG', '/D__forceinline=__inline', '-O2', '-Qip'],
        'fallback': {'toolchain': 'msvc5_sp3', 'compiler': 'cl.exe',
                     'flags': ['/c', '/nologo', '/MT', '/W3', '/DWIN32', '/DNDEBUG', '/D__forceinline=__inline', '/O2']},
        # Talon names the RenderStruct slot functions d3d_<Member> (Jupiter's rdll_RenderDLLSetup naming); the
        # Blood II atlas names them by the verified LT1 slot (docs/seed_pass/renderer.md). Pair by the slot:
        # strip the prefix, and map the two Talon member names that differ from the LT1 slot names (the
        # 'alias in Talon/Jupiter header' column of that table).
        'name_prefix_strip': ['d3d_'],
        'name_alias': {'getscreenformat': 'getbufferformat', 'unoptimizesurface': 'deoptimizesurface'},
    },
}

# Jupiter (jsj2008 tree, "Jupiter Ex build 69"): the closest surviving descendant for the parts of the LT1
# engine that AVP2-Reconstructed does not cover or covers less closely (docs/suddenattack_johnson.md section 6,
# docs/seed_pass/lineage_mining.md). Compiled per engine image, like the original: Client.exe variant with
# DE_CLIENT_COMPILE + DE_LOCAL_SERVERBIND (runtime client/kernel/model/sound/server/shared/world/... units),
# Server.dll variant with DE_SERVER_COMPILE, plus the separately built libraries (lith, stdlith, rezmgr, ltmem,
# ButeMgr) -- the same compile setup as scripts/johnsonsweep.py (VC5 SP3 /O2 /GX, VC6 fallback, DX7 headers,
# build/johnson_shim for the one VC5-incompatible header), whose objects (build/seedsweep/jupiter_<variant>,
# jupiterlibs_<variant>) are reused. One seed name for both images so that leverage.py sees a function paired
# with the same Jupiter function in both images as a dual-oracle function.
SEEDS['jupiter'] = {
    'desc': 'Jupiter (jsj2008) runtime per engine image (DE_CLIENT_COMPILE / DE_SERVER_COMPILE) + libs '
            '(lith/stdlith/rezmgr/ltmem/ButeMgr), VC5 SP3 /O2 /GX (VC6 fallback)',
    'per_module': {'Client.exe': 'client', 'Server.dll': 'server'},
    'trees': ['jupiter', 'jupiterlibs'],
    # normal runtime/* and libs/* implementation only: the legacy layers (runtime/kernel/toport, tools/shared/*)
    # are a separate seed ('jupiter_legacy')
    'exclude_units': ['kernel/toport/'],
}

# Jupiter legacy layers (docs/seed_pass/jupiter_legacy.md): older copies of engine files preserved inside the
# Jupiter tree next to the live runtime -- runtime/kernel/toport/src (port templates; stringmgr/dutil/load_pcx/
# stringhelper keep pre-Jupiter forms, bindmgr/text_mgr there are bodiless port stubs and are left out),
# tools/shared/engine (the tools' private engine snapshot: classbind, concommand, conparse, dhashtable,
# dsys_interface, bindmgr, streamsim, dtxmgr, load_pcx, ...; sys/win/streamsim.cpp is a byte copy of
# engine/streamsim.cpp), tools/shared/model and tools/shared/world (DEdit/ModelEdit libraries). Compiled per
# engine image with the 'jupiter' setup (scripts/johnsonsweep.py cfg_for(variant, 'jupiter'): VC5 SP3 /O2 /GX,
# DE_CLIENT_COMPILE / DE_SERVER_COMPILE) twice: with the live runtime headers first and with the legacy
# directories' own (older) headers first -- the layers were written against headers that are partly gone, and
# each order compiles a different subset (toport/load_pcx.cpp needs tools/shared/engine/pixelformat.h); the
# sweep keeps the better pairing per function. Objects: build/seedsweep/jupiter_legacy_<variant>[_lh].
SEEDS['jupiter_legacy'] = {
    'desc': 'Jupiter (jsj2008) legacy layers: runtime/kernel/toport/src + tools/shared/{engine,model,world}, '
            'per engine image, VC5 SP3 /O2 /GX (VC6 fallback), runtime-headers-first and legacy-headers-first',
    'per_module': {'Client.exe': 'client', 'Server.dll': 'server'},
    'legacy_layers': {
        'jlegacy_toport': 'assets/external/jupiter_jsj2008/runtime/kernel/toport/src',
        'jlegacy_tengine': 'assets/external/jupiter_jsj2008/tools/shared/engine',
        'jlegacy_tmodel': 'assets/external/jupiter_jsj2008/tools/shared/model',
        'jlegacy_tworld': 'assets/external/jupiter_jsj2008/tools/shared/world',
    },
    'legacy_include': ['assets/external/jupiter_jsj2008/tools/shared/engine',
                       'assets/external/jupiter_jsj2008/tools/shared/engine/sys/win',
                       'assets/external/jupiter_jsj2008/tools/shared/world',
                       'assets/external/jupiter_jsj2008/tools/shared/model'],
    'legacy_exclude': ['jlegacy_toport/bindmgr.cpp', 'jlegacy_toport/text_mgr.cpp', 'jlegacy_tengine/sys/'],
}


def legacy_objects(cfg, module, recompile):
    """Objects of the 'jupiter_legacy' seed: junctions build/seedsweep/ws/jlegacy_* -> the legacy directories,
    compiled with the module's Jupiter variant in both header orders; unit names are the Jupiter paths
    ('@legacy_headers' marks the legacy-headers-first build)."""
    import johnsonsweep as JS                   # lazy: johnsonsweep imports this module
    variant = cfg['per_module'][module]
    for name, target in cfg['legacy_layers'].items():
        link = os.path.normpath(os.path.join(ROOT, 'build', 'seedsweep', 'ws', name))
        if not os.path.exists(link):
            os.makedirs(os.path.dirname(link), exist_ok=True)
            subprocess.run(['cmd', '/d', '/c', 'mklink', '/J', link, os.path.normpath(os.path.join(ROOT, target))],
                           capture_output=True)
    base, _ = JS.cfg_for(variant, 'jupiter')
    objs = []
    for suffix, include in (('', base['include'] + cfg['legacy_include']), ('_lh', cfg['legacy_include'] + base['include'])):
        tcfg = dict(base, workspace={}, root='build/seedsweep/ws', srcs='jlegacy_*/**/*.cpp', exclude=cfg['legacy_exclude'],
                    include=include)
        for rel, path in compile_seed('jupiter_legacy_%s%s' % (variant, suffix), tcfg, recompile):
            layer, rest = rel.split('/', 1)
            unit = cfg['legacy_layers'][layer].split('jupiter_jsj2008/', 1)[1] + '/' + rest
            objs.append((unit + ('@legacy_headers' if suffix else ''), path))
    return objs


def per_module_objects(cfg, module, recompile):
    """Objects of a per-module seed (Jupiter): compile each tree's variant for the module (cached)."""
    if cfg.get('legacy_layers'):
        return legacy_objects(cfg, module, recompile)
    import johnsonsweep as JS                   # lazy: johnsonsweep imports this module
    variant = cfg['per_module'][module]
    objs = []
    for tree in cfg['trees']:
        tcfg, _ = JS.cfg_for(variant, tree)
        for rel, path in compile_seed('%s_%s' % (tree, variant), tcfg, recompile):
            if any(rel.startswith(x) for x in cfg.get('exclude_units', [])):
                continue
            objs.append(((tree + '/' if tree != cfg['trees'][0] else '') + rel, path))
    return objs


def seed_key(cfg, fname):
    """Name key of a seed function, with the seed's own naming conventions folded onto Blood II's."""
    k = D.name_key(fname)
    if not k:
        return k
    for p in cfg.get('name_prefix_strip', []):
        if k.startswith(p) and '::' not in k:
            k = k[len(p):]
            break
    return cfg.get('name_alias', {}).get(k, k)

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
    inc = []
    for d in cfg['include']:
        inc += [p for p in glob.glob(os.path.join(ROOT, d)) if os.path.isdir(p)]
    chain = []                                  # (label, compiler, flags, env): primary, then fallback
    for c in [cfg] + ([cfg['fallback']] if cfg.get('fallback') else []):
        env = dict(toolchain_env(c['toolchain'], cfg.get('dx', 'dx6')))
        env['INCLUDE'] = ';'.join(inc + [env['INCLUDE']])
        chain.append((c['toolchain'], tool(env, c.get('compiler', 'cl.exe')), c['flags'], env))
    root = os.path.join(ROOT, cfg['root'])
    srcs = [p for p in glob.glob(os.path.join(root, cfg['srcs']), recursive=True)
            if not any(x in p.replace('\\', '/') for x in cfg['exclude'])]
    outdir = os.path.join(ROOT, 'build', 'seedsweep', seed, 'obj')
    os.makedirs(outdir, exist_ok=True)
    used_path = os.path.join(outdir, '_toolchains.json')
    used = json.load(open(used_path)) if os.path.exists(used_path) and not recompile else {}

    def one(p):
        rel = os.path.relpath(p, root).replace(os.sep, '/')
        out = os.path.join(outdir, rel.replace('/', '__')[:-4] + '.obj')
        if os.path.exists(out) and not recompile:
            return rel, out, 0, used.get(rel, chain[0][0])
        rc = 1
        for label, cc, flags, env in chain:
            r = compiler_process.compile([cc] + flags + ['/Fo' + out, p], capture_output=True, text=True, env=env, cwd=root)
            rc = r.returncode
            if rc == 0 and os.path.exists(out):
                return rel, out, 0, label
        return rel, out, rc, None
    res = list(cf.ThreadPoolExecutor(8).map(one, srcs))
    ok = [(rel, out) for rel, out, rc, _ in res if rc == 0 and os.path.exists(out)]
    used = {rel: lab for rel, out, rc, lab in res if lab}
    json.dump(used, open(used_path, 'w'), indent=0)
    per = collections.Counter(used.values())
    print('%s: %d of %d units compiled (%s)' % (seed, len(ok), len(res), ', '.join('%s %d' % kv for kv in sorted(per.items()))))
    return ok


def seed_functions(objs, cfg=None):
    out = []
    for rel, path in objs:
        o = coff.CoffObj(open(path, 'rb').read())
        for fname, i, s0, e0 in D.obj_functions(o):
            if e0 - s0 < 6:
                continue
            ins = D.insns_obj(o, i, s0, e0)
            out.append({'unit': rel, 'name': fname, 'key': seed_key(cfg or {}, fname), 'size': e0 - s0, 'ins': ins})
    return out


def grams(ins, k=4):
    ev = ['C' if e.startswith('C:') else e for i in ins for e in i.events]
    return {'\n'.join(ev[j:j + k]) for j in range(max(len(ev) - k + 1, 1))} if ev else set()


def sweep(seed, module, sfuncs, use_names=True):
    """use_names=False: feature pairing only (precision checks against name-established truth)."""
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
        keys = [x for x in names.get(rva, '').split('|') if x] if use_names else []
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
        # Feature grams are sets; Counter's first-seen tie order used to depend on PYTHONHASHSEED.
        for k, v in sorted(votes.items(), key=lambda kv: (-kv[1], kv[0]))[:4]:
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
    ap.add_argument('--features-only', action='store_true',
                    help='no name pairing (output analysis/seedsweep/features_only/; for precision checks)')
    a = ap.parse_args(argv)
    cfg = SEEDS[a.seed]
    if not cfg.get('per_module'):
        objs = compile_seed(a.seed, cfg, a.recompile)
        sfuncs = seed_functions(objs, cfg)
        print('%d seed functions' % len(sfuncs))
    os.makedirs(os.path.join(ROOT, 'analysis', 'seedsweep'), exist_ok=True)
    for module in a.module or ['Client.exe', 'Server.dll']:
        if cfg.get('per_module'):
            sfuncs = seed_functions(per_module_objects(cfg, module, a.recompile), cfg)
            print('%d seed functions (%s variant)' % (len(sfuncs), cfg['per_module'][module]))
        inv, res = sweep(a.seed, module, sfuncs, use_names=not a.features_only)
        sub = os.path.join(ROOT, 'analysis', 'seedsweep', *(['features_only'] if a.features_only else []))
        os.makedirs(sub, exist_ok=True)
        out = os.path.join(sub, '%s__%s.json' % (a.seed, module))
        json.dump({'seed': a.seed, 'desc': cfg['desc'], 'module': module, 'features_only': a.features_only,
                   'functions': res}, open(out, 'w'), indent=0)
        tot = sum(f['size'] for f in inv)
        byc = collections.Counter()
        for v in res.values():
            byc[v['class']] += v['size']
        print('%s vs %s: %d first-party bytes' % (a.seed, module, tot))
        for c in sorted(byc, key=RANK.get):
            print('  %-26s %8d B  %5.1f %%' % (c, byc[c], 100.0 * byc[c] / tot))


if __name__ == '__main__':
    main(sys.argv[1:])
