"""Promotion gate for reconstruction patches (strict acceptance, adapted from the icytower workflow).

Usage:
  python scripts/gate.py CANDIDATE.patch [--series b2_21] [--tc msvc5_sp3] [--link-tc TC] [--only TARGET ...]
                                         [--name NNNN-title] [--promote]
  python scripts/gate.py --compare-link-hosts [--series b2_21] [--lane-dir DIR]

The candidate patch (unified diff against the tree *after* the current series, with an evidence
header) is checked by fresh builds of baseline and candidate for every target in measure.TARGETS
(or --only). It is ACCEPTED only if:
  1. every target builds;
  2. no function that is FUNCTION_MATCH in the baseline is anything else in the candidate,
     and no EXACT/EXACT_EXCEPT_TIMESTAMP target loses that state;
  3. the candidate gains at least one FUNCTION_MATCH (or improves a target state);
  4. a second clean build of the candidate reproduces every object file and the linked images
     byte-for-byte apart from COFF/PE timestamps (repeatable emission).
Oracle bytes never feed compilation or linking. With --promote an accepted patch is copied to
recon/patches/<series>/<name>.patch; then re-run scripts/measure.py to refresh match_status.json.
--compare-link-hosts holds the source series fixed and checks the stock host against the configured hosts.
"""
import argparse, glob, json, os, shutil, struct, subprocess, sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(__file__))
import mktree
import suites
from measure import TARGETS, target_oracle

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
PY = sys.executable
OK_STATES = ('EXACT', 'EXACT_EXCEPT_TIMESTAMP')
STRICT = ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')


def build_and_compare(src, out, targets, a, stock_link_host=False):
    res = {}
    for name, proj, cfg, outname, oracle in targets:
        bdir = os.path.join(out, name)
        cmd = [PY, os.path.join(ROOT, 'scripts', 'build.py'), proj, cfg, '--tc', a.tc, '--src', src, '--out', bdir, '--map']
        if a.link_tc:
            cmd += ['--link-tc', a.link_tc]
        if stock_link_host:
            cmd += ['--stock-link-host']
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode:
            res[name] = {'build_failed': (r.stdout + r.stderr)[-1500:]}; continue
        js = os.path.join(bdir, 'compare.json')
        cmd = [PY, os.path.join(ROOT, 'scripts', 'pecompare.py'), oracle, os.path.join(bdir, outname), '--json', js]
        if proj != 'cres':
            cmd += ['--map', os.path.splitext(os.path.join(bdir, outname))[0] + '.map']
        subprocess.run(cmd, capture_output=True, check=True)
        rep = json.load(open(js))
        state = 'EXACT' if rep['whole_file_identical'] else 'EXACT_EXCEPT_TIMESTAMP' if rep['identical_except_timestamps'] else 'OTHER'
        res[name] = {'state': state, 'status': rep.get('functions', {}).get('status', {}), 'dir': bdir, 'out': outname}
    return res


def strip_obj_timestamp(b):
    return b[:4] + b'\0\0\0\0' + b[8:] if len(b) > 8 else b


def reproducible(dir1, dir2, outname):
    bad = []
    for o in glob.glob(os.path.join(dir1, 'obj', '*.obj')):
        p = os.path.join(dir2, 'obj', os.path.basename(o))
        if not os.path.exists(p) or strip_obj_timestamp(open(o, 'rb').read()) != strip_obj_timestamp(open(p, 'rb').read()):
            bad.append(os.path.basename(o))
    sys.path.insert(0, os.path.dirname(__file__))
    from pecompare import Image, normalized
    if normalized(Image(os.path.join(dir1, outname))) != normalized(Image(os.path.join(dir2, outname))):
        bad.append(outname)
    return bad


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('candidate', nargs='?')
    ap.add_argument('--compare-link-hosts', action='store_true', help='compare stock and configured hosts on identical source')
    ap.add_argument('--series', default='b2_21')
    ap.add_argument('--upto', help='baseline = series patches up to this number (default: all)')
    ap.add_argument('--tc', default='msvc5_sp3')
    ap.add_argument('--link-tc')
    ap.add_argument('--only', action='append')
    ap.add_argument('--name')
    ap.add_argument('--promote', action='store_true')
    ap.add_argument('--lane-dir', type=Path, help='fresh private directory for a nonpublishing diagnostic')
    ap.add_argument('--out', help='diagnostic report path inside --lane-dir')
    ap.add_argument('--patch-backend', choices=('patch', 'git'), default='patch',
                    help='git is an exploratory fallback for private diagnostics only')
    a = ap.parse_args(argv)
    if a.compare_link_hosts:
        if a.candidate or a.promote:
            ap.error('--compare-link-hosts compares build settings and takes no patch or --promote')
        if (a.link_tc or a.tc) != 'msvc5_sp3' or os.environ.get('B2_LINK_DIR'):
            ap.error('--compare-link-hosts requires the VC5 SP3 linker without a B2_LINK_DIR override')
    elif not a.candidate:
        ap.error('a candidate patch or --compare-link-hosts is required')
    if a.lane_dir and a.promote:
        ap.error('--lane-dir is for nonpublishing diagnostics')
    if not a.lane_dir and (a.out or a.patch_backend != 'patch'):
        ap.error('--out and alternate patch application require --lane-dir')
    with mktree.private_output(a.lane_dir, a.out, 'gate.json') as (lane, report):
        return run(a, lane, report)


def run(a, lane, report):
    targets = [t for t in TARGETS if not a.only or t[0] in a.only]
    if not targets:
        raise ValueError('No game targets selected')
    targets = [(*t[:4], target_oracle(t[4], lane)) for t in targets]
    g = str(lane / 'gate') if lane else os.path.join(ROOT, 'build', 'gate')
    if not lane and os.path.exists(g):
        shutil.rmtree(g)
    materialize = {'pristine': suites.input_path('assets/blood2src'), 'backend': a.patch_backend} if lane else {}
    base = mktree.make(a.series, a.upto, dst=os.path.join(g, 'src_base'), **materialize)
    cand = mktree.make(a.series, a.upto, dst=os.path.join(g, 'src_cand'), **materialize)
    if a.candidate:
        r = mktree.apply_patch(a.candidate, cand, backend=a.patch_backend)
        if r.returncode:
            raise SystemExit('REJECT: candidate does not apply\n' + r.stdout + r.stderr)
    B = build_and_compare(base, os.path.join(g, 'base'), targets, a, stock_link_host=a.compare_link_hosts)
    C = build_and_compare(cand, os.path.join(g, 'cand'), targets, a)
    C2 = build_and_compare(cand, os.path.join(g, 'cand2'), targets, a)
    verdict, gained, lost = [], [], []
    for name, *_ in targets:
        b, c = B[name], C[name]
        if 'build_failed' in c:
            verdict.append('%s: candidate build failed' % name); continue
        if 'build_failed' in b:
            verdict.append('%s: baseline build failed' % name); continue
        if b['state'] in OK_STATES and c['state'] not in OK_STATES:
            verdict.append('%s: lost %s' % (name, b['state']))
        # identical COMDAT/static copies may be attributed to a different contributing object
        # between builds, so compare by symbol name: matched if any instance of the name matches
        def by_name(st):
            d = {}
            for k, v in st.items():
                n = k.split('|')[0]
                d[n] = d.get(n) in STRICT and d[n] or v
            return d
        bn, cn = by_name(b['status']), by_name(c['status'])
        lost += [(name, fn, cn.get(fn)) for fn, st in bn.items() if st in STRICT and cn.get(fn) not in STRICT]
        gained += [(name, fn) for fn, st in cn.items() if st in STRICT and bn.get(fn) not in STRICT]
        if c['state'] in OK_STATES and b['state'] not in OK_STATES:
            gained.append((name, c['state']))
        irreproducible = reproducible(c['dir'], C2[name]['dir'], c['out']) if 'dir' in C2[name] else ['second build failed']
        if irreproducible:
            verdict.append('%s: not reproducible: %s' % (name, irreproducible[:5]))
    if lost:
        verdict.append('%d FUNCTION_MATCH regressions' % len(lost))
    if not gained:
        verdict.append('no FUNCTION_MATCH gained')
    print('gained %d:' % len(gained), gained[:30])
    print('lost %d:' % len(lost), lost[:30])
    if report:
        path = Path(report)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps({'passed': not verdict, 'patch_backend': a.patch_backend,
                                    'exploratory': a.patch_backend != 'patch',
                                    'compare_link_hosts': a.compare_link_hosts,
                                    'gained': gained, 'lost': lost, 'refusals': verdict}, indent=1))
    if verdict:
        print('REJECT:', '; '.join(verdict))
        return 1
    print('ACCEPT' if a.patch_backend == 'patch' else 'ACCEPT (exploratory Git patch application)')
    if a.promote:
        if not a.name:
            raise SystemExit('--promote needs --name NNNN-title')
        dst = os.path.join(mktree.PATCHES, a.series, a.name + '.patch')
        shutil.copyfile(a.candidate, dst)
        print('promoted ->', dst, '(run scripts/measure.py to refresh analysis/match_status.json)')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
