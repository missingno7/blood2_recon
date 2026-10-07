"""Compile the reconstructed renderer translation units (Intel C/C++; toolchain per module in the manifest: 2.1 = ICL 3.0 P98309,
SDK 24.2a oracles = ICL 2.4 P98012) and strictly verify them against the shipping renderers (d3d.ren, soft.ren).

Usage:
  python scripts/build_renderer.py [--module d3d.ren] [--tu d3d_surface] [--verbose]
  python scripts/build_renderer.py --rank [--variants "-O1 -Qip;-O2 -Qip;..."]   (compiler-flag ranking)
  python scripts/build_renderer.py --rank --variants "intel_cc_2.4:-O1 -Qip;intel_cc_3.0:-O1 -Qip"
                                   (a 'TOOLCHAIN:' prefix selects scripts/env/<TOOLCHAIN>.cmd for that variant only;
                                    unprefixed variants use the module's manifest toolchain, as before)

Reads recon/renderer/manifest.json:
  modules            image, toolchain (scripts/env/<toolchain>.cmd), dx (DirectX SDK tree for the env script),
                     compiler (icl.exe), cflags, defines
  include_dirs       repository-relative include directories
  translation_units  source (path under the repository, or a file of a seeded unit with "seeded": UNIT),
                     modules, functions {module: {name: rva}} (name = the plain function name or the decorated
                     symbol, or 're:REGEX' for the one object symbol matching it -- compiler-generated names
                     with a hash such as Intel's static initialiser / atexit destructor stubs), cflags {module: flags} (per-TU override), defines {module: [...]}, not_linked {module: [...]},
                     object (object file name when one source is compiled more than once, e.g. with different
                     defines), include_dirs (TU-only include directories, searched after the manifest's),
                     seeded_includes ([UNIT]: a seeded unit of headers, materialized and searched first),
                     toolchain {module: env script} + compiler {module: exe} (a first-party library object built by
                     another compiler, e.g. StdLith's struct_bank.cpp by Visual C++ 5.0; default: the module's)
Strict verification is scripts/engverify.py verify() + check_vtables(), unchanged (the same rules as the engine:
EXACT_MATCH / FUNCTION_MATCH_STRICT need identical bytes and every relocation proven -- imports by IAT name,
literals by contents, other symbols by a bijective symbol <-> address binding across all verified objects).
Objects go to build/renderer/<module>/; results to analysis/renderer_recon_status.json (generated).
Verification uses copies of the objects (build/renderer/<module>/verify/) whose data-section symbols (.data1 = Intel's
per-object FP constant pool, .data, .bss, .rdata) are renamed per object (qualified_copy): they are file-local symbols,
which engverify qualifies by object except for '.'-names; nothing else changes.

--rank compiles every TU of each module with each flag variant (default: VARIANTS) and reports the strict
bytes per variant (the tcrank idea for the renderers: which measured nearby compiler setting reproduces each
function); it writes nothing under analysis/.
"""
import argparse, collections, glob, json, os, shutil, struct, subprocess, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from build import toolchain_env, tool
import coff, engverify
import deltaclass as D
from objmatch import patterns

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
STRICT = ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')
VARIANTS = ['-O1 -Qip', '-O2 -Qip', '-O1', '-O2', '-O2 -G5 -Qip', '-Od']


def load_manifest(paths=None):
    paths = paths or sorted(glob.glob(os.path.join(ROOT, 'recon', 'renderer', 'manifest*.json')))
    man = {'modules': {}, 'include_dirs': [], 'translation_units': []}
    for p in paths:
        m = json.load(open(p))
        man['modules'].update(m.get('modules', {}))
        man['include_dirs'] += m.get('include_dirs', [])
        man['translation_units'] += m.get('translation_units', [])
    return man


def unit_dir(unit, cache={}):
    """Materialize recon/seeded/<unit> into build/renderer/seeded/<unit> (not build/seeded: that tree belongs
    to the engine build); same procedure as scripts/materialize_seeded.py materialize()."""
    if unit in cache:
        return cache[unit]
    import materialize_seeded as ms
    src = os.path.join(ms.SEEDED, unit)
    dst = os.path.join(ROOT, 'build', 'renderer', 'seeded', unit)
    meta = json.load(open(os.path.join(src, 'seed.json')))
    base_repo = os.path.join(ROOT, meta['base_repo'])
    if os.path.exists(dst):
        shutil.rmtree(dst)
    os.makedirs(dst)
    edits = json.load(open(os.path.join(src, 'edits.json'), encoding='latin-1'))
    for f, info in meta['files'].items():
        os.makedirs(os.path.dirname(os.path.join(dst, f)) or dst, exist_ok=True)
        if not info['base']:
            shutil.copyfile(os.path.join(src, 'own', f), os.path.join(dst, f))
            continue
        bp = os.path.join(base_repo, info['base'])
        if ms.sha(bp) != info['base_sha256']:
            raise SystemExit('base file changed: %s' % bp)
        ex = {}
        for ep_rel, h in info.get('extra_bases', {}).items():
            ep = os.path.join(base_repo, ep_rel)
            if ms.sha(ep) != h:
                raise SystemExit('base file changed: %s' % ep)
            ex[ep_rel] = ms.lines(ep)
        with open(os.path.join(dst, f), 'w', encoding='latin-1', newline='') as g:
            g.writelines(ms.apply_ops(ms.lines(bp), edits[f], ex))
    bad = [f for f, info in meta['files'].items() if ms.sha(os.path.join(dst, f)) != info['sha256']]
    if bad:
        raise SystemExit('materialized %s differs from the verified candidate: %s' % (unit, bad))
    cache[unit] = dst
    return dst


def parse_variant(v):
    """A --rank variant is 'FLAGS' or 'TOOLCHAIN:FLAGS' (TOOLCHAIN = scripts/env/<name>.cmd, e.g.
    'intel_cc_3.0:-O1 -Qip'); without a prefix the module's manifest toolchain is used (default behaviour)."""
    v = v.strip()
    head, sep, rest = v.partition(':')
    if sep and head and not head.startswith('-') and not head.startswith('/') and ' ' not in head:
        return head, rest.strip()
    return None, v


def compile_module(mod, cfg, man, out, tus, flags_override=None, verbose=False, toolchain=None):
    """Compile the TUs of one module; returns [(tu, obj)] and the failures. `toolchain` overrides the
    manifest's toolchain (env script name) for this compile only."""
    env = toolchain_env(toolchain or cfg['toolchain'], cfg.get('dx'))
    cc = tool(env, cfg.get('compiler', 'icl.exe'))
    incs = []
    for d in man['include_dirs'] + cfg.get('include_dirs', []):
        incs += ['/I', os.path.join(ROOT, d)]
    done, failed = [], []
    for tu in tus:
        # A TU may name its own toolchain per module ('toolchain': {module: env script}, 'compiler': {module: exe}):
        # first-party library objects the renderers link (StdLith.lib, built by Microsoft Visual C++ 5.0 like the
        # engine's copy) are compiled with that toolchain; everything else uses the module's (Intel C/C++) one.
        tu_tc = tu.get('toolchain', {}).get(mod)
        if tu_tc and not flags_override:
            tu_env = toolchain_env(tu_tc, cfg.get('dx'))
            tu_cc = tool(tu_env, tu.get('compiler', {}).get(mod, 'cl.exe'))
        else:
            tu_env, tu_cc = env, cc
        if tu.get('seeded'):
            udir = unit_dir(tu['seeded'])
            src = os.path.join(udir, tu['source'])
            tu_incs = ['/I', udir] + incs
        else:
            src = os.path.join(ROOT, tu['source'])
            tu_incs = list(incs)
        for d in tu.get('include_dirs', []):
            tu_incs += ['/I', os.path.join(ROOT, d)]
        for u in tu.get('seeded_includes', []):
            tu_incs = ['/I', unit_dir(u)] + tu_incs
        flags = flags_override or tu.get('cflags', {}).get(mod, cfg['cflags'])
        defs = []
        for d in cfg.get('defines', []) + tu.get('defines', {}).get(mod, []):
            defs += ['/D' + d]
        obj = os.path.join(out, (tu.get('object') or os.path.splitext(os.path.basename(src))[0]) + '.obj')
        if os.path.exists(obj):
            os.remove(obj)
        cmd = [tu_cc] + flags.split() + defs + tu_incs + ['/c', '/Fo' + obj, os.path.basename(src)]
        r = subprocess.run(cmd, env=tu_env, cwd=os.path.dirname(src), capture_output=True, text=True, errors='replace')
        if r.returncode or not os.path.exists(obj):
            failed.append((tu['source'], (r.stdout + r.stderr)[-3000:]))
            continue
        if verbose and 'warning' in r.stdout.lower():
            print(r.stdout[-1500:])
        done.append((tu, obj))
    return done, failed


def expectations(mod, done):
    """Map the manifest's function names to the objects' symbols: {(obj, symbol): rva}, absent set."""
    expected, absent, missing = {}, set(), []
    for tu, obj in done:
        o = coff.CoffObj(open(obj, 'rb').read())
        syms = [f[0] for _, _, funcs, _, _ in patterns(o) for f in funcs[:1]]
        ob = os.path.basename(obj)

        def resolve(name):
            if name in syms:
                return name
            if name.startswith('re:'):
                # compiler-generated names that carry a per-path / per-compile hash (Intel C/C++ static
                # initialiser '___sti__<file>_<hash>' and its atexit destructor stub '__<hex>'): the unique
                # symbol of the object matching the regular expression (name lookup only)
                import re
                hits = [s for s in syms if re.match(name[3:], s)]
                return hits[0] if len(hits) == 1 else None
            hits = [s for s in syms if D.name_key(s) == D.name_key(name)]
            return hits[0] if len(hits) == 1 else None
        for name, rva in tu.get('functions', {}).get(mod, {}).items():
            s = resolve(name)
            if s is None:
                missing.append(name)
                continue
            expected[(ob, s)] = int(rva, 16)
        for name in tu.get('not_linked', {}).get(mod, []):
            s = resolve(name)
            if s:
                absent.add((ob, s))
    return expected, absent, missing


def qualified_copy(obj, tag):
    """A copy of OBJ whose data-section symbols (.data1, .data, .bss, .rdata: the section-definition symbols that
    Intel C/C++ relocations use for its per-object FP constant pool '.data1' and file-local data) carry a name
    unique to this object ('.<tag>' + section initial). These symbols are file-local (storage class 3) like the
    statics engverify qualifies with the object name; engverify leaves '.'-names unqualified (VC5 objects never
    reference such a section from two objects), so without this the one name '.data1' of several Intel objects
    would have to bind to several image addresses. Each object's section still has to bind to exactly one image
    address (bijection unchanged); code sections and every other symbol are untouched."""
    data = bytearray(open(obj, 'rb').read())
    _, nsec, _, symptr, nsym, opt, _ = struct.unpack_from('<HHIIIHH', data, 0)
    secnames = []
    for i in range(nsec):
        secnames.append(bytes(data[20 + opt + i * 40:28 + opt + i * 40]).rstrip(b'\0'))
    i = 0
    while i < nsym:
        o = symptr + i * 18
        name = bytes(data[o:o + 8])
        secnum, cls, naux = struct.unpack_from('<h', data, o + 12)[0], data[o + 16], data[o + 17]
        nm = name.rstrip(b'\0')
        if cls == 3 and secnum > 0 and nm in (b'.data1', b'.data', b'.bss', b'.rdata') and \
                secnames[secnum - 1] == nm:
            new = ('.%s%s' % (tag, nm[1:2].decode())).encode()[:8]
            data[o:o + 8] = new.ljust(8, b'\0')
        i += 1 + naux
    out = os.path.join(os.path.dirname(obj), 'verify')
    os.makedirs(out, exist_ok=True)
    path = os.path.join(out, os.path.basename(obj))
    open(path, 'wb').write(bytes(data))
    return path


def verify(mod, cfg, done):
    expected, absent, missing = expectations(mod, done)
    image = os.path.join(ROOT, cfg['image'])
    objs = [qualified_copy(o, '%03d' % k) for k, (_, o) in enumerate(done)]
    res, binds, conf = engverify.verify(image, mod, objs, expected, absent)
    return res, binds, conf, expected, missing


def coverage(mod, res):
    inv = os.path.join(ROOT, 'analysis', 'engine_functions.json')
    if not os.path.exists(inv):
        return None
    fp = {int(f['rva'], 16): f['size'] for f in json.load(open(inv))['functions']
          if f['module'] == mod and f['state'] != 'THIRD_PARTY_EXTERNAL'}
    spans = [(int(r['rva'], 16), int(r['rva'], 16) + r['size']) for r in res if r['status'] in STRICT and r.get('rva')]
    sr = {rv for rv, sz in fp.items() if any(lo <= rv and rv + sz <= hi for lo, hi in spans)}
    return {'first_party_bytes': sum(fp.values()), 'first_party_functions': len(fp),
            'strict_bytes': sum(fp[rv] for rv in sr), 'strict_functions': len(sr)}


def oracle_crosscheck(man, status):
    """For a module that is the second oracle of a target ('oracle_of'): every function that is strict on the
    oracle but not on the target is characterised by scripts/deltaclass.py between the two SHIPPING functions
    (target build vs oracle build). Identical semantic events (NEAR_CODEGEN_ONLY) mean the source text proven on
    the oracle also explains the target up to code generation -> 'COMPILER_VARIANT_CANDIDATE' (a separate label;
    the target's strict status is not changed). Written to status[target]['oracle_crosscheck']."""
    for omod, ocfg in man['modules'].items():
        tmod = ocfg.get('oracle_of')
        if not tmod or omod not in status or tmod not in status:
            continue
        tcfg = man['modules'][tmod]
        tres = {r['func']: r for r in status[tmod]['results']}
        timg = os.path.join(ROOT, tcfg['image'])
        oimg = os.path.join(ROOT, ocfg['image'])
        rows = []
        for r in status[omod]['results']:
            t = tres.get(r['func'])
            if not t or r['status'] not in STRICT:
                continue
            row = {'func': r['func'], 'oracle': omod, 'oracle_rva': r['rva'], 'oracle_status': r['status'],
                   'target_status': t['status'], 'target_rva': t.get('rva') or t.get('expected')}
            if t['status'] not in STRICT and row['target_rva']:
                trva, orva = int(row['target_rva'], 16), int(r['rva'], 16)
                A = D.insns_pe(timg, trva, t['size'], D.atlas_names(tmod))
                B = D.insns_pe(oimg, orva, r['size'], None)
                c = D.classify(A, B, asserted=True)
                row.update({'shipping_delta': c['class'], 'ratio_events': c['ratio_events'], 'flags': c['flags'],
                            'label': 'COMPILER_VARIANT_CANDIDATE' if c['class'] in ('STRICT_EXACT_CANDIDATE', 'NEAR_CODEGEN_ONLY')
                            else 'SOURCE_OR_COMPILER_DELTA'})
            rows.append(row)
        status[tmod]['oracle_crosscheck'] = rows
        cv = [x for x in rows if x.get('label') == 'COMPILER_VARIANT_CANDIDATE']
        print('%s vs oracle %s: %d functions strict on the oracle; %d strict on %s too; %d more differ from the '
              'oracle build only by code generation (COMPILER_VARIANT_CANDIDATE, %d B)'
              % (tmod, omod, len(rows), sum(1 for x in rows if x['target_status'] in STRICT), tmod, len(cv),
                 sum(tres[x['func']]['size'] for x in cv)))
        for x in rows:
            if x.get('shipping_delta'):
                print('   %-34s target %-10s shipping delta %-24s %s' % (D.name_key(x['func']), x['target_status'][:10],
                                                                     x['shipping_delta'], x['label']))


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--module', action='append')
    ap.add_argument('--tu', action='append')
    ap.add_argument('--verbose', action='store_true')
    ap.add_argument('--rank', action='store_true', help='rank compiler flag variants (no status written)')
    ap.add_argument('--variants', help='";"-separated flag variants for --rank')
    a = ap.parse_args(argv)
    man = load_manifest()
    rc = 0
    status_path = os.path.join(ROOT, 'analysis', 'renderer_recon_status.json')
    status = {}
    for mod, cfg in man['modules'].items():
        if a.module and mod not in a.module:
            continue
        tus = [tu for tu in man['translation_units'] if mod in tu['modules']
               and (not a.tu or any(t.lower() in tu['source'].lower() for t in a.tu))]
        if not tus:
            continue
        out = os.path.join(ROOT, 'build', 'renderer', mod)
        os.makedirs(out, exist_ok=True)
        if a.rank:
            variants = a.variants.split(';') if a.variants else VARIANTS
            base = cfg['cflags'].split()
            base = [f for f in base if not (f.startswith('-O') or f.startswith('/O') or f in ('-Qip', '-G5', '/G5', '-G6'))]
            per_fn = collections.defaultdict(dict)
            print('%s: flag ranking over %d TU(s)' % (mod, len(tus)))
            for v in variants:
                vtc, vflags = parse_variant(v)
                if vtc and not os.path.exists(os.path.join(ROOT, 'scripts', 'env', vtc + '.cmd')):
                    print('  %-16s no env script scripts/env/%s.cmd -- skipped' % (v, vtc)); continue
                vout = os.path.join(out, 'rank_' + (vtc + '_' if vtc else '') +
                                    vflags.replace('-', '').replace(' ', '_').replace('/', ''))
                os.makedirs(vout, exist_ok=True)
                done, failed = compile_module(mod, cfg, man, vout, tus, flags_override=' '.join(base + vflags.split()),
                                              toolchain=vtc)
                if failed:
                    print('  %-16s compile failed: %s' % (v, failed[0][0])); continue
                res, _, _, expected, _ = verify(mod, cfg, done)
                exp_syms = {s for (_, s) in expected}
                b = sum(r['size'] for r in res if r['status'] in STRICT and r['func'] in exp_syms)
                n = sum(1 for r in res if r['status'] in STRICT and r['func'] in exp_syms)
                for r in res:
                    if r['func'] in exp_syms:
                        per_fn[r['func']][v] = r['status'] in STRICT
                print('  %-16s strict %3d fn %6d B (of %d expected functions)' % (v, n, b, len(exp_syms)))
            only = collections.defaultdict(list)
            for fn, d in per_fn.items():
                ok = [v for v, s in d.items() if s]
                if len(ok) == 1:
                    only[ok[0]].append(fn)
            for v, fns in only.items():
                print('  only %-12s: %s' % (v, ', '.join(D.name_key(f) for f in fns)))
            continue
        done, failed = compile_module(mod, cfg, man, out, tus, verbose=a.verbose)
        for src, txt in failed:
            print('COMPILE FAILED', src); print(txt); rc = 1
        if not done:
            continue
        res, binds, conf, expected, missing = verify(mod, cfg, done)
        located = {r['func']: int(r['rva'], 16) for r in res if r['status'] in STRICT and r.get('rva')}
        vts = engverify.check_vtables(os.path.join(ROOT, cfg['image']), [o for _, o in done], located, mod)
        by, n = collections.Counter(), collections.Counter()
        for r in res:
            by[r['status']] += r['size']
            n[r['status']] += 1
        print('%s: bytes %s functions %s' % (mod, dict(by), dict(n)))
        cov = coverage(mod, res)
        if cov and cov['first_party_bytes']:
            print('   inventory first-party: %d B in %d functions; strictly reconstructed %d B (%d functions)'
                  % (cov['first_party_bytes'], cov['first_party_functions'], cov['strict_bytes'], cov['strict_functions']))
        if missing:
            print('   manifest functions not found in the objects:', missing)
        exp_syms = {s: rv for (_, s), rv in expected.items()}
        for r in res:
            if r['status'] not in STRICT + ('NOT_LINKED',) or a.verbose:
                print('   %-28s %-8s %-46s %s' % (r['status'], r.get('rva') or r.get('expected') or '', r['func'][:46],
                                                 '; '.join(r.get('problems', []))[:200]))
        if conf:
            print('   binding conflicts:', conf)
        status[mod] = {'results': res, 'bindings': binds, 'conflicts': conf, 'coverage': cov,
                       'vtables': [{'vtable': v[0], 'rva': v[1], 'slots': v[2]} for v in vts]}
        if cov and not cov['first_party_bytes']:
            del status[mod]['coverage']
    if not a.rank:
        oracle_crosscheck(man, status)
    if not a.rank:
        cur = json.load(open(status_path)) if os.path.exists(status_path) else {}
        cur.update(status)
        os.makedirs(os.path.dirname(status_path), exist_ok=True)
        json.dump(cur, open(status_path, 'w'), indent=1)
    return rc


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
