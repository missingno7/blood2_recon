"""Measure where the source comes from and refresh recon/knowledge/licensing/source_origins.tsv.

  python tools/restore/origins.py            show what is out of date
  python tools/restore/origins.py --write    update the table (rows of deleted files go, new files get one)

The three numbers are the percent of a file's code lines that also occur in Monolith's release, in Jupiter and in
AVP2-Reconstructed. A code line has at least 15 characters without spaces; comments and preprocessor lines do not count.
A recorded origin is never lowered. A `project` file becomes `jupiter` or `avp2-reconstructed` when at least 60 % of its lines
stand in the file of the same name there, and `adapted` from 30 % of either source on. Short declarations are often equal in
independent code, so a file that says a source `was not used` stays `project`. A file that names its base file gets that origin by
hand. The reference sources are needed."""
import collections, re, sys
from pathlib import Path
sys.path[:0] = [str(Path(__file__).resolve().parents[2] / 'scripts')]
import suites

ROOT = Path(__file__).resolve().parents[2]
TABLE = ROOT / 'recon/knowledge/licensing/source_origins.tsv'
EXTERNAL = Path(suites.oracle_root()) / 'assets/external'
SOURCES = [('monolith', [ROOT / 'src/game', ROOT / 'src/engine/public']),
           ('jupiter', [EXTERNAL / 'jupiter_jsj2008', EXTERNAL / 'gh_jupiter']),
           ('avp2-reconstructed', [EXTERNAL / 'gh_avp2_recon'])]
CODE = {'.c', '.cpp', '.h', '.inl'}
TERMS = 'GPL-2.0-or-later'


def lines(text):
    text = re.sub(r'"(?:\\.|[^"\\\n])*"|//[^\n]*|/\*.*?\*/',
                  lambda m: m[0] if m[0][0] == '"' else '\n' * m[0].count('\n'), text, flags=re.S)
    short = (re.sub(r'\s+', '', l) for l in text.split('\n'))
    return [l for l in short if len(l) >= 15 and l[0] != '#']


def share(own, pool):
    return round(100 * sum(l in pool for l in own) / len(own)) if own else 0


def references():
    """For each source: every code line, and the files by lower-case name as (path in the source, its lines)."""
    out = []
    for name, dirs in SOURCES:
        pool, by_name = set(), collections.defaultdict(list)
        for d in dirs:
            if not d.is_dir():
                sys.exit('missing reference source: %s' % d.name)
            for p in sorted(d.rglob('*')):
                if p.suffix.lower() in CODE and p.is_file():
                    l = set(lines(p.read_text(encoding='latin-1')))
                    pool |= l
                    by_name[p.name.lower()].append((p.relative_to(d).as_posix(), l))
        out.append((name, pool, by_name))
    return out


def main(write):
    refs = references()
    old = TABLE.read_text(encoding='utf-8').splitlines()
    head = next(i for i, l in enumerate(old) if l.startswith('file\t')) + 1
    rows = {r[0]: r for r in (l.split('\t') for l in old[head:])}
    files = sorted(p.relative_to(ROOT).as_posix() for p in (ROOT / 'src').rglob('*') if p.is_file())
    new = {}
    for f in files:
        if f.startswith('src/game/'):
            continue
        before = rows.get(f)
        _, origin, terms, base, *_ = before or [f, 'project', TERMS, '']
        if origin == 'monolith-release' or Path(f).suffix.lower() not in CODE:
            new[f] = before or [f, origin, terms, base, '0', '0', '0']
            continue
        text = (ROOT / f).read_text(encoding='latin-1')
        own = lines(text)
        percent = [share(own, pool) for _, pool, _ in refs]
        if origin in ('project', 'adapted') and 'was not used' not in text[:2000]:
            same = [(share(own, l), name, path) for name, _, by in refs[1:] for path, l in by.get(Path(f).name.lower(), ())]
            best = max(same, key=lambda x: x[0], default=(0, '', ''))
            if best[0] >= 60 and len(own) >= 3:
                origin, base = best[1:]
            elif max(percent[1:]) >= 30 and len(own) >= 3:
                origin = 'adapted'
        new[f] = [f, origin, terms, base] + [str(x) for x in percent]
        if before is None or before[1] != origin:
            print('%-26s %s -> %s %s %s' % ('origin' if before else 'new file', f, origin, base, percent))
    for f in sorted(set(rows) - set(new)):
        print('gone', f)
    print('%d rows, %d changed; %s' % (len(new), sum(rows.get(f) != r for f, r in new.items()),
                                       dict(collections.Counter(r[1] for r in new.values()))))
    if write:
        TABLE.write_text('\n'.join(old[:head] + ['\t'.join(r) for _, r in sorted(new.items())]) + '\n', encoding='utf-8', newline='\n')


if __name__ == '__main__':
    main('--write' in sys.argv[1:])
