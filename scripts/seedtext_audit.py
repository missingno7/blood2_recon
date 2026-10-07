"""Audit reconstructed sources for verbatim seed text (licence hygiene for the public repository).

Usage: python scripts/seedtext_audit.py [DIR ...] [--threshold 0.25]
       python scripts/seedtext_audit.py --edits
For every .c/.cpp/.h under the given dirs (default recon/engine, recon/ltguimgr) count substantive
lines (>= 25 chars after stripping, not comments-only) that occur verbatim (whitespace-normalized) in
any seed tree under assets/external (Jupiter derivatives, AVP2-Reconstructed, Sudden Attack, NOLF,
FEAR SDK, Shogo source). Files above the threshold should become seeded units
(scripts/materialize_seeded.py) instead of being stored as plain text.

For --edits, inserted text is presumed to be our own: isolated lines also found in a seed tree are
acceptable. The audit flags only a contiguous run of at least 10 substantive inserted lines that
match seed text. It reports the number of substantive matches and the longest run per entry. Matches
to that unit file's own base are listed separately as informational missed copy-range opportunities.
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


def seed_index(wanted=None):
    """Return normalized substantive seed lines -> seed files, retaining file provenance."""
    index = {}
    for s in SEEDS:
        root = os.path.join(ROOT, 'assets', 'external', s)
        for dp, dn, fn in os.walk(root):
            dn.sort()
            if '.git' in dp:
                continue
            for n in sorted(fn):
                if not n.lower().endswith(EXT):
                    continue
                p = os.path.join(dp, n)
                try:
                    with open(p, encoding='latin-1') as f:
                        for line in f:
                            key = norm(line)
                            if (len(key) >= 25 and not key.startswith(('//', '/*', '*')) and
                                    (wanted is None or key in wanted)):
                                index.setdefault(key, set()).add(os.path.relpath(p, ROOT).replace(os.sep, '/'))
                except OSError:
                    pass
    return index


def _base_lines(meta, unit):
    """Read one unit file's primary base without materializing or writing seeded source."""
    info = meta.get('files', {}).get(unit, {})
    if not info.get('base'):
        return set(), None
    base_repo = os.path.join(ROOT, meta.get('base_repo', ''))
    path = os.path.join(base_repo, info['base'].replace('/', os.sep))
    try:
        with open(path, encoding='latin-1') as f:
            return {norm(line) for line in f if substantive(line)}, info['base']
    except OSError:
        return set(), info['base']


def _source_label(files, limit=3):
    files = sorted(files)
    if len(files) <= limit:
        return ','.join(files) if files else '-'
    return ','.join(files[:limit]) + ',... (+%d files)' % (len(files) - limit)


def audit_edits():
    """Audit inserted text ops only; copied ranges intentionally remain references."""
    root = os.path.join(ROOT, 'recon', 'seeded')
    # Restrict the provenance index to normalized lines that actually occur in text ops. This avoids
    # retaining millions of unrelated seed lines while preserving every matching file for these keys.
    wanted = set()
    edit_paths = []
    for dp, dn, fn in os.walk(root):
        dn.sort()
        for n in sorted(fn):
            if n == 'edits.json':
                edit_paths.append(os.path.join(dp, n))
                try:
                    with open(os.path.join(dp, n), encoding='utf-8') as f:
                        units = json.load(f)
                    if isinstance(units, dict):
                        for ops in units.values():
                            if isinstance(ops, list):
                                for op in ops:
                                    if isinstance(op, list) and len(op) == 2 and op[0] == 'text' and isinstance(op[1], list):
                                        wanted.update(norm(line) for line in op[1]
                                                      if isinstance(line, str) and substantive(line))
                except (OSError, ValueError):
                    pass
    index = seed_index(wanted)
    flagged = malformed = entries = max_run = 0
    for p in edit_paths:
        dp = os.path.dirname(p)
        try:
            with open(p, encoding='utf-8') as f:
                units = json.load(f)
            with open(os.path.join(dp, 'seed.json'), encoding='utf-8') as f:
                meta = json.load(f)
        except (OSError, ValueError) as e:
            print('ERROR %s: %s' % (os.path.relpath(p, ROOT), e))
            malformed += 1
            continue
        for unit, ops in sorted(units.items()):
            if not isinstance(ops, list):
                print('ERROR %s:%s: operations are not a list' % (os.path.relpath(p, ROOT), unit))
                malformed += 1
                continue
            text_ops = []
            previous_was_text = False
            valid = True
            for op in ops:
                if not isinstance(op, list) or not op:
                    valid = False
                    break
                if op[0] == 'text' and len(op) == 2 and isinstance(op[1], list):
                    if not all(isinstance(line, str) for line in op[1]):
                        valid = False
                        break
                    if previous_was_text:
                        text_ops[-1].extend(op[1])
                    else:
                        text_ops.append(list(op[1]))
                    previous_was_text = True
                elif (op[0] == 'copy' and len(op) >= 3 and
                      isinstance(op[1], int) and isinstance(op[2], int) and
                      all(isinstance(x, str) for x in op[3:])):
                    previous_was_text = False
                    continue
                else:
                    valid = False
                    break
            if not valid:
                print('ERROR %s:%s: malformed edit operation' % (os.path.relpath(p, ROOT), unit))
                malformed += 1
                continue
            base_set, base_name = _base_lines(meta, unit)
            matches, base_matches = 0, []
            best_len, best_files = 0, set()
            # Each text op is an inserted block; a copy operation between them breaks adjacency.
            for op_i, lines in enumerate(text_ops, 1):
                run_len, run_files = 0, set()
                for line_i, line in enumerate(lines, 1):
                    if not substantive(line):
                        if run_len > best_len:
                            best_len, best_files = run_len, set(run_files)
                        run_len, run_files = 0, set()
                        continue
                    key = norm(line)
                    sources = index.get(key, set())
                    if sources:
                        matches += 1
                        run_len += 1
                        run_files.update(sources)
                    else:
                        if run_len > best_len:
                            best_len, best_files = run_len, set(run_files)
                        run_len, run_files = 0, set()
                    if key in base_set:
                        base_matches.append('%d.%d' % (op_i, line_i))
                if run_len > best_len:
                    best_len, best_files = run_len, set(run_files)
            flagged += best_len >= 10
            max_run = max(max_run, best_len)
            entries += 1
            seed_files = _source_label(best_files)
            base_label = ('%d [%s]' % (len(base_matches), ','.join(base_matches)) if base_matches else '0')
            print('%-60s substantive_matches=%d longest_run=%d seed_files=%s base_matches=%s%s' %
                  (os.path.relpath(p, ROOT).replace(os.sep, '/') + ':' + unit,
                   matches, best_len, seed_files, base_label,
                   (' (base ' + base_name + ')') if base_matches and base_name else ''))
    print('inserted text entries: %d; maximum contiguous run: %d; entries with run >=10: %d; malformed: %d' %
          (entries, max_run, flagged, malformed))
    # Malformed entries are reported, but policy failure is solely a contiguous 10-line run.
    return 1 if flagged else 0


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('dirs', nargs='*')
    ap.add_argument('--threshold', type=float, default=0.25,
                    help='whole-file seed-match fraction threshold (not used with --edits)')
    ap.add_argument('--edits', action='store_true', help='audit text ops in recon/seeded/*/edits.json')
    a = ap.parse_args(argv)
    if a.edits:
        return audit_edits()
    seed = set(seed_index())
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
