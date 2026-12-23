"""Which function of each related engine corresponds to each of ours, with evidence beyond the shared name.

  python scripts/correspondence.py build            writes recon/knowledge/semantics/functions.tsv and the lead lists in build/correspondence
  python scripts/correspondence.py show NAME        everything known about a function (any part of its name, or IMAGE:0xRVA)
  python scripts/correspondence.py source NAME      print the related source functions themselves (Jupiter, AVP2-Reconstructed)

Donors: the symbols of Shogo for Linux and Mac (original names), the unoptimised Shogo 2.2 beta server (addresses only), Jupiter (released
later source) and AVP2-Reconstructed (reconstructed later source). A pair starts from an equal name, from the older alignment by content
(sibling_symbols.py) or from a reviewed row in recon/knowledge/semantics/reviewed_functions.tsv. Evidence is counted separately:
  calls    called functions with the same name        strings  the same text constant
  globals  the same global variables                  content  the older alignment, which does not read our names
  args     the same number of parameters
high = two of calls, strings, globals, content; medium = one of them; low = the name alone. `conflicts` lists what speaks against the pair.
Donor paths and revisions are in DONORS, so the table can be made again when a donor changes."""
import collections, csv, json, re, subprocess, sys
from pathlib import Path

sys.path[:0] = [str(Path(__file__).resolve().parent), str(Path(__file__).resolve().parents[1] / 'tools' / 'restore')]
import suites

ROOT = suites.ROOT
OUT = ROOT / 'recon' / 'knowledge' / 'semantics'
LEADS = ROOT / 'build' / 'correspondence'
EXT = suites.oracle_root() / 'assets' / 'external'
DONORS = {'avp2r': [EXT / 'gh_avp2_recon_2026-12-22' / d for d in ('src', 'include')],
          'jupiter': [EXT / 'jupiter_jsj2008', EXT / 'gh_jupiter']}
FIELDS = ['image', 'rva', 'size', 'function', 'file', 'shogo_linux', 'shogo_mac', 'shogo_debug', 'jupiter', 'avp2r', 'confidence', 'evidence', 'conflicts']
IMAGES = {'Client.exe': ('server.dll',), 'Server.dll': ('server.dll',), 'd3d.ren': ('glx.ren', 'soft.ren'), 'soft.ren': ('soft.ren', 'glx.ren'),
          'softsnd.dll': (), 'ima.dll': ()}
KEYWORDS = set('if for while switch return sizeof do else case new delete catch throw defined'.split())


def undecorate(symbols):
    """{symbol: (qualified name, parameters or None)}"""
    from agent import agentlib
    out = {}
    for s in symbols:
        if not s.startswith('?'):
            out[s] = (s.lstrip('_').split('@')[0], None)
            continue
        name, full = agentlib.undecorate(s, True), agentlib.undecorate(s, False)
        i = full.find(name + '(')
        depth, k = 0, i + len(name)
        while i >= 0 and k < len(full):
            depth += (full[k] == '(') - (full[k] == ')')
            k += 1
            if not depth:
                break
        args = full[i + len(name) + 1:k - 1] if i >= 0 else None
        out[s] = (name, None if args is None else [] if args in ('', 'void') else split_args(args))
    return out


def split_args(text):
    out, depth, cur = [], 0, ''
    for c in text:
        depth += (c in '(<[') - (c in ')>]')
        if c == ',' and not depth:
            out.append(cur.strip())
            cur = ''
        else:
            cur += c
    return out + ([cur.strip()] if cur.strip() else [])


def key(name):
    return name.replace(' ', '').lower()


def last(name):
    return key(name).split('::')[-1]


# ---- our side
def ours():
    import restore
    rows, table = [], {}
    for image in IMAGES:
        with open(ROOT / 'recon' / 'state' / (image + '.tsv'), encoding='utf-8', newline='') as f:
            rows += [dict(r, image=image) for r in csv.DictReader(f, delimiter='\t')]
    names = undecorate({r['symbol'] for r in rows if not r['symbol'].startswith('re:')})
    inventory = {(f['module'], int(f['rva'], 16)): f for f in
                 json.load(open(suites.oracle_root() / 'analysis' / 'engine_functions.json', encoding='utf-8'))['functions']}
    for r in rows:
        if r['symbol'].startswith(('re:', '$', '_$', '.', '___sti__', '__exit_callback', '??_C', '??_H', '??_I', '??_G', '??_E')):
            continue
        name, args = names[r['symbol']]
        f = inventory.get((r['image'], int(r['rva'], 16)), {})
        k = (r['image'], int(r['rva'], 16))
        if k in table and not table[k]['file'].startswith('src/libraries') and '::' not in name:
            continue
        table[k] = {'image': r['image'], 'rva': int(r['rva'], 16), 'size': int(r['size']), 'symbol': r['symbol'], 'name': name, 'args': args, 'object': r['object'],
                    'file': r['tu'], 'strings': set(f.get('strings') or []), 'debug': f.get('debug_sibling'), 'calls': set(), 'globals': set()}
    return table


def our_calls(table):
    """Called names and used globals from the relocations of our own objects, as the last link of each program (scripts/build_all.py) used them. A missing
    object would silently weaken the evidence of its functions, so it is an error."""
    import restore
    by = collections.defaultdict(list)
    for v in table.values():
        by[v['image'], v['object'].lower(), v['file'].lower()].append(v)
    todo, missing = [], []
    for job in restore.jobs_of_manifests():
        vs = by.get((job[3], suites.object_name(job[2]).lower(), job[2]['source'].lower()))
        obj = ROOT / 'build' / 'game' / 'work' / job[3] / 'obj' / suites.object_name(job[2])
        if vs and obj.exists():
            todo.append((vs, restore.functions(obj)))
        elif vs:
            missing.append(obj.relative_to(ROOT).as_posix())
    if missing:
        sys.exit('Link the programs first (scripts/build_all.py); no object for ' + ', '.join(missing[:5]) + (' ...' if len(missing) > 5 else ''))
    syms = {n for _, fs in todo for _, refs in fs.values() for _, _, n in refs if isinstance(n, str)}
    un = undecorate(syms)
    for vs, fs in todo:
        for v in vs:
            if v['symbol'] in fs:
                v['calls'] = {last(un[n][0]) for _, t, n in fs[v['symbol']][1] if isinstance(n, str) and t == 0x14}
                v['globals'] = {last(un[n][0]) for _, t, n in fs[v['symbol']][1] if isinstance(n, str) and t == 6 and not n.startswith(('??_', '__real', '.'))}
    return len(todo)


# ---- donors
def symbol_donor(path, module):
    d = json.load(open(path, encoding='utf-8'))
    byaddr = {f['addr']: f for f in d['functions']}
    out = []
    for f in d['functions']:
        s = f.get('sig')
        if not s or f.get('crt'):
            continue
        out.append({'name': s['name'], 'args': s.get('params'), 'where': '%s %#x' % (module, f['addr']), 'sig': s['demangled'], 'mangled': f['name'],
                    'strings': set(f['strings']), 'calls': {last(byaddr[c]['sig']['name']) for c in f['calls'] if c in byaddr and byaddr[c].get('sig')} |
                    {c.lower() for c in f.get('ext_calls', []) if isinstance(c, str)}, 'module': module, 'tu': f.get('tu'), 'globals': {g.lower() for g in f.get('data_syms', []) if isinstance(g, str)}})
    return out


STRIP = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'', re.S)
DEFINITION = re.compile(r'^(?!\s*(?:else|return|typedef|#))[A-Za-z_][\w:<>,*&~ \t]*?((?:\w+(?:<[\w, *]+>)?::)*(?:~?\w+|operator\s*[^\s(]+))[ \t]*\(([^;{}]*?)\)\s*(?:const\s*)?(?::[^;{]*)?\{', re.M)


def source_functions(path, root, label):
    text = path.read_text(encoding='latin-1')
    strings = []

    def blank(m):
        s = m[0]
        if s[0] == '"':
            strings.append((m.start(), s[1:-1]))
            return '"' + ' ' * (len(s) - 2) + '"'
        return re.sub(r'[^\n]', ' ', s)
    clean = STRIP.sub(blank, text)
    for m in DEFINITION.finditer(clean):
        if last(m[1]) in KEYWORDS:
            continue
        depth, i = 0, m.end() - 1
        while i < len(clean):
            depth += (clean[i] == '{') - (clean[i] == '}')
            i += 1
            if not depth:
                break
        body = clean[m.end():i]
        yield {'name': m[1].replace(' ', ''), 'args': split_args(re.sub(r'\s+', ' ', m[2]).replace('void', '') if m[2].strip() == 'void' else re.sub(r'\s+', ' ', m[2])),
               'where': '%s:%d' % (path.relative_to(root).as_posix(), clean.count('\n', 0, m.start(1)) + 1), 'module': label,
               'calls': {c.lower() for c in re.findall(r'(\w+)\s*\(', body)} - KEYWORDS, 'strings': {s for p, s in strings if m.end() <= p < i and len(s) > 3},
               'span': (path, m.start(), i)}


def source_donor(label):
    out, seen = [], set()
    for root in DONORS[label]:
        for p in sorted(root.rglob('*')):
            if p.suffix.lower() in ('.cpp', '.h', '.inl', '.c') and p.is_file():
                low = p.as_posix().lower()
                if label == 'jupiter' and ('/game/' in low or '/tools/' in low or '/clientfx/' in low):
                    continue
                for f in source_functions(p, root.parent if label == 'avp2r' else EXT, label):
                    k = (key(f['name']), len(f['args']), len(f['calls']))
                    if k not in seen:
                        seen.add(k)
                        out.append(f)
    return out


# ---- pairs
def compare(a, b, vocabulary):
    x, y = a['calls'] & vocabulary, b['calls'] & vocabulary
    same = x & y
    ev, bad = [], []
    if len(same) >= 2 or (same and len(same) * 2 >= min(len(x), len(y))):
        ev.append('calls %d/%d' % (len(same), len(x | y)))
    elif len(x) >= 3 and len(y) >= 3 and not same:
        bad.append('no common call')
    s = {t.lower() for t in a['strings']} & {t.lower() for t in b['strings']}
    if s:
        ev.append('strings %d' % len(s))
    g = a['globals'] & b.get('globals', set())
    if g:
        ev.append('globals %d' % len(g))
    if a['args'] is not None and b['args'] is not None:
        if len(a['args']) == len(b['args']):
            ev.append('args %d' % len(a['args']))
        else:
            bad.append('args %d/%d' % (len(a['args']), len(b['args'])))
    return ev, bad


def pair(table, donor, label, modules_of, aligned, reviewed):
    full, short = collections.defaultdict(list), collections.defaultdict(list)
    vocabulary = {last(v['name']) for v in table.values()} | {'memcpy', 'memset', 'strcmp', 'stricmp', 'strncpy', 'sprintf', 'malloc', 'free', 'strlen', 'atoi', 'rand'}
    for d in donor:
        full[key(d['name'])].append(d)
        short[last(d['name'])].append(d)
    for v in table.values():
        mods = modules_of(v)
        fit = lambda ds: [d for d in ds if mods is None or d['module'] in mods]
        c = fit(full.get(key(v['name']), []))
        note = ''
        al = aligned.get((v['image'], v['rva']))
        if not c and len(last(v['name'])) > 5:
            c = fit(short.get(last(v['name']), []))
            c = c if len({key(d['name']) for d in c}) == 1 else []
            note = 'other class' if c else ''
        r = reviewed.get((v['image'], v['rva'], label))
        if r is not None:
            c = [d for d in donor if d['where'] == r or key(d['name']) == key(r)] if r else []
            note = 'reviewed'
        if not c:
            if al:
                v.setdefault('other', {})[label] = al
            continue
        scored = sorted(((compare(v, d, vocabulary), d) for d in c), key=lambda x: (-len([e for e in x[0][0] if not e.startswith('args')]), len(x[0][1])))
        (ev, bad), best = scored[0]
        if al:
            if key(al['name']) == key(best['name']):
                ev.append('content')
            elif al['confidence'] != 'low':
                bad.append('content says ' + al['name'])
        if note:
            ev.append(note)
        v.setdefault('pairs', {})[label] = (best, ev, bad)


def load_reviewed():
    p = OUT / 'reviewed_functions.tsv'
    if not p.exists():
        return {}
    with open(p, encoding='utf-8', newline='') as f:
        return {(r['image'], int(r['rva'], 16), r['donor']): r['target'] for r in csv.DictReader(f, delimiter='\t')}


def alignment():
    p = suites.oracle_root() / 'analysis' / 'sibling_symbols.json'
    out = {'shogo_linux': {}, 'shogo_mac': {}}
    if p.exists():
        for image, fs in json.load(open(p, encoding='utf-8')).items():
            if image in IMAGES:
                for rva, es in fs.items():
                    for e in es if isinstance(es, list) else []:
                        if e['source'] in out and e.get('signature') and e.get('method') != 'anchor':
                            s = e['signature']
                            out[e['source']][image, int(rva, 16)] = {'name': (s['class'] + '::' if s.get('class') else '') + s['method'], 'confidence': e['confidence'],
                                                                      'sig': e['demangled']}
    return out


def build():
    table = ours()
    objects = our_calls(table)
    sib = suites.oracle_root() / 'build' / 'sibling_symbols'
    linux = [f for m in ('server.dll', 'soft.ren', 'glx.ren') for f in symbol_donor(sib / ('elf_%s.json' % m), m)]
    mac = symbol_donor(sib / 'pef_retail10_2000-11_Shogo.json', 'mac') + symbol_donor(sib / 'pef_retail10_2000-10_SW-Renderer.out.json', 'mac-soft')
    al, reviewed = alignment(), load_reviewed()
    mac_of = lambda v: ('mac-soft',) if v['image'].endswith('.ren') else ('mac',)
    source_of = lambda v: None
    pair(table, linux, 'shogo_linux', lambda v: IMAGES[v['image']], al['shogo_linux'], reviewed)
    pair(table, mac, 'shogo_mac', mac_of, al['shogo_mac'], reviewed)
    sources = {l: source_donor(l) for l in ('jupiter', 'avp2r')}
    for l, d in sources.items():
        pair(table, d, l, source_of, {}, reviewed)
    rows, weak, used = [], [], set()
    for (image, rva), v in sorted(table.items(), key=lambda x: (list(IMAGES).index(x[0][0]), x[0][1])):
        p = v.get('pairs', {})
        cats = {e.split()[0] for _, ev, _ in p.values() for e in ev} & {'calls', 'strings', 'content', 'globals'}
        conf = '' if not p else 'high' if len(cats) >= 2 else 'medium' if cats else 'low'
        cell = lambda l: '%s @ %s' % (p[l][0].get('sig') or p[l][0]['name'], p[l][0]['where']) if l in p else ''
        for l in ('shogo_linux', 'shogo_mac'):
            if l in p:
                used.add(key(p[l][0]['name']))
        d = v['debug']
        rows.append({'image': image, 'rva': '%#x' % rva, 'size': v['size'], 'function': v['name'], 'file': v['file'], 'shogo_linux': cell('shogo_linux'),
                     'shogo_mac': cell('shogo_mac'), 'shogo_debug': '%s %s' % (d['rva'], d['confidence']) if d else '', 'jupiter': cell('jupiter'), 'avp2r': cell('avp2r'),
                     'confidence': conf, 'evidence': '; '.join('%s: %s' % (l, ', '.join(ev)) for l, (_, ev, _) in p.items() if ev),
                     'conflicts': '; '.join('%s: %s' % (l, ', '.join(bad)) for l, (_, _, bad) in p.items() if bad)})
        if not p:
            weak.append((image, '%#x' % rva, v['size'], v['name'], v['file'], '; '.join('%s: %s (%s)' % (l, o['sig'], o['confidence']) for l, o in v.get('other', {}).items())))
    OUT.mkdir(parents=True, exist_ok=True)
    LEADS.mkdir(parents=True, exist_ok=True)
    write(OUT / 'functions.tsv', FIELDS, [[r[f] for f in FIELDS] for r in rows])
    write(LEADS / 'ours_without_counterpart.tsv', ['image', 'rva', 'size', 'function', 'file', 'content_alignment'], weak)
    words = set()
    for p in (ROOT / 'src').rglob('*'):
        if p.suffix.lower() in ('.cpp', '.h', '.c') and 'game' not in p.parts:
            words |= set(re.findall(r'[A-Za-z_]\w*', p.read_text(encoding='latin-1')))
    orphan = sorted({(d['module'], d['sig'], d['where'].split()[-1], d.get('tu') or '') for d in linux + mac
                     if re.sub(r'<.*', '', d['name'].split('::')[-1]).lstrip('~') not in words and not d['name'].startswith(('_', 'std::'))})
    write(LEADS / 'originals_not_in_our_source.tsv', ['module', 'symbol', 'address', 'unit'], orphan)
    c = collections.Counter((r['image'], r['confidence'] or 'none') for r in rows)
    print(len(rows), 'functions,', objects, 'objects,', {k: len(d) for k, d in [('linux', linux), ('mac', mac), *sources.items()]})
    for image in IMAGES:
        print('%-12s' % image, {k: c[image, k] for k in ('high', 'medium', 'low', 'none')})
    print(sum(bool(r['conflicts']) for r in rows), 'with a conflict;', len(orphan), 'original symbols not in our source')


def write(path, head, rows):
    path.write_text('\n'.join('\t'.join(str(x).replace('\t', ' ').replace('\n', ' ') for x in r) for r in [head, *rows]) + '\n', encoding='utf-8', newline='\n')


def find(name):
    with open(OUT / 'functions.tsv', encoding='utf-8', newline='') as f:
        rows = list(csv.DictReader(f, delimiter='\t'))
    m = re.match(r'([\w.]+):(0x[0-9a-f]+)$', name, re.I)
    if m:
        return [r for r in rows if r['image'].lower().startswith(m[1].lower()) and int(r['rva'], 16) == int(m[2], 16)]
    return [r for r in rows if key(r['function']) == key(name) or last(r['function']) == key(name)] or [r for r in rows if key(name) in key(r['function'])]


def show(name):
    for r in find(name)[:12]:
        print('\n'.join('%-12s %s' % (k, v) for k, v in r.items() if v), '\n')


def source(name):
    done = set()
    for r in find(name)[:6]:
        for l in ('jupiter', 'avp2r'):
            where = r[l].split(' @ ')[-1]
            if where and where not in done:
                done.add(where)
                p, line = where.rsplit(':', 1)
                path = (EXT if l == 'jupiter' else DONORS['avp2r'][0].parent) / p
                for f in source_functions(path, path.parent, l):
                    if f['where'].endswith(':' + line):
                        q, a, b = f['span']
                        print('// ==== %s %s' % (l, where))
                        print(q.read_text(encoding='latin-1')[a:b], '\n')


if __name__ == '__main__':
    if len(sys.argv) < 2 or sys.argv[1] not in ('build', 'show', 'source') or (sys.argv[1] != 'build' and len(sys.argv) < 3):
        sys.exit(__doc__)
    build() if sys.argv[1] == 'build' else {'show': show, 'source': source}[sys.argv[1]](sys.argv[2])
