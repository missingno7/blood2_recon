"""Identifier ancestry: Blood II atlas names (analysis/atlas.json: held names + Shogo/sibling symbol names) that
occur as identifiers in the Sudden Attack Johnson tree but in neither Jupiter nor AVP2-Reconstructed, i.e. the
"older (LT1-like) code Johnson preserved" test at the name level.

Usage: python scripts/johnsonnames.py [--out analysis/suddenattack_names.json]

Reports, per module, how many of the atlas's (unique) function/method identifiers occur in each tree and the
Johnson-only intersection (names only; no source text).
"""
import argparse, collections, json, os, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import johnsonmap as M

ROOT = M.ROOT
ID = re.compile(r'[A-Za-z_][A-Za-z0-9_]{3,}')
EXT = ('.cpp', '.c', '.h', '.hpp', '.inl')


def idents(roots):
    s = set()
    for r in roots:
        for dp, dn, fn in os.walk(r):
            dn[:] = [d for d in dn if d != '.git']
            for n in fn:
                if n.lower().endswith(EXT):
                    s.update(ID.findall(open(os.path.join(dp, n), 'rb').read().decode('latin-1')))
    return s


def base(name):
    """last identifier of a (possibly qualified / templated) function name"""
    name = re.sub(r'<[^<>]*>', '', name or '')
    name = re.sub(r'\(.*$', '', name)
    return re.split(r'::', name)[-1].strip().lstrip('~')


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=os.path.join(ROOT, 'analysis', 'suddenattack_names.json'))
    a = ap.parse_args(argv)
    J = idents([os.path.join(M.SA, 'Johnson_Engine'), os.path.join(M.SA, 'Johnson_Libs')])
    U = idents(M.JUP)
    A = idents(M.AVP)
    print('identifiers: johnson %d jupiter %d avp2 %d' % (len(J), len(U), len(A)))
    atlas = json.load(open(os.path.join(ROOT, 'analysis', 'atlas.json')))['functions']
    res = {}
    only = collections.defaultdict(set)
    for f in atlas:
        if f['scope'] != 'RUNTIME':
            continue
        names = set()
        if f.get('name'):
            names.add(base(f['name']))
        ss = f.get('sibling_symbol') or {}
        if ss.get('demangled'):
            names.add(base(ss['demangled']))
        for n in names:
            if len(n) < 5:
                continue
            m = f['module']
            r = res.setdefault(m, collections.Counter())
            r['names'] += 1
            r['johnson'] += n in J
            r['jupiter'] += n in U
            r['avp2'] += n in A
            if n in J and n not in U and n not in A:
                r['johnson_only'] += 1
                only[m].add(n)
            if n not in J and n not in U and n not in A:
                r['in_none'] += 1
    for m, r in res.items():
        print(m, dict(r))
    json.dump({'summary': {m: dict(r) for m, r in res.items()}, 'johnson_only_names': {m: sorted(v) for m, v in only.items()}},
              open(a.out, 'w'), indent=1)


if __name__ == '__main__':
    main(sys.argv[1:])
