"""Seed pass (client/server/network managers): function-level counterpart map between candidate seed
source files (Jupiter Ex, AVP2-Reconstructed, Sudden Attack/Johnson) and Blood II 2.1 engine code.

Usage:
  python scripts/seed_mgr_map.py [--json analysis/seed_pass/managers_map.json] [--only LABEL] [-v]

For every function definition in a seed file (light C++ parser: comments/strings/preprocessor aware,
top-level and namespace-level bodies) we collect: qualified name, line range, string literals,
RETURN_ERROR function-name tokens, and (AVP2-Reconstructed) the `// FUNCTION: LITHTECH 0x...`
annotation. Blood II side: first-party RUNTIME functions of the module(s) with atlas names
(analysis/atlas.json), RETURN_ERROR names (analysis/engine_errnames.json) and referenced strings
(analysis/engine_functions.json). Counterpart evidence, strongest first:
  name      the seed's (class-alias-normalised) name equals the Blood II atlas name
  reterr    the seed's RETURN_ERROR(.., NAME, ..) token is printed by exactly one Blood II function
  strings   >= 2 shared distinctive literals (len >= 6) or 1 literal of len >= 14, unique best
  manual    pairs proven by this pass: the seed function whose (renamed, RENAMED) name is that of a
            function reconstructed here with EXACT_MATCH/FUNCTION_MATCH_STRICT
            (build/seedpass/managers/status.json)
For seed functions with a strict reconstruction, 'source_similarity_to_strict_reconstruction' is the
token-sequence similarity (difflib ratio; comments dropped, LT2+ type spellings mapped to LT1 ones,
TOKEN_RENAME) between the seed body and the strictly matching LT1 body -- a measured distance from
the seed to code that compiles to Blood II, where compiling the seed file itself is not feasible.
Only unique Blood II targets are accepted (one Blood II function per seed function per evidence
kind; conflicts are reported). This maps correspondence; it says nothing about similarity -- that is
measured by compiling (scripts/seedtest.py, scripts/seed_mgr_build.py).
"""
import argparse, collections, json, os, re, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
EXT = os.path.join(ROOT, 'assets', 'external')
BS = chr(92)

J = 'jupiter_jsj2008/runtime/'
A = 'gh_avp2_recon/'
S = 'gh_suddenattack/code/Johnson_Engine/Runtime/'
SEEDS = [
    # label, path (relative to assets/external), Blood II modules searched
    ('jupiter:clientmgr.cpp', J + 'client/src/clientmgr.cpp', ['Client.exe']),
    ('jupiter:cobject.cpp', J + 'client/src/cobject.cpp', ['Client.exe']),
    ('jupiter:servermgr.cpp', J + 'server/src/servermgr.cpp', ['Server.dll', 'Client.exe']),
    ('jupiter:netmgr.cpp', J + 'kernel/net/src/netmgr.cpp', ['Server.dll', 'Client.exe']),
    ('avp2:clientmgr.cpp', A + 'src/client/clientmgr.cpp', ['Client.exe']),
    ('avp2:cobject.cpp', A + 'src/client/cobject.cpp', ['Client.exe']),
    ('avp2:cutil.cpp', A + 'src/client/cutil.cpp', ['Client.exe']),
    ('avp2:servermgr.cpp', A + 'src/server/servermgr.cpp', ['Server.dll', 'Client.exe']),
    ('avp2:netmgr.cpp', A + 'src/kernel/net/netmgr.cpp', ['Server.dll', 'Client.exe']),
    ('avp2:packet.cpp', A + 'src/kernel/net/packet.cpp', ['Server.dll', 'Client.exe']),
    ('avp2:impl_common.cpp', A + 'src/shared/impl_common.cpp', ['Server.dll', 'Client.exe']),
    ('johnson:clientmgr.cpp', S + 'client/src/clientmgr.cpp', ['Client.exe']),
    ('johnson:sys/clientmgr.cpp', S + 'client/src/sys/src/clientmgr.cpp', ['Client.exe']),
    ('johnson:servermgr.cpp', S + 'server/src/servermgr.cpp', ['Server.dll', 'Client.exe']),
    ('johnson:netmgr.cpp', S + 'kernel/net/src/netmgr.cpp', ['Server.dll', 'Client.exe']),
]

# Later-generation class names -> the LT1 (Blood II) interface/class names used by the atlas.
CLASS_ALIAS = {'CLTServer': 'ServerDE', 'ILTServer': 'ServerDE', 'CLTClient': 'ClientDE', 'ILTClient': 'ClientDE',
               'CLTCommon': 'CommonLT', 'ILTCommon': 'CommonLT', 'CLTPhysics': 'CPhysicsLT',
               'CLTServerPhysics': 'SPhysicsLT', 'CLTModelClient': 'CModelLT'}


def strip_code(src):
    """Return (code with comments blanked, list of (pos, literal)) keeping offsets/newlines."""
    out = list(src); lits = []
    i, n = 0, len(src)
    while i < n:
        c = src[i]
        if src.startswith('//', i):
            j = src.find('\n', i)
            j = n if j < 0 else j
            for k in range(i, j):
                out[k] = ' '
            i = j
        elif src.startswith('/*', i):
            j = src.find('*/', i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != '\n':
                    out[k] = ' '
            i = j
        elif c == '"' or c == "'":
            j = i + 1
            while j < n and src[j] != c:
                j += 2 if src[j] == BS else 1
            if c == '"':
                lits.append((i, src[i + 1:j]))
            for k in range(i + 1, j):
                if out[k] != '\n':
                    out[k] = ' '
            i = j + 1
        elif c == '#' and (i == 0 or src[i - 1] == '\n' or src[:i].rsplit('\n', 1)[-1].strip() == ''):
            j = i
            while True:
                e = src.find('\n', j)
                if e < 0:
                    e = n; break
                if src[e - 1] == BS:
                    j = e + 1; continue
                break
            for k in range(i, e):
                if out[k] != '\n':
                    out[k] = ' '
            i = e
        else:
            i += 1
    return ''.join(out), lits


SKIP_HEAD = re.compile(r'^\s*(class|struct|union|enum|typedef|namespace|extern\s+"C")\b')


def parse_functions(path):
    src = open(path, encoding='latin1').read()
    code, lits = strip_code(src)
    line_of = lambda p: src.count('\n', 0, p) + 1
    funcs = []
    depth = 0
    seg_start = 0
    i, n = 0, len(code)
    ns_depths = []
    while i < n:
        c = code[i]
        if c == '{':
            if depth == len(ns_depths):
                head = code[seg_start:i]
                hs = ' '.join(head.split())
                if re.match(r'^(namespace\b|extern\s*$)', hs) or hs.startswith('namespace'):
                    ns_depths.append(depth + 1); depth += 1; i += 1; seg_start = i; continue
                # find matching brace
                d, j = 1, i + 1
                while j < n and d:
                    if code[j] == '{':
                        d += 1
                    elif code[j] == '}':
                        d -= 1
                    j += 1
                if '(' in hs and not SKIP_HEAD.match(hs) and '=' not in hs.split('(')[0]:
                    # name: identifier before the first '(' (constructors' init lists come after ')')
                    pre = hs.split('(')[0].strip()
                    m = re.search(r'((?:[A-Za-z_]\w*\s*::\s*)*~?[A-Za-z_]\w*(?:\s*operator\s*\S+)?)$', pre)
                    name = re.sub(r'\s+', '', m.group(1)) if m else pre
                    if name not in ('if', 'while', 'for', 'switch', 'return', 'define_holder', 'sizeof'):
                        body_lits = [l for p, l in lits if i <= p < j]
                        body = src[i:j]
                        reterr = re.findall(r'RETURN_ERROR(?:_PARAM)?\s*\(\s*\w+\s*,\s*([\w:]+)', body)
                        ann = None
                        pre_text = src[max(0, seg_start - 400):seg_start + len(head)]
                        am = re.findall(r'//\s*(?:FUNCTION|STUB):\s*LITHTECH\s+(0x[0-9a-fA-F]+)', pre_text)
                        if am:
                            ann = am[-1]
                        funcs.append({'name': name, 'line': line_of(i - len(head) + (len(head) - len(head.lstrip()))),
                                      'end': line_of(j), 'lines': line_of(j) - line_of(i) + 1,
                                      'strings': body_lits, 'reterr': reterr, 'avp2_addr': ann,
                                      'sig': hs[:200]})
                i = j; seg_start = i; continue
            depth += 1
        elif c == '}':
            if ns_depths and depth == ns_depths[-1]:
                ns_depths.pop()
            depth -= 1
            seg_start = i + 1
        elif c == ';' and depth == len(ns_depths):
            seg_start = i + 1
        i += 1
    return src, funcs


def norm_name(name):
    parts = name.split('::')
    if len(parts) >= 2 and parts[-2] in CLASS_ALIAS:
        parts[-2] = CLASS_ALIAS[parts[-2]]
    return '::'.join(parts[-2:]) if len(parts) >= 2 else parts[0]


def load_b2(module):
    atlas = {int(f['rva'], 16): f for f in json.load(open(os.path.join(ROOT, 'analysis', 'atlas.json')))['functions']
             if f['module'] == module}
    inv = {int(f['rva'], 16): f for f in json.load(open(os.path.join(ROOT, 'analysis', 'engine_functions.json')))['functions']
           if f['module'] == module}
    err = json.load(open(os.path.join(ROOT, 'analysis', 'engine_errnames.json'))).get(module, {}).get('functions', {})
    out = {}
    for rva, a in atlas.items():
        if a['scope'] != 'RUNTIME':
            continue
        f = inv.get(rva, {})
        nm = re.sub(r'\(.*$', '', a['name']) if a['name'] else None   # sibling-symbol names carry signatures
        out[rva] = {'rva': rva, 'size': a['size'], 'name': nm, 'class': a['class'], 'tu': a['tu'],
                    'strings': set(f.get('strings', [])), 'errnames': set(err.get('%#x' % rva, {}).keys()),
                    'jupiter_name': a.get('jupiter_name')}
    return out


def match(funcs, b2, manual):
    by_name = collections.defaultdict(list)
    by_err = collections.defaultdict(list)
    by_str = collections.defaultdict(set)
    for rva, f in b2.items():
        if f['name']:
            by_name[f['name']].append(rva)
            by_name[re.sub(r'^\[concmd\] ', '', f['name'])].append(rva)
        for e in f['errnames']:
            by_err[e].append(rva)
        for s in f['strings']:
            by_str[s].add(rva)
    res = []
    for fn in funcs:
        cands = collections.OrderedDict()
        key = norm_name(fn['name'])
        for e in manual.get(fn['name'], []):
            if e in b2:
                cands.setdefault(e, []).append('manual')
        hits = set(by_name.get(key, [])) | set(by_name.get(fn['name'], []))
        if len(hits) == 1:
            cands.setdefault(next(iter(hits)), []).append('name')
        for t in set(fn['reterr']):
            for alias in {t, norm_name(t)}:
                h = set(by_err.get(alias, []))
                if len(h) == 1:
                    cands.setdefault(next(iter(h)), []).append('reterr:' + alias)
        S = [s for s in set(fn['strings']) if len(s) >= 6 and s in by_str]
        votes = collections.Counter()
        for s in S:
            if len(by_str[s]) <= 3:
                for r in by_str[s]:
                    votes[r] += 2 if len(s) >= 14 else 1
        if votes:
            top = votes.most_common(2)
            if top[0][1] >= 2 and (len(top) == 1 or top[1][1] < top[0][1]):
                cands.setdefault(top[0][0], []).append('strings:%d' % top[0][1])
        fn = dict(fn)
        fn['counterparts'] = [{'rva': '%#x' % r, 'size': b2[r]['size'], 'b2_name': b2[r]['name'],
                               'atlas_class': b2[r]['class'], 'evidence': ev,
                               'tu': (b2[r]['tu'] or '').split(BS)[-1] or None} for r, ev in cands.items()]
        res.append(fn)
    return res


# Reconstruction name -> later-generation seed names (renamed functions).
RENAMED = {'CServerMgr::HandleCommandChanges': ['CServerMgr::ProcessClientCommands'],
           'sm_ActivateObject': ['sm_ActivateObjectCB', 'sm_ResetDeactivateTimer'],
           'cm_SetupError': ['CClientMgr::SetupError'],
           'sm_FreeObjectScript': ['sm_FreeObjectOfClass'],
           'sm_EndCachingFiles': ['CServerMgr::FreeUnusedModels']}

# Token renames applied to seed code before measuring source similarity (type/macro spelling only).
TOKEN_RENAME = {'LTLink': 'DLink', 'LTList': 'DList', 'LTRESULT': 'DRESULT', 'LT_OK': 'DE_OK', 'LTNULL': 'NULL',
                'LTObject': 'DObject', 'LTTRUE': 'TRUE', 'LTFALSE': 'FALSE', 'LTBOOL': 'BOOL', 'uint32': 'DDWORD',
                'uint16': 'WORD', 'uint8': 'BYTE', 'int32': 'int', 'ObjectMapEntry': 'DRecord', 'LTRecord': 'DRecord',
                'bool': 'BOOL', 'true': 'TRUE', 'false': 'FALSE', 'LT_ERROR': 'DE_ERROR', 'ServerData': 'SObjData',
                'LTGUID': 'DGUID', 'LTVector': 'DVector'}


def demangle_plain(mangled):
    """'?f@C@@...' -> 'C::f'; '??1C@@...' -> 'C::~C'; templates/statics -> None."""
    if not mangled.startswith('?') or '?$' in mangled:
        return None
    if mangled.startswith('??1'):
        cls = mangled[3:].split('@')[0]
        return '%s::~%s' % (cls, cls)
    if mangled.startswith('??'):
        return None
    parts = mangled[1:].split('@@')[0].split('@')
    return '::'.join(reversed(parts))


def tokens(code):
    code = re.sub(r'//[^\n]*', '', code)
    code = re.sub(r'/\*.*?\*/', '', code, flags=re.S)
    toks = re.findall(r'[A-Za-z_]\w*|\d+|\S', code)
    return [TOKEN_RENAME.get(t, t) for t in toks]


def body_of(src, fn):
    lines = src.split('\n')
    return '\n'.join(lines[fn['line'] - 1:fn['end']])


def main(argv):
    import difflib
    ap = argparse.ArgumentParser()
    ap.add_argument('--json', default=os.path.join(ROOT, 'analysis', 'seed_pass', 'managers_map.json'))
    ap.add_argument('--only'); ap.add_argument('-v', action='store_true')
    a = ap.parse_args(argv)
    b2 = {m: load_b2(m) for m in ('Server.dll', 'Client.exe')}
    # proven (strict) reconstructions of this pass: build/seedpass/managers/status.json
    st = os.path.join(ROOT, 'build', 'seedpass', 'managers', 'status.json')
    proven = {m: {} for m in b2}
    if os.path.exists(st):
        for m, s in json.load(open(st)).items():
            for r in s['results']:
                if r['status'] in ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT'):
                    plain = demangle_plain(r['func'])
                    if plain:
                        proven[m][plain] = int(r['rva'], 16)
    # reconstructed source bodies (for the similarity measure)
    recon = {}
    srcdir = os.path.join(ROOT, 'build', 'seedpass', 'managers', 'src')
    if os.path.isdir(srcdir):
        for f in os.listdir(srcdir):
            if f.endswith('.cpp'):
                rsrc, rfuncs = parse_functions(os.path.join(srcdir, f))
                for fn in rfuncs:
                    recon[fn['name']] = tokens(body_of(rsrc, fn))
    manual = {m: collections.defaultdict(list) for m in b2}
    seedname_to_recon = {}
    for m in b2:
        for plain, rva in proven[m].items():
            for alias in [plain] + RENAMED.get(plain, []):
                manual[m][alias].append(rva)
                seedname_to_recon.setdefault(alias, plain)
    out = {'_doc': __doc__.split('\n\n')[0], 'files': []}
    for label, rel, mods in SEEDS:
        if a.only and a.only not in label:
            continue
        path = os.path.join(EXT, rel)
        if not os.path.exists(path):
            out['files'].append({'label': label, 'path': rel, 'missing': True}); continue
        src, funcs = parse_functions(path)
        for fn in funcs:
            r = seedname_to_recon.get(fn['name'])
            if r and r in recon:
                fn['source_similarity_to_strict_reconstruction'] = round(
                    difflib.SequenceMatcher(None, tokens(body_of(src, fn)), recon[r], autojunk=False).ratio(), 3)
                fn['reconstruction'] = r
        head = '\n'.join(src.split('\n')[:40])
        created = re.findall(r'CREATED\s*:\s*(.+)', head)
        sims = [fn['source_similarity_to_strict_reconstruction'] for fn in funcs if 'source_similarity_to_strict_reconstruction' in fn]
        fileinfo = {'label': label, 'path': rel, 'created': created[0].strip() if created else None,
                    'n_functions': len(funcs), 'modules': {},
                    'functions_with_strict_reconstruction': len(sims),
                    'mean_source_similarity_to_strict_reconstruction': round(sum(sims) / len(sims), 3) if sims else None}
        for m in mods:
            res = match(funcs, b2[m], manual[m])
            matched = [f for f in res if f['counterparts']]
            b2set = {}
            for f in matched:
                for c in f['counterparts']:
                    b2set[c['rva']] = c
            unresolved = sum(c['size'] for c in b2set.values() if c['atlas_class'] == 'CURRENTLY_UNRESOLVED')
            prv = set(proven[m].values())
            fileinfo['modules'][m] = {
                'seed_functions_with_counterpart': len(matched),
                'b2_functions': len(b2set), 'b2_bytes': sum(c['size'] for c in b2set.values()),
                'b2_bytes_currently_unresolved': unresolved,
                'b2_functions_strict_this_pass': sum(1 for c in b2set.values() if int(c['rva'], 16) in prv),
                'b2_bytes_strict_this_pass': sum(c['size'] for c in b2set.values() if int(c['rva'], 16) in prv),
                'evidence_kinds': dict(collections.Counter(e.split(':')[0] for f in matched for c in f['counterparts'] for e in c['evidence'])),
                'functions': [{k: f.get(k) for k in ('name', 'line', 'lines', 'avp2_addr', 'reterr', 'counterparts',
                                                      'reconstruction', 'source_similarity_to_strict_reconstruction')}
                              for f in res]}
            print('%-26s %-10s %4d fns, %3d w/ counterpart -> %3d B2 fns %6d B (unres %6d B; strict here %d) sim %s %s' % (
                label, m, len(funcs), len(matched), len(b2set), fileinfo['modules'][m]['b2_bytes'], unresolved,
                fileinfo['modules'][m]['b2_functions_strict_this_pass'], fileinfo['mean_source_similarity_to_strict_reconstruction'],
                fileinfo['modules'][m]['evidence_kinds']))
            if a.v:
                for f in matched:
                    print('    %-45s %s' % (f['name'][:45], '; '.join('%s %s %s' % (c['rva'], c['b2_name'], ','.join(c['evidence'])) for c in f['counterparts'])))
        out['files'].append(fileinfo)
    os.makedirs(os.path.dirname(a.json), exist_ok=True)
    json.dump(out, open(a.json, 'w'), indent=1)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
