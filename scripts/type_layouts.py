"""Measure C/C++ record layouts with each manifest unit's historical compiler.

  build [--batch START STOP | --finish]  fresh measurements, with an optional bounded batch
  odr [--check]                         compare measured views within and across programs
  canonical [--check]                   compare recorded views with canonical.tsv and opaque_views.tsv
  lifetime                             list opaque storage with evidence of a nontrivial type
  gaps [TYPE] / show TYPE                inspect views and their measured offsets
"""
import argparse
import bisect, collections, csv, hashlib, json, os, re, shutil, struct, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path[:0] = [str(Path(__file__).resolve().parent), str(Path(__file__).resolve().parents[1] / 'tools' / 'restore')]
import coff, suites
import restore

ROOT = suites.ROOT
OUT = ROOT / 'recon' / 'knowledge' / 'semantics'
UNITS = ROOT / 'build' / 'correspondence' / 'layouts.json'
STAGE = UNITS.parent / 'layout_measurements'
COMMENT = re.compile(r"""//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'""", re.S)
HEAD = re.compile(r'\b(struct|class|union)\s*(\w+)?\s*(?::[^{;]*)?\{')
UNKNOWN = re.compile(r'(?i)^(?:m_)?(?:unknown|unk|ours_|pad|reserved|field|fill|opaque|dummy|gap|raw|bytes)(?:$|_|[0-9A-Z])')
POINTER = re.compile(r'\(\s*(?:(?:\w+::)+|__(?:cdecl|stdcall|fastcall|thiscall)\s+)*[*&]\s*(?:(?:const|volatile)\s+)*(\w+)\s*(?:\[[^\]]*\]\s*)*\)\s*\(')
DECL_NAME = re.compile(r'\b([A-Za-z_]\w*)\s*((?:\[[^\]]*\]\s*)*)$')
TYPEDEF = re.compile(r'\btypedef\s+((?:[\w:*&]+[ \t]+)*[\w:*&]+[ \t*]+)(\w+)\s*;')


def blank(text):
    return COMMENT.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), text)


def split_declarations(text):
    depth, start = 0, 0
    for m in re.finditer(r'[(),\[\]<>]', text):
        c = m[0]
        if c in '([<':
            depth += 1
        elif c in ')]>':
            depth = max(0, depth - 1)
        elif not depth:
            yield text[start:m.start()].strip()
            start = m.end()
    yield text[start:].strip()


def data_members(body):
    members, omitted = [], []
    for st in body.split(';'):
        st = re.sub(r'\b(public|private|protected)\s*:', ' ', st).strip()
        if not st or re.match(r'(friend|typedef|enum|static|virtual|using|template)\b', st):
            continue
        base = ''
        for part in split_declarations(st):
            if '(' not in part and (bit := re.search(r'(?<!:):(?!:)', part)):
                name = DECL_NAME.search(part[:bit.start()].strip())
                omitted.append((name[1] if name else part, 'bit-field has no address or sizeof'))
                continue
            decl = ' '.join((base + ' ' + part).split())
            pointer = POINTER.search(decl)
            if pointer and pointer.start() == decl.index('('):
                members.append((pointer[1], decl))
                base = base or decl[:pointer.start()].rstrip()
            elif '(' not in part and (name := DECL_NAME.search(part)) and (name.start() or base):
                prefix = part[:name.start()].rstrip()
                if prefix in {'struct', 'class', 'union'}:
                    continue
                members.append((name[1], decl))
                base = base or prefix.rstrip(' *&')
    return members, omitted


def structures(text):
    """Enumerate records, including empty records and records that cannot be named by a TU-scope probe."""
    text = blank(re.sub(r'^[ \t]*#.*$', lambda m: ' ' * len(m[0]), text, flags=re.M))
    heads = {m.end() - 1: m for m in HEAD.finditer(text)}
    scopes, records = [], []
    for brace in re.finditer(r'[{}]', text):
        pos = brace.start()
        if brace[0] == '{':
            head = heads.get(pos)
            scope = re.search(r'\bnamespace\s*(\w*)\s*$', text[max(0, pos - 150):pos])
            if head:
                reason = next((owner[4] for owner in reversed(scopes) if owner[4]), '')
                if re.search(r'template\s*<[^;{}]*>\s*$', text[max(0, head.start() - 300):head.start()]):
                    reason = 'class template requires an instantiation'
                name = head[2] or ''
                qualifiers = [owner[2] for owner in scopes if owner[2]]
                qualified = '::'.join([*qualifiers, name]) if name else ''
                scopes.append((pos, head, name, [], reason, qualified))
            else:
                linkage = re.search(r'\bextern\s*$', text[max(0, pos - 100):pos])
                name = scope[1] if scope else ''
                reason = '' if scope or linkage else 'block-local record'
                scopes.append((pos, None, name, [], reason, ''))
            continue
        if not scopes:
            continue
        start, head, name, children, reason, qualified = scopes.pop()
        siblings = scopes[-1][3] if scopes else None
        if not head:
            if siblings is not None:
                siblings.append((start, pos + 1, None, ''))
            continue
        if not qualified:
            alias = re.match(r'\s*(\w+)\s*;', text[pos + 1:])
            if alias and re.search(r'\btypedef\s*$', text[max(0, head.start() - 30):head.start()]):
                qualified = '::'.join([*(owner[2] for owner in scopes if owner[2]), alias[1]])
            else:
                reason = reason or 'anonymous record has no standalone type name'
        body, cursor = [], start + 1
        for opening, closing, child, child_body in children:
            if child:
                body.append(text[cursor:child.start()])
                trailing = text[closing:pos].lstrip()
                if child[2]:
                    if trailing.startswith(';'):
                        body.append(' ; ')
                    else:
                        body.append(child[2] + ' ')
                elif trailing.startswith(';'):
                    # Unnamed union/struct members can be addressed directly on the parent.
                    body.append(' ; ' + child_body + ' ; ')
                else:
                    body.append('anonymous_record ')
            else:
                body.extend((text[cursor:opening], ' ; '))
            cursor = closing
        body.append(text[cursor:pos])
        body = ''.join(body)
        if siblings is not None:
            siblings.append((start, pos + 1, head, body))
        members, omitted = data_members(body)
        lifetime = sorted(set(re.findall(r'(?<!\w)(~?' + re.escape(name) + r')\s*\(', body))) if name else []
        if head[1] == 'union':
            lifetime = [m for m in lifetime if m.startswith('~')]
        if re.search(r'\bvirtual\b', body):
            lifetime.append('virtual')
        records.append((qualified, members, omitted, head.start(), reason, lifetime))
    return sorted(records, key=lambda record: record[3])


def probe_values(obj, expected):
    o = coff.CoffObj(obj.read_bytes())
    symbol = next((s for s in o.symbols if 'RST_PROBE' in s['name'] and s['section'] > 0), None)
    if symbol is None:
        raise ValueError('missing probe COFF symbol')
    data = o.section_data(symbol['section'] - 1)[symbol['value']:]
    size = 12 * len(expected)
    if len(data) < size + 4 or struct.unpack_from('<I', data, size)[0] != 0xffffffff:
        raise ValueError('missing probe terminator or truncated measurements')
    rows = list(struct.iter_unpack('<III', data[:size]))
    if [row[0] for row in rows] != expected:
        raise ValueError('missing, duplicate or reordered probe rows')
    return rows


def probe(job, defs, tmp, tree):
    """Measure all addressable members and preserve the diagnostics for excluded expressions."""
    _, man, tu, mod = job
    src = tree / tu['source']
    raw = src.read_bytes().rstrip(b'\x1a') + b'\n'
    result, omitted = {}, {}
    asks = [(t, m) for t, d in defs.items() if not d['reason']
            for m in [None, *(m for m, _ in d['members'])]]
    live = list(range(len(asks)))
    name = src.with_name('rst_probe_' + tmp.name + src.suffix)
    obj = tmp / 'probe.obj'
    # Intel's gate helper derives the temporary object name from this source, even
    # when the production manifest uses an explicit object name shared by variants.
    t2 = dict(tu, source=name.relative_to(tree).as_posix(), obj=name.stem + '.obj')
    # Probe the identifiers seen in the declaration, even if an include later
    # in the TU defines a macro with the same name (e.g. Win32's PlaySound).
    identifiers = {part for t, m in asks for part in t.split('::') if part.isidentifier()}
    identifiers.update(m for _, m in asks if m)
    lines = ['', *(f'#undef {name}' for name in sorted(identifiers)),
             'extern const unsigned long RST_PROBE[];', 'const unsigned long RST_PROBE[] = {']
    first = raw.count(b'\n') + len(lines) + 1
    try:
        while live:
            body = list(lines)
            for n in live:
                t, m = asks[n]
                ctype = ('struct ' + t) if src.suffix.lower() == '.c' and defs[t]['c_tag'] else t
                expr = f'{n}, sizeof({ctype}), 0,' if m is None else (
                    f'{n}, (unsigned long)&(({ctype}*)0x1000)->{m}, sizeof((({ctype}*)0x1000)->{m}),')
                body.append(expr)
            name.write_bytes(raw + '\n'.join([*body, '0xffffffff };', '']).encode())
            made, err = restore.vc5phase._compile_tu(man, t2, mod, str(tree), str(obj), flags=' /Dprivate=public /Dprotected=public')
            if made:
                for n, value, width in probe_values(obj, live):
                    t, m = asks[n]
                    if m is None:
                        result[t] = [value, {}]
                    elif t in result:
                        result[t][1][m] = [value - 0x1000, width]
                break
            rejected = {}
            for line in (err or '').splitlines():
                match = re.search(r'rst_probe_\w+\.\w+\((\d+)\)\s*:\s*(?:fatal )?error', line, re.I)
                if match:
                    index = int(match[1]) - first
                    if 0 <= index < len(live):
                        rejected[live[index]] = line[match.end():].strip()
            if not rejected:
                raise ValueError('probe compiler failed: ' + (err or 'no diagnostic').strip())
            dead = {asks[n][0] for n in rejected if asks[n][1] is None}
            for n, msg in rejected.items():
                t, m = asks[n]
                omitted.setdefault(t, {})[m or ''] = msg
            live = [n for n in live if n not in rejected and asks[n][0] not in dead]
        if asks and not result:
            raise ValueError('probe measured no records')
        return result, omitted
    finally:
        name.unlink(missing_ok=True)
        obj.unlink(missing_ok=True)


def definitions(job, tree):
    """Read the compiler's active declarations and retain their defining file and probe eligibility."""
    _, man, tu, mod = job
    env, cmd = restore.vc5phase._cmdline(man, tu, mod, '', str(tree), exact=True)
    src = tree / tu['source']
    cmd = [c for c in cmd if not c.startswith(('/Yu', '/Yc', '/YX', '/FA', '-FA'))]
    with restore.vc5phase.compile_slot():
        p = subprocess.run(cmd + ['/E', src.name], env=env, cwd=src.parent, capture_output=True, timeout=30)
    if p.returncode or not p.stdout:
        raise ValueError('preprocessor failed: ' + (p.stderr or p.stdout)[-1400:].decode('latin-1').strip())
    out = p.stdout.decode('latin-1').replace('\r', '')
    marks = [(m.end(), m[1].replace('\\', '/')) for m in re.finditer(r'^#(?:line)? ?\d+ "([^"]*)".*$', out, re.M)]
    if not marks:
        raise ValueError('preprocessor produced no source line markers')
    base = tree.as_posix().lower() + '/'
    offsets, res, aliases = [a for a, _ in marks], {}, collections.defaultdict(set)
    for m in TYPEDEF.finditer(out):
        aliases[m[2]].add(m[1].strip())
    for name, members, omitted, pos, reason, lifetime in structures(out):
        k = bisect.bisect_right(offsets, pos) - 1
        f = marks[k][1] if k >= 0 else ''
        f = os.path.normpath(os.path.join(src.parent, f)).replace('\\', '/').lower()
        if not f.startswith(base + 'src/'):
            continue
        f = f[len(base):]
        key = name
        if reason or not name:
            line = out.count('\n', offsets[k], pos)
            # The line relative to the marker identifies separate anonymous or local records.
            marker_line = int(re.search(r'#(?:line)? ?(\d+)', out[out.rfind('\n', 0, offsets[k]) + 1:offsets[k]])[1])
            key = f'{name or "<anonymous>"}@{f}:{line + marker_line}'
        if key in res:
            if res[key]['file'] == f and res[key]['members'] == members and res[key]['lifetime'] == lifetime:
                continue
            raise ValueError(f'ambiguous probe type {key}: {res[key]["file"]}, {f}')
        res[key] = dict(file=f, members=members, omitted=omitted, reason=reason, lifetime=lifetime,
                        c_tag=bool(re.match(r'\bstruct\s+\w+', out[pos:])))
    unique = {n: next(iter(ds)) for n, ds in aliases.items() if len(ds) == 1}
    return res, unique


def job_key(job):
    suite, _, tu, image = job
    return "|".join((suite, tu["source"], image, suites.object_name(tu)))


def inventory():
    jobs = []
    for suite in suites.SUITES:
        man = suites.manifest(suite)
        for tu in man['translation_units']:
            for mod in tu['modules']:
                if mod not in man['modules']:
                    raise ValueError(f'{suite}: {tu["source"]}: unknown program {mod}')
                jobs.append((suite, man, tu, mod))
    counts = collections.Counter(map(job_key, jobs))
    duplicates = sorted(k for k, n in counts.items() if n > 1)
    if duplicates or not jobs:
        raise ValueError('invalid manifest inventory: ' + ', '.join(duplicates))
    return jobs


def source_stamp():
    """Detect changes to the inputs between batches and before checking a saved database."""
    h = hashlib.sha256()
    code = Path(__file__).read_bytes()
    h.update(code[code.index(b'COMMENT = '):code.index(b'def read_database(')])
    files = [ROOT / 'scripts/vc5phase.py', ROOT / 'scripts/suites.py']
    files += [p for d in ('src', 'recon/manifests') for p in (ROOT / d).rglob('*') if p.is_file()]
    for p in sorted(files):
        h.update(p.relative_to(ROOT).as_posix().encode() + b'\0')
        h.update(hashlib.sha256(p.read_bytes()).digest())
    return h.hexdigest()


def write_json(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    part = path.with_suffix('.tmp')
    part.write_text(json.dumps(data, separators=(',', ':')), encoding='utf-8')
    part.replace(path)


def read_json(path):
    return json.loads(path.read_text(encoding='utf-8'))


def measure(job, tmp, tree):
    try:
        defs, aliases = definitions(job, tree)
        res, rejected = probe(job, defs, tmp, tree)
        layouts, omitted = {}, []
        for t, d in defs.items():
            f = d['file']
            absent = rejected.get(t, {})
            if t not in res:
                omitted.append([t, f, '', d['reason'] or absent.get('', 'no size measurement')])
                continue
            total, ms = res[t]
            for m, why in [*d['omitted'], *((m, absent.get(m, 'no member measurement'))
                                             for m, _ in d['members'] if m not in ms)]:
                omitted.append([t, f, m, why])
            layouts[t] = [total, f, sorted((*ms[m], m, decl, member_type(decl, m, aliases))
                                           for m, decl in d['members'] if m in ms), d['lifetime']]
        return dict(types=layouts, omitted=omitted)
    except (OSError, ValueError, subprocess.SubprocessError, struct.error, SystemExit) as e:
        return dict(error=str(e), types={}, omitted=[])


def build(start=None, stop=None, finish=False):
    jobs, stamp = inventory(), source_stamp()
    expected = list(map(job_key, jobs))
    if start is None and not finish:
        start, stop = 0, len(jobs)
        finish = True
    if start is not None:
        if not 0 <= start < stop <= len(jobs):
            raise ValueError(f'batch outside inventory of {len(jobs)} jobs')
        STAGE.mkdir(parents=True, exist_ok=True)
        if start == 0:
            write_json(STAGE / 'run.json', dict(stamp=stamp, jobs=expected))
            for part in STAGE.glob('unit-*.json'):
                part.unlink()
        if read_json(STAGE / 'run.json') != dict(stamp=stamp, jobs=expected):
            raise ValueError('measurement inputs changed, restart at batch 0')
        with tempfile.TemporaryDirectory(prefix='layout_', dir=STAGE) as scratch:
            top = Path(scratch)
            tree = top / 'tree'
            shutil.copytree(ROOT / 'src', tree / 'src')
            shutil.copytree(ROOT / 'recon' / 'manifests', tree / 'recon' / 'manifests')

            def one(i):
                d = top / f'{i:03d}'
                d.mkdir()
                return i, measure(jobs[i], d, tree)

            with ThreadPoolExecutor(max_workers=6) as pool:
                for i, unit in pool.map(one, range(start, stop)):
                    write_json(STAGE / f'unit-{i:04d}.json', unit)
                    if 'error' in unit:
                        print(expected[i], unit['error'], flush=True)
        print(f'Freshly measured jobs {start} through {stop - 1} of {len(jobs)}', flush=True)
    if finish:
        if read_json(STAGE / 'run.json') != dict(stamp=stamp, jobs=expected):
            raise ValueError('measurement inputs changed, restart at batch 0')
        paths = [STAGE / f'unit-{i:04d}.json' for i in range(len(jobs))]
        missing = [k for k, p in zip(expected, paths) if not p.is_file()]
        if missing:
            raise ValueError('missing units: ' + ', '.join(missing))
        units = {k: read_json(p) for k, p in zip(expected, paths)}
        publish(dict(stamp=stamp, units=units))
        return int(any('error' in u for u in units.values()))


def write_table(path, header, rows):
    path.parent.mkdir(parents=True, exist_ok=True)
    part = path.with_suffix('.tmp')
    with part.open('w', encoding='utf-8', newline='') as f:
        writer = csv.writer(f, delimiter='\t', lineterminator='\n', quoting=csv.QUOTE_NONE, escapechar='\\')
        writer.writerow(header)
        writer.writerows(rows)
    part.replace(path)


def publish(database):
    rows = collections.defaultdict(lambda: [set(), set()])
    found, measured, omissions, errors = set(), set(), [], []
    for key, unit in database['units'].items():
        image = key.split('|')[2]
        if 'error' in unit:
            errors.append((key, unit['error']))
        for t, f, m, why in unit['omitted']:
            found.add(t)
            omissions.append((t, f, m, key, why))
        for t, (size, f, ms, _) in unit['types'].items():
            found.add(t)
            measured.add(t)
            for o, width, m, decl, _ in ms:
                files, images = rows[t, o, m, width, size, decl]
                files.add(f)
                images.add(image)
    write_table(OUT / 'types.tsv', ['type', 'offset', 'member', 'size', 'type_size', 'declaration', 'files', 'images'],
                ((t, hex(o), m, width, hex(size), decl, ', '.join(sorted(files)), ', '.join(sorted(images)))
                 for (t, o, m, width, size, decl), (files, images) in sorted(rows.items())))
    unique = {(t, f, m, ' '.join(why.split())) for t, f, m, _, why in omissions}
    write_table(OUT / 'layout_omissions.tsv', ['type', 'file', 'member', 'reason'], sorted(unique))
    write_json(UNITS, database)
    print(f'{len(database["units"])} units, {len(errors)} failed; {len(found)} records found, {len(measured)} measured, '
          f'{len(found - measured)} unmeasurable; {len(rows)} member rows')
    print('Omission instances by reason:', dict(collections.Counter(why for _, _, _, why in sorted(unique))))
    for key, err in errors:
        print(key, err)


# VC5's built-in int and long are different C++ types even when both occupy 4 bytes.
SCALARS = {n: kind for kind, names in {
    'unsigned_char': 'BYTE DBYTE uint8', 'unsigned_short': 'WORD D_WORD uint16',
    'int': 'BOOL signed signed_int', 'unsigned_int': 'UINT unsigned',
    'unsigned_long': 'DWORD'}.items() for n in names.split()}
BUILTIN_WORDS = set('void bool char short int long signed unsigned float double const volatile'.split())


def plain(decl):
    """Normalize spelling without equating unrelated storage-compatible C++ types."""
    decl = re.sub(r'\b(struct|class|union)\s+', '', decl)
    decl = re.sub(r'\b(short|long)\s+int\b', r'\1', decl)
    decl = re.sub(r'\b(unsigned|signed)\s+(char|short|int|long)\b', r'\1_\2', decl)
    decl = re.sub(r'\b\w+\b', lambda m: SCALARS.get(m[0], m[0]), decl)
    return re.sub(r'\s*([^\w\s])\s*', r'\1', ' '.join(decl.split()))


def resolve_type(text, aliases):
    prefix = re.match(r'^((?:(?:const|volatile)\s+)*)(\w+)(?!\w|::)', text)
    if prefix:
        start, end = prefix.span(2)
        token = prefix[2]
        seen = set()
        while token in aliases and token not in seen:
            seen.add(token)
            token = aliases[token]
        text = text[:start] + token + text[end:]
    return plain(text)


def parameter_type(decl, aliases):
    pointer = POINTER.search(decl)
    if pointer:
        return member_type(decl, pointer[1], aliases)
    name = DECL_NAME.search(decl)
    if name and name.start() and name[1] not in BUILTIN_WORDS:
        prefix = decl[:name.start()].strip()
        if prefix.split()[-1] not in {'struct', 'class', 'union', 'const', 'volatile'} or '*' in prefix:
            decl = prefix + name[2]
    return resolve_type(decl, aliases)


def member_type(decl, member, aliases):
    pointer = POINTER.search(decl)
    if pointer:
        start, end = pointer.span(1)
        parameters = decl[pointer.end():decl.rfind(')')]
        params = ','.join(parameter_type(p, aliases) for p in split_declarations(parameters))
        return resolve_type(decl[:start] + decl[end:pointer.end()] + params + ')', aliases)
    start, end = DECL_NAME.search(decl).span(1)
    return resolve_type(decl[:start] + decl[end:], aliases)


def read_database():
    if not UNITS.is_file():
        raise ValueError('layout database missing, run build')
    database = read_json(UNITS)
    if database.get('stamp') != source_stamp():
        raise ValueError('layout measurements are stale, run build')
    return database


def coverage_errors(database, expected):
    units = database['units']
    yield from (f'{key}: missing unit' for key in sorted(set(expected) - units.keys()))
    yield from (f'{key}: unexpected unit' for key in sorted(units.keys() - set(expected)))
    for key, unit in units.items():
        if 'error' in unit:
            yield f'{key}: {unit["error"]}'
        for t, f, m, reason in unit['omitted']:
            if reason not in {'block-local record', 'class template requires an instantiation',
                              'anonymous record has no standalone type name', 'bit-field has no address or sizeof'}:
                yield f'{key}: {f} {t} {m}: {reason}'


def reviewed_views():
    path = OUT / 'views.tsv'
    if not path.is_file():
        return {}
    with path.open(encoding='utf-8', newline='') as f:
        return {r['view']: r['native'] for r in csv.DictReader(f, delimiter='\t')}


def native_type(t, names):
    seen = set()
    while t in names:
        if t in seen:
            raise ValueError(f'cyclic type view mapping for {t}')
        seen.add(t)
        t = names[t]
    return t


def variants(database):
    for key, unit in database['units'].items():
        _, source, image, *_ = key.split('|')
        for t, (size, f, members, lifetime) in unit['types'].items():
            yield key, source, image, t, size, f, members, lifetime


def difference(views):
    # Compare offsets, names and types independently of declaration text.
    if len({v[4] for v in views}) > 1:
        return 'size'
    if len({tuple(sorted((o, n) for o, n, *_ in v[6])) for v in views}) > 1:
        return 'layout'
    if len({tuple(sorted((o, m) for o, _, m, *_ in v[6])) for v in views}) > 1:
        return 'members'
    if len({tuple(sorted((o, m, ty) for o, _, m, _, ty in v[6])) for v in views}) > 1:
        return 'types'
    if len({tuple(v[7]) for v in views}) > 1:
        return 'lifetime'
    return ''


def odr(check=False, database=None, expected=None):
    """Report differences in one image and across images, preserving each TU configuration."""
    if database is None:
        database = read_database()
        expected = list(map(job_key, inventory()))
    by_type = collections.defaultdict(list)
    names = reviewed_views()
    for view in variants(database):
        by_type[native_type(view[3], names)].append(view)
    print('type\tdifference\tscope\tprograms\tdefinitions')
    count = collections.Counter()
    for t, views in sorted(by_type.items()):
        images = collections.defaultdict(list)
        for v in views:
            images[v[2]].append(v)
        groups = [('within', vs) for vs in images.values()]
        if len(images) > 1:
            groups.append(('cross', views))
        for scope, vs in groups:
            kind = difference(vs)
            if kind:
                count[scope, kind] += 1
                print(f'{t}\t{kind}\t{scope}\t' + ', '.join(sorted({v[2] for v in vs})) + '\t' +
                      '; '.join(sorted({f'{v[4]:#x} {v[5]} ({v[1]})' for v in vs})))
    errors = list(coverage_errors(database, expected))
    for error in sorted(set(errors)):
        print('#', error)
    print('#', dict(count), f'{len(errors)} coverage errors')
    return int(bool(check and (count or errors)))


CANONICAL_FIELDS = ['type', 'native_owner', 'total_size', 'member', 'offset', 'size', 'type_declaration',
                    'evidence', 'view_files']


def canonical_type(text, names):
    text = re.sub(r'(?:\w+::)*\w+', lambda m: native_type(m[0], names), plain(text))
    # The compiler supplies the byte size separately. Literal array counts can
    # also be compared when the source spells the extent as two offsets.
    number = r'(?:0[xX][0-9a-fA-F]+|0[0-7]*|[1-9][0-9]*)'

    def extent(match):
        values = [int(value, 16 if value.lower().startswith('0x') else 8 if value.startswith('0') else 10) if value else 0
                  for value in match.groups()]
        return f'[{values[0] - values[1]}]'

    return re.sub(r'\[(' + number + r')(?:-(' + number + r'))?\]', extent, text)


# A selector can end in @IMAGE or @IMAGE|SOURCE for a measured build variant.
# A qualified selector takes precedence over an unqualified definition of the view.
def view_selectors(t, file, image, source):
    return (t, f'{file}@{image}|{source.lower()}'), (t, f'{file}@{image}'), (t, file)


OPAQUE_FIELDS = ['type', 'view_file', 'member', 'offset', 'size', 'stands_for', 'reason']


def opaque_members(rows):
    """Read exact substitutions and explicitly sized omissions.

    A member spells its measured type and canonical type as 'local => native'.
    '@span Owner' is the target of an array covering several whole fields.
    '@vptr' is a compiler-generated spelling for a leading pointer. '@tail'
    names an omitted suffix, and '@record' names a declaration-only stand-in.
    Both of those use the native owner alone in the stands_for column.
    """
    entries = {}
    for row in rows:
        t, file, name, offset, width, stands_for, reason = (row.get(c) or '' for c in OPAQUE_FIELDS)
        if not all(s.strip() for s in (t, file, name, offset, width, stands_for, reason)):
            raise ValueError(f'blank opaque field: {row}')
        offset, width = int(offset, 0), int(width, 0)
        if offset < 0 or width <= 0:
            raise ValueError(f'invalid opaque extent: {row}')
        storage, sep, target = stands_for.partition(' => ')
        if (name in {'@tail', '@record'}) == bool(sep) or (sep and not all((storage, target))):
            raise ValueError(f'invalid opaque substitution: {row}')
        key = (t, file, name)
        if key in entries:
            raise ValueError(f'duplicate opaque member: {row}')
        entries[key] = (offset, width, storage, target)
    return entries


def canonical_errors(database, rows, expected, opaque_rows=()):
    """Check every listed view and require each reviewed substitution to be used."""
    yield from coverage_errors(database, expected)
    by_view, owners, declared, checked = collections.defaultdict(dict), {}, set(), set()
    names = reviewed_views()
    try:
        opaque = opaque_members(opaque_rows)
    except (TypeError, ValueError) as e:
        yield f'invalid opaque table: {e}'
        opaque = {}
    used = set()
    for row in rows:
        try:
            t, owner, total, name, offset, width, ty, evidence, files = (row[c] for c in CANONICAL_FIELDS)
            if not all((t, owner, name, ty, evidence, files)):
                raise ValueError('blank canonical field')
            total, offset, width = (int(value, 0) for value in (total, offset, width))
            if total <= 0 or offset < 0 or width <= 0 or offset + width > total:
                raise ValueError('canonical member outside record')
            if owner in owners and owners[owner] != total:
                raise ValueError('inconsistent total size')
            owners[owner] = total
            for file in files.split(', '):
                selector = (t, file)
                fields = by_view[selector]
                if any(owner != item[0] for item in fields.values()):
                    raise ValueError('view has multiple native owners')
                if (offset, name) in fields:
                    raise ValueError('duplicate canonical member')
                fields[offset, name] = (owner, width, canonical_type(ty, names), ty)
                declared.add(selector)
        except (KeyError, TypeError, ValueError) as e:
            yield f'invalid canonical row {row}: {e}'

    # An explicitly listed union may expose several names at an offset.
    identities = collections.defaultdict(set)
    aliases = collections.defaultdict(set)
    terminal_arrays = collections.defaultdict(set)
    for fields in by_view.values():
        for (off, name), (owner, width, ty, _) in fields.items():
            array = re.fullmatch(r'(.+)\[(\d+)\]', ty)
            if array and off + width == owners[owner]:
                terminal_arrays[owner, off, name, array[1]].add((width, int(array[2])))
    array_prefixes = set()
    for selector, fields in by_view.items():
        offsets = collections.defaultdict(set)
        for (off, name), (owner, width, ty, _) in fields.items():
            if ty == '?':
                continue
            array = re.fullmatch(r'(.+)\[(\d+)\]', ty)
            tail = opaque.get((*selector, '@tail'))
            end = off + width
            if array and tail == (end, owners[owner] - end, owner, ''):
                for full_width, count in terminal_arrays[owner, off, name, array[1]]:
                    if 0 < int(array[2]) < count and width * count == full_width * int(array[2]):
                        array_prefixes.add((selector, off, full_width, name))
                        width, ty = full_width, f'{array[1]}[{count}]'
                        break
            offsets[owner, off].add((name, width, ty))
        for key, members_at_offset in offsets.items():
            identities[key].update(members_at_offset)
            if len(members_at_offset) > 1:
                aliases[key].add(frozenset(members_at_offset))
    for (owner, off), options in sorted(identities.items()):
        if len(options) > 1 and frozenset(options) not in aliases[owner, off]:
            yield f'{owner}+{off:#x}: conflicting canonical identities {sorted(options)}'
    extents = collections.defaultdict(set)
    for (owner, off), options in identities.items():
        extents[owner].update((off, off + width, name) for name, width, _ in options)

    listed_types = {t for t, _ in declared}
    for key, source, image, t, size, file, members, lifetime in variants(database):
        native = native_type(t, names)
        if t not in listed_types and native not in owners:
            continue
        label = f'{key}: {file} {t}'
        selectors = view_selectors(t, file, image, source)
        selector = next((s for s in selectors if s in by_view), None)
        fields = by_view[selector] if selector else {}
        owner = next(iter(fields.values()))[0] if fields else native

        def review(member):
            return next(((*s, member) for s in selectors if (*s, member) in opaque), None)

        total = owners.get(owner)
        if not fields:
            record = review('@record')
            if record and not members and total and size < total and opaque[record] == (0, size, owner, ''):
                used.add(record)
            else:
                yield f'{label}: unlisted view'
            continue
        checked.add(selector)
        tail = review('@tail')
        prefix = (tail and size < total and opaque[tail] == (size, total - size, owner, '')
                  and all((selector, lo, hi - lo, name) in array_prefixes
                          for lo, hi, name in extents[owner] if lo < size < hi)
                  and all(off + field[1] <= size for (off, _), field in fields.items()))
        if prefix:
            used.add(tail)
        if size != total and not prefix:
            yield f'{label}: size {size:#x}, expected {total:#x}'
        seen = set()
        for off, width, name, decl, ty in members:
            observed = canonical_type(ty, names)
            field = fields.get((off, name))
            entry = review(name)
            if field is None:
                # A bulk array can represent whole fields, never part of a field
                # or a single known field under a different name.
                covered = [(lo, hi, n) for lo, hi, n in extents[owner] if lo < off + width and off < hi]
                if (entry and opaque[entry][0:2] == (off, width) and opaque[entry][3] == f'@span {owner}'
                        and canonical_type(opaque[entry][2], names) == observed and observed.endswith(']')
                        and covered and all(off <= lo and hi <= off + width for lo, hi, _ in covered)
                        and all((lo, hi) != (off, off + width) for lo, hi, _ in covered)
                        and all((lo, n) not in fields for lo, _, n in covered)
                        and not any(n == name for _, _, n in extents[owner])):
                    used.add(entry)
                else:
                    yield f'{label}+{off:#x}: unexplained member {decl}'
                continue
            seen.add((off, name))
            _, canonical_width, expected_type, display_type = field
            if width == canonical_width and expected_type in ('?', observed):
                continue
            if (width == canonical_width and entry and opaque[entry][:2] == (off, width)
                    and canonical_type(opaque[entry][2], names) == observed
                    and canonical_type(opaque[entry][3], names) == expected_type):
                used.add(entry)
            else:
                yield f'{label}+{off:#x}: {decl} ({width}), expected {display_type} ({canonical_width})'
        for off, name in sorted(fields.keys() - seen):
            _, width, expected_type, _ = fields[off, name]
            entry = review(name)
            # In a polymorphic BaseService view the vptr occupies the leading
            # bytes before the first measured data member.
            if (entry and opaque[entry][:2] == (off, width) and opaque[entry][2] == '@vptr'
                    and canonical_type(opaque[entry][3], names) == expected_type and off == 0
                    and 'virtual' in lifetime and min((m[0] for m in members), default=0) == width):
                used.add(entry)
            else:
                yield f'{label}+{off:#x}: expected member {name} has no measurement'
    for t, f in sorted(declared - checked):
        yield f'{f} {t}: canonical view has no measurement'
    for t, f, name in sorted(opaque.keys() - used):
        yield f'{f} {t}.{name}: unused opaque entry or its measured offset, size or type changed'
    if not declared:
        yield 'canonical table does not list any views'


def canonical(check):
    database = read_database()
    with (OUT / 'canonical.tsv').open(encoding='utf-8', newline='') as f:
        rows = list(csv.DictReader(f, delimiter='\t', quoting=csv.QUOTE_NONE))
    path = OUT / 'opaque_views.tsv'
    opaque = []
    if path.is_file():
        with path.open(encoding='utf-8', newline='') as f:
            opaque = list(csv.DictReader(f, delimiter='\t', quoting=csv.QUOTE_NONE))
    errors = collections.defaultdict(set)
    for error in canonical_errors(database, rows, list(map(job_key, inventory())), opaque):
        context, _, issue = error.partition(': ')
        if '|' in context and issue:
            errors[issue].add(context)
        else:
            errors[error].add('')
    for issue, contexts in sorted(errors.items()):
        if contexts == {''}:
            print(issue)
        else:
            example = min(contexts)
            print(f'{issue} [{len(contexts)} configuration(s), e.g. {example}]')
    print(f'{len(rows)} canonical rows, {len(opaque)} opaque entries, '
          f'{len(errors)} differences in {sum(map(len, errors.values()))} occurrences')
    return int(bool(check and errors))


def lifetime_debt(database):
    """Locate opaque storage sharing an offset with a measured nontrivial object view."""
    by_type = collections.defaultdict(list)
    names = reviewed_views()
    nontrivial_types = {}
    for key, unit in database['units'].items():
        types = unit['types']
        nontrivial = {n for n, d in types.items() if d[3]}
        while True:
            additions = {n for n, d in types.items() if n not in nontrivial and
                         any(item[-1].split('[')[0] in nontrivial for item in d[2])}
            if not additions:
                break
            nontrivial.update(additions)
        nontrivial_types[key] = nontrivial
    all_nontrivial = set().union(*nontrivial_types.values())
    for view in variants(database):
        by_type[native_type(view[3], names)].append(view)
    debt = set()
    for owner, views in by_type.items():
        concrete = collections.defaultdict(set)
        opaque = []
        for v in views:
            key, _, _, t, _, file, members, _ = v
            nontrivial = nontrivial_types[key]
            for off, width, name, decl, ty in members:
                if re.fullmatch(r'(?:char|signed_char|unsigned_char)\[.*\]|void\*+', ty):
                    opaque.append((off, width, ty.count('*'), t, file, decl))
                else:
                    target = ty.removeprefix('const ').split('[')[0].rstrip('*')
                    if target in nontrivial or target in all_nontrivial:
                        concrete[off].add((width, ty.count('*'), t, file, decl))
        for off, width, depth, t, file, decl in opaque:
            for other_off, matches in concrete.items():
                if not off <= other_off < off + width:
                    continue
                for other_width, other_depth, other_t, other_file, evidence in matches:
                    if depth == other_depth and other_off + other_width <= off + width:
                        debt.add((owner, hex(off), t, file, decl, other_t, other_file, evidence))
    header = ['native_owner', 'offset', 'view', 'file', 'opaque_member', 'typed_view', 'typed_file', 'typed_member']
    write_table(OUT / 'layout_lifetime.tsv', header, sorted(debt))
    print(f'{len(debt)} potential lifetime debts with a measured typed view')
    return 0


def load():
    with open(OUT / 'types.tsv', encoding='utf-8', newline='') as f:
        rows = list(csv.DictReader(f, delimiter='\t', quoting=csv.QUOTE_NONE))
    types = collections.defaultdict(list)
    for r in rows:
        types[r['type']].append((int(r['offset'], 16), r['member'], int(r['size']), int(r['type_size'], 16), r['declaration'], r['files']))
    return types


def natives(types):
    """{view: native type}: reviewed rows first, then the plain name inside the view's name confirmed by a cast between the two."""
    out = reviewed_views()
    casts = collections.Counter()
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
        g[native_type(t, nat)].add(t)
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


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest='command', required=True)
    b = sub.add_parser('build', help='measure with the real compiler, without a cache')
    batch = b.add_mutually_exclusive_group()
    batch.add_argument('--batch', type=int, nargs=2, metavar=('START', 'STOP'))
    batch.add_argument('--finish', action='store_true', help='publish after every batch in the fresh run exists')
    for command in ('odr', 'canonical'):
        sub.add_parser(command).add_argument('--check', action='store_true')
    sub.add_parser('gaps').add_argument('type', nargs='?')
    sub.add_parser('show').add_argument('type')
    sub.add_parser('lifetime')
    args = parser.parse_args()
    try:
        if args.command == 'build':
            result = build(*(args.batch or (None, None)), finish=args.finish)
            expected = list(map(job_key, inventory()))
            if args.batch:
                start, stop = args.batch
                database = {'units': {expected[i]: read_json(STAGE / f'unit-{i:04d}.json')
                                      for i in range(start, stop)}}
                expected = expected[start:stop]
            else:
                database = read_database()
            return int(bool(result or next(coverage_errors(database, expected), None)))
        if args.command == 'odr':
            return odr(args.check)
        if args.command == 'canonical':
            return canonical(args.check)
        if args.command == 'lifetime':
            return lifetime_debt(read_database())
        if args.command == 'gaps':
            gaps(args.type)
        else:
            show(args.type)
    except (OSError, ValueError) as e:
        print(e, file=sys.stderr)
        return 1


if __name__ == '__main__':
    sys.exit(main())
