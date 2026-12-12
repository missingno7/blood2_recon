"""Compile ordinary recon/drivers sources with the pinned historical compiler; strict whole-module verification.
Full successful builds regenerate recon/strict_ledger.json; analysis details remain generated.
Use --root for private source trees, --module to select an image, --tu for partial builds.
"""
import argparse, glob, json, os, shutil, subprocess, sys

sys.path.insert(0, os.path.dirname(__file__))
from build import toolchain_env, tool, compile_slot
import coff, engverify
import suites, ledgercheck

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
STRICT = ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')


def engverify_purecall(image):
    import pefile, re
    pe = pefile.PE(image, fast_load=True)
    ts = next(s for s in pe.sections if s.Characteristics & 0x20)
    text = ts.get_data()[:ts.Misc_VirtualSize]
    hits = [m.start() for m in re.finditer(re.escape(b'\x6a\x19\xe8') + b'....' + re.escape(b'\x83\xc4\x04\xc3'), text, re.S)]
    return ts.VirtualAddress + hits[0] if len(hits) == 1 else None


def main(argv):
    global ROOT
    ap = argparse.ArgumentParser()
    ap.add_argument('--root')
    ap.add_argument('--module', action='append')
    ap.add_argument('--tu', action='append')
    ap.add_argument('--verbose', action='store_true')
    ap.add_argument('--manifest', action='append',
                    help='default: recon/drivers/manifest*.json (one fragment per driver, merged)')
    a = ap.parse_args(argv)
    engverify.ROOT = str(suites.oracle_root())
    if a.root: ROOT = os.path.abspath(a.root)
    paths = a.manifest or sorted(glob.glob(os.path.join(ROOT, 'recon', 'drivers', 'manifest*.json')))
    man = {'modules': {}, 'include_dirs': [], 'libraries': {}, 'translation_units': []}
    for p in paths:
        m = json.load(open(p))
        man['modules'].update(m.get('modules', {}))
        man['include_dirs'] += m.get('include_dirs', [])
        man['libraries'].update(m.get('libraries', {}))
        man['translation_units'] += m.get('translation_units', [])
    rc = 0
    status_path = os.path.join(ROOT, 'analysis', 'drivers_recon_status.json')
    status = json.load(open(status_path)) if os.path.exists(status_path) else {}
    for mod, cfg in man['modules'].items():
        if a.module and mod not in a.module:
            continue
        env = toolchain_env(cfg['toolchain'], cfg.get('dx'))
        out = os.path.join(ROOT, 'build', 'drivers', mod)
        os.makedirs(out, exist_ok=True)
        objs, expected, absent, ignore = [], {}, set(), set()
        lib_objs = {}                                   # library key -> [obj] (EH funclet layout)
        for tu in man['translation_units']:
            if mod not in tu['modules']:
                continue
            if a.tu and not any(t.lower() in tu['source'].lower() for t in a.tu):
                continue
            dirs = cfg.get('include_dirs', []) + tu.get('include_dirs', man.get('include_dirs', []))
            tu_incs = [x for d in dirs for x in ('/I', suites.include_path(ROOT, d))]
            src = os.path.join(ROOT, tu['source'])
            lib = man.get('libraries', {}).get(tu.get('lib'), {})
            cflags = tu.get('cflags', {}).get(mod, lib.get('cflags', cfg['cflags']))
            for d in lib.get('include_dirs', []):
                tu_incs = ['/I', os.path.join(ROOT, d)] + tu_incs
            defs = []
            for d in tu.get('defines', {}).get(mod, []):
                defs += ['/D', d]
            obj = os.path.join(out, tu.get('obj', os.path.splitext(os.path.basename(src))[0] + '.obj'))
            # compiled from the source's directory by base name (object .file record = file name only)
            cmd = [tool(env, 'cl')] + cflags.split() + defs + tu_incs + ['/c', '/Fo' + obj, os.path.basename(src)]
            with compile_slot():
                r = subprocess.run(cmd, env=env, cwd=os.path.dirname(src), capture_output=True, text=True, errors='replace')
            if r.returncode:
                print('COMPILE FAILED', tu['source']); print(r.stdout[-3000:]); rc = 1; continue
            if a.verbose and 'warning' in r.stdout:
                print(r.stdout[-1500:])
            objs.append(obj)
            if tu.get('lib'):
                lib_objs.setdefault(tu['lib'], []).append(obj)
            ob = os.path.basename(obj)
            for fn, rv in tu.get('functions', {}).get(mod, {}).items():
                expected[(ob, fn)] = int(rv, 16)
            absent.update((ob, fn) for fn in tu.get('not_linked', {}).get(mod, []))
            ignore.update((ob, fn) for fn in tu.get('ignore', {}).get(mod, []))
        # EH funclet sections (.text$x) are laid out per library/project in link order inside a window
        for key, lobjs in lib_objs.items():
            lib = man['libraries'].get(key, {})
            win = lib.get('funclet_window', {}).get(mod)
            if win:
                fexp, fabs = engverify.funclet_layout(suites.input_path(cfg['image']), lobjs,
                                                      (int(win[0], 16), int(win[1], 16)), lib.get('link_order', []))
                for k, v in fexp.items():
                    expected.setdefault(k, v)
                absent |= fabs
        # authentic CRT members (ORIGINAL_BINARY_LIBRARY) verified alongside: proves the identity of CRT
        # functions the inventory does not name (e.g. operator delete, which identical-code folding shares
        # with first-party free() wrappers), so that folded bindings can be accepted
        for spec in cfg.get('crt_objects', []):
            libp, member = spec.rsplit(':', 1)
            lib = suites.input_path(libp)
            for name, body in coff.read_archive(open(lib, 'rb').read()):
                if name.replace(chr(92), '/').lower().endswith('/' + member.lower()):
                    crt = os.path.join(out, 'crt_' + member)
                    open(crt, 'wb').write(body)
                    objs.append(crt)
                    for fn, rv in cfg.get('crt_functions', {}).items():
                        expected[(os.path.basename(crt), fn)] = int(rv, 16)
                    break
            else:
                print('CRT member not found:', spec); rc = 1
        if not objs:
            continue
        image = suites.input_path(cfg['image'])
        # The inventory's library matcher can name a first-party function after a byte-similar CRT
        # function (softsnd.dll 0x19a0 'is' __getmbcp). A library name is dropped where the manifest
        # places a first-party function of a verified object and that name is not the function's own
        # symbol (reported; the strict check of that function itself still decides).
        fp_rvas = {rv: fn for (ob, fn), rv in expected.items() if not ob.startswith('crt_')}
        orig_lan = engverify.load_atlas_names

        def lan(module, _orig=orig_lan):
            names = _orig(module)
            for rv in [r for r in names if r in fp_rvas]:
                if not engverify.lib_name_ok(names[rv], fp_rvas[rv]):
                    print('   library name %s at %#x overridden by first-party %s' % ('|'.join(names[rv][:2]), rv, fp_rvas[rv][:60]))
                    del names[rv]
            return names
        engverify.load_atlas_names = lan
        try:
            res, binds, conf = engverify.verify(image, mod, objs, expected, absent, ignore)
        finally:
            engverify.load_atlas_names = orig_lan
        # Imports whose export names are themselves decorated (ima.dll: IMUSIC25.DLL exports
        # "_AllocAAEngine2@8"): engverify compares the undecorated symbol with the IAT name; accept the
        # IAT entry when it equals the full decorated name (same DLL function, proven by name).
        for r in res:
            if r['status'] != 'CODEGEN_EQUIVALENT' or 'checks' not in r:
                continue
            fixed, still = [], []
            for c in r['checks']:
                nm, tgt, what = c
                if nm.startswith('__imp_') and what == 'import mismatch: ' + nm[len('__imp_'):]:
                    fixed.append((nm, tgt, 'import ok (decorated export name)'))
                else:
                    fixed.append(c)
            r['checks'] = fixed
            pr = [p for p in r.get('problems', []) if not any(
                p.startswith(nm + ': import mismatch: ' + nm[len('__imp_'):]) for nm, _, _ in fixed if nm.startswith('__imp_'))]
            if not pr and len(pr) != len(r.get('problems', [])):
                r['status'] = 'EXACT_MATCH' if r.get('raw_equal') else 'FUNCTION_MATCH_STRICT'
            r['problems'] = pr
        for r in res:
            if (r['obj'], r['func']) in ignore:
                r['status'] = 'IGNORED'
                r.setdefault('problems', []).append('copy not kept by the linker; proven from another TU')
        located = {}
        for r in res:
            if r['status'] in STRICT and r.get('rva'):
                located.setdefault(r['func'], int(r['rva'], 16))
        # the CRT's _purecall is not named by the inventory in these images: locate it by its bytes (VC5
        # LIBCMT: push 19h; call _amsg_exit; add esp,4; ret) when it is unique, so that vtables with
        # pure virtual slots can be placed
        pc = engverify_purecall(image)
        if pc is not None:
            located.setdefault('__purecall', pc)
        vts = engverify.check_vtables(image, objs, located, mod)
        status[mod] = {'results': res, 'bindings': binds, 'conflicts': conf,
                       'vtables': [{'vtable': v[0], 'rva': v[1], 'slots': v[2]} for v in vts]}
        by, n = {}, {}
        for r in res:
            by[r['status']] = by.get(r['status'], 0) + r['size']
            n[r['status']] = n.get(r['status'], 0) + 1
        print('%s: bytes %s functions %s' % (mod, by, n))
        # coverage of the inventory's first-party functions (analysis/engine_functions.json): a function
        # is strictly reconstructed when a strict first-party COMDAT starts at its RVA (CRT objects
        # verified alongside are not counted)
        inv = os.path.join(ROOT, 'analysis', 'engine_functions.json')
        if os.path.exists(inv):
            fp = {int(f['rva'], 16): f['size'] for f in json.load(open(inv))['functions']
                  if f['module'] == mod and suites.inventory_state(f, cfg) != 'THIRD_PARTY_EXTERNAL'}
            spans = [(int(r['rva'], 16), int(r['rva'], 16) + r['size']) for r in res
                     if r['status'] in STRICT and r.get('rva') and not r['obj'].startswith('crt_')]
            sr = {rv for rv, sz in fp.items() if any(lo <= rv and rv + sz <= hi for lo, hi in spans)}
            cov = sum(sz for rv, sz in fp.items() if rv in sr)
            status[mod]['coverage'] = {'first_party_bytes': sum(fp.values()), 'strict_bytes': cov,
                                       'strict_functions': len([rv for rv in fp if rv in sr]),
                                       'first_party_functions': len(fp)}
            print('   inventory first-party: %d B in %d functions; strictly reconstructed %d B (%d functions); '
                  'unresolved %d B' % (sum(fp.values()), len(fp), cov, len([rv for rv in fp if rv in sr]),
                                       sum(fp.values()) - cov))
        for r in res:
            if r['status'] not in STRICT + ('NOT_LINKED', 'NOT_LINKED_UNCONFIRMED', 'IGNORED') or a.verbose:
                print('   %-28s %-8s %-50s %s' % (r['status'], r.get('rva') or r.get('expected') or '', r['func'][:50],
                                               '; '.join(r.get('problems', []))[:160]))
        for r in res:
            for nn in r.get('folded_empty', []):
                print('   folded empty body accepted in %s: %s' % (r['func'][:40], nn[:140]))
        nvt = sum(1 for v in vts if isinstance(v[1], str) and v[2] and all(x[3] for x in v[2]))
        print('   vtables: %d located and fully verified of %d' % (nvt, len(vts)))
        for name, where, rows in vts:
            bad = [x for x in rows if x[3] is False]
            unk = [x for x in rows if x[3] is None]
            if bad or (unk and isinstance(where, str)) or not isinstance(where, str):
                print('   vtable %-40s at %s mismatching %s unverified %s' % (name, where, bad, [(x[1], x[2]) for x in unk]))
        if conf:
            print('   binding conflicts:', conf)
    os.makedirs(os.path.dirname(status_path), exist_ok=True)
    # re-read before writing: only the modules built by this run are replaced
    cur = json.load(open(status_path)) if os.path.exists(status_path) else {}
    cur.update({k: v for k, v in status.items() if not a.module or k in a.module})
    json.dump(cur, open(status_path, 'w'), indent=1)
    if not rc and not a.tu and not a.root:
        ledgercheck.write_build(ROOT, 'drivers', {m:v for m,v in status.items() if not a.module or m in a.module})
    return rc


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
