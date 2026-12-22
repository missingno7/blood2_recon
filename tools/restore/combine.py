"""Which of several justified edits can go in together?

VC5 numbers every declaration of a unit. A correct edit (a private copy of a type replaced by its header, a shortened view
completed) can shift that count and change the code of an unrelated function, and two correct edits can cancel each other's
shift. Trying them one at a time cannot find that. This tool measures the combinations.

  python tools/restore/combine.py add NAME EVIDENCE [--requires A,B]   store the current uncommitted edit as a piece and take it out
                                                                       of the source again (pieces/NAME.json)
  python tools/restore/combine.py list                                 the stored pieces
  python tools/restore/combine.py show NAME                            its edits
  python tools/restore/combine.py single                               the losses of each piece alone (with what it requires)
  python tools/restore/combine.py solve [--full N] [--must A,B] [--drop A,B] [--apply]
                                                                       the largest set of pieces that loses nothing

A piece must be right by itself: the search only decides which ones go in together. An edit whose only reason is its effect on
the compiler (an unused declaration, a header nobody needs, another order without a source for it) is not a piece.
Pieces are alternatives when they change the same lines; the search then takes at most one of them.

solve measures each unit with every subset of the pieces that reach it (all subsets up to --full pieces, default 7; beyond that
subsets of up to 3 pieces and those that lack up to 2), then finds the largest set that every unit accepts. Results are cached by
content in .trial/combine.json."""
import argparse, difflib, hashlib, itertools, json, os, shutil, subprocess, sys, threading
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import restore as R

W = R.W
DIR = W / 'pieces'


def read(path):
    return path.read_bytes().decode('latin-1')


def edits_between(old, new):
    """[(old text, new text)] with enough unchanged lines around each change to make the old text unique in OLD."""
    a, b, ops = R.hunks(old, new)
    text, out = old.decode('latin-1'), []
    for op, i, j, k, l in ops:
        if op == 'equal':
            continue
        before = after = 0
        while True:
            x = b''.join(a[i - before:j + after]).decode('latin-1')
            if x and text.count(x) == 1:
                break
            grow = (before < i, after < len(a) - j)
            if not any(grow):
                raise SystemExit('cannot place an edit')
            before, after = before + grow[0], after + grow[1]
        head, tail = b''.join(a[i - before:i]).decode('latin-1'), b''.join(a[j:j + after]).decode('latin-1')
        out.append([x, head + b''.join(b[k:l]).decode('latin-1') + tail])
    return out


def add(name, evidence, requires):
    files = R.changed_files('HEAD')
    if not files:
        sys.exit('No uncommitted edit.')
    piece = {'name': name, 'evidence': evidence, 'requires': requires, 'edits': [], 'create': {}}
    for q in requires:
        if not (DIR / (q + '.json')).exists():
            sys.exit('unknown piece: ' + q)
    if requires:
        # the edit was made on top of the required pieces: only what they do not contain belongs to this one
        tree = {f: R.base_text(f, 'HEAD') for f in files}
        for q in requires:
            tree = applied(tree, [load(q)])
            if tree is None:
                sys.exit('the required pieces exclude each other')
    for f in files:
        old = tree.get(f) if requires else R.base_text(f, 'HEAD')
        new = (W / f).read_bytes() if (W / f).exists() else None
        if new is None:
            sys.exit('a piece cannot delete a file: ' + f)
        if old is None:
            piece['create'][f] = new.decode('latin-1')
        elif old != new:
            piece['edits'] += [[f, x, y] for x, y in edits_between(old, new)]
    DIR.mkdir(exist_ok=True)
    (DIR / (name + '.json')).write_text(json.dumps(piece, indent=1), encoding='utf-8')
    for f in files:
        old = R.base_text(f, 'HEAD')
        (W / f).unlink() if old is None else (W / f).write_bytes(old)
    print('piece %s: %d edits, %d new files; the source is back at the last save' % (name, len(piece['edits']), len(piece['create'])))


def load(name):
    return json.loads((DIR / (name + '.json')).read_text(encoding='utf-8'))


def files_of(piece):
    return {e[0] for e in piece['edits']} | set(piece['create'])


def applied(tree, pieces):
    """TREE {file: bytes or None} with PIECES applied, or None when they do not fit together."""
    tree, todo = dict(tree), list(pieces)
    while todo:
        rest = []
        for p in todo:
            new = dict(tree)
            for f, text in p['create'].items():
                if new.get(f) is not None and new[f] != text.encode('latin-1'):
                    return None
                new[f] = text.encode('latin-1')
            for f, x, y in p['edits']:
                t = new.get(f)
                if t is None or t.count(x.encode('latin-1')) != 1:
                    new = None
                    break
                new[f] = t.replace(x.encode('latin-1'), y.encode('latin-1'))
            if new is None:
                rest.append(p)                   # perhaps another piece must come first
            else:
                tree = new
        if len(rest) == len(todo):
            return None
        todo = rest
    return tree


class Search:
    def __init__(self, pieces):
        self.p = {p['name']: p for p in pieces}
        self.files = sorted(set().union(*(files_of(p) for p in pieces))) if pieces else []
        self.base = {f: R.base_text(f, 'HEAD') for f in self.files}
        self.acc, self.jobs = R.accepted(), R.jobs_of_manifests()
        self.cache_file = W / '.trial' / 'combine.json'
        self.cache = json.loads(self.cache_file.read_text()) if self.cache_file.exists() else {}
        self.trees, self.lock, self.head = [], threading.Lock(), R.git('rev-parse', 'HEAD:src').strip()
        self.reach()

    def closed(self, names):
        out = set(names)
        while True:
            more = {q for n in out for q in self.p[n]['requires']} - out
            if not more:
                return frozenset(out)
            out |= more

    def valid(self, names):
        return self.closed(names) == frozenset(names)

    def tree(self):
        with self.lock:
            if self.trees:
                return self.trees.pop()
            n = len(list((W / '.trial').glob('combo*')))
            d = W / '.trial' / ('combo%d' % n)
            d.mkdir()
        subprocess.run('git -C "%s" archive HEAD src recon/manifests | tar -x -C "%s"' % (W.as_posix(), d.as_posix()), shell=True, check=True)
        return d

    def put(self, d, texts):
        for f in self.files:
            t, dst = texts[f], d / f
            if t is None:
                dst.unlink(missing_ok=True)
            elif not dst.exists() or dst.read_bytes() != t:
                dst.parent.mkdir(parents=True, exist_ok=True)
                dst.write_bytes(t)

    def reach(self):
        """job number -> the pieces that can change what it compiles."""
        self.relevant = {i: set() for i in range(len(self.jobs))}
        d = self.tree()
        for names in [frozenset()] + [self.closed({n}) for n in self.p]:
            texts = applied(self.base, [self.p[n] for n in names])
            if texts is None:
                raise SystemExit('piece does not apply: ' + ', '.join(names))
            self.put(d, texts)
            cache = {}
            for i, job in enumerate(self.jobs):
                seen = R.includes(job, d, cache)
                self.relevant[i] |= {n for n, p in self.p.items() if seen & {f.lower() for f in files_of(p)}}
        self.trees.append(d)
        self.relevant = {i: frozenset(v) for i, v in self.relevant.items() if v}

    def key(self, i, texts):
        h = hashlib.sha256((self.head + R.job_key(self.jobs[i])).encode())
        for f in sorted(set().union(*(files_of(self.p[n]) for n in self.relevant[i]))):
            h.update(f.encode() + b'\0' + (texts[f] or b'') + b'\0')
        return h.hexdigest()[:24]

    def measure(self, wanted):
        """WANTED {frozenset of pieces: job numbers} -> {(job number, set): [lost functions]}; a set that does not fit together gives None."""
        out = {}

        def one(item):
            names, numbers = item
            texts = applied(self.base, [self.p[n] for n in sorted(names)])
            if texts is None:
                return {(i, names): None for i in numbers}
            keys = {i: self.key(i, texts) for i in numbers}
            todo = [i for i in numbers if keys[i] not in self.cache]
            if todo:
                d = self.tree()
                self.put(d, texts)
                ren = R.renames_of([(R.base_text(f), texts[f]) for f in self.files])
                lost, _, _, failed = R.run([self.jobs[i] for i in todo], d, ren, self.acc)
                bad = {}
                for mod, source, func, status in lost:
                    bad.setdefault((mod, source), []).append(func + ' ' + status)
                failed = dict(failed)
                for i in todo:
                    k = R.job_key(self.jobs[i])
                    self.cache[keys[i]] = ['does not compile'] if k in failed else bad.get((self.jobs[i][3], self.jobs[i][2]['source']), [])
                with self.lock:
                    self.trees.append(d)
            return {(i, names): self.cache[keys[i]] for i in numbers}
        with ThreadPoolExecutor(3) as pool:
            for r in pool.map(one, wanted.items()):
                out.update(r)
        self.cache_file.write_text(json.dumps(self.cache))
        return out

    def close(self):
        for d in self.trees:
            shutil.rmtree(d, ignore_errors=True)


def single(s):
    wanted = {}
    for n in s.p:
        c = s.closed({n})
        wanted[c] = [i for i, r in s.relevant.items() if r & c]
    got = s.measure(wanted)
    for n in s.p:
        c = s.closed({n})
        bad = [(s.jobs[i], got[i, c]) for i in wanted[c] if got[i, c]]
        print('%s: %d units, %s' % (n, len(wanted[c]), 'loses nothing' if not bad else 'loses in %d' % len(bad)))
        for job, fs in bad[:12]:
            print('    %s %s: %s' % (job[3], job[2]['source'].split('/')[-1], '; '.join(fs[:4])))


def subsets(rel, full, must):
    rel = sorted(rel)
    if len(rel) <= full:
        sizes = range(len(rel) + 1)
    else:
        sizes = sorted({0, 1, 2, 3, len(rel) - 2, len(rel) - 1, len(rel)})
    return [frozenset(c) for n in sizes for c in itertools.combinations(rel, n)]


def solve(s, full, must, limit=200000):
    """The largest valid set of pieces whose restriction to each unit was measured without a loss."""
    wanted = {}
    for i, rel in s.relevant.items():
        for c in subsets(rel, full, must):
            # a piece whose requirement does not reach the unit is measured with it: its text must still apply
            wanted.setdefault(s.closed(c), []).append(i)
    wanted = {c: sorted(set(v)) for c, v in wanted.items()}
    print('%d pieces, %d units, %d measurements' % (len(s.p), len(s.relevant), sum(map(len, wanted.values()))), flush=True)
    got = s.measure(wanted)
    table = {i: {c & s.relevant[i] for c, v in wanted.items() if i in v and got[i, c] == []} for i in s.relevant}
    # units with the same table are one constraint
    rules = {(s.relevant[i], frozenset(table[i])) for i in table}
    order = sorted(s.p, key=lambda n: -sum(n in r for r, _ in rules))
    best = [None]

    def possible(inside, decided):
        for rel, ok in rules:
            known = rel & decided
            want = rel & inside
            if not any(c & known == want for c in ok):
                return False
        return True

    def walk(k, inside):
        if best[0] is not None and len(inside) + len(order) - k <= len(best[0]):
            return
        if not possible(frozenset(inside), frozenset(order[:k])):
            return
        if k == len(order):
            if must <= inside and s.valid(inside) and applied(s.base, [s.p[n] for n in sorted(inside)]) is not None:
                best[0] = set(inside)
            return
        walk(k + 1, inside | {order[k]})
        if order[k] not in must:
            walk(k + 1, inside)
    walk(0, set())
    return best[0], got, wanted


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('command', choices=['add', 'list', 'show', 'single', 'solve'])
    ap.add_argument('args', nargs='*')
    ap.add_argument('--requires', default='')
    ap.add_argument('--must', default='')
    ap.add_argument('--drop', default='')
    ap.add_argument('--full', type=int, default=7)
    ap.add_argument('--apply', action='store_true')
    a = ap.parse_args(argv)
    names = lambda t: {x for x in t.split(',') if x}
    (W / '.trial').mkdir(exist_ok=True)
    if a.command == 'add':
        return add(a.args[0], ' '.join(a.args[1:]) or sys.exit('What shows that the edit is right?'), sorted(names(a.requires)))
    pieces = [load(p.stem) for p in sorted(DIR.glob('*.json')) if p.stem not in names(a.drop)]
    if a.command == 'list':
        for p in pieces:
            print('%s (%s)%s: %s' % (p['name'], ', '.join(sorted(files_of(p))), ' requires ' + ','.join(p['requires']) if p['requires'] else '', p['evidence']))
        return
    if a.command == 'show':
        p = load(a.args[0])
        for f, x, y in p['edits']:
            print('--- ' + f)
            sys.stdout.writelines(l if l.endswith('\n') else l + '\n' for l in difflib.unified_diff(x.splitlines(True), y.splitlines(True), n=2, lineterm='\n'))
        for f, t in p['create'].items():
            print('+++ new file %s\n%s' % (f, t))
        return
    if R.changed_files('HEAD'):
        sys.exit('Save the source first, or store the edit as a piece.')
    if a.args:
        pieces = [p for p in pieces if p['name'] in a.args]
    pieces = [p for p in pieces if not set(p['requires']) & names(a.drop)]
    s = Search(pieces)
    try:
        if a.command == 'single':
            return single(s)
        best, got, wanted = solve(s, a.full, names(a.must))
        if best is None:
            print('No set satisfies the request.')
            return
        print('LARGEST SET (%d of %d): %s' % (len(best), len(s.p), ', '.join(sorted(best))))
        for n in sorted(set(s.p) - best):
            c = frozenset(best) | s.closed({n})
            bad = ['%s %s: %s' % (s.jobs[i][3], s.jobs[i][2]['source'].split('/')[-1], '; '.join(v[:2])) for i, v in
                   ((i, s.measure({c: [i]})[i, c]) for i in s.relevant if s.relevant[i] & c) if v]
            print('  without %s: with it %s' % (n, ' | '.join(bad[:4]) or 'it excludes another piece'))
        if a.apply:
            for f, t in applied(s.base, [s.p[n] for n in sorted(best)]).items():
                if t is not None:
                    (W / f).parent.mkdir(parents=True, exist_ok=True)
                    (W / f).write_bytes(t)
            print('applied; run restore.py check --all, then save')
    finally:
        s.close()


if __name__ == '__main__':
    main(sys.argv[1:])
