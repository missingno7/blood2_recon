"""Where do the names of a workspace's change come from?  Run inside a workspace, or give its path.

  python tools/restore/words.py [WORKSPACE]

Lists every identifier the change introduces and every one it removes, with the donors that contain it:
  B2   Blood II's own released headers and game source, or a string in its programs      SHOGO  symbols of Shogo (Linux, Mac), assertions of debug builds
  JUP  Jupiter source                                                                     AVP2R  AVP2-Reconstructed (its names can be invented)
A comment that Jupiter or Blood II's own source also has is original and must stay. A removed name that a better donor has than its replacement is a mistake to undo. A new name without a donor must be a plain descriptive
word, or be marked as ours. The index of donor words is kept in build/correspondence/words.json; delete it when a donor changes."""
import collections, json, re, subprocess, sys
from pathlib import Path

sys.path[:0] = [str(Path(__file__).resolve().parents[2] / 'scripts')]
import suites

WORD = re.compile(r'[A-Za-z_]\w{2,}')
CODE = ('.cpp', '.h', '.c', '.inl')
STRIP = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:[^"\\\n]|\\.)*"', re.S)
COMMENT = re.compile(r'//[^\n]*|/\*.*?\*/', re.S)
RANK = ['B2', 'SHOGO', 'JUP', 'AVP2R']


def comments(text):
    """Normalised comment lines that say something."""
    for m in COMMENT.finditer(text):
        for l in m[0].splitlines():
            l = ' '.join(l.strip('/*-=# \t\r').split()).lower()
            if len(l) > 11 and ' ' in l:
                yield l


def index(root):
    path = root / 'build' / 'correspondence' / 'words.json'
    if path.exists():
        return {k: set(v) for k, v in json.load(open(path, encoding='utf-8')).items()}
    import correspondence as C
    out = {k: set() for k in [*RANK, 'comments']}

    def add(k, dirs, skip=()):
        for d in dirs:
            for p in d.rglob('*'):
                if p.suffix.lower() in CODE and p.is_file() and not any(s in p.as_posix().lower() for s in skip):
                    text = p.read_text(encoding='latin-1')
                    out[k].update(WORD.findall(STRIP.sub(' ', text)))
                    if k != 'AVP2R':
                        out['comments'].update(comments(text))
    add('B2', [root / 'src' / 'engine' / 'public', root / 'src' / 'game'])
    add('JUP', C.DONORS['jupiter'], ('/game/', '/clientfx/'))
    add('AVP2R', C.DONORS['avp2r'])
    for f in json.load(open(root / 'analysis' / 'engine_functions.json', encoding='utf-8'))['functions']:
        for s in f.get('strings') or []:
            out['B2'].update(WORD.findall(s))
    for p in (root / 'build' / 'sibling_symbols').glob('*.json'):
        fs = json.load(open(p, encoding='utf-8')).get('functions')
        for f in fs if isinstance(fs, list) else []:
            if not isinstance(f, dict):
                continue
            if f.get('sig'):
                out['SHOGO'].update(WORD.findall(f['sig']['demangled']))
            out['SHOGO'].update(g for g in f.get('data_syms', []) if isinstance(g, str))
    import asserts
    for b in asserts.BUILDS:
        for _, _, _, e, _ in asserts.load(b):
            out['SHOGO'].update(WORD.findall(e))
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps({k: sorted(v) for k, v in out.items()}), encoding='utf-8')
    return out


def main():
    ws = Path(sys.argv[1] if len(sys.argv) > 1 else '.').resolve()
    root = suites.oracle_root()
    donors = index(root)
    git = lambda *a: subprocess.run(['git', '-C', str(ws), *a], capture_output=True).stdout.decode('latin-1')
    names = [n for n in git('diff', '--name-only', 'base', '--', 'src').splitlines() if n]
    old, new, where, lost = collections.Counter(), collections.Counter(), collections.defaultdict(set), []
    for n in names:
        a, b = git('show', 'base:' + n), (ws / n).read_text(encoding='latin-1') if (ws / n).exists() else ''
        lost += [(n, c) for c in sorted(set(comments(a)) - set(comments(b))) if c in donors['comments']]
        a, b = STRIP.sub(' ', a), STRIP.sub(' ', b)
        ca, cb = collections.Counter(WORD.findall(a)), collections.Counter(WORD.findall(b))
        old.update(ca), new.update(cb)
        for w in set(ca) | set(cb):
            if ca[w] != cb[w]:
                where[w].add(n.split('/')[-1])
    of = lambda w: ' '.join(k for k in RANK if w in donors[k]) or '-'
    for title, words in (('introduced', [w for w in new if not old[w]]), ('removed', [w for w in old if not new[w]])):
        print(title)
        for w in sorted(words, key=lambda w: (of(w), w)):
            print('  %-22s %-34s %3d  %s' % (of(w), w, new[w] or old[w], ', '.join(sorted(where[w])[:4])))

    print('original comments removed')
    for n, c in lost:
        print('  %s: %s' % (n, c))


if __name__ == '__main__':
    main()
