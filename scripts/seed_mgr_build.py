"""Seed pass (client/server/network managers): compile the back-evolved candidate TUs under
build/seedpass/managers/src and verify them strictly against Blood II 2.1 (scripts/engverify.py logic).

Usage:
  python scripts/seed_mgr_build.py [--module Server.dll] [--tu NAME] [--json OUT] [-v]

Reads build/seedpass/managers/manifest.json (same schema as recon/engine/manifest.json: translation
units with per-module expected RVAs and not_linked lists). Compile flags and toolchain per module are
taken from recon/engine/manifest.json (Server.dll /O1, Client.exe /O2, VC5 SP3) -- not modified here.
Include path: build/seedpass/managers/layouts, build/seedpass/managers/src, then the engine
reconstruction include dirs of recon/engine/manifest.json (read-only use).
Objects: build/seedpass/managers/obj/<module>/. Results: build/seedpass/managers/status.json.
This is a staging area: nothing here is adopted into recon/engine (the Server.dll worker owns that).
"""
import argparse, collections, json, os, subprocess, sys

sys.path.insert(0, os.path.dirname(__file__))
from build import toolchain_env, tool
import engverify

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
MGR = os.path.join(ROOT, 'build', 'seedpass', 'managers')


def materialise_dynarray(dst):
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    src = open(os.path.join(ROOT, 'assets', 'blood2src', 'Misc', 'Dynarray.h'), 'rb').read().replace(b'\r', b'')
    open(dst, 'wb').write(src)
    for p in sorted(os.listdir(os.path.join(ROOT, 'recon', 'patches', 'b2_21'))):
        if p.startswith(('0001', '0002')):
            patch = open(os.path.join(ROOT, 'recon', 'patches', 'b2_21', p), 'rb').read().replace(b'\r', b'')
            subprocess.run(['patch', '-p2', '--no-backup-if-mismatch', dst], input=patch, check=True,
                           cwd=os.path.dirname(dst), capture_output=True)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--module', action='append'); ap.add_argument('--tu', action='append')
    ap.add_argument('--json'); ap.add_argument('-v', action='store_true')
    ap.add_argument('--pin', action='store_true',
                    help='record the RVA of every EXACT/STRICT result as the expected RVA in the manifest')
    a = ap.parse_args(argv)
    eng = json.load(open(os.path.join(ROOT, 'recon', 'engine', 'manifest.json')))
    man = json.load(open(os.path.join(MGR, 'manifest.json')))
    incs = []
    # patched_misc: released Misc/Dynarray.h with recon/patches/b2_21/0001+0002 applied (the shipping
    # form; the engine's CMoArray<T>::Insert instantiations show the same revision), materialised by
    # scripts/seed_mgr_build.py itself when missing.
    pm = os.path.join(MGR, 'patched_misc', 'Dynarray.h')
    if not os.path.exists(pm):
        materialise_dynarray(pm)
    for d in ['build/seedpass/managers/layouts', 'build/seedpass/managers/src',
              'build/seedpass/managers/patched_misc'] + eng['include_dirs']:
        incs += ['/I', os.path.join(ROOT, d)]
    status = {}
    rc = 0
    for mod, cfg in eng['modules'].items():
        if a.module and mod not in a.module:
            continue
        env = toolchain_env(cfg['toolchain'], None)
        out = os.path.join(MGR, 'obj', mod)
        os.makedirs(out, exist_ok=True)
        objs, expected, absent = [], {}, set()
        for tu in man['translation_units']:
            if mod not in tu['modules']:
                continue
            if a.tu and not any(t.lower() in tu['source'].lower() for t in a.tu):
                continue
            src = os.path.join(ROOT, tu['source'])
            obj = os.path.join(out, os.path.splitext(os.path.basename(src))[0] + '.obj')
            defs = []
            for d in tu.get('defines', {}).get(mod, []):
                defs += ['/D', d]
            cmd = [tool(env, 'cl')] + cfg['cflags'].split() + defs + incs + ['/c', '/Fo' + obj, src]
            r = subprocess.run(cmd, env=env, capture_output=True, text=True, errors='replace')
            if r.returncode:
                print('COMPILE FAILED', tu['source']); print(r.stdout[-3000:]); rc = 1; continue
            if a.v and 'warning' in r.stdout:
                print(r.stdout[-1500:])
            objs.append(obj)
            for fn, rv in tu.get('functions', {}).get(mod, {}).items():
                expected[fn] = int(rv, 16)
            absent.update(tu.get('not_linked', {}).get(mod, []))
        if not objs:
            continue
        res, binds, conf = engverify.verify(os.path.join(ROOT, cfg['image']), mod, objs, expected, absent)
        status[mod] = {'results': res, 'bindings': binds, 'conflicts': conf}
        by = collections.Counter(); bb = collections.Counter()
        for r in res:
            by[r['status']] += 1; bb[r['status']] += r['size']
        print('%s: %s  (bytes %s)' % (mod, dict(by), dict(bb)))
        for r in res:
            print('  %-28s %5d %-50s %s %s' % (r['status'], r['size'], r['func'][:50], r.get('rva', r.get('expected')),
                                             '; '.join(r.get('problems', []))[:150]))
        if conf:
            print('  binding conflicts:', conf)
    if a.pin:
        for tu in man['translation_units']:
            stem = os.path.splitext(os.path.basename(tu['source']))[0]
            for mod, st in status.items():
                if mod not in tu['modules']:
                    continue
                fns = tu.setdefault('functions', {}).setdefault(mod, {})
                for r in st['results']:
                    if r['status'] in ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT') and r['obj'].split('.')[0] == stem:
                        fns.setdefault(r['func'], r['rva'])
        json.dump(man, open(os.path.join(MGR, 'manifest.json'), 'w'), indent=1)
    p = a.json or os.path.join(MGR, 'status.json')
    old = json.load(open(p)) if os.path.exists(p) and not a.json else {}
    old.update(status)
    json.dump(old, open(p, 'w'), indent=1)
    return rc


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
