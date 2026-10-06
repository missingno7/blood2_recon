"""Line-level "older form" probe for the Sudden Attack Johnson engine files that differ from Jupiter.

Usage: python scripts/johnsonlines.py [--map analysis/suddenattack_johnson.json] [--out analysis/suddenattack_lines.json]

For every Johnson file the differential map (scripts/johnsonmap.py) classed NEAR_JUPITER / DIVERGENT, take the
normalised substantive lines (>= 20 chars, comments stripped) that Johnson has and its best Jupiter counterpart
lacks ("Johnson-only lines"), and classify them:
  in_avp2      the same line occurs somewhere in AVP2-Reconstructed  (candidate: older form Johnson kept, Jupiter changed)
  in_jupiter   the line occurs elsewhere in the Jupiter trees        (moved/renamed code, not new)
  tagged       the raw (comment-including) Johnson text carries a bracketed developer tag marker in the hunk's file
  new          none of the above (Sudden Attack-specific edits or Jupiter-side removals)
and, in the other direction, lines Jupiter has that Johnson lacks and AVP2 has ("Johnson dropped the older form").
Output: counts and file paths only (no source text).
"""
import argparse, collections, json, os, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import johnsonmap as M

ROOT = M.ROOT


def sub_lines(path):
    return [l for l in M.norm_lines(M.read(path)) if len(l) >= 20]


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--map', default=os.path.join(ROOT, 'analysis', 'suddenattack_johnson.json'))
    ap.add_argument('--out', default=os.path.join(ROOT, 'analysis', 'suddenattack_lines.json'))
    a = ap.parse_args(argv)
    rows = json.load(open(a.map))['files']
    avp_lines = set(); jup_lines = set()
    for p in M.walk(M.AVP):
        avp_lines.update(sub_lines(p))
    for p in M.walk(M.JUP):
        jup_lines.update(sub_lines(p))
    print('avp2 lines %d, jupiter lines %d' % (len(avp_lines), len(jup_lines)), flush=True)
    TAG = re.compile(r'\[[A-Za-z0-9_ ]{3,16}\]')
    out = []
    tot = collections.Counter()
    for r in rows:
        if r['cls'] not in ('NEAR_JUPITER', 'DIVERGENT') or not r['jup_path'] or not r['path'].endswith(('.cpp', '.c', '.h', '.inl')):
            continue
        jp = os.path.join(M.EXT_ASSETS, r['jup_path'])
        sp = os.path.join(M.SA, r['path'])
        J = sub_lines(sp); U = sub_lines(jp)
        Jc = collections.Counter(J); Uc = collections.Counter(U)
        jonly = list((Jc - Uc).elements())
        uonly = list((Uc - Jc).elements())
        raw = M.read(sp)
        c = collections.Counter()
        for l in jonly:
            if l in avp_lines:
                c['in_avp2'] += 1
            elif l in jup_lines:
                c['in_jupiter'] += 1
            else:
                c['new'] += 1
        d = collections.Counter()
        for l in uonly:
            d['jupiter_only'] += 1
            if l in avp_lines:
                d['jupiter_only_in_avp2'] += 1
        rec = {'path': r['path'], 'cls': r['cls'], 'jup': r['jup'], 'johnson_only': len(jonly), **c, **d,
               'tags': len(TAG.findall(raw))}
        out.append(rec)
        for k, v in rec.items():
            if isinstance(v, int) and k != 'jup':
                tot[k] += v
    json.dump({'totals': tot, 'files': out}, open(a.out, 'w'), indent=0)
    print('files compared: %d' % len(out))
    for k in ('johnson_only', 'in_avp2', 'in_jupiter', 'new', 'jupiter_only', 'jupiter_only_in_avp2', 'tags'):
        print('  %-22s %7d' % (k, tot[k]))
    top = sorted((o for o in out if o.get('in_avp2')), key=lambda o: -o['in_avp2'])[:15]
    print('files with Johnson-only lines that exist in AVP2:')
    for o in top:
        print('  %4d of %5d  %s' % (o['in_avp2'], o['johnson_only'], o['path']))


if __name__ == '__main__':
    main(sys.argv[1:])
