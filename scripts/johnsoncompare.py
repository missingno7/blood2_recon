"""Three-way comparison of seed sweeps per Blood II function: AVP2 (scripts/seedsweep.py), Jupiter (jsj2008) and
Sudden Attack Johnson (scripts/johnsonsweep.py --tree jupiter|johnson), all compiled natively with VC5 SP3 /O2 and
classified by scripts/deltaclass.py.

Usage: python scripts/johnsoncompare.py [--module Client.exe] [--variant client] [--json OUT]

Verdict per Blood II function (a seed is "closer" when its class ranks strictly better, or when both are near
classes and its semantic-event ratio is higher by >= 0.15):
  JOHNSON_BEYOND_BOTH    Johnson closer than AVP2 and than Jupiter  -> the only genuine "Johnson adds" case
  JOHNSON_VIA_JUPITER    Johnson closer than AVP2, but Jupiter is as close (Jupiter-obtainable)
  AVP2_OR_JUPITER_BETTER Johnson is not the closest seed
Output holds addresses, names, classes and numbers only.
"""
import argparse, collections, json, os, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import seedsweep as S

ROOT = S.ROOT
RANK = S.RANK
NEAR = ('STRICT_EXACT_CANDIDATE', 'NEAR_CODEGEN_ONLY', 'NEAR_LAYOUT_DELTA', 'NEAR_INLINE_OUTLINE', 'NEAR_LOCAL_DELTA')
LOCAL = RANK['NEAR_LOCAL_DELTA']


def closer(x, y):
    """is pair x strictly closer than pair y (None = no pair)?"""
    if x is None:
        return False
    rx = RANK[x['class']]
    ry = RANK[y['class']] if y else 99
    if rx != ry:
        return rx < ry
    return rx <= LOCAL and x['ratio_events'] > (y['ratio_events'] if y else 0) + 0.15


def best(a, b):
    if a is None:
        return b
    if b is None:
        return a
    return b if closer(b, a) else a


def merge(a, b):
    """union of two sweeps (engine runtime + libs): per Blood II function the closer pair"""
    out = dict(a)
    for k, v in b.items():
        if k not in out or closer(v, out[k]):
            out[k] = v
    return out


def load(path):
    return json.load(open(path))['functions'] if os.path.exists(path) else {}


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--module', default='Client.exe')
    ap.add_argument('--variant', default='client')
    ap.add_argument('--json')
    a = ap.parse_args(argv)
    sub = os.path.join(ROOT, 'analysis', 'suddenattack')
    rer = os.path.join(sub, 'avp2rerun__%s.json' % a.module)
    av = load(rer if os.path.exists(rer) else os.path.join(ROOT, 'analysis', 'seedsweep', 'avp2__%s.json' % a.module))
    jo = load(os.path.join(sub, 'johnson_%s__%s.json' % (a.variant, a.module)))
    ju = load(os.path.join(sub, 'jupiter_%s__%s.json' % (a.variant, a.module)))
    jo = merge(jo, load(os.path.join(sub, 'johnsonlibs_%s__%s.json' % (a.variant, a.module))))
    ju = merge(ju, load(os.path.join(sub, 'jupiterlibs_%s__%s.json' % (a.variant, a.module))))
    lev = {f['rva']: f for f in json.load(open(os.path.join(ROOT, 'analysis', 'leverage.json')))['functions']
           if f['module'] == a.module}
    tot = collections.Counter(); totn = collections.Counter()
    rows = []
    for rva in sorted(set(av) | set(jo) | set(ju), key=lambda x: int(x, 16)):
        A, J, U = av.get(rva), jo.get(rva), ju.get(rva)
        size = (J or A or U)['size']
        L = lev.get(rva, {})
        if closer(J, A) and closer(J, U):
            k = 'JOHNSON_BEYOND_BOTH'
        elif closer(J, A):
            k = 'JOHNSON_VIA_JUPITER'
        else:
            k = 'AVP2_OR_JUPITER_BETTER'
        tot[k] += size; totn[k] += 1
        if k != 'AVP2_OR_JUPITER_BETTER':
            f = lambda p: p and {'class': p['class'], 'ratio': p['ratio_events'], 'pairing': p['pairing'],
                                 'unit': p['seed_unit'], 'func': p['seed_func']}
            rows.append({'rva': rva, 'size': size, 'route': L.get('route', '?'), 'cluster': L.get('cluster'),
                         'name': L.get('name'), 'verdict': k, 'avp2': f(A), 'jupiter': f(U), 'johnson': f(J)})
    print('%s: Johnson vs AVP2 and Jupiter, per Blood II function (%d / %d / %d paired functions)' % (
        a.module, len(av), len(ju), len(jo)))
    for k in ('JOHNSON_BEYOND_BOTH', 'JOHNSON_VIA_JUPITER', 'AVP2_OR_JUPITER_BETTER'):
        print('  %-24s %5d funcs %8d B' % (k, totn[k], tot[k]))
    for k in ('JOHNSON_BEYOND_BOTH', 'JOHNSON_VIA_JUPITER'):
        sel = [r for r in rows if r['verdict'] == k]
        nr = [r for r in sel if r['johnson']['class'] in NEAR and r['route'] != 'STRICT']
        print('  %s: near seed on a non-strict function: %d funcs %d B' % (k, len(nr), sum(r['size'] for r in nr)))
        by = collections.Counter()
        for r in nr:
            by[(r['route'], r['johnson']['pairing'])] += r['size']
        for key, v in sorted(by.items(), key=lambda x: -x[1]):
            print('     %-24s %-10s %6d B' % (key[0], key[1], v))
    # head to head, only functions both trees paired
    h = collections.Counter(); hn = collections.Counter()
    for rva in set(jo) & set(ju):
        J, U = jo[rva], ju[rva]
        k = 'johnson_closer' if closer(J, U) else 'jupiter_closer' if closer(U, J) else 'equal'
        h[k] += J['size']; hn[k] += 1
    print('  Johnson vs Jupiter head to head (both paired: %d funcs): %s' % (
        len(set(jo) & set(ju)), ', '.join('%s %d funcs %d B' % (k, hn[k], h[k]) for k in ('johnson_closer', 'jupiter_closer', 'equal'))))
    print('  paired only by Johnson: %d funcs %d B; only by Jupiter: %d funcs %d B' % (
        len(set(jo) - set(ju)), sum(jo[r]['size'] for r in set(jo) - set(ju)),
        len(set(ju) - set(jo)), sum(ju[r]['size'] for r in set(ju) - set(jo))))
    # side result: the Jupiter family (Johnson ~ Jupiter) as the seed where AVP2 is absent or worse
    ju_rows = []
    for rva, U in ju.items():
        A = av.get(rva)
        L = lev.get(rva, {})
        if closer(U, A) and U['class'] in NEAR and L.get('route') != 'STRICT':
            ju_rows.append({'rva': rva, 'size': U['size'], 'route': L.get('route', '?'), 'cluster': L.get('cluster'),
                            'name': L.get('name'), 'unit': U['seed_unit'], 'func': U['seed_func'], 'class': U['class'],
                            'ratio': U['ratio_events'], 'pairing': U['pairing'], 'avp2_class': A and A['class']})
    print('  Jupiter (~Johnson) closer than AVP2 with a near class on a non-strict function: %d funcs %d B' % (
        len(ju_rows), sum(r['size'] for r in ju_rows)))
    byu = collections.Counter(); byc = collections.Counter()
    for r in ju_rows:
        byu[r['unit']] += r['size']
        byc[r['pairing'] == 'features'] += r['size']
    print('     name-paired (confirmed) %d B, feature-paired (unconfirmed) %d B' % (byc[False], byc[True]))
    for u, b in byu.most_common(12):
        print('     %-55s %6d B' % (u, b))
    if a.json:
        json.dump({'module': a.module, 'summary': {k: {'funcs': totn[k], 'bytes': tot[k]} for k in tot}, 'rows': rows, 'jupiter_closer_than_avp2': ju_rows},
                  open(a.json, 'w'), indent=0)


if __name__ == '__main__':
    main(sys.argv[1:])
