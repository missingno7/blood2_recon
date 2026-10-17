"""Compile ordinary recon/engine sources with the pinned historical compiler; strict whole-module verification.
Full successful builds regenerate recon/strict_ledger.json; analysis details remain generated.
Use --root for private source trees, --module to select an image, --tu for partial builds.
"""
import argparse, json, os, subprocess, sys

sys.path.insert(0, os.path.dirname(__file__))
from build import toolchain_env, tool, compile_slot
import engverify, suites, ledgercheck

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--module', action='append')
    ap.add_argument('--tu', action='append')
    ap.add_argument('--root', help='private plain-source tree root')
    a = ap.parse_args(argv)
    engverify.ROOT = str(suites.oracle_root())
    root = os.path.abspath(a.root) if a.root else ROOT
    man = suites.manifest('engine', root)
    rc = 0
    status_path = os.path.join(root, 'analysis', 'engine_recon_status.json')
    status = json.load(open(status_path)) if os.path.exists(status_path) else {}
    for mod, cfg in man['modules'].items():
        if a.module and mod not in a.module:
            continue
        env = toolchain_env(cfg['toolchain'], None)
        out = os.path.join(root, 'build', 'engine', mod)
        os.makedirs(out, exist_ok=True)
        objs, expected, absent, ignore = [], {}, set(), set()
        lib_objs = {}                                   # library key -> [obj] (funclet layout)
        for tu in man['translation_units']:
            if mod not in tu['modules']:
                continue
            if a.tu and not any(t.lower() in tu['source'].lower() for t in a.tu):
                continue
            tu_incs = [x for d in tu.get('include_dirs', man['include_dirs']) for x in ('/I', suites.include_path(root, d))]
            src = os.path.join(root, tu['source'])
            obj = os.path.join(out, os.path.splitext(os.path.basename(src))[0] + '.obj')
            # a TU (or the library it belongs to) may override the module flags: first-party library
            # objects are built separately (StdLith, RezMgr/Lith: /GX /O2)
            lib = man.get('libraries', {}).get(tu.get('lib'), {})
            cflags = tu.get('cflags', {}).get(mod, lib.get('cflags', cfg['cflags']))
            # per-module preprocessor defines of a TU (e.g. DE_SERVER_COMPILE for the server build of a
            # source shared with the client)
            defs = []
            for d in tu.get('defines', {}).get(mod, []):
                defs += ['/D', d]
            # compiled from the source's directory by base name: the object's .file record then holds
            # only the file name, so an object does not depend on where its text lives (recon/engine or
            # a materialized seeded unit) or on the checkout path
            cmd = [tool(env, 'cl')] + cflags.split() + defs + tu_incs + ['/c', '/Fo' + obj, os.path.basename(src)]
            with compile_slot():
                r = subprocess.run(cmd, env=env, cwd=os.path.dirname(src), capture_output=True, text=True, errors='replace')
            if r.returncode:
                print('COMPILE FAILED', tu['source']); print(r.stdout[-2000:]); rc = 1; continue
            objs.append(obj)
            if tu.get('lib'):
                lib_objs.setdefault(tu['lib'], []).append(obj)
            ob = os.path.basename(obj)
            for fn, rv in tu.get('functions', {}).get(mod, {}).items():
                expected[(ob, fn)] = int(rv, 16)       # per object: file-local names repeat across TUs
            absent.update((ob, fn) for fn in tu.get('not_linked', {}).get(mod, []))
            # 'ignore': COMDAT copies this object emits whose strict proof comes from another TU (the copy
            # the linker kept was compiled elsewhere; VC5 operand order depends on TU context)
            ignore.update((ob, fn) for fn in tu.get('ignore', {}).get(mod, []))
        # EH funclet sections (.text$x) of separately built libraries: expected RVAs by layout
        for key, lobjs in lib_objs.items():
            lib = man['libraries'][key]
            win = lib.get('funclet_window', {}).get(mod)
            if win:
                fexp, fabs = engverify.funclet_layout(suites.input_path(cfg['image']), lobjs,
                                                      (int(win[0], 16), int(win[1], 16)), lib.get('link_order', []))
                for k, v in fexp.items():
                    expected.setdefault(k, v)
                absent |= fabs
        if not objs:
            continue
        image = suites.input_path(cfg['image'])
        res, binds, conf = engverify.verify(image, mod, objs, expected, absent, ignore)
        for r in res:
            if (r['obj'], r['func']) in ignore:
                r['status'] = 'IGNORED'
                r.setdefault('problems', []).append('copy not kept by the linker; proven from another TU')
        located = {}
        for r in res:
            if r['status'] in ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT') and r.get('rva'):
                located.setdefault(r['func'], int(r['rva'], 16))
        vts = engverify.check_vtables(image, objs, located, mod)
        status[mod] = {'results': res, 'bindings': binds, 'conflicts': conf,
                       'vtables': [{'vtable': v[0], 'rva': v[1], 'slots': v[2]} for v in vts]}
        by = {}
        for r in res:
            by[r['status']] = by.get(r['status'], 0) + r['size']
        print('%s: %s' % (mod, by))
        for r in res:
            if r['status'] not in ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT', 'NOT_LINKED', 'NOT_LINKED_UNCONFIRMED', 'IGNORED'):
                print('   %-28s %s %s' % (r['status'], r['func'][:60], '; '.join(r.get('problems', []))[:150]))
        for r in res:
            for n in r.get('folded_empty', []):
                print('   folded empty body accepted in %s: %s' % (r['func'][:40], n[:140]))
            for n in r.get('atlas_label_overridden', []):
                print('   atlas library label overridden in %s: %s' % (r['func'][:40], n[:160]))
        nvt = sum(1 for v in vts if isinstance(v[1], str) and v[2] and all(x[3] for x in v[2]))
        print('   vtables: %d located and fully verified of %d' % (nvt, len(vts)))
        for name, where, rows in vts:
            bad = [x for x in rows if x[3] is False]
            unk = [x for x in rows if x[3] is None]
            if bad or (unk and isinstance(where, str)):
                print('   vtable %-40s at %s mismatching %s unverified %s' % (name, where, bad, [(x[1], x[2]) for x in unk]))
        if conf:
            print('   binding conflicts:', conf)
    os.makedirs(os.path.dirname(status_path), exist_ok=True)
    json.dump(status, open(status_path, 'w'), indent=1)
    if not rc and not a.tu and not a.root:
        ledgercheck.write_build(root, 'engine', {m:v for m,v in status.items() if not a.module or m in a.module})
    return rc


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
