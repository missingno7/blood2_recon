"""Audit reconstructed sources for verbatim seed text (licence hygiene for the public repository).

Usage: python scripts/seedtext_audit.py [DIR ...] [--threshold 0.25]
       python scripts/seedtext_audit.py --edits [--threshold 0.25]
For every .c/.cpp/.h under the given dirs (default recon/engine, recon/ltguimgr) count substantive
lines (>= 25 chars after stripping, not comments-only) that occur verbatim (whitespace-normalized) in
any seed tree under assets/external (Jupiter derivatives, AVP2-Reconstructed, Sudden Attack, NOLF,
FEAR SDK, Shogo source). Files above the threshold should become seeded units
(scripts/materialize_seeded.py) instead of being stored as plain text.
"""
import argparse, json, os, re, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
SEEDS = ['jupiter_jsj2008', 'gh_jupiter', 'gh_ltjs', 'gh_katana_lithtech', 'gh_avp2_recon', 'gh_suddenattack',
         'gh_nolf_osgcc', 'gh_fear_sdk', 'gh_nolf2']
EXT = ('.c', '.cpp', '.h', '.hpp', '.inl')


def norm(l):
    return re.sub(r'\s+', ' ', l.strip())


def substantive(l):
    s = norm(l)
    return len(s) >= 25 and not s.startswith(('//', '/*', '*'))


def audit_edits(seed, threshold):
    """Audit inserted text ops only; copy ranges intentionally remain stored as references."""
    base = os.path.join(ROOT, 'recon', 'seeded')
    ten_line_flags = threshold_flags = malformed = 0
    for dp, dn, fn in os.walk(base):
        dn.sort()
        for n in sorted(fn):
            if n != 'edits.json':
                continue
            p = os.path.join(dp, n)
            try:
                units = json.load(open(p, encoding='utf-8'))
            except (OSError, ValueError) as e:
                print('ERROR %s: %s' % (os.path.relpath(p, ROOT), e))
                malformed += 1
                continue
            for unit, ops in sorted(units.items()):
                if not isinstance(ops, list):
                    print('ERROR %s:%s: operations are not a list' % (os.path.relpath(p, ROOT), unit))
                    malformed += 1
                    continue
                lines = []
                valid = True
                for op in ops:
                    if not isinstance(op, list) or not op:
                        valid = False
                        break
                    if op[0] == 'text' and len(op) == 2 and isinstance(op[1], list):
                        lines.extend(op[1])
                    elif (op[0] == 'copy' and len(op) >= 3 and
                          isinstance(op[1], int) and isinstance(op[2], int) and
                          all(isinstance(x, str) for x in op[3:])):
                        continue
                    else:
                        valid = False
                        break
                if not valid:
                    print('ERROR %s:%s: malformed edit operation' % (os.path.relpath(p, ROOT), unit))
                    malformed += 1
                    continue
                L = [norm(line) for line in lines if isinstance(line, str) and substantive(line)]
                if not L:
                    continue
                v = sum(1 for line in L if line in seed)
                r = v / len(L)
                reasons = []
                if v >= 10:
                    reasons.append('10+ verbatim seed lines')
                if r >= threshold:
                    reasons.append('above %.0f%% threshold' % (threshold * 100))
                ten_line_flags += v >= 10
                threshold_flags += r >= threshold
                print('%5.1f%% %4d/%-4d %-60s %s' %
                      (100 * r, v, len(L), os.path.relpath(p, ROOT) + ':' + unit, ', '.join(reasons)))
    print('inserted text files: 10+ verbatim lines %d; above %.0f%% threshold %d; malformed %d' %
          (ten_line_flags, threshold * 100, threshold_flags, malformed))
    return 1 if malformed or ten_line_flags else 0


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('dirs', nargs='*')
    ap.add_argument('--threshold', type=float, default=0.25)
    ap.add_argument('--edits', action='store_true', help='audit text ops in recon/seeded/*/edits.json')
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
    if a.edits:
        return audit_edits(seed, a.threshold)
    flagged = 0
    for d in a.dirs or ['recon/engine', 'recon/ltguimgr']:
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
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
