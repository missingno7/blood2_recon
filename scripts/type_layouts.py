"""Member offsets of every structure in the source, measured with the compiler that builds it, and where partial views disagree.

  python scripts/type_layouts.py build           writes recon/knowledge/semantics/types.tsv (type, member, offset, size, declaration, files)
  python scripts/type_layouts.py gaps [TYPE]     same native object, same offset: a field one view names and another leaves unknown or names otherwise
  python scripts/type_layouts.py show TYPE       all views of one native object side by side
  python scripts/type_layouts.py odr [--check]   types that units of one program define differently: size, layout, members or only their types;
                                                 with --check everything but a member's type is an error

A probe that reads offsets and sizes is appended to a private copy of each unit, so inheritance, packing and vtables are the compiler's.
Views of one object are found from casts between their pointers and from recon/knowledge/semantics/views.tsv (view, native)."""
import bisect, collections, csv, hashlib, json, os, re, shutil, struct, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path[:0] = [str(Path(__file__).resolve().parent), str(Path(__file__).resolve().parents[1] / 'tools' / 'restore')]
import coff, suites
import restore

ROOT = suites.ROOT
OUT = ROOT / 'recon' / 'knowledge' / 'semantics'
UNITS = ROOT / 'build' / 'correspondence' / 'layouts.json'
CACHE = Path(suites.oracle_root()) / 'build' / 'layout_cache'          # shared by the workspaces of this checkout
MEASURES = b'1'          # raise it when the probe itself changes
COMMENT = re.compile(r'//[^\n]*|/\*.*?\*/', re.S)
HEAD = re.compile(r'\b(struct|class|union)\s+(\w+)\s*(?::[^{;]*)?\{')
UNKNOWN = re.compile(r'(?i)^(m_)?(unk|unknown|ours_|ours|pad|reserved|field|fill|opaque|dummy|gap|raw|bytes)')


def blank(text):
    return COMMENT.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), text)


def structures(text):
    """(name, [(member, declaration)], position) of every named structure defined at any depth."""
    text = blank(text)
    for m in HEAD.finditer(text):
        if re.search(r'template\s*<[^;{}]*$', text[:m.start()][-300:]):
            continue                    # a class template has no layout of its own
        depth, i, body = 1, m.end(), ''
        while i < len(text) and depth:
            c = text[i]
            depth += (c == '{') - (c == '}')
            if depth == 1 and c not in '{}':
                body += c
            elif depth == 1:
                body += ' ; '
            i += 1
        members = []
        for st in re.sub(r'^[ \t]*#.*$', '', body, flags=re.M).split(';'):
            st = re.sub(r'\b(public|private|protected)\s*:', ' ', st).strip()
            if not st or '(' in st or re.match(r'(friend|typedef|enum|static|virtual|using|template|struct\s+\w+$|class\s+\w+$)\b', st):
                continue
            head, *rest = re.split(r',(?![^<]*>)', st)
            for k, part in enumerate([head, *rest]):
                n = re.search(r'(\w+)\s*((?:\[[^\]]*\]\s*)*)$', part)
                if n and ':' not in part.replace('::', '') and not n[1].isdigit():
                    base = re.sub(r'[\s*&]*\w+\s*(?:\[[^\]]*\]\s*)*$', '', head)
                    members.append((n[1], ' '.join((part if k == 0 else base + ' ' + part).split())))
        if members:
            yield m[2], members, m.start()


def probe(job, defs, tmp, tree):
    """{type: (size, {member: (offset, size)})} as this unit's compiler lays them out."""
    suite, man, tu, mod = job
    raw = (tree / tu['source']).read_bytes()
    src_dir, ext = (tree / tu['source']).parent, Path(tu['source']).suffix
    result, turn = {}, [0]

    def ask(names):
        asks = [(t, m) for t in names for m in [None, *(m for m, _ in defs[t])]]
        dead = set()
        for _ in range(6):
            live = [(n, a) for n, a in enumerate(asks) if n not in dead and a[0] not in dead]
            if not live:
                return
            lines = ['', '#undef offsetof', 'extern const unsigned long RST_PROBE[];', 'const unsigned long RST_PROBE[] = {']
            first = raw.count(b'\n') + len(lines) + 1
            for n, (t, m) in live:
                lines.append('%d, sizeof(%s), 0,' % (n, t) if m is None else
                             '%d, (unsigned long)&((%s*)0x1000)->%s, sizeof(((%s*)0x1000)->%s),' % (n, t, m, t, m))
            lines.append('0xffffffff };')
            turn[0] += 1
            name = src_dir / ('rst_probe_%s_%d%s' % (tmp.name, turn[0], ext))
            obj = tmp / ('probe%d.obj' % turn[0])
            name.write_bytes(raw + '\n'.join(lines).encode() + b'\n')
            t2 = dict(tu, source=name.relative_to(tree).as_posix())
            made, err = restore.vc5phase._compile_tu(man, t2, mod, str(tree), str(obj), flags=' /Dprivate=public /Dprotected=public')
            if made:
                o = coff.CoffObj(obj.read_bytes())
                s = next((s for s in o.symbols if 'RST_PROBE' in s['name'] and s['section'] > 0), None)
                if s is None:
                    return
                data = o.section_data(s['section'] - 1)[s['value']:]
                v = struct.unpack('<%dI' % (len(data) // 4), data[:len(data) // 4 * 4])
                for k in range(0, len(v) - 2, 3):
                    if v[k] >= len(asks):
                        break
                    t, m = asks[v[k]]
                    if m is None:
                        result[t] = (v[k + 1], {})
                    elif t in result:
                        result[t][1][m] = (v[k + 1] - 0x1000, v[k + 2])
                return
            bad = {int(n) for n in re.findall(r'rst_probe_\w+\.\w+\((\d+)\)\s*:\s*error', err or '', re.I)}
            hit = {live[n - first][0] for n in bad if 0 <= n - first < len(live)}
            dead |= hit | {asks[n][0] for n in hit if asks[n][1] is None}
            if not hit:
                break
        if len(names) > 1:              # too many errors at once, or the compiler gave up: ask in halves
            ask(names[:len(names) // 2])
            ask(names[len(names) // 2:])
    ask(list(defs))
    return result


def definitions(job, tree):
    """{type: ([(member, declaration)], file)} that this unit really sees: its preprocessed text, conditions resolved."""
    suite, man, tu, mod = job
    env, cmd = restore.vc5phase._cmdline(man, tu, mod, '', str(tree), exact=True)
    src = tree / tu['source']
    cmd = [c for c in cmd if not c.startswith(('/Yu', '/Yc', '/YX', '/FA', '-FA'))]
    out = subprocess.run(cmd + ['/E', src.name], env=env, cwd=src.parent, capture_output=True).stdout.decode('latin-1').replace('\r', '')
    marks = [(m.end(), m[1].replace('\\\\', '/').replace('\\', '/')) for m in re.finditer(r'^#(?:line)? ?\d+ "([^"]*)".*$', out, re.M)]
    at, res = [a for a, _ in marks], {}
    base = tree.as_posix().lower() + '/'
    for name, members, pos in structures(out):
        k = bisect.bisect_right(at, pos) - 1
        f = marks[k][1] if k >= 0 else ''
        f = os.path.normpath(os.path.join(src.parent, f)).replace('\\', '/').lower()
        if f.startswith(base + 'src/') and not f.startswith(base + 'src/game/') and name not in res:
            res[name] = (members, f[len(base):])
    return res


def build():
    CACHE.mkdir(parents=True, exist_ok=True)
    texts, reached = {}, {}

    def key(job):
        """The unit's settings and the text of everything it includes: an unchanged unit needs no new measurement."""
        h = hashlib.sha256(MEASURES + json.dumps([job[2], job[1]['modules'][job[3]]], sort_keys=True).encode())
        for f in sorted(restore.includes(job, tree, reached)):
            if f not in texts:
                texts[f] = hashlib.sha256((tree / f).read_bytes()).digest()
            h.update(f.encode() + b'\0' + texts[f])
        return h.hexdigest()[:32]
    top = Path(tempfile.mkdtemp(prefix='layout_', dir=ROOT / 'build'))
    tree = top / 'tree'
    shutil.copytree(ROOT / 'src', tree / 'src')
    shutil.copytree(ROOT / 'recon' / 'manifests', tree / 'recon' / 'manifests')
    jobs = [j for j in restore.jobs_of_manifests() if '@' not in j[3]]

    def one(x):
        n, job = x
        saved = CACHE / (key(job) + '.json')
        if saved.exists():
            defs, res = json.loads(saved.read_text(encoding='utf-8'))
            return job, defs, res
        d = top / ('%03d' % n)
        d.mkdir()
        defs = definitions(job, tree)
        res = probe(job, {t: ms for t, (ms, _) in defs.items()}, d, tree)
        if res or not defs:
            part = d / 'result.json'
            part.write_text(json.dumps([defs, res]), encoding='utf-8')
            os.replace(part, saved)
        return job, defs, res
    rows, units, failed = collections.defaultdict(lambda: [set(), set()]), {}, []
    try:
        with ThreadPoolExecutor(20) as ex:
            for job, defs, res in ex.map(one, enumerate(jobs)):
                if not res and defs:
                    failed.append(restore.job_key(job))
                unit = units.setdefault('%s %s' % (job[3], job[2]['source']), {})
                for t, (size, ms) in res.items():
                    decl, f = defs[t]
                    unit[t] = [size, f, sorted((*ms[m], m, d) for m, d in decl if m in ms)]
                    for m, d in decl:
                        if m in ms:
                            k = (t, ms[m][0], m, ms[m][1], size, d)
                            rows[k][0].add(f)
                            rows[k][1].add(job[3])
    finally:
        shutil.rmtree(top, ignore_errors=True)
    OUT.mkdir(parents=True, exist_ok=True)
    UNITS.parent.mkdir(parents=True, exist_ok=True)
    UNITS.write_text(json.dumps(units), encoding='utf-8')
    out = [[t, '%#x' % o, m, s, '%#x' % size, decl, ', '.join(sorted(f)), ', '.join(sorted(im))] for (t, o, m, s, size, decl), (f, im) in sorted(rows.items())]
    (OUT / 'types.tsv').write_text('\n'.join('\t'.join(map(str, r)) for r in
                                   [['type', 'offset', 'member', 'size', 'type_size', 'declaration', 'files', 'images'], *out]) + '\n', encoding='utf-8', newline='\n')
    print(len(out), 'members of', len({r[0] for r in out}), 'types; units without a probe:', failed)


# One scalar type under the names the SDK, windows.h and StdLith (as macros) give it.
SCALARS = {n: kind for kind, names in {
    'u8': 'BYTE DBYTE uint8 unsigned_char', 'u16': 'WORD D_WORD uint16 unsigned_short', 'i32': 'BOOL DBOOL int long signed_int signed_long',
    'u32': 'DWORD DDWORD uint32 UINT unsigned unsigned_int unsigned_long'}.items() for n in names.split()}


def plain(decl):
    """A member declaration without the spelling: scalar aliases, struct/class keywords and spaces do not count, everything else does."""
    decl = re.sub(r'\b(struct|class)\s+', '', decl)
    decl = re.sub(r'\b(unsigned|signed)\s+(char|short|int|long)\b', r'\1_\2', decl)
    head = re.match(r'\w+', decl)
    if head and head[0] in SCALARS:
        decl = SCALARS[head[0]] + decl[head.end():]
    return re.sub(r'\s*([^\w\s])\s*', r'\1', ' '.join(decl.split()))


def odr(check=False):
    """Types whose definition differs between units of one program: different size, member offsets, member names,
    or only the declared type of a member. With --check all but the last are errors: every copy must describe the same memory."""
    units = json.load(open(UNITS, encoding='utf-8'))
    variants = collections.defaultdict(lambda: collections.defaultdict(set))
    for u, types in units.items():
        image, src = u.split(' ', 1)
        for t, (size, f, ms) in types.items():
            variants[image, t][size, f, tuple(map(tuple, ms))].add(src)
    merged = collections.defaultdict(set)
    for (image, t), vs in variants.items():
        shapes = {(size, tuple((o, n) for o, n, _, _ in ms)) for size, _, ms in vs}
        members = {tuple((o, m) for o, _, m, _ in ms) for _, _, ms in vs}
        texts = {tuple((o, m, plain(d)) for o, _, m, d in ms) for _, _, ms in vs}
        if len(texts) > 1:
            sizes = {size for size, _, _ in vs}
            kind = 'size' if len(sizes) > 1 else 'layout' if len(shapes) > 1 else 'members' if len(members) > 1 else 'types'
            merged[t].add((kind, image, len(vs), tuple(sorted({(hex(size), f) for size, f, _ in vs}))))
    print('type\tdifference\tprograms\tdefinitions')
    count = collections.Counter()
    for t, xs in sorted(merged.items()):
        kind = min((x[0] for x in xs), key=['size', 'layout', 'members', 'types'].index)
        count[kind] += 1
        print('%s\t%s\t%s\t%s' % (t, kind, ', '.join(sorted({x[1] for x in xs})), '; '.join('%s %s' % d for d in sorted({d for x in xs for d in x[3]}))))
    print('#', dict(count))
    sizes = collections.defaultdict(lambda: collections.defaultdict(set))
    for (image, t), vs in variants.items():
        for size, _, _ in vs:
            sizes[t][size].add(image)
    for t, xs in sorted(sizes.items()):
        if len(xs) > 1 and t not in merged:
            print('# %s has another size in another program: %s' % (t, '; '.join('%#x %s' % (z, ', '.join(sorted(i))) for z, i in sorted(xs.items()))))
    if check and set(count) - {'types'}:
        sys.exit('Copies of one structure disagree about its size, its offsets or the names of its members.')


def load():
    with open(OUT / 'types.tsv', encoding='utf-8', newline='') as f:
        rows = list(csv.DictReader(f, delimiter='\t', quoting=csv.QUOTE_NONE))
    types = collections.defaultdict(list)
    for r in rows:
        types[r['type']].append((int(r['offset'], 16), r['member'], int(r['size']), int(r['type_size'], 16), r['declaration'], r['files']))
    return types


def natives(types):
    """{view: native type}: reviewed rows first, then the plain name inside the view's name confirmed by a cast between the two."""
    out = {}
    p = OUT / 'views.tsv'
    if p.exists():
        with open(p, encoding='utf-8', newline='') as f:
            out = {r['view']: r['native'] for r in csv.DictReader(f, delimiter='\t')}
    var, casts = {}, collections.Counter()
    for p in (ROOT / 'src').rglob('*'):
        if p.suffix.lower() in ('.cpp', '.h', '.c') and 'game' not in p.relative_to(ROOT / 'src').parts[:1]:
            text = blank(p.read_text(encoding='latin-1'))
            local = collections.defaultdict(set)
            for t, v in re.findall(r'\b(\w+)\s*\*\s*(\w+)\s*[,;=)]', text):
                local[v].add(t)
            for t, v in re.findall(r'\(\s*(?:const\s+)?(?:struct\s+)?(\w+)\s*\*\s*\)\s*\(?\s*(\w+)\b', text):
                for u in local.get(v, ()):
                    if u != t and t in types and len(local[v]) == 1:
                        casts[t, u] += 1
    for (t, u), n in casts.most_common():
        if t not in out and re.search(r'(?i)view|ours|owner|cleanup|load', t) and u in types | {'Model': 0}:
            out[t] = u
    return out


def groups(types):
    nat, g = natives(types), collections.defaultdict(set)
    for t in types:
        root, seen = t, set()
        while root in nat and root not in seen:
            seen.add(root)
            root = nat[root]
        g[root].add(t)
    return g


def gaps(only=None):
    types = load()
    for root, views in sorted(groups(types).items()):
        if len(views) < 2 and len({x[5] for t in views for x in types[t]}) < 2 or only and only not in views | {root}:
            continue
        at = collections.defaultdict(set)
        for t in views:
            for o, m, s, _, d, f in types[t]:
                at[o].add((m, s, t, d, f))
        lines = []
        for o, ms in sorted(at.items()):
            names = {re.sub(r'^m_(p|n|b|f|h)?(?=[A-Z])', '', m[0]).lower() for m in ms}
            if len(names) > 1:
                lines.append('  +%#05x  %s' % (o, ' | '.join('%s::%s (%d)' % (t, m, s) for m, s, t, _, _ in sorted(ms))))
        # unknown bytes of one view that another view explains
        for t in views:
            for o, m, s, _, d, _ in types[t]:
                if UNKNOWN.match(m) and s > 4:
                    inside = sorted({(o2, m2) for t2 in views if t2 != t for o2, m2, _, _, _, _ in types[t2] if o <= o2 < o + s and not UNKNOWN.match(m2)})
                    if inside:
                        lines.append('  +%#05x  %s::%s [%d bytes] holds %s' % (o, t, m, s, ', '.join('%s +%#x' % (b, a) for a, b in inside[:12])))
        if lines:
            print('%s: %s' % (root, ', '.join(sorted(views - {root}))))
            print('\n'.join(lines))


def show(name):
    types = load()
    for root, views in groups(types).items():
        if name in views or name == root:
            for o, m, s, size, d, f, t in sorted((*x, t) for t in views for x in types[t]):
                print('+%#05x %-4d %-28s %-34s %s' % (o, s, t, m, f))


if __name__ == '__main__':
    if len(sys.argv) < 2 or sys.argv[1] not in ('build', 'gaps', 'show', 'odr'):
        sys.exit(__doc__)
    {'build': build, 'odr': lambda: odr('--check' in sys.argv), 'gaps': lambda: gaps(*sys.argv[2:3]), 'show': lambda: show(sys.argv[2])}[sys.argv[1]]()
