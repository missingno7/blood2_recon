"""Audit reconstructed sources for verbatim seed text (licence hygiene for the public repository).

Usage: python scripts/seedtext_audit.py [DIR ...] [--threshold 0.25]
For every .c/.cpp/.h under the given dirs (default recon/engine, recon/ltguimgr) count substantive
lines (>= 25 chars after stripping, not comments-only) that occur verbatim (whitespace-normalized) in
any seed tree under assets/external (Jupiter derivatives, AVP2-Reconstructed, Sudden Attack, NOLF,
FEAR SDK, Shogo source). Files above the threshold should become seeded units
(scripts/materialize_seeded.py) instead of being stored as plain text.
"""
import argparse, os, re, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
SEEDS = ['jupiter_jsj2008', 'gh_jupiter', 'gh_ltjs', 'gh_katana_lithtech', 'gh_avp2_recon', 'gh_suddenattack',
         'gh_nolf_osgcc', 'gh_fear_sdk', 'gh_nolf2']
EXT = ('.c', '.cpp', '.h', '.hpp', '.inl')


def norm(l):
    return re.sub(r'\s+', ' ', l.strip())


def substantive(l):
    s = norm(l)
    return len(s) >= 25 and not s.startswith(('//', '/*', '*'))


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('dirs', nargs='*', default=['recon/engine', 'recon/ltguimgr'])
    ap.add_argument('--threshold', type=float, default=0.25)
    a = ap.parse_args(argv)
    seed = set()
    for s in SEEDS:
        base = os.path.join(ROOT, 'assets', 'external', s)
        for dp, dn, fn in os.walk(base):
            if '.git' in dp:
                continue
            for n in fn:
                if n.lower().endswith(EXT):
                    try:
                        for l in open(os.path.join(dp, n), encoding='latin-1'):
                            if substantive(l):
                                seed.add(norm(l))
                    except OSError:
                        pass
    flagged = 0
    for d in a.dirs:
        for dp, dn, fn in os.walk(os.path.join(ROOT, d)):
            for n in sorted(fn):
                if not n.lower().endswith(EXT):
                    continue
                p = os.path.join(dp, n)
                L = [norm(l) for l in open(p, encoding='latin-1') if substantive(l)]
                if not L:
                    continue
                v = sum(1 for l in L if l in seed)
                r = v / len(L)
                mark = 'SEEDED-UNIT' if r >= a.threshold else ''
                flagged += bool(mark)
                print('%5.1f%% %4d/%-4d %-60s %s' % (100 * r, v, len(L), os.path.relpath(p, ROOT), mark))
    print('files above threshold: %d' % flagged)


if __name__ == '__main__':
    main(sys.argv[1:])
