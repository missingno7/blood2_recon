"""Read and compare trace.ren boundary captures (JSON lines written by tools/renderer_trace/trace_ren.cpp).

usage:
  renderer_trace.py check FILE [--expect-selftest LEVEL]   structural validation (exit 1 on failure)
  renderer_trace.py summary FILE                           lifecycle, resources, scenes, snapshots
  renderer_trace.py diff A B                               renderer-boundary differences between two captures

OURS diagnostic tool; captures reference game resources by file name only and must not be committed.
"""
import collections
import json
import sys


def load(path):
    recs = []
    with open(path, 'rb') as f:
        for n, line in enumerate(f, 1):
            line = line.strip()
            if not line:
                continue
            try:
                recs.append(json.loads(line.decode('latin-1')))
            except ValueError as e:
                raise SystemExit('%s:%d: bad JSON (%s)' % (path, n, e))
    return recs


def pair_calls(recs):
    """Match call/ret records per thread with a stack; returns (pairs, problems)."""
    stacks = collections.defaultdict(list)
    pairs, problems = [], []
    for r in recs:
        if r['ev'] == 'call':
            stacks[r['tid']].append(r)
        elif r['ev'] == 'ret':
            st = stacks[r['tid']]
            if not st:
                problems.append('ret without call: seq %d %s' % (r['seq'], r['fn']))
                continue
            c = st.pop()
            if c['fn'] != r['fn']:
                problems.append('ret %s (seq %d) does not match open call %s (seq %d)' % (r['fn'], r['seq'], c['fn'], c['seq']))
            if c['depth'] != r['depth']:
                problems.append('depth mismatch %s: call %d ret %d' % (r['fn'], c['depth'], r['depth']))
            pairs.append((c, r))
    for tid, st in stacks.items():
        for c in st:
            if c['fn'] not in ('Term',):
                problems.append('unreturned call %s seq %d (tid %s)' % (c['fn'], c['seq'], tid))
    return pairs, problems


def check(path, expect_selftest=None):
    recs = load(path)
    problems = []
    last = {}
    for r in recs:      # one session per DLL load (enumeration and rendering load trace.ren separately)
        k = r.get('sess')
        if k in last and r['seq'] <= last[k]:
            problems.append('sequence not monotonic within session %s at seq %d' % (k, r['seq']))
        last[k] = r['seq']
    pairs, p = pair_calls(recs)
    problems += p
    if expect_selftest is not None:
        lvl = int(expect_selftest)
        by_fn = collections.defaultdict(list)
        for c, r in pairs:
            by_fn[c['fn']].append((c, r))
        def need(cond, what):
            if not cond:
                problems.append('selftest: ' + what)
        need(any(r['ev'] == 'setup' and r['level'] == lvl for r in recs), 'setup record at level %d' % lvl)
        need(any(r['ev'] == 'mode' and r.get('internal') == 'mock' for r in recs), 'mode enumeration record')
        init = by_fn.get('Init', [])
        need(init and init[0][0].get('mode', {}).get('internal') == 'mock' and init[0][0]['mode']['w'] == 640,
             'Init call decoded the RenderStructInit mode (released RMode layout)')
        need(init and init[0][1]['eax'] == '00000007', 'Init return 7')
        if lvl >= 2:
            cp = [c for c, r in by_fn.get('cb.CPrint', [])]
            need(cp and cp[0].get('str') == 'init %d %s %.2f', 'CPrint format string logged')
            fl = [r for c, r in by_fn.get('cb.GetVarValueFloat', [])]
            need(fl and abs(fl[0].get('float', 0) - 3.25) < 1e-6, 'GetVarValueFloat st(0) result captured (3.25)')
            rs = by_fn.get('RenderScene', [])
            need(rs and rs[0][1]['eax'] == '00000014', 'RenderScene return 20')
            nested = [c for c, r in by_fn.get('BindTexture', []) if c['depth'] == 1]
            need(nested, 'nested BindTexture (renderer re-entry) recorded with depth 1')
            need(any(r['ev'] == 'scene' and r['drawMode'] == 2 for r in recs), 'scene record decoded (drawMode 2)')
        bt = by_fn.get('BindTexture', [])
        need(bt and bt[0][1].get('tex', {}).get('renderData') == 'b0de0005', 'renderer +0x08 write visible after BindTexture')
        term = by_fn.get('Term', [])
        need(term and 'counts' in term[0][1], 'Term return carries call counts')
        need(any(r['ev'] == 'released' for r in recs), 'real renderer released after Term')
    for p in problems:
        print('FAIL:', p)
    print('%s: %d records, %d call/ret pairs, %s' % (path, len(recs), len(pairs), 'OK' if not problems else '%d problems' % len(problems)))
    return 0 if not problems else 1


def summarize(path, out=print):
    recs = load(path)
    pairs, problems = pair_calls(recs)
    life = [r for r in recs if r['ev'] in ('load', 'setup', 'released', 'unload', 'error')
            or (r['ev'] == 'call' and r['fn'] in ('Init', 'Term', 'CreateContext', 'DeleteContext', 'SetSoftSky', 'SetMasterPalette'))]
    out('== lifecycle (%d events)' % len(life))
    for r in life[:200]:
        extra = r.get('world') or (r.get('mode') or {}).get('internal') or r.get('target') or ''
        out('  %8.1f ms  %-8s %-16s %s' % (r['t'], r['ev'], r.get('fn', ''), extra))
    counts = collections.Counter(c['fn'] for c, _ in pairs)
    out('== calls'); [out('  %-28s %d' % kv) for kv in sorted(counts.items())]
    bound, unbound = set(), set()
    for c, r in pairs:
        tex = (c.get('tex') or {}).get('file')
        if c['fn'] == 'BindTexture' and tex:
            bound.add(tex)
        if c['fn'] == 'UnbindTexture' and tex:
            unbound.add(tex)
    out('== textures: %d bound, %d unbound, %d bound but never unbound' % (len(bound), len(unbound), len(bound - unbound)))
    scenes = [r for r in recs if r['ev'] == 'scene']
    if scenes:
        modes = collections.Counter(s['drawMode'] for s in scenes)
        out('== scenes: %d decoded, draw modes %s, rect %s, fov %s' % (len(scenes), dict(modes), scenes[0]['rect'], scenes[0]['fov']))
    for s in [r for r in recs if r['ev'] == 'snapshot'][:5]:
        types = collections.Counter(o.get('type') for o in s['objects'])
        drawn = collections.Counter(o.get('type') for o in s['objects'] if o.get('drawn'))
        out('== snapshot scene %d (frame code %d): %d client objects %s, drawn this frame %d %s, %d polygrids'
            % (s['n'], s['frameCode'], s['nObjects'], dict(types), s['nDrawn'], dict(drawn), s['nPolyGrids']))
    if problems:
        out('== pairing problems: %d (first: %s)' % (len(problems), problems[0]))
    return recs, pairs


def diff(a, b):
    ra, pa = summarize(a, out=lambda *x: None)
    rb, pb = summarize(b, out=lambda *x: None)
    def lifeseq(recs):
        return [(r['fn'], r.get('world')) for r in recs if r['ev'] == 'call' and r['fn'] in ('Init', 'Term', 'CreateContext', 'DeleteContext')]
    la, lb = lifeseq(ra), lifeseq(rb)
    print('lifecycle identical' if la == lb else 'lifecycle differs:\n  A %s\n  B %s' % (la, lb))
    ca = collections.Counter(c['fn'] for c, _ in pa)
    cb = collections.Counter(c['fn'] for c, _ in pb)
    for fn in sorted(set(ca) | set(cb)):
        if fn.startswith('cb.') or fn in ('BindTexture', 'UnbindTexture', 'SetMasterPalette', 'QueryDeletePalette', 'GetHook'):
            if ca[fn] != cb[fn]:
                print('  %-26s A %6d  B %6d' % (fn, ca[fn], cb[fn]))
    sa = {s['n']: s for s in ra if s['ev'] == 'scene'}
    sb = {s['n']: s for s in rb if s['ev'] == 'scene'}
    common = sorted(set(sa) & set(sb))
    camdiff = [n for n in common if sa[n]['pos'] != sb[n]['pos'] or sa[n]['rot'] != sb[n]['rot']]
    print('scenes: A %d, B %d, common %d, camera differs in %d' % (len(sa), len(sb), len(common), len(camdiff)))
    if common:
        # The game simulation runs on wall-clock frame time, so two runs drift slightly even with identical input:
        # report the magnitude, not just a count (captures must be frame-capped, see tools/renderer_trace/README.md).
        dp = sorted(max(abs(x - y) for x, y in zip(sa[n]['pos'], sb[n]['pos'])) for n in common)
        ft = [abs(sa[n]['frameTime'] - sb[n]['frameTime']) for n in common]
        print('  camera position delta (world units): median %.3g, p95 %.3g, max %.3g; frameTime delta max %.3g'
              % (dp[len(dp) // 2], dp[int(len(dp) * 0.95)], dp[-1], max(ft)))
        for k in ('fov', 'farZ', 'rect', 'drawMode', 'lightDir', 'lightColor', 'lightScale', 'lightAdd', 'modelAdd', 'modelDirAdd'):
            nd = [n for n in common if k in sa[n] and sa[n].get(k) != sb[n].get(k)]
            if nd:
                print('  scene field %-11s differs in %d scenes (first scene %d: A %s B %s)' % (k, len(nd), nd[0], sa[nd[0]].get(k), sb[nd[0]].get(k)))
    na = [r for r in ra if r['ev'] == 'snapshot']
    nb = [r for r in rb if r['ev'] == 'snapshot']
    for i, (x, y) in enumerate(zip(na, nb)):
        ta = collections.Counter(o.get('type') for o in x['objects'])
        tb = collections.Counter(o.get('type') for o in y['objects'])
        stamp = 'A stamps %d drawn, B stamps %d' % (x['nDrawn'], y['nDrawn'])
        print('  snapshot %d (scene A %d / B %d): objects A %d B %d, by type %s, %s' % (
            i, x['n'], y['n'], x['nObjects'], y['nObjects'], 'identical' if ta == tb else 'A %s B %s' % (dict(ta), dict(tb)), stamp))
    ra_ret = {c['fn']: r['eax'] for c, r in pa if c['fn'] in ('Init', 'GetInfoFlags', 'GetBufferFormat')}
    rb_ret = {c['fn']: r['eax'] for c, r in pb if c['fn'] in ('Init', 'GetInfoFlags', 'GetBufferFormat')}
    for fn in sorted(set(ra_ret) | set(rb_ret)):
        if ra_ret.get(fn) != rb_ret.get(fn):
            print('  return %s: A %s B %s' % (fn, ra_ret.get(fn), rb_ret.get(fn)))


def main(argv):
    if len(argv) < 3:
        raise SystemExit(__doc__)
    cmd = argv[1]
    if cmd == 'check':
        exp = argv[argv.index('--expect-selftest') + 1] if '--expect-selftest' in argv else None
        return check(argv[2], exp)
    if cmd == 'summary':
        summarize(argv[2])
        return 0
    if cmd == 'diff':
        diff(argv[2], argv[3])
        return 0
    raise SystemExit(__doc__)


if __name__ == '__main__':
    sys.exit(main(sys.argv))
