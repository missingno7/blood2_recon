"""Find the include list with which a file of the engine is exact in every program that contains it.

    headerfit.py UNIT counts A:B [--at PLACE] [EDITS]     at which numbers of extra declarations is the file exact?
    headerfit.py UNIT search --after HEADER [--pairs N] [--from H,H,...] [EDITS]
                                                          which real headers of the source tree make it exact?
EDITS: --drop HEADER and --add HEADER@AFTER, each as often as needed. PLACE as in vc5phase.py (default late: after the last #include).

Run it in a workspace made by restore.py. Nothing in the source tree is changed. A variant is compared with the accepted source of the
workspace: an accepted function counts as kept if its code and references equal the ones of the base object, or if it is proven exact.
'?' marks functions that only a build of the whole program can decide; they are never left out silently. `restore.py check` decides.

The compiler numbers all declarations of a file in one sequence, and some choices of the generated code depend on the number. A count at
which everything is exact says how much the original declared there. It does not say what: a header needs its own evidence (declarations
that the file uses, the include lists of later engine versions, a table or variable that the header leaves in the program). Unrelated
headers fit by chance about once in 64 to 128 tries, so a long search always finds some. Such a hit is no reason to include a header."""
import argparse, itertools, os, re, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import restore as R
from restore import suites, vc5phase


def include_line(header):
    return re.compile(rb'(?m)^[ \t]*#[ \t]*include[ \t]*["<]' + re.escape(header.encode()) + rb'[">][^\n]*(\n|\Z)')


def edited(text, drop=(), add=()):
    """TEXT without the includes DROP and with the includes ADD, pairs (header, the include it follows)."""
    for h in drop:
        text, n = include_line(h).subn(b'', text)
        if n != 1:
            raise SystemExit('--drop %s: %d includes in the file' % (h, n))
    for h, after in add:
        m = include_line(after).search(text)
        if not m:
            raise SystemExit('no include of %s in the file' % after)
        end = b'\r\n' if m[0].endswith(b'\r\n') else b'\n'
        text = text[:m.end()] + (b'' if m[0].endswith(b'\n') else end) + b'#include "' + h.encode() + b'"' + end + text[m.end():]
    return text


def runs(numbers):
    out = []
    for n in numbers:
        if out and n == out[-1][1] + 1:
            out[-1][1] = n
        else:
            out.append([n, n])
    return ' '.join('%d' % a if a == b else '%d-%d' % (a, b) for a, b in out)


def settle(base, made, is_accepted, judge):
    """(lost, undecided) of one compiled variant. BASE, MADE: {symbol: (code, references)}; JUDGE() gives {symbol: status}."""
    changed = sorted(k for k in base if made.get(k) != base[k] and is_accepted(k))
    status = judge() if changed else {}
    lost = [k for k in changed if k not in made or status.get(k) not in (*R.STRICT, R.UNSURE)]
    return lost, [k for k in changed if k not in lost and status.get(k) == R.UNSURE]


class Unit:
    def __init__(self, name):
        found = [j for j in R.jobs_of_manifests() if j[2]['source'].lower().endswith('/' + name.lower())]
        if len({j[2]['source'] for j in found}) != 1:
            raise SystemExit('%s: %d files of that name' % (name, len({j[2]['source'] for j in found})))
        self.jobs, self.path = found, R.W / found[0][2]['source']
        self.text, self.acc = self.path.read_bytes(), R.accepted()
        cache, tree = R.base_cache(), R.BaseTree()
        tree()
        self.base = [R.functions(R.base_object(j, cache, tree)) for j in found]

    def try_all(self, texts):
        """For each text: None if it does not compile, else [(program, lost, undecided)]."""
        out = [[] for _ in texts]
        for job, base in zip(self.jobs, self.base):
            _, man, tu, mod = job
            name = suites.object_name(tu)
            with vc5phase._Trees(vc5phase._tu_text(tu, None, None)[1], 'headerfit') as trees:
                def one(i):
                    with trees.lease() as root:
                        obj, _ = vc5phase._compile_tu(man, tu, mod, root, os.path.join(root, 'build', job[0], mod, name), texts[i])
                        if obj is None:
                            return None
                        made = R.functions(obj)

                        def judge():
                            return {k: r['status'] for k, r in R.judge(job, obj, lambda n: n, self.acc, ()).items()}
                        return (mod, *settle(base, made, lambda k: R.is_accepted(self.acc, mod, name, k), judge))
                with ThreadPoolExecutor(min(int(os.environ['BLOOD2_COMPILE_SLOTS']), 12)) as ex:
                    for i, r in enumerate(ex.map(one, range(len(texts)))):
                        out[i].append(r)
        return [None if None in o else o for o in out]


def short(symbols, n=4):
    return ' '.join(re.sub(r'^\?+', '', s)[:28] for s in symbols[:n]) + (' +%d' % (len(symbols) - n) if len(symbols) > n else '')


def losses(result):
    return sum(len(lost) for _, lost, _ in result)


def counts(unit, text, at, spec):
    ks = vc5phase._ks(spec)
    got = unit.try_all([vc5phase._place(text, at, k)[0] for k in ks])
    if None in got:
        raise SystemExit('the file does not compile with these edits')
    for p, job in enumerate(unit.jobs):
        lost = [set(g[p][1]) for g in got]
        fewest = min(map(len, lost))
        always = sorted(set.intersection(*lost))
        open_ = sorted({f for g in got for f in g[p][2]})
        print('%-11s fewest lost %d at %s%s%s' % (job[3], fewest, runs([k for k, l in zip(ks, lost) if len(l) == fewest]),
              '; never exact: ' + short(always) if always else '', '; ? ' + short(open_) if open_ else ''))
    good = [k for k, g in zip(ks, got) if not losses(g)]
    print('every program exact at', runs(good) or 'no count')


def search(unit, text, after, pairs, names):
    have = {m.decode().lower() for m in re.findall(rb'#[ \t]*include[ \t]*["<]([^">]+)', text)}
    every = {p.name for p in (R.W / 'src/engine').rglob('*.h')}
    pool = sorted(h for h in (names or every) if h.lower() not in have)
    if set(pool) - every:
        raise SystemExit('not in src/engine: ' + ' '.join(sorted(set(pool) - every)))

    def attempt(sets):
        got = unit.try_all([edited(text, add=[(h, after) for h in reversed(s)]) for s in sets])
        return sorted(((losses(g), s, g) for s, g in zip(sets, got) if g), key=lambda x: (x[0], x[1]))
    singles = attempt([()] + [(h,) for h in pool])
    nothing = next((g for _, s, g in singles if not s), None)
    print('%d of %d headers compile there' % (len(singles) - (nothing is not None), len(pool)))
    show(singles[:12])
    active = [s[0] for _, s, g in singles if s and g != nothing][:pairs]
    if len(active) > 1:
        print('pairs of', len(active), 'headers that change something')
        show(attempt(list(itertools.combinations(active, 2)))[:20])


def show(rows):
    for n, s, g in rows:
        print('%3d  %-44s %s' % (n, ' '.join(s) or '(nothing added)', '; '.join(
            '%s: %s%s' % (m, short(lost, 3), ' ? ' + short(open_, 2) if open_ else '') for m, lost, open_ in g if lost or open_)), flush=True)


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('unit'); ap.add_argument('what', choices=('counts', 'search')); ap.add_argument('range', nargs='?', default='0:31')
    ap.add_argument('--at', default='late'); ap.add_argument('--after'); ap.add_argument('--pairs', type=int, default=0)
    ap.add_argument('--from', dest='names'); ap.add_argument('--drop', action='append', default=[]); ap.add_argument('--add', action='append', default=[])
    a = ap.parse_args(argv)
    if not R.CONF.exists():
        raise SystemExit('run this in a workspace made by restore.py new')
    if a.what == 'search' and not a.after:
        ap.error('search needs --after HEADER')
    R.scratch_environment()
    unit = Unit(a.unit)
    text = edited(unit.text, a.drop, [x.split('@', 1) for x in a.add])
    if a.what == 'counts':
        counts(unit, text, a.at, a.range)
    else:
        search(unit, text, a.after, a.pairs, a.names and a.names.split(','))


if __name__ == '__main__':
    main(sys.argv[1:])
