"""Collects the findings of finished regions in recon/knowledge/semantics/findings.tsv.

  python tools/restore/findings.py add FILE REGION       add or replace the rows of one region (columns as in docs/restoration/WORKER.md)
  python tools/restore/findings.py list [TEXT]           rows that contain TEXT; the default lists what is still open
  python tools/restore/findings.py summary               counts per region and status

Open means blocked or unresolved: knowledge that the source does not have, or a question for later research."""
import collections, csv, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TABLE = ROOT / 'recon' / 'knowledge' / 'semantics' / 'findings.tsv'
COLUMNS = ['region', 'kind', 'where', 'old', 'new', 'class', 'confidence', 'status', 'evidence']
STATUS = ['APPLIED_STRICT', 'APPLIED_PARTIAL', 'BLOCKED_CODEGEN', 'BLOCKED_LAYOUT', 'BLOCKED_CONTEXT', 'VERSION_DIVERGENCE', 'METADATA_ONLY', 'UNRESOLVED']


def read(path):
    if not path.exists():
        return []
    with open(path, encoding='utf-8', newline='') as f:
        return [{k: (v or '').strip() for k, v in r.items() if k} for r in csv.DictReader(f, delimiter='\t', quoting=csv.QUOTE_NONE)]


def problems(rows):
    out = []
    for n, r in enumerate(rows, 2):
        if r.get('status') not in STATUS:
            out.append('line %d: status %r' % (n, r.get('status')))
        elif not r.get('evidence') and r['status'] != 'UNRESOLVED':
            out.append('line %d: no evidence' % n)
        if any(':/Prog/' in v or ':\\' in v and 'Prog' in v for v in r.values()):
            out.append('line %d: a local path' % n)
    return out


def write(rows):
    TABLE.parent.mkdir(parents=True, exist_ok=True)
    rows = sorted(rows, key=lambda r: [r.get(c, '') for c in COLUMNS])
    TABLE.write_text('\n'.join('\t'.join(r.get(c, '') for c in COLUMNS) for r in [dict(zip(COLUMNS, COLUMNS)), *rows]) + '\n', encoding='utf-8', newline='\n')


def summary():
    c = collections.Counter((r['region'], r['status']) for r in read(TABLE))
    regions = sorted({r for r, _ in c})
    print('| Region | ' + ' | '.join(STATUS) + ' |\n' + '|---' * (len(STATUS) + 1) + '|')
    for r in regions:
        print('| %s | %s |' % (r, ' | '.join(str(c[r, s]) for s in STATUS)))
    print('| **all** | %s |' % ' | '.join(str(sum(c[r, s] for r in regions)) for s in STATUS))


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[:1] == ['add'] and len(a) == 3:
        new = [dict(r, region=a[2]) for r in read(Path(a[1]))]
        bad = problems(new)
        if bad or not new:
            sys.exit('\n'.join(bad) or 'no rows')
        write([r for r in read(TABLE) if r['region'] != a[2]] + new)
        print(len(new), 'rows of', a[2])
    elif a[:1] == ['list']:
        for r in read(TABLE):
            if (a[1].lower() in ' '.join(r.values()).lower()) if len(a) > 1 else not r['status'].startswith(('APPLIED_STRICT', 'METADATA', 'VERSION')):
                print('\t'.join(r[c] for c in COLUMNS))
    elif a == ['summary']:
        summary()
    else:
        sys.exit(__doc__)
