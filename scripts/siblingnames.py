"""Propagate original function names from sibling binaries to Blood II 2.1 through unique
function-level correspondences (scripts/nearmap.py).

Usage: python scripts/siblingnames.py
For every analysis/nearmap/<MODULE>__<BUILD>.json: discover the sibling's functions, harvest the
sibling's RETURN_ERROR names (same detector as scripts/errnames.py), and for each NEAR_UNIQUE pair
record the sibling's name. A propagated name is evidence class SIBLING_BINARY_NAME (the name existed
in a sibling build of the same engine lineage; the Blood II function corresponds by near-identity),
weaker than a Blood II RETURN_ERROR name. Output: analysis/sibling_names.json (generated).
"""
import collections, glob, json, os, sys

sys.path.insert(0, os.path.dirname(__file__))
import x86disc, errnames

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))


def sibling_errnames(path):
    img = x86disc.PEImg(path)
    bodies = x86disc.discover(img)[0]
    funcs = [{'rva': hex(r), 'size': f.end - r} for r, f in bodies.items() if f.end > r]
    old = errnames.ROOT
    r = errnames.scan_path(path, funcs)
    return r


def main():
    out, summary = {}, []
    b2names = json.load(open(os.path.join(ROOT, 'analysis', 'engine_errnames.json')))
    cache = {}
    for nm in sorted(glob.glob(os.path.join(ROOT, 'analysis', 'nearmap', '*.json'))):
        d = json.load(open(nm))
        if d['sibling'] not in cache:
            cache[d['sibling']] = sibling_errnames(d['sibling'])
        sn = cache[d['sibling']]
        sfun = (sn or {}).get('functions', {})
        mine = ((b2names.get(d['module']) or {}).get('functions') or {})
        new = agree = differ = 0
        nb = 0
        for rva, m in d['functions'].items():
            if m['class'] != 'NEAR_UNIQUE':
                continue
            c = sfun.get(m['sibling_rva'])
            if not c or len(c) != 1:
                continue
            name = next(iter(c))
            mine_c = mine.get(rva)
            rec = out.setdefault(d['module'], {}).setdefault(rva, [])
            rec.append({'name': name, 'build': d['build'], 'sibling_rva': m['sibling_rva'], 'score': m['score']})
            if mine_c and len(mine_c) == 1:
                if next(iter(mine_c)) == name:
                    agree += 1
                else:
                    differ += 1
            else:
                new += 1; nb += m['size']
        summary.append((d['module'], d['build'], (sn or {}).get('sites', 0), agree, differ, new, nb))
        print('%-11s <- %-14s sibling RETURN_ERROR sites %4d | agree %3d | differ %3d | NEW names %3d (%d bytes)' % summary[-1])
    json.dump(out, open(os.path.join(ROOT, 'analysis', 'sibling_names.json'), 'w'), indent=1)


if __name__ == '__main__':
    main()
