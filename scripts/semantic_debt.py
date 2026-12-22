"""How much of the reconstructed source is still guessed, opaque or odd: counts per subsystem and category.

  python scripts/semantic_debt.py                       the current tree
  python scripts/semantic_debt.py --since COMMIT        the same next to an older commit (before -> now)
  python scripts/semantic_debt.py --list CATEGORY [PATH]   the places of one category

These are leads, not a score: a short name or real padding is no defect, and a better understanding can raise a count. src/game (released
source) and src/engine/public (released SDK) are not counted. Categories are described in CATEGORIES."""
import collections, io, re, subprocess, sys, tarfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CODE = ('.cpp', '.h', '.c', '.inl')
UNKNOWN = r'(?:m_)?(?:Unk|unk|Unknown|unknown|ours_unknown|ours_unk)_?[0-9A-Fa-f]*(?:_OURS)?'
CATEGORIES = {
    'unknown_member': ('declared members and variables named unknown', re.compile(r'\b' + UNKNOWN + r'\b(?=\s*(?:\[[^\]]*\]\s*)?(?:;|,|:))')),
    'opaque_bytes': ('arrays of raw bytes that stand for unread members', re.compile(r'\b(?:char|DBYTE|unsigned char|BYTE)\s+(?:\w*(?:[Uu]nk|[Pp]ad|[Pp]refix|[Oo]paque|[Uu]nread)\w*)\s*\[[^\]]+\]')),
    'invented_name': ('names marked as ours (each distinct name once)', re.compile(r'\b(?:ours_\w+|OURS_\w+|Ours[A-Z]\w*|\w+_OURS|\w+View(?:OURS)?)\b')),
    'offset_access': ('members reached by a byte offset instead of a name', re.compile(r'\((?:unsigned\s+)?(?:char|BYTE|DBYTE|uint8|unsigned char)\s*\*\s*\)\s*\w[\w>.\-]*\s*\+\s*(?:0x[0-9A-Fa-f]+|\d+)\b')),
    'pointer_cast': ('casts between pointers', re.compile(r'\((?:const\s+)?(?:struct\s+|class\s+|unsigned\s+)?\w+\s*\*+\s*\)\s*(?=[\w(&*])')),
    'magic_flag': ('bits tested or set by number', re.compile(r'(?:[&|]=?|\^=)\s*~?\(?(?:0x[0-9A-Fa-f]+|[1-9]\d*)\b(?!\s*[*/<])')),
    'numbered_name': ('names made of a letter group and a number (var1, param_2, temp3)', re.compile(r'\b(?:var|param|arg|local|temp|tmp|val|value|ptr|field|flag|count|limit|array|start)_?[0-9]+[0-9a-fA-F]*\b')),
    'local_extern': ('extern declarations inside a .cpp file', re.compile(r'^\s*extern\s+(?!"C")[^;{]*;', re.M)),
    'doubt_comment': ('comments about doubt or an unfinished state', re.compile(r'(?i)//[^\n]*\b(?:OURS|hypothes\w+|inferred|not (?:yet )?reconstructed|unresolved|uncertain|guess\w*|unknown)\b')),
}
PER_NAME = {'invented_name'}
IN_COMMENT = {'doubt_comment'}
STRIP = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:[^"\\\n]|\\.)*"', re.S)


def subsystem(path):
    parts = path.split('/')
    if parts[1] == 'engine':
        return 'engine/' + (parts[2] if len(parts) > 3 else 'other')
    if parts[1] == 'renderer':
        return 'renderer/' + (parts[2] if len(parts) > 3 else 'other')
    return '/'.join(parts[1:3]) if len(parts) > 3 else parts[1]


def wanted(path):
    return path.startswith('src/') and path.lower().endswith(CODE) and not path.startswith(('src/game/', 'src/engine/public/'))


def tree(commit=None):
    if commit is None:
        for p in sorted((ROOT / 'src').rglob('*')):
            rel = p.relative_to(ROOT).as_posix()
            if p.is_file() and wanted(rel):
                yield rel, p.read_text(encoding='latin-1')
        return
    data = subprocess.run(['git', '-C', str(ROOT), 'archive', commit, 'src'], capture_output=True, check=True).stdout
    with tarfile.open(fileobj=io.BytesIO(data)) as t:
        for m in t:
            if m.isfile() and wanted(m.name):
                yield m.name, t.extractfile(m).read().decode('latin-1')


def scan(files):
    """{category: {subsystem: count}} and {category: [(path, line, text)]}"""
    count, places, seen = collections.defaultdict(collections.Counter), collections.defaultdict(list), set()
    for path, text in files:
        clean = STRIP.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), text)
        for cat, (_, pattern) in CATEGORIES.items():
            if cat == 'local_extern' and path.lower().endswith('.h'):
                continue
            body = text if cat in IN_COMMENT else clean
            for m in pattern.finditer(body):
                if cat in PER_NAME:
                    if (cat, m[0]) in seen:
                        continue
                    seen.add((cat, m[0]))
                count[cat][subsystem(path)] += 1
                places[cat].append((path, body.count('\n', 0, m.start()) + 1, ' '.join(m[0].split())[:90]))
    return count, places


def table(now, old=None):
    subs = sorted({s for c in (now, old or {}) for v in c.values() for s in v})
    cats = list(CATEGORIES)
    cell = lambda c, s: '%d' % now[c][s] if old is None else '%d' % now[c][s] if old[c][s] == now[c][s] else '%d -> %d' % (old[c][s], now[c][s])
    lines = ['| Subsystem | ' + ' | '.join(c.replace('_', ' ') for c in cats) + ' |', '|---' * (len(cats) + 1) + '|']
    lines += ['| %s | %s |' % (s, ' | '.join(cell(c, s) for c in cats)) for s in subs]
    total = lambda t, c: sum(t[c].values())
    lines.append('| **all** | %s |' % ' | '.join('%d' % total(now, c) if old is None or total(old, c) == total(now, c) else '%d -> %d' % (total(old, c), total(now, c)) for c in cats))
    return '\n'.join(lines)


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[:1] == ['--list'] and len(a) > 1 and a[1] in CATEGORIES:
        for p, l, t in scan(tree())[1][a[1]]:
            if len(a) < 3 or a[2] in p:
                print('%s:%d: %s' % (p, l, t))
    elif not a or a[0] == '--since' and len(a) == 2:
        print(table(scan(tree())[0], scan(tree(a[1]))[0] if a else None))
    else:
        sys.exit(__doc__)
