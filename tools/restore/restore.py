"""Private workspaces for source restoration: edit freely, see in seconds which compiled functions changed, keep what is neutral.

  python tools/restore/restore.py new DIR            a workspace (own git history, base = this checkout's src/) outside the repository
Inside a workspace (run from its root):
  python tools/restore/restore.py check              compile every unit that reaches a changed file; report changed and lost functions
  python tools/restore/restore.py check --all | NAME... | --functions      all units | units by name | list each changed function
  python tools/restore/restore.py rename TABLE [DIR|FILE...]   whole-word renames; TABLE lines: old|new|evidence. Refuses taken names
  python tools/restore/restore.py isolate            find the largest part of the current edits that loses nothing; the rejected
                                                     part goes to rejected/<n>.diff and is taken out of the source
  python tools/restore/restore.py save TEXT          check, then record the current state as a commit of the workspace
  python tools/restore/restore.py patch OUTDIR       promotion input: patch.json, delta.json (when functions are renamed) and tus.txt per suite

`check` compares each object with the one of the base source: code bytes and relocation targets, function by function, after the
renames found in the edit. An equal object cannot lose a match. A function that differs is judged by the strict verifier: LOST when it
was accepted and is no longer exact. The publication gate stays the only proof."""
import collections, csv, difflib, hashlib, json, os, re, shutil, subprocess, sys, tempfile, threading, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

W = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(W / 'scripts'), str(W / 'scripts' / 'agent')]
CONF = W / '.restore.json'
if CONF.exists():
    os.environ.setdefault('BLOOD2_ORACLE_ROOT', json.loads(CONF.read_text())['main'])
    os.environ.setdefault('BLOOD2_COMPILE_SLOTS', '28')
import coff, engverify, suites
import build_renderer
import vc5phase

STRICT = ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')
TOKEN = re.compile(rb'[A-Za-z_][A-Za-z0-9_]*|[0-9][0-9A-Za-z_.]*|"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'|\s+|[^\sA-Za-z0-9_]')
WORD = re.compile(rb'[A-Za-z_][A-Za-z0-9_]*$')
COPIED = ['src', 'scripts', 'tools', 'recon/manifests', 'recon/state', 'recon/knowledge/source_notes', 'recon/knowledge/headers',
          'recon/knowledge/compiler', 'recon/knowledge/semantics', 'recon/ledger_identity_migrations.tsv', 'recon/path_migrations.tsv',
          'recon/discarded_copies.tsv', 'recon/syntax_evidence.json', 'recon/corrections', 'docs/QUICKSTART.md', 'docs/GOALS.md',
          'docs/restoration']


def new(target):
    target = Path(target).resolve()
    if W in target.parents or target == W:
        sys.exit('The workspace must lie outside the repository.')
    if target.exists() and any(target.iterdir()):
        sys.exit('%s is not empty.' % target)
    for name in COPIED:
        src, dst = W / name, target / name
        if src.is_dir():
            shutil.copytree(src, dst, ignore=shutil.ignore_patterns('__pycache__', '*.pyc'))
        elif src.exists():
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src, dst)
    main = json.loads(CONF.read_text())['main'] if CONF.exists() else str(suites.oracle_root())
    (target / '.restore.json').write_text(json.dumps({'main': main}))
    (target / '.gitignore').write_text('__pycache__/\n*.pyc\n/build/\n/.trial/\n/rejected/\n/.restore.json\n/out/\n')
    (target / '.gitattributes').write_text('* -text\n')
    (target / 'analysis').mkdir(exist_ok=True)
    for name in ('engine_functions.json', 'engine_errnames.json', 'renderer_knowledge.json', 'library_attributions.json'):
        if (Path(main) / 'analysis' / name).exists():
            shutil.copy2(Path(main) / 'analysis' / name, target / 'analysis' / name)
    git = ['git', '-C', str(target), '-c', 'user.name=workspace', '-c', 'user.email=workspace@localhost', '-c', 'core.autocrlf=false']
    subprocess.run(git + ['init', '-q'], check=True)
    subprocess.run(git + ['add', '-A', '--', 'src', 'recon', '.gitignore', '.gitattributes'], check=True, capture_output=True)
    subprocess.run(git + ['commit', '-q', '-m', 'base'], check=True)
    subprocess.run(git + ['tag', 'base'], check=True)
    print('workspace', target)


def git(*args, binary=False):
    r = subprocess.run(['git', '-C', str(W), '-c', 'core.autocrlf=false', '-c', 'core.quotepath=false', '-c', 'user.name=workspace',
                        '-c', 'user.email=workspace@localhost', *args], capture_output=True)
    if r.returncode:
        sys.exit(r.stderr.decode(errors='replace'))
    return r.stdout if binary else r.stdout.decode(errors='replace')


def changed_files(against='base'):
    names = set(git('diff', '--name-only', against, '--', 'src').split('\n')) | \
        set(git('ls-files', '--others', '--exclude-standard', '--', 'src').split('\n'))
    return sorted(n for n in names if n)


def base_text(name, against='base'):
    r = subprocess.run(['git', '-C', str(W), 'show', '%s:%s' % (against, name)], capture_output=True)
    return r.stdout if r.returncode == 0 else None


# ---- units and what they include
def jobs_of_manifests(root=W):
    out = []
    for suite in suites.SUITES:
        man = suites.manifest(suite, root)
        for tu in man['translation_units']:
            for mod in tu['modules']:
                if mod in man['modules']:
                    out.append((suite, man, tu, mod))
    return out


def includes(job, root, cache):
    """Every file under src/ that the unit reaches by #include (all preprocessor arms)."""
    _, man, tu, mod = job
    cfg = man['modules'][mod]
    lib = man.get('libraries', {}).get(tu.get('lib'), {})
    dirs = [Path(root) / d for d in lib.get('include_dirs', []) + cfg.get('include_dirs', []) +
            tu.get('include_dirs', man.get('include_dirs', [])) if suites.local_include(d)]
    seen, todo = set(), [Path(root) / tu['source']]
    while todo:
        p = Path(os.path.normpath(todo.pop()))
        if p in seen:
            continue
        seen.add(p)
        if p not in cache:
            cache[p] = re.findall(rb'^[ \t]*#[ \t]*include[ \t]*["<]([^">]+)[">]', p.read_bytes(), re.M)
        for name in cache[p]:
            for d in [p.parent, *dirs]:
                q = d / name.decode('latin-1')
                if q.is_file():
                    todo.append(q)
                    break
    return {p.relative_to(root).as_posix().lower() for p in seen if root in p.parents}


# ---- renames contained in an edit
def tokens(text):
    return TOKEN.findall(text)


def hunks(old, new):
    a, b = old.splitlines(True), new.splitlines(True)
    return a, b, difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes()


def renames_of(edits):
    """{old: new} of the identifiers that an edit replaces one for one."""
    votes = collections.defaultdict(collections.Counter)
    for old, new in edits:
        if old is None or new is None:
            continue
        a, b, ops = hunks(old, new)
        for op, i, j, k, l in ops:
            if op == 'replace':
                x, y = [t for t in tokens(b''.join(a[i:j])) if not t.isspace()], [t for t in tokens(b''.join(b[k:l])) if not t.isspace()]
                if len(x) == len(y):
                    for s, t in zip(x, y):
                        if s != t and WORD.match(s) and WORD.match(t):
                            votes[s.decode()][t.decode()] += 1
    return {k: v.most_common(1)[0][0] for k, v in votes.items()}


def signatures():
    """symbols.tsv of the workspace: 'old<TAB>new' mangled names of functions whose parameter or return type changes on purpose."""
    p = W / 'symbols.tsv'
    return dict(l.split('\t')[:2] for l in p.read_text(encoding='utf-8').splitlines() if l.strip()) if p.exists() else {}


def moves():
    """moves.tsv of the workspace: 'source<TAB>to<TAB>symbol<TAB>modules' of accepted functions that another unit now provides."""
    p = W / 'moves.tsv'
    rows = [l.split('\t') for l in p.read_text(encoding='utf-8').splitlines() if l.strip()] if p.exists() else []
    return [dict(zip(('source', 'to', 'symbol', 'modules'), r)) for r in rows]


def scratch_environment():
    """Keep temporary files and compiler locks of this workspace in its .trial folder."""
    trial = W / '.trial'
    trial.mkdir(exist_ok=True)
    tempfile.tempdir = str(trial)
    for var in ('TMP', 'TEMP'):
        os.environ[var] = str(trial)
    os.environ['BLOOD2_COMPILE_LOCK_DIR'] = str(trial / 'locks')


def renamer(names):
    exact = signatures()
    if exact:
        plain = _renamer(names)
        return lambda s: exact.get(s) or plain(s)
    return _renamer(names)


def _renamer(names):
    if not names:
        return lambda s: s
    alt = '|'.join(sorted(map(re.escape, names), key=len, reverse=True))
    # a mangled name is ?name@scope@@..., with types as Uname@@, Vname@@, Tname@@, W4name@@
    rx = re.compile(r'(?<![A-Za-z0-9_])(?:%s)(?![A-Za-z0-9_])|(?:(?<=[UVT])|(?<=W4)|(?<=\?\?[0-9])|(?<=\?\?_[GE]))(?:%s)(?=@)|(?<=^_)(?:%s)$'
                    % (alt, alt, alt))
    return lambda s: rx.sub(lambda m: names[m[0]], s)


# ---- one object
LOCAL = re.compile(r'^(\$[A-Za-z]+|_\$[A-Z]+|__sti__|___sti__\w*?_cpp_|\?\?_C@)[\w@?$]*$')


def functions(path, places=None):
    """{symbol: (code, relocations)} of every code symbol of an object, compiler-numbered local names reduced to their kind.
    PLACES, a dictionary, receives {(symbol, offset): place of the compiler-numbered constant or variable used there}."""
    o = coff.CoffObj(open(path, 'rb').read())
    for s in o.symbols:                          # one exit callback of the Intel compiler: its name is a memory address
        if s['class'] == 3 and s['type'] == 0x20 and re.match(r'__[0-9a-f]{7,8}$', s['name']):
            s['name'] = '__exit_callback'
    by_index = {s['index']: s for s in o.symbols}
    out = {}
    for n, sec in enumerate(o.sections):
        if not sec['flags'] & 0x20:
            continue
        fs = sorted((s for s in o.symbols if s['section'] == n + 1 and s['type'] == 0x20 and s['class'] in (2, 3)), key=lambda s: s['value'])
        if not fs:
            fs = [s for s in o.symbols if s['section'] == n + 1 and s['class'] == 3 and s['value'] == 0][:1]
        data, rel = o.section_data(n), o.relocs(n)
        for i, f in enumerate(fs):
            lo, hi = f['value'], fs[i + 1]['value'] if i + 1 < len(fs) else len(data)
            refs, used = [], {}
            for va, sym, typ in rel:
                if lo <= va < hi:
                    s = by_index[sym]
                    name = s['name']
                    if name.startswith('.') or (LOCAL.match(name) and s['section'] > 0):
                        m = LOCAL.match(name)
                        if m and s['section'] != n + 1:
                            used[va - lo] = (s['section'], s['value'])
                        text = None
                        if name.startswith(('$SG', '??_C@')):              # a string literal: its text counts, not its number
                            text = o.section_data(s['section'] - 1)[s['value']:].split(b'\0', 1)[0]
                        name = ('local', m[1] if m else name, (s['value'] - lo) if s['section'] == n + 1 else None, text)
                    refs.append((va - lo, typ, name))
            key, k = f['name'], 2
            while key in out:
                key, k = '%s#%d' % (f['name'], k), k + 1
            out[key] = (data[lo:hi], refs)
            if places is not None:
                places.update({(key, at): where for at, where in used.items()})
    return out


def shared_differently(before, after):
    """The functions whose anonymous constants are shared with other functions in one object and not in the other. Equal code and
    equal values hide this: the original can have the same value twice, and then each function needs its own copy."""
    common = sorted(before.keys() & after.keys())
    out = set()
    for one, two in ((before, after), (after, before)):
        first = {}                                # place in ONE -> its first use; every later use must agree with it in TWO
        for use in common:
            lead = first.setdefault(one[use], use)
            if two[lead] != two[use]:
                out |= {lead[0], use[0]}
    return out


def compile_job(job, root, obj):
    _, man, tu, mod = job
    try:
        return vc5phase._compile_tu(man, tu, mod, str(root), str(obj))
    except Exception as e:
        return None, repr(e)


def job_key(job):
    return '%s|%s|%s' % (job[0], job[2]['source'], job[3]) + ('|' + job[2]['obj'] if job[2].get('obj') else '')


def accepted():
    out = {}
    for p in (W / 'recon' / 'state').glob('*.tsv'):
        with open(p, encoding='utf-8', newline='') as f:
            rows = csv.DictReader(f, delimiter='\t')
            if 'symbol' in (rows.fieldnames or []):
                out[p.name[:-4]] = {(r['object'].lower(), r['symbol']): r for r in rows}
    return out


def is_accepted(acc, mod, obj, symbol):
    rows = acc.get(mod, {})
    return (obj.lower(), symbol) in rows or any(o == obj.lower() and s.startswith('re:') and re.match(s[3:], symbol)
                                                for o, s in rows if s.startswith('re:'))


def base_cache():
    """Objects of the base source, shared by all workspaces of the same base."""
    h = hashlib.sha256()
    h.update(git('rev-parse', 'base:src').encode() + git('rev-parse', 'base:recon/manifests').encode())
    d = Path(json.loads(CONF.read_text())['main']) / 'build' / 'restore_base' / h.hexdigest()[:16]
    d.mkdir(parents=True, exist_ok=True)
    return d


def base_object(job, cache, basetree):
    p = cache / (hashlib.sha256(job_key(job).encode()).hexdigest()[:20])
    obj = p / suites.object_name(job[2])
    if not obj.exists():
        p.mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(dir=cache) as t:
            made, err = compile_job(job, basetree(), Path(t) / obj.name)
            if made is None:
                raise RuntimeError('base source does not compile: %s %s' % (job_key(job), err))
            try:
                os.replace(made, obj)
            except PermissionError:           # another thread or workspace made the same object and somebody reads it
                if not obj.exists():
                    raise
    return obj


class BaseTree:
    def __init__(self):
        self.path = None

    def __call__(self):
        if self.path is None:
            d = W / '.trial' / 'base'
            if not d.exists():
                d.parent.mkdir(exist_ok=True)
                t = Path(tempfile.mkdtemp(dir=d.parent))
                subprocess.run('git -C "%s" archive base src recon/manifests | tar -x -C "%s"' % (W.as_posix(), t.as_posix()), shell=True, check=True)
                try:
                    t.rename(d)
                except OSError:
                    pass
            self.path = d
        return self.path


def unit_renamer(names, job, root, have, cache={}):
    """The renames as this unit sees them. An identifier can be renamed in one part of the source while another part still has its own
    declaration of the old name (the engine's and the renderer's view of one structure). HAVE: every name in the unit's new object;
    a symbol follows the full table unless only the table without the identifiers that the unit still uses gives a name in HAVE."""
    full, part = renamer(names), []

    def partial(n):
        if not part:
            used = set()
            for f in includes(job, root, {}):
                if f not in cache:
                    cache[f] = {t.decode('latin-1') for t in tokens((Path(root) / f).read_bytes()) if WORD.match(t)}
                used |= cache[f]
            part.append(renamer({k: v for k, v in names.items() if k not in used}))
        return part[0](n)

    def new(n):
        if n in have:
            return n               # a name that the new object still has was not renamed in this unit
        m = full(n)
        if m in have:
            return m
        q = partial(n)
        return q if q in have else m
    return new


def judge(job, obj, new, acc, changed):
    """Strict verdict of the changed functions: (lost, still or newly exact). NEW: old symbol -> new symbol in this unit."""
    suite, man, tu, mod = job
    tu2 = dict(tu)
    for field in ('functions', 'not_linked', 'ignore'):
        v = tu.get(field, {}).get(mod)
        if v:
            ren = (lambda n: n if n.startswith('re:') else new(n))
            tu2[field] = {**tu[field], mod: {ren(k): x for k, x in v.items()} if isinstance(v, dict) else [ren(k) for k in v]}
    engverify.ROOT = str(suites.oracle_root())
    res = build_renderer.verify(mod, man['modules'][mod], [(tu2, str(obj))])[0]
    return {('__exit_callback' if re.match(r'__[0-9a-f]{7,8}$', r['func']) else r['func']): r for r in res}


RENAMED = collections.defaultdict(dict)      # source -> {old symbol: (its new name, accepted)}, filled by run()


def base_keys():
    """The units that the base builds, by job key."""
    if not hasattr(base_keys, 'keys'):
        base_keys.keys = {job_key(j) for j in jobs_of_manifests(BaseTree()())}
    return base_keys.keys


def run(jobs, root, names, acc, stop=False):
    """Compile JOBS from ROOT and compare with the base objects. Returns (lost, changed, gained, failures). STOP: end at the first loss."""
    cache, basetree = base_cache(), BaseTree()
    basetree()
    top = Path(tempfile.mkdtemp(prefix='rst_', dir=W / '.trial'))
    known = base_keys()

    halt = threading.Event()

    def one(ix):
        i, job = ix
        if halt.is_set():
            return None
        d, obj_name = top / str(i), suites.object_name(job[2])
        d.mkdir()
        obj, err = compile_job(job, root, d / suites.object_name(job[2]))
        if obj is None:
            if stop:
                halt.set()
            return job, None, err, None
        there, here = {}, {}
        b = functions(obj, here)
        have = {*b, *(n for _, r in b.values() for _, _, n in r if isinstance(n, str))}
        now = unit_renamer(names, job, root, have)
        base = functions(base_object(job, cache, basetree), there) if job_key(job) in known else {}      # a unit that the edit adds
        a = {now(k): (c, [(o, t, now(n) if isinstance(n, str) else n) for o, t, n in r]) for k, (c, r) in base.items()}
        diff = sorted({k for k in a.keys() | b.keys() if a.get(k) != b.get(k)} |
                      shared_differently({(now(k), at): where for (k, at), where in there.items()}, here))
        # Intel's compiler can put the body into 'name.' and leave a stub in 'name'; the accepted function is both together
        diff = sorted({*diff, *(k.replace('.@', '@') for k in diff if '.@' in k and k.replace('.@', '@') in b)})
        res = judge(job, obj, now, acc, diff) if diff else {}
        was = {now(k): k for k in base}
        if stop and any(is_accepted(acc, job[3], obj_name, was.get(k, k)) and res.get(k, {}).get('status') not in (*STRICT, UNSURE) for k in diff):
            halt.set()
        return job, (diff, b, was), None, res
    lost, changed, gained, failed = [], [], [], []
    try:
        with ThreadPoolExecutor(min(int(os.environ['BLOOD2_COMPILE_SLOTS']), 16)) as ex:
            for made in ex.map(one, enumerate(jobs)):
                if made is None:
                    continue
                job, d, err, res = made
                if d is None:
                    failed.append((job_key(job), err))
                    continue
                diff, b, was = d
                ob = suites.object_name(job[2])
                seen = RENAMED[job[2]['source']]      # one unit is built for several images: accepted in any of them counts
                for k, old in was.items():
                    if k != old and k in b:
                        seen[old] = (k, is_accepted(acc, job[3], ob, old) or seen.get(old, (k, False))[1])
                for k in diff:
                    ok = k in b and res.get(k, {}).get('status') in STRICT
                    before = is_accepted(acc, job[3], ob, was.get(k, k))
                    row = (job[3], job[2]['source'], k, 'gone' if k not in b else res.get(k, {}).get('status', '?'))
                    changed.append(row)
                    if before and not ok:
                        lost.append(row)
                    elif ok and not before:
                        gained.append(row)
    finally:
        shutil.rmtree(top, ignore_errors=True)
    return lost, changed, gained, failed


UNSURE = 'CODEGEN_EQUIVALENT'                 # equal code; who owns a shared copy or a variable shows only in the whole program


def confirmed(lost):
    """The rows of LOST that the whole program confirms. A row judged UNSURE from its object alone is decided by a full build of its image."""
    asked = [r for r in lost if r[3] == UNSURE]
    if not asked:
        return lost
    mods = {j[3]: (j[0], suites.object_name(j[2])) for j in jobs_of_manifests()}
    owner = {(j[3], j[2]['source']): suites.object_name(j[2]) for j in jobs_of_manifests()}
    exact = set()
    for suite in sorted({mods[r[0]][0] for r in asked}):
        cmd = [sys.executable, '-B', str(W / 'scripts' / ('build_%s.py' % suite)), '--root', str(W)]
        for m in sorted({r[0] for r in asked if mods[r[0]][0] == suite}):
            cmd += ['--module', m]
        status = W / 'analysis' / ('%s_recon_status.json' % suite)
        status.unlink(missing_ok=True)
        subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, cwd=W)
        if status.exists():
            for m, v in json.loads(status.read_text()).items():
                exact |= {(m, r['obj'], r['func']) for r in v['results'] if r['status'] in STRICT}
    return [r for r in lost if r[3] != UNSURE or (r[0], owner[r[0], r[1]], r[2]) not in exact]


def affected(files, root=W):
    cache, want = {}, {f.lower() for f in files}
    return [j for j in jobs_of_manifests() if includes(j, root, cache) & want]


def current_names(against='base'):
    return renames_of([(base_text(f, against), (W / f).read_bytes() if (W / f).exists() else None) for f in changed_files(against)])


def new_units(jobs, changed, root=W):
    """What to know about units that the edit adds: functions without a strict match (no accepted row can report them as lost, but
    the linker may select their copies), and objects that the recorded link order does not name yet."""
    out = []
    for job in jobs:
        out.append('NEW UNIT ' + job_key(job))
        out += ['  NOT EXACT %s %s' % (k, status) for mod, source, k, status in changed
                if (mod, source) == (job[3], job[2]['source']) and status not in STRICT
                and (k, status) not in (('.text', '?'), ('.text1', '?'))]        # the compiler's own empty sections
        order, obj = Path(root) / 'scripts' / 'link' / (job[3] + '.order'), suites.object_name(job[2]).lower()
        if order.is_file() and obj not in {l.partition('#')[0].strip().lower() for l in order.read_text().splitlines()}:
            out.append('  NO LINK POSITION: add %s to scripts/link/%s.order' % (obj, job[3]))
    return out


def check(args):
    t0 = time.time()
    keys = [a.lower() for a in args if not a.startswith('--')]
    files = changed_files()
    if '--all' in args:
        jobs = jobs_of_manifests()
    elif keys:
        jobs = [j for j in jobs_of_manifests() if any(k in j[2]['source'].lower() for k in keys)]
    else:
        jobs = affected(files)
        gone = [f for f in files if not (W / f).exists()]
        if gone:
            jobs = jobs_of_manifests()
    lost, changed, gained, failed = run(jobs, W, current_names(), accepted())
    for k, err in failed:
        print('COMPILE FAILED', k, '\n' + ('\n'.join(l for l in err.splitlines() if 'error' in l.lower() or 'fatal' in l.lower()) or err)[:1200])
    for r in (changed if '--functions' in args else []):
        print('CHANGED', *r)
    alone, lost = len(lost), confirmed(lost)
    if alone > len(lost):
        print('%d functions look lost in their object alone and are exact in the whole program.' % (alone - len(lost)))
    for r in lost:
        print('LOST   ', *r)
    for r in gained:
        print('GAINED ', *r)
    print('%d files changed, %d compiles, %.0fs: %d functions differ from the base, %d lost, %d gained, %d units do not compile'
          % (len(files), len(jobs), time.time() - t0, len(changed), len(lost), len(gained), len(failed)))
    now = {job_key(j) for j in jobs_of_manifests()}
    for k in sorted(base_keys() - now):
        print('NO LONGER BUILT', k, '(its accepted functions need another owner)')
    for line in new_units([j for j in jobs_of_manifests() if job_key(j) not in base_keys()], changed):
        print(line)
    ok = not lost and not failed
    print('RESULT', 'OK' if ok else 'NOT NEUTRAL')
    return ok


def rename(args):
    table, scope = args[0], args[1:] or ['src/engine', 'src/renderer', 'src/libraries', 'src/drivers']
    pairs = {}
    for l in open(table, encoding='utf-8'):
        if l.strip() and not l.startswith('#'):
            a, b = l.rstrip('\n').split('|')[:2]
            if a in pairs:
                sys.exit('twice in the table: ' + a)
            pairs[a.strip()] = b.strip()
    files = [p for s in scope for p in ([W / s] if (W / s).is_file() else sorted((W / s).rglob('*'))) if p.is_file()]
    text = {p: p.read_bytes() for p in files}
    used = collections.Counter(t.decode() for b in text.values() for t in re.findall(rb'[A-Za-z_][A-Za-z0-9_]*', b))
    bad = [(a, b) for a, b in pairs.items() if used[b] and b not in pairs]
    for a, b in bad:
        print('TAKEN  %s -> %s: %s already occurs %d times in this scope (narrow the scope, or check that both are the same thing and pass --merge)'
              % (a, b, b, used[b]))
    if bad and '--merge' not in sys.argv:
        for a, _ in bad:
            del pairs[a]
    for a in [a for a in pairs if not used[a]]:
        print('UNUSED ', a)
        del pairs[a]
    if not pairs:
        return
    rx = re.compile(rb'(?<![A-Za-z0-9_])(?:' + b'|'.join(sorted((re.escape(a.encode()) for a in pairs), key=len, reverse=True)) + rb')(?![A-Za-z0-9_])')
    n = 0
    for p, b in text.items():
        c = rx.sub(lambda m: pairs[m[0].decode()].encode(), b)
        if c != b:
            p.write_bytes(c)
            n += 1
    print('%d names in %d files' % (len(pairs), n))


# ---- isolate
def word_sub(pairs):
    if not pairs:
        return lambda b: b
    rx = re.compile(rb'(?<![A-Za-z0-9_])(?:' + b'|'.join(sorted(map(re.escape, pairs), key=len, reverse=True)) + rb')(?![A-Za-z0-9_])')
    return lambda b: rx.sub(lambda m: pairs[m[0]], b)


class Edit:
    """The edit of a set of files, split into independent pieces.

    A name that vanished everywhere in favour of a new one is a piece of its own ('name', old, new). What is left is compared with the
    renamed text: single words replaced in place are pieces per word pair, other hunks are joined when they share a name that only
    exists before or only after."""

    def __init__(self, files, against):
        self.text = {f: (base_text(f, against), (W / f).read_bytes() if (W / f).exists() else None) for f in files}
        words = lambda b: set(re.findall(rb'[A-Za-z_]\w*', b or b''))
        old_words = set().union(*(words(o) for o, _ in self.text.values()))
        new_words = set().union(*(words(n) for _, n in self.text.values()))
        names = {a.encode(): b.encode() for a, b in renames_of(self.text.values()).items()}
        names = {a: b for a, b in names.items() if a not in new_words and b not in old_words}
        once = collections.Counter(names.values())
        self.names = {a: b for a, b in names.items() if once[b] == 1}
        sub = word_sub(self.names)
        self.mid = {f: (None if o is None else sub(o)) for f, (o, n) in self.text.items()}
        self.ops, parent, pieces = {}, {}, collections.defaultdict(list)

        def find(x):
            parent.setdefault(x, x)
            while parent[x] != x:
                parent[x] = parent[parent[x]]
                x = parent[x]
            return x
        mid_words = set().union(*(words(m) for m in self.mid.values()))
        for f, (o, n) in self.text.items():
            if o is None or n is None:
                pieces[find(('file', f))].append((f, None, None))
                continue
            a, b, ops = self.ops[f] = hunks(self.mid[f], n)
            for h, (op, i, j, k, l) in enumerate(ops):
                if op == 'equal':
                    continue
                x, y = tokens(b''.join(a[i:j])), tokens(b''.join(b[k:l]))
                subs = [(p, s, t) for p, (s, t) in enumerate(zip(x, y)) if s != t]
                if len(x) == len(y) and all(WORD.match(s) and WORD.match(t) for _, s, t in subs):
                    for p, s, t in subs:
                        pieces[find((s, t))].append((f, h, p))
                    continue
                me = find(('hunk', f, h))
                for w in {w for w in set(x) ^ set(y) if WORD.match(w) and (w not in mid_words or w not in new_words)}:
                    parent[find(('word', w))] = me = find(me)
                pieces[me].append((f, h, None))
        joined = collections.defaultdict(list)
        for k, v in pieces.items():
            joined[find(k)] += v
        self.atoms = [(('name', a, b), [(f, 'name', a) for f, (o, _) in self.text.items() if a in words(o)]) for a, b in self.names.items()]
        self.atoms += list(joined.items())

    def label(self, atom):
        k, v = atom
        if k[0] == 'name':
            return '%s -> %s' % (k[1].decode(), k[2].decode())
        if isinstance(k[0], bytes):
            return '%s -> %s in %s' % (k[0].decode(), k[1].decode(), ', '.join(sorted({f for f, _, _ in v})[:3]))
        lines = []
        for f, h, _ in v[:3]:
            lines.append(f if h is None else '%s:%d' % (f, self.ops[f][2][h][3] + 1))
        return ', '.join(lines) + (' and %d more' % (len(v) - 3) if len(v) > 3 else '')

    def apply(self, chosen, root):
        taken = {k[1] for k, _ in chosen if k[0] == 'name'}
        back = word_sub({b: a for a, b in self.names.items() if a not in taken})
        pick, whole = collections.defaultdict(set), set()
        for k, v in chosen:
            if k[0] != 'name':
                for f, h, p in v:
                    whole.add(f) if h is None else pick[f].add((h, p))
        for f, (o, n) in self.text.items():
            dst = Path(root) / f
            if o is None or n is None:
                text = n if f in whole else o
            else:
                a, b, ops = self.ops[f]
                out = []
                for h, (op, i, j, k, l) in enumerate(ops):
                    want = {p for m, p in pick[f] if m == h}
                    if op == 'equal' or None in want:
                        out.append(b''.join(b[k:l]))
                    elif want:
                        x, y = tokens(b''.join(a[i:j])), tokens(b''.join(b[k:l]))
                        out.append(b''.join(y[q] if q in want else t for q, t in enumerate(x)))
                    else:
                        out.append(b''.join(a[i:j]))
                text = back(b''.join(out))
            if text is None:
                dst.unlink(missing_ok=True)
            else:
                dst.parent.mkdir(parents=True, exist_ok=True)
                if not dst.exists() or dst.read_bytes() != text:
                    dst.write_bytes(text)


def isolate(args):
    files = changed_files('HEAD')
    if not files:
        sys.exit('Nothing changed since the last save.')
    edit = Edit(files, 'HEAD')
    trial = W / '.trial' / 'tree'
    if trial.exists():
        shutil.rmtree(trial)
    trial.mkdir(parents=True)
    subprocess.run('git -C "%s" archive HEAD src recon/manifests | tar -x -C "%s"' % (W.as_posix(), trial.as_posix()), shell=True, check=True)
    acc, tries, uncompiled = accepted(), [0], set()
    jobs, all_changed = affected(files, W), changed_files()

    def good(chosen):
        """Every unit that the chosen pieces reach still has all its matches."""
        tries[0] += 1
        edit.apply(chosen, trial)
        names = renames_of([(base_text(f), (trial / f).read_bytes() if (trial / f).exists() else None) for f in all_changed])
        cache, want = {}, {f.lower() for _, v in chosen for f, _, _ in v}
        lost, _, _, failed = run([j for j in jobs if includes(j, trial, cache) & want], trial, names, acc, stop=True)
        good.failed = bool(failed)
        return not [r for r in lost if r[3] != UNSURE] and not failed

    def grow(kept, rest):
        if not rest or good(kept + rest):
            return kept + rest
        if len(rest) == 1:
            if good.failed:
                uncompiled.add(rest[0][0])
            return kept
        half = len(rest) // 2
        return grow(grow(kept, rest[:half]), rest[half:])
    kept = grow([], edit.atoms)
    again = [a for a in edit.atoms if a[0] in uncompiled]      # these may only have missed another piece
    if len(again) > 1 or (again and kept):
        uncompiled.clear()
        kept = grow(kept, again)
    left = [a for a in edit.atoms if a not in kept]
    for a in left:
        print('REJECTED', edit.label(a), '(does not compile alone)' if a[0] in uncompiled else '')
    if left:
        d = W / 'rejected'
        d.mkdir(exist_ok=True)
        edit.apply(kept, W)
        out = d / ('%d.diff' % (len(list(d.glob('*.diff'))) + 1))
        with open(out, 'wb') as o:
            for f, (_, n) in edit.text.items():
                now = (W / f).read_bytes() if (W / f).exists() else b''
                o.writelines(difflib.diff_bytes(difflib.unified_diff, now.splitlines(True), (n or b'').splitlines(True), f.encode(), f.encode()))
        print('rejected edits:', out)
    print('%d of %d pieces kept, %d trials. Run check: it decides the functions that only the whole program can judge.'
          % (len(kept), len(edit.atoms), tries[0]))


def save(args):
    if not check([]):
        sys.exit('Not saved. Use isolate, or repair the edit.')
    git('add', '-A', '--', 'src')
    print(git('commit', '-q', '--allow-empty', '-m', ' '.join(args) or 'step').strip() or 'saved')


# ---- hand over
def patch(args):
    out = Path(args[0])
    out.mkdir(parents=True, exist_ok=True)
    main = Path(json.loads(CONF.read_text())['main'])
    names = current_names()
    lost, _, _, failed = run(affected(changed_files()), W, names, accepted())      # the objects tell which accepted functions got a new name
    moved = moves()
    lost = [k for k in lost if not any(m['source'] in str(k) and m['symbol'].split('@')[0].lstrip('?') in str(k) for m in moved)]
    if failed or confirmed(lost):
        sys.exit('The edit is not neutral; run check.')
    split = lambda b: [(l.rstrip(b'\r\n'), l[len(l.rstrip(b'\r\n')):]) for l in b.splitlines(True)]
    suite_of = lambda f: 'renderer' if f.startswith('src/renderer') else 'drivers' if f.startswith('src/drivers') else 'engine'
    edits = collections.defaultdict(list)
    for f in changed_files():
        a, b = base_text(f), (W / f).read_bytes() if (W / f).exists() else None
        if a is None and f.lower().endswith('.h'):
            edits[suite_of(f)].append({'file': f, 'create': True, 'old': '', 'new': b.decode('latin-1')})
            continue
        if a is None or b is None:
            print('ADD/REMOVE by hand:', f)
            continue
        x, y, fixed = split(a), split(b), []
        for op, i, j, k, l in difflib.SequenceMatcher(None, [t for t, _ in x], [t for t, _ in y], autojunk=False).get_opcodes():
            e = ((x[i][1] if i < len(x) else x[-1][1]) or b'\r\n') if x else b'\r\n'
            fixed += x[i:j] if op == 'equal' else [(t, e) for t, _ in y[k:l]]
        c = b''.join(t + e for t, e in fixed)
        if c != a:
            edits[suite_of(f)].append({'file': f, 'base_sha256': hashlib.sha256(a).hexdigest(), 'old': a.decode('latin-1'), 'new': c.decode('latin-1')})
    now = main if (main / 'recon' / 'manifests').exists() else W
    for suite, ed in edits.items():
        d = out / suite
        d.mkdir(exist_ok=True)
        (d / 'patch.json').write_text(json.dumps({'edits': ed}))
        touched, ops, tus = [e['file'] for e in ed], [], []
        for j in affected(touched):
            if j[0] == suite and j[2] not in tus:
                tus.append(j[2])
        for tu in tus:
            old = {s for field in ('functions', 'not_linked', 'ignore') for v in tu.get(field, {}).values() for s in v if not s.startswith('re:')}
            pairs = {s: new for s, (new, is_acc) in RENAMED[tu['source']].items() if is_acc or s in old}
            if pairs:
                ops.append({'op': 'rename_functions', 'tu': tu['source'], 'renames': pairs})
        for m in moved:
            if suite_of(m['source']) == suite:
                ops.append({'op': 'move_functions', 'from': m['source'], 'to': m['to'], 'functions': [m['symbol']], 'modules': m['modules'].split(',')})
        base = {p.relative_to(now).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest() for p in suites.manifest_paths(suite, now)}
        (d / 'delta.json').unlink(missing_ok=True)
        if ops:
            (d / 'delta.json').write_text(json.dumps({'version': 1, 'suite': suite, 'base': base, 'ops': ops}, indent=1))
        (d / 'tus.txt').write_text(','.join(dict.fromkeys(t['source'] for t in tus)))
        print(suite, len(ed), 'files', len(tus), 'units', sum(len(o.get('renames', ())) for o in ops), 'function names')


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    cmd, rest = sys.argv[1], sys.argv[2:]
    if cmd == 'new':
        new(rest[0])
    else:
        if not CONF.exists():
            sys.exit('Run this inside a workspace (restore.py new DIR).')
        (W / '.trial').mkdir(exist_ok=True)
        r = {'check': check, 'rename': rename, 'isolate': isolate, 'save': save, 'patch': patch}[cmd](rest)
        sys.exit(1 if r is False else 0)
