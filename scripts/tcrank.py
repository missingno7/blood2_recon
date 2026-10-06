"""Rank nearby compiler back ends by measured output against the shipping binaries.

Usage: python scripts/tcrank.py [--target object_2.1 ...] [--tc msvc5_rtm ...] [--link-tc msvc5_sp3]

Policy (owner, 2026-10): the exact historical tool binary is not a prerequisite. For every target
(scripts/measure.py TARGETS) each compiler tree is built with the *same* linker, compared strictly
(scripts/pecompare.py), and per function the set of back ends that reproduce it
(EXACT_MATCH/FUNCTION_MATCH_STRICT) is recorded. Outputs:
  - per target: strict bytes per compiler (ranking), the best single compiler, and the union
    ("reproducible by some nearby back end") with the bytes only other back ends reach;
  - analysis/tcrank.json (generated, git-ignored).
A function reproduced only by a back end other than the one chosen for its module is labelled
COMPILER_VARIANT_MATCH in the reports (the source is proven; the exact original back end is not).
"""
import argparse, collections, json, os, subprocess, sys

sys.path.insert(0, os.path.dirname(__file__))
import mktree
from measure import TARGETS

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
STRICT = ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')
DEFAULT_TCS = ['msvc5_rtm', 'msvc5_sp2', 'msvc5_cc_nt5_1592', 'msvc5_sp3', 'msvc6_rtm']


def by_name(status):
    d = {}
    for k, v in status.items():
        n = k.split('|')[0]
        d[n] = v if d.get(n) not in STRICT else d[n]
    return d


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--target', action='append')
    ap.add_argument('--tc', action='append')
    ap.add_argument('--link-tc', default='msvc5_sp3')
    ap.add_argument('--series', default='b2_21')
    a = ap.parse_args(argv)
    tcs = a.tc or DEFAULT_TCS
    src = mktree.make(a.series)
    out = {'link_tc': a.link_tc, 'targets': {}}
    py = sys.executable
    for name, proj, cfg, outname, oracle in TARGETS:
        if a.target and name not in a.target:
            continue
        if proj == 'cres':
            continue
        per_tc, sizes = {}, {}
        for tc in tcs:
            bdir = os.path.join(ROOT, 'build', 'tcrank', tc, name)
            cmd = [py, os.path.join(ROOT, 'scripts', 'build.py'), proj, cfg, '--tc', tc, '--link-tc', a.link_tc,
                   '--src', src, '--out', bdir, '--map']
            if proj == 'cshell':
                lt = os.path.join(ROOT, 'build', 'measure', 'msvc5_sp3', 'ltguimgr')
                if os.path.exists(os.path.join(lt, 'LTGUIMgr.lib')):
                    cmd += ['--lib-first', lt]
            r = subprocess.run(cmd, capture_output=True, text=True)
            if r.returncode:
                per_tc[tc] = None
                print('%-13s %-18s BUILD FAILED' % (name, tc)); continue
            js = os.path.join(bdir, 'compare.json')
            subprocess.run([py, os.path.join(ROOT, 'scripts', 'pecompare.py'), oracle, os.path.join(bdir, outname),
                            '--map', os.path.splitext(os.path.join(bdir, outname))[0] + '.map', '--json', js],
                           capture_output=True, check=True)
            f = json.load(open(js))['functions']
            per_tc[tc] = by_name(f['status'])
            # function sizes from unmatched/effective lists are partial; use per-function sizes via status keys
            for fn, n in ((x[0], x[2]) for x in f.get('unmatched', [])):
                sizes[fn] = n
            sizes.update({e[0]: e[2] for e in f.get('effective_only', [])})
            sb = f['strict_bytes']
            print('%-13s %-18s strict %6.2f%%  (%s)' % (name, tc, f['strict_match_pct'],
                                                     ', '.join('%s %d' % kv for kv in sorted(sb.items()))))
        valid = {tc: st for tc, st in per_tc.items() if st}
        if not valid:
            continue
        allf = set().union(*[set(st) for st in valid.values()])
        repro = {fn: sorted(tc for tc, st in valid.items() if st.get(fn) in STRICT) for fn in allf}
        best = max(valid, key=lambda tc: sum(1 for fn in allf if valid[tc].get(fn) in STRICT))
        only_other = {fn: tcs_ for fn, tcs_ in repro.items() if tcs_ and best not in tcs_}
        none = [fn for fn, tcs_ in repro.items() if not tcs_]
        out['targets'][name] = {
            'best_single': best,
            'strict_functions': {tc: sum(1 for fn in allf if st.get(fn) in STRICT) for tc, st in valid.items()},
            'union_strict_functions': sum(1 for v in repro.values() if v),
            'functions_total': len(allf),
            'only_other_backends': only_other,
            'reproduced_by_none': none,
        }
        print('%-13s best single: %s | union: %d/%d functions | only other back ends: %d | none: %d' % (
            name, best, out['targets'][name]['union_strict_functions'], len(allf), len(only_other), len(none)))
    json.dump(out, open(os.path.join(ROOT, 'analysis', 'tcrank.json'), 'w'), indent=1)


if __name__ == '__main__':
    main(sys.argv[1:])
