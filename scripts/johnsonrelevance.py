"""Per Blood II cluster (analysis/leverage.json): is the Sudden Attack Johnson tree a better or additional seed?

Usage: python scripts/johnsonrelevance.py [--top 40] [--json analysis/suddenattack/relevance.json]

For every leverage cluster with non-strict bytes in Client.exe / Server.dll (renderers report ancestry only, see
scripts/johnsonstrings.py): Johnson counterpart file(s) by TU label (class from scripts/johnsonmap.py, similarity to
Jupiter / AVP2), and the near-seed bytes the three compiled sweeps give (AVP2 re-run, Jupiter, Johnson) on the
cluster's non-strict functions, plus the bytes where Johnson is strictly closer than both.
Inputs: analysis/leverage.json, analysis/suddenattack/{avp2rerun,jupiter_client,johnson_client,...}__*.json,
analysis/suddenattack_johnson.json. Output: numbers and paths only.
"""
import argparse, collections, json, os, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import seedsweep as S
from johnsoncompare import closer, merge, NEAR

ROOT = S.ROOT
SUB = os.path.join(ROOT, 'analysis', 'suddenattack')
WEAK = ('SEED_RELATED', 'BINARY_GUIDED', 'NAMED', 'NO_PRACTICAL_ROUTE', 'SEED_NEAR_UNCONFIRMED')


def load(p):
    return json.load(open(p))['functions'] if os.path.exists(p) else {}


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--top', type=int, default=40)
    ap.add_argument('--json', default=os.path.join(SUB, 'relevance.json'))
    a = ap.parse_args(argv)
    lev = json.load(open(os.path.join(ROOT, 'analysis', 'leverage.json')))
    jm = json.load(open(os.path.join(ROOT, 'analysis', 'suddenattack_johnson.json')))['files']
    byname = collections.defaultdict(list)
    for r in jm:
        byname[os.path.basename(r['path']).lower().rsplit('.', 1)[0]].append(r)
    sweeps = {'Client.exe': ('client', 'Client.exe'), 'Server.dll': ('server', 'Server.dll')}
    out = []
    for module, (var, _) in sweeps.items():
        av = load(os.path.join(SUB, 'avp2rerun__%s.json' % module))
        jo = load(os.path.join(SUB, 'johnson_%s__%s.json' % (var, module)))
        ju = load(os.path.join(SUB, 'jupiter_%s__%s.json' % (var, module)))
        jo = merge(jo, load(os.path.join(SUB, 'johnsonlibs_%s__%s.json' % (var, module))))
        ju = merge(ju, load(os.path.join(SUB, 'jupiterlibs_%s__%s.json' % (var, module))))
        fn = [f for f in lev['functions'] if f['module'] == module]
        clus = collections.defaultdict(list)
        for f in fn:
            clus[f['cluster']].append(f)
        for label, fs in clus.items():
            weak = [f for f in fs if f['route'] in WEAK]
            wb = sum(f['size'] for f in weak)
            if not wb:
                continue
            nb = {k: 0 for k in ('avp2', 'jupiter', 'johnson', 'johnson_closer_than_both')}
            for f in weak:
                A, U, J = av.get(f['rva']), ju.get(f['rva']), jo.get(f['rva'])
                for k, x in (('avp2', A), ('jupiter', U), ('johnson', J)):
                    if x and x['class'] in NEAR:
                        nb[k] += f['size']
                if J and J['class'] in NEAR and closer(J, A) and closer(J, U):
                    nb['johnson_closer_than_both'] += f['size']
            cand = []
            if not label.startswith('('):
                for r in byname.get(label.lower(), []):
                    if '/Tools/' in r['path'] or '/Plugins/' in r['path']:
                        continue
                    cand.append({'path': r['path'].replace('Johnson_Engine/', '').replace('Runtime/', ''), 'cls': r['cls'],
                                 'jup': r['jup'], 'avp2': r['avp2']})
            out.append({'module': module, 'cluster': label, 'bytes': sum(f['size'] for f in fs), 'weak_bytes': wb,
                        'near_bytes_on_weak': nb, 'johnson_files': cand})
    out.sort(key=lambda r: -r['weak_bytes'])
    for module in sweeps:
        print(module)
        for r in [x for x in out if x['module'] == module][:a.top]:
            n = r['near_bytes_on_weak']
            jf = ', '.join('%s %s j%.2f a%.2f' % (c['path'].split('/')[-1], c['cls'][:5], c['jup'], c['avp2']) for c in r['johnson_files'][:2])
            print('  %-34s weak %6d  near(avp2 %5d jup %5d joh %5d beyond %4d)  %s' % (
                r['cluster'][:34], r['weak_bytes'], n['avp2'], n['jupiter'], n['johnson'], n['johnson_closer_than_both'], jf))
    json.dump(out, open(a.json, 'w'), indent=0)
    tot = collections.Counter()
    for r in out:
        for k, v in r['near_bytes_on_weak'].items():
            tot[(r['module'], k)] += v
        tot[(r['module'], 'weak')] += r['weak_bytes']
    print(dict(tot))


if __name__ == '__main__':
    main(sys.argv[1:])
