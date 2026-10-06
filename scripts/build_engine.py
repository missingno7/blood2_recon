"""Compile the reconstructed engine translation units and strictly verify them against the shipping
engine modules.

Usage: python scripts/build_engine.py [--module Server.dll] [--tu bindmgr]

Reads recon/engine/manifest.json (modules: image, toolchain, cflags; translation units: source,
modules, expected function RVAs). Objects go to build/engine/<module>/; verification results
(scripts/engverify.py) to analysis/engine_recon_status.json (generated, git-ignored), which
scripts/atlas.py folds into the reconstruction atlas.
"""
import argparse, json, os, subprocess, sys

sys.path.insert(0, os.path.dirname(__file__))
from build import toolchain_env, tool
import engverify

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--module', action='append')
    ap.add_argument('--tu', action='append')
    a = ap.parse_args(argv)
    man = json.load(open(os.path.join(ROOT, 'recon', 'engine', 'manifest.json')))
    incs = []
    for d in man['include_dirs']:
        incs += ['/I', os.path.join(ROOT, d)]
    status_path = os.path.join(ROOT, 'analysis', 'engine_recon_status.json')
    status = json.load(open(status_path)) if os.path.exists(status_path) else {}
    rc = 0
    for mod, cfg in man['modules'].items():
        if a.module and mod not in a.module:
            continue
        env = toolchain_env(cfg['toolchain'], None)
        out = os.path.join(ROOT, 'build', 'engine', mod)
        os.makedirs(out, exist_ok=True)
        objs, expected = [], {}
        for tu in man['translation_units']:
            if mod not in tu['modules']:
                continue
            if a.tu and not any(t.lower() in tu['source'].lower() for t in a.tu):
                continue
            src = os.path.join(ROOT, tu['source'])
            obj = os.path.join(out, os.path.splitext(os.path.basename(src))[0] + '.obj')
            cmd = [tool(env, 'cl')] + cfg['cflags'].split() + incs + ['/c', '/Fo' + obj, src]
            r = subprocess.run(cmd, env=env, capture_output=True, text=True, errors='replace')
            if r.returncode:
                print('COMPILE FAILED', tu['source']); print(r.stdout[-2000:]); rc = 1; continue
            objs.append(obj)
            for fn, rv in tu.get('functions', {}).get(mod, {}).items():
                expected[fn] = int(rv, 16)
        if not objs:
            continue
        res, binds, conf = engverify.verify(os.path.join(ROOT, cfg['image']), mod, objs, expected)
        status[mod] = {'results': res, 'bindings': binds, 'conflicts': conf}
        by = {}
        for r in res:
            by[r['status']] = by.get(r['status'], 0) + r['size']
        print('%s: %s' % (mod, by))
        for r in res:
            if r['status'] not in ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT'):
                print('   %-28s %s %s' % (r['status'], r['func'][:60], '; '.join(r.get('problems', []))[:150]))
        if conf:
            print('   binding conflicts:', conf)
    json.dump(status, open(status_path, 'w'), indent=1)
    return rc


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
