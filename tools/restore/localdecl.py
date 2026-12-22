"""Survey and measure local C++ declarations with the restoration compiler.

  python -B tools/restore/localdecl.py survey
  python -B tools/restore/localdecl.py try UNIT|all [--jobs 6] [--seconds 52] [--apply]
  python -B tools/restore/localdecl.py relocate [--apply]
  python -B tools/restore/localdecl.py tables
  python -B tools/restore/localdecl.py self-check

UNIT is a source path or an unambiguous filename/stem. Run try again to resume.
The cache and experiment trees live in .trial. Only --apply edits sources.
"""
import argparse
from collections import Counter, defaultdict
from concurrent.futures import FIRST_COMPLETED, ThreadPoolExecutor, wait
from dataclasses import dataclass, replace
from functools import lru_cache
import csv
import hashlib
from itertools import combinations, islice
import json
import os
from pathlib import Path
from queue import SimpleQueue
import re
import shutil
import sqlite3
import sys
import tempfile
import time

sys.dont_write_bytecode = True
import restore as R

W = R.W
TRIAL = W / '.trial'
TABLES = W / 'recon/knowledge/headers'
SCOPES = {'engine', 'drivers', 'renderer'}
HEADERS = {'.h', '.hpp', '.inl', '.hh', '.hxx'}
IDENT = re.compile(r'[A-Za-z_]\w*\Z')
LEX = re.compile(
    r'//[^\r\n]*|/\*[\s\S]*?\*/|"(?:[^"\\\n]|\\.)*"|\x27(?:[^\x27\\\n]|\\.)*\x27'
    r'|(?m:^[ \t]*\#[ \t]*\w+(?:[^\r\n\\]|\\\r?\n|\\[^\r\n])*)'
    r'|[A-Za-z_]\w*|\d[\w.]*|::|->\*?|\.\*|\.\.\.|<<=?|>>=?|[=!<>+*/%&|^-]=|\+\+|--|&&|\|\||\x23\x23|\S'
)
WORDS = set('void bool char wchar_t short int long signed unsigned float double const volatile '
            'struct class enum union typename __int64 __cdecl __stdcall __fastcall'.split())
INLINE = {'inline', '__inline', '__forceinline', 'LTINLINE', 'FORCEINLINE', '_inline', 'INLINE_FN'}
ALIASES = {'D_WORD': ('unsigned', 'short'), 'DBYTE': ('unsigned', 'char'),
           'DDWORD': ('unsigned', 'long'), 'uint8': ('unsigned', 'char'),
           # servermgr_lt1.h typedef; Shogo server symbols use the struct tag.
           'ObjectMgr': ('ObjectMgr_t',)}
GUARD = re.compile(r'^[ \t]*#[ \t]*(if|ifdef|ifndef|elif|else|endif)\b')
INCLUDE = re.compile(r'^[ \t]*#[ \t]*include\s*["<]([^">]+)[">]')
MACRO = re.compile(r'^[ \t]*#[ \t]*define\s+([A-Za-z_]\w*)(\()?')


def tokens(text):
    return [m for m in LEX.finditer(text) if not m[0].startswith(('//', '/*'))]


def groups(seq):
    """Split comma lists without splitting template arguments or nested declarators."""
    left = depth = 0
    for i, t in enumerate(seq):
        if t in ('(', '[', '{', '<'):
            depth += 1
        elif t in (')', ']', '}', '>'):
            depth -= 1
        elif t == ',' and depth == 0:
            yield seq[left:i]
            left = i + 1
    yield seq[left:]


def canonical(seq):
    return tuple(word for token in seq for word in ALIASES.get(token, (token,)))


def param_type(seq):
    """Return parameter spelling minus an optional name (including array declarators)."""
    seq = seq[:seq.index('=')] if '=' in seq else seq[:]
    for i in range(len(seq) - 2):
        if seq[i:i + 2] == ['(', '*'] and IDENT.fullmatch(seq[i + 2]):
            return canonical(seq[:i + 2] + seq[i + 3:]), 1
    i = seq.index('[') - 1 if '[' in seq else len(seq) - 1
    if i > 0 and IDENT.fullmatch(seq[i]) and seq[i] not in WORDS and seq[i - 1] != '::':
        prior = set(seq[:i]) - {'const', 'volatile', 'struct', 'class', 'enum', 'union', 'typename'}
        if prior:
            return canonical(seq[:i] + seq[i + 1:]), 1
    return canonical(seq), 0


@dataclass(frozen=True)
class Decl:
    file: str
    start: int
    end: int
    line: int
    name: str
    kind: str
    form: tuple
    cost: int
    signature: tuple = ()
    conditional: bool = False

    @property
    def header(self):
        return Path(self.file).suffix.lower() in HEADERS


def names_of(seq, body):
    """Recognize the top-level declaration, including alias and definition witnesses."""
    while len(seq) > 1 and seq[0] in ('public', 'private', 'protected') and seq[1] == ':':
        seq = seq[2:]
    if seq[:2] == ['template', '<']:
        depth = 1
        for i, t in enumerate(seq[2:], 2):
            depth += (t == '<') - (t == '>')
            if not depth:
                seq = seq[i + 1:]
                break
    if not seq:
        return
    first = seq[0]
    if first in ('using', 'template', 'namespace', 'return', 'friend'):
        return
    record = next((i for i, t in enumerate(seq[:2])
                   if t in ('struct', 'class', 'union', 'enum')), None)
    if record is not None and ('}' in seq or len(seq) == record + 2):
        tag = seq[record + 1:record + 2]
        if tag and IDENT.fullmatch(tag[0]):
            kind = ('enum' if seq[record] == 'enum' else 'record') if body else 'forward'
            cost = 1 + sum(bool(part) for part in groups(body[1:])) if kind == 'enum' else 7
            yield tag[0], kind, cost + (first == 'typedef' and seq[-1:] == tag), ()
        if first == 'typedef' and body:
            for tail in groups(seq[seq.index('}') + 1:]):
                if tail and IDENT.fullmatch(tail[-1]) and tail[-1:] != tag:
                    yield tail[-1], 'typedef', 1, ()
        return
    pointer = re.search(r'\( (?:__\w+ )?\* (\w+) \) \(', ' '.join(seq))
    if first == 'extern' and pointer:
        yield pointer[1], 'extern', 1, ()
        return
    if first == 'typedef':
        for tail in groups(seq[1:]):
            ptr = next((tail[i + 2] for i in range(len(tail) - 2)
                        if tail[i:i + 2] == ['(', '*']), None)
            name = ptr or (tail[tail.index('[') - 1] if '[' in tail else tail[-1] if tail else '')
            if IDENT.fullmatch(name):
                yield name, 'typedef', 1, ()
        return
    prefix = seq[:seq.index('(')] if '(' in seq else []
    if len(prefix) >= 2 and '=' not in prefix and IDENT.fullmatch(prefix[-1]):
        cut = len(prefix) - 1
        qualifiers = [prefix[-1]]
        while cut >= 2 and prefix[cut - 1] == '::':
            cut -= 2
            if prefix[cut] == '>':
                depth = 1
                while cut > 0 and depth:
                    cut -= 1
                    depth += (prefix[cut] == '>') - (prefix[cut] == '<')
                cut -= 1
            if cut < 0:
                return
            qualifiers.append(prefix[cut])
        name = '::'.join(reversed(qualifiers))
        if name in WORDS or name.startswith('__declspec'):
            return
        params = []
        depth = 1
        for t in seq[len(prefix) + 1:]:
            depth += (t == '(') - (t == ')')
            if not depth:
                break
            params.append(t)
        parts = [param_type(p) for p in groups(params)]
        signature = canonical(t for t in prefix[:cut] if t not in INLINE and t != 'extern'), tuple(p for p, _ in parts)
        kind = 'inline' if body and INLINE.intersection(prefix) else 'function' if body else 'prototype'
        cost = (4 if body else 1) + sum(n for _, n in parts)
        yield name, kind, cost, signature
    elif not body and first != 'static':
        for i, segment in enumerate(groups(seq)):
            start = segment[:segment.index('=')] if '=' in segment else segment
            name = start[start.index('[') - 1] if '[' in start else start[-1] if start else ''
            if len(start) > (0 if i else 1) and IDENT.fullmatch(name) and name not in WORDS:
                yield name, 'extern' if first == 'extern' and '=' not in segment else 'global', 1, ()


def declarations(file, raw):
    seq, body, start = [], [], 0
    parens = braces = conditions = 0
    block = ''
    linkage = ''

    def emit(end):
        form = tuple(m[0] for m in tokens(raw[start:end]))
        line = raw.count('\n', 0, start) + 1
        lang = next((f for f in form[:2] if f in ('"C"', '"C++"')), linkage)
        for name, kind, cost, sig in names_of(seq, body):
            if sig:
                sig = (lang, *sig)
            if lang and kind == 'extern':
                sig = (lang,)
            yield Decl(file, start, end, line, name, kind, form, cost, sig, bool(conditions))

    stream = iter(tokens(raw))
    current = next(stream, None)
    while current is not None:
        m, current = current, next(stream, None)
        t = m[0].lstrip()
        if t.startswith('#'):
            directive = GUARD.match(t)
            if directive:
                op = directive[1]
                conditions += 1 if op.startswith('if') else -1 if op == 'endif' else 0
            macro = MACRO.match(t)
            if macro and not braces:
                end = m.end()
                rest = t[macro.end():].replace('\\\r\n', '').replace('\\\n', '')
                yield Decl(file, m.start(), end, raw.count('\n', 0, m.start()) + 1, macro[1],
                           'macro', (bool(macro[2]), *(p[0] for p in tokens(rest))), 0, (), bool(conditions))
            continue
        if braces:
            braces += (t == '{') - (t == '}')
            if braces:
                body.append(t)
            else:
                if block == 'function':
                    yield from emit(m.end())
                    seq, body = [], []
                elif block == 'record':
                    seq.append('}')
                else:
                    body = []
            continue
        if not seq:
            start = m.start()
        if t == '}' and not seq:
            linkage = ''
            continue
        if t == '{' and not parens:
            braces = 1
            if seq in (['extern', '"C"'], ['extern', '"C++"']):
                linkage = seq[1]
                seq = []
                braces = 0
            elif seq and any(k in seq[:3] for k in ('struct', 'class', 'enum', 'union')) and '(' not in seq:
                block = 'record'
                body = ['{']
            elif ')' in seq and '=' not in seq:
                block = 'function'
                body = ['{']
            else:
                block = 'initializer'
            continue
        if t == ';' and not parens:
            if seq:
                yield from emit(m.end())
            seq, body = [], []
        else:
            parens += (t == '(') - (t == ')')
            seq.append(t)


def read_rows(path):
    with path.open(encoding='utf-8', newline='') as stream:
        return list(csv.DictReader((l for l in stream if not l.startswith('#')), delimiter='\t'))


def header_members(raw, decl):
    fragment = raw[decl.start:decl.end]
    matches = tokens(fragment)
    start = next(m.end() for m in matches if m[0] == '{')
    end = next(m.start() for m in reversed(matches) if m[0] == '}')
    offset = decl.start + start
    for member in declarations(decl.file, fragment[start:end]):
        if member.kind in ('function', 'inline', 'prototype'):
            yield replace(member, name=decl.name + '::' + member.name,
                          kind='inline' if member.kind == 'function' else member.kind,
                          start=offset + member.start, end=offset + member.end,
                          line=raw.count('\n', 0, offset + member.start) + 1)


class Survey:
    def __init__(self):
        self.raw, self.by_file, self.by_name = {}, {}, defaultdict(list)
        self.switches = {r['switch'] for r in read_rows(TABLES / 'context_switches.tsv')}
        for p in sorted((W / 'src').rglob('*')):
            suffix = p.suffix.lower()
            if suffix not in HEADERS | {'.cpp', '.c'} or not p.is_file():
                continue
            f = p.relative_to(W).as_posix()
            if suffix not in HEADERS and f.split('/')[1] not in SCOPES:
                continue
            raw = self.raw[f] = p.read_bytes().decode('latin-1')
            self.by_file[f] = list(declarations(f, raw))
            for d in self.by_file[f]:
                self.by_name[d.name].append(d)
                if d.header and d.kind == 'record':
                    for member in header_members(raw, d):
                        self.by_name[member.name].append(member)
        self.paths = {f.casefold(): f for f in self.raw}
        self.jobs = R.jobs_of_manifests()
        self.reach, self.unit_jobs, self.dirs = {}, defaultdict(list), {}
        self.affected = defaultdict(list)
        cache = {}
        for j in self.jobs:
            source = self.paths.get(j[2]['source'].casefold(), j[2]['source'])
            key = R.job_key(j)
            self.reach[key] = R.includes(j, W, cache)
            for f in self.reach[key]:
                self.affected[f].append(j)
            self.unit_jobs[source].append(j)
            _, man, tu, mod = j
            cfg = man['modules'][mod]
            lib = man.get('libraries', {}).get(tu.get('lib'), {})
            dirs = tu.get('include_dirs', man.get('include_dirs', []))
            if mod.split('@', 1)[0].lower().endswith('.ren') or cfg.get('compiler', '').lower() == 'icl.exe':
                dirs = dirs + cfg.get('include_dirs', [])
            else:
                dirs = list(reversed(lib.get('include_dirs', []))) + cfg.get('include_dirs', []) + dirs
            self.dirs[key] = dirs

    def includes(self, unit, file):
        return [file.lower() in self.reach[R.job_key(j)] for j in self.unit_jobs[unit]]

    def resolve(self, unit, file):
        basename = Path(file).name
        for j in self.unit_jobs[unit]:
            if file.lower() in self.reach[R.job_key(j)]:
                continue
            dirs = [Path(unit).parent, *map(Path, self.dirs[R.job_key(j)])]
            found = next((p for d in dirs if (p := W / d / basename).is_file() or p == W / file), None)
            if found is None or found != W / file:
                return False
        return bool(self.unit_jobs[unit])

    def sites(self):
        for d in (d for ds in self.by_file.values() for d in ds):
            if d.header or not d.file.lower().endswith('.cpp') or d.kind in ('function', 'global'):
                continue
            peers = [p for p in self.by_name[d.name] if p.file != d.file]
            if peers:
                yield d, peers

    @lru_cache(maxsize=None)
    def header_costs(self, unit, file):
        """Estimate the extra counter contribution of the header and its unseen includes."""
        paths, todo = {}, [(Path(file).name, file)]
        jobs = self.unit_jobs[unit]
        seen = set.intersection(*(self.reach[R.job_key(j)] for j in jobs))
        dirs = list(map(Path, self.dirs[R.job_key(jobs[0])]))
        while todo:
            spelling, f = todo.pop()
            if f.lower() in seen or f in paths:
                continue
            paths[f] = (spelling, sum(d.cost for d in self.by_file[f]))
            for m in tokens(self.raw[f]):
                match = INCLUDE.match(m[0])
                if match:
                    name = match[1]
                    for parent in (Path(f).parent, Path(unit).parent, *dirs):
                        key = os.path.normpath(parent / name).replace('\\', '/').lower()
                        if key in self.paths:
                            todo.append((name, self.paths[key]))
                            break
        return tuple(sorted(paths.items()))


def macro_int(form):
    """Recognize signed int literals and parenthesized shifts with a signed int result."""
    if form[0]:
        return None
    literal = r'(?:0[xX][0-9a-fA-F]+|0|[1-9][0-9]*)'
    spelling = ' '.join(form[1:])
    direct = re.fullmatch(literal, spelling)
    shift = re.fullmatch(r'\(\s*(' + literal + r')\s*<<\s*(' + literal + r')\s*\)', spelling)
    if direct:
        value = int(spelling, 0)
    elif shift and 0 <= int(shift[2], 0) < 31:
        value = int(shift[1], 0) << int(shift[2], 0)
    else:
        return None
    return value if value < 2 ** 31 else None


def equivalent(d, peer):
    if d.kind == peer.kind and d.kind in ('prototype', 'extern') and d.signature != peer.signature:
        return False
    if d.form == peer.form and d.kind == peer.kind:
        return True
    if d.kind == peer.kind == 'macro':
        value = macro_int(d.form)
        return value is not None and value == macro_int(peer.form)
    if d.kind == 'prototype' and peer.kind in ('prototype', 'inline'):
        return d.signature == peer.signature and '=' not in d.form and '=' not in peer.form
    if d.kind == 'forward' and peer.kind in ('record', 'forward'):
        return d.form[0] in ('struct', 'class') and peer.form[0] in ('struct', 'class')
    if d.kind == peer.kind == 'extern' and '(' not in d.form and '(' not in peer.form:
        return object_type(d) == object_type(peer)
    if d.kind == peer.kind and d.kind in ('record', 'enum'):
        if d.name == 'Node_t' and d.file.startswith('src/engine/') and peer.file == 'src/engine/world/world_node.h':
            # The engine uses the 0x34-byte layout documented in world_node.h.
            # The soft-renderer constructor is disabled in engine builds.
            fields = re.sub(r'#ifdef RENDERER_SOFT.*?#endif', '', layout_form(peer))
            local = re.sub(r'(?:void|SISurface) \* m_pPoly', 'struct WorldPoly_t * m_pPoly', layout_form(d))
            local = local.replace('void * m_pLeaf', 'struct Leaf_t * m_pLeaf')
            return local.split() == fields.split()
        return layout_form(d) == layout_form(peer)
    return False


def layout_form(d):
    """Compare the tag and body. A typedef alias is surveyed independently."""
    form = list(d.form[:len(d.form) - d.form[::-1].index('}')])
    if form[0] == 'typedef':
        form.pop(0)
    spelling = ' '.join(canonical(form))
    if d.name == 'ParticleSystem_t':
        # particle_system.h and C_Util.cpp both establish the 0x30-byte list head.
        spelling = spelling.replace('BYTE m_ParticleHead [ 0x30 ]', 'PSParticle m_ParticleHead')
    return spelling


def ordered_peers(s, d, peers):
    return sorted(peers, key=lambda p: (
        not p.header, not equivalent(d, p), not any(s.includes(d.file, p.file)),
        Path(p.file).parent != Path(d.file).parent, p.file, p.line))


def survey(s):
    out = csv.writer(sys.stdout, delimiter='\t', lineterminator='\n')
    out.writerow('suite name kind unit line owner equal includes_owner local_cost owner_cost include_cost'.split())
    for d, peers in s.sites():
        owners = ordered_peers(s, d, peers)
        for p in dict.fromkeys(owners):
            seen = s.includes(d.file, p.file)
            extra = ''
            if p.header and s.resolve(d.file, p.file):
                charges = dict(s.header_costs(d.file, p.file))
                extra = len({name for name, _ in charges.values()}) + sum(cost for _, cost in charges.values())
            out.writerow((d.file.split('/')[1], d.name, d.kind, d.file, d.line, p.file, int(d.form == p.form),
                          'yes' if seen and all(seen) else 'some' if any(seen) else 'no', d.cost, p.cost, extra))


def self_check():
    ds = list(declarations('test.cpp', """
#include "test.h"
#define F(x) ((x) + 1) /* comment */
typedef struct Tag { char x; } Alias;
enum Flags { A, B = 2 };
extern D *p, *q;
extern "C" { void f(int n, const Tag *, void (*cb)(int), Tag); }
inline void g(int x) { if (x) { int local; } }
static void normal() { extern int inner; }
void f(int, const Tag *tag, void (*)(int), Tag);
"""))
    assert [(d.name, d.kind, d.cost) for d in ds] == [
        ('F', 'macro', 0), ('Tag', 'record', 7), ('Alias', 'typedef', 1),
        ('Flags', 'enum', 3), ('p', 'extern', 1), ('q', 'extern', 1),
        ('f', 'prototype', 3), ('g', 'inline', 5), ('normal', 'function', 4), ('f', 'prototype', 2)]
    assert not equivalent(ds[6], ds[-1])
    assert ds[6].signature[1:] == ds[-1].signature[1:]
    assert list(declarations('a.cpp', '#define F(x) ((x)+1)'))[0].form == ds[0].form
    assert macro_int((False, '(', '1', '<<', '2', ')')) == macro_int((False, '4')) == 4
    assert macro_int((False, '(', '1UL', '<<', '2', ')')) is None
    inline, = declarations('a.cpp', 'template<class T> inline void A<T>::Init(T *p) {}')
    assert (inline.name, inline.kind, inline.cost) == ('A::Init', 'inline', 5)
    raw = '#include "types.h"\r\nextern int x; // Native counter.\r\n'
    d, = declarations('a.cpp', raw)
    p = Piece(d.file, (d,), 'counters.h', True, (('counters.h', ('counters.h', 1)),))
    assert delta([p]) == 1
    assert edit_source(raw, [p]) == b'#include "types.h"\r\n#include "counters.h"\r\n// Native counter.\r\n'
    print('self-check OK')


@dataclass(frozen=True)
class Piece:
    unit: str
    declarations: tuple
    owner: str
    add: bool
    charges: tuple

    @property
    def cost(self):
        return sum(d.cost for d in self.declarations)


def local_switch(s, d, owner):
    undef = r'(?m)^\s*#\s*undef\s+' + re.escape(d.name) + r'\b'
    return d.kind == 'macro' and (d.name in s.switches or any(re.search(undef, s.raw[f]) for f in (d.file, owner)))


def candidates(s):
    spans = defaultdict(list)
    for ds in s.by_file.values():
        for d in ds:
            spans[d.file, d.start, d.end].append(d)
    replacements = defaultdict(dict)
    for d, peers in s.sites():
        for p in ordered_peers(s, d, peers):
            if not p.header or not equivalent(d, p) or not s.resolve(d.file, p.file):
                continue
            grouped = tuple(spans[d.file, d.start, d.end])
            if not all(any(q.file == p.file and equivalent(g, q) for q in s.by_name[g.name]) for g in grouped):
                continue
            if 'static' in d.form[:3] and d.kind == 'prototype' and 'static' not in p.form[:3]:
                continue
            if local_switch(s, d, p.file):
                continue
            fragment = s.raw[d.file][d.start:d.end]
            if d.kind != 'macro' and any(m[0].lstrip().startswith('#') for m in tokens(fragment)):
                continue
            seen = s.includes(d.file, p.file)
            charges = s.header_costs(d.file, p.file) if not all(seen) else ()
            piece = Piece(d.file, grouped, p.file, not all(seen), charges)
            replacements[d.file][d.start, p.file] = piece
    return {f: list(p.values()) for f, p in replacements.items()}


def line_end(raw, offset):
    i = raw.find('\n', offset)
    return len(raw) if i < 0 else i + 1


def edit_source(raw, pieces, include_only=()):
    edits = []
    needed = [(p.owner, p.declarations[0].start) for p in pieces if p.add] + list(include_only)
    headers = sorted({Path(f).name for f, _ in needed}, key=str.lower)
    seen = set()
    for piece in pieces:
        d = piece.declarations[0]
        if d.start in seen:
            return None
        seen.add(d.start)
        lo, hi = raw.rfind('\n', 0, d.start) + 1, line_end(raw, d.end)
        before, after = raw[lo:d.start], raw[d.end:hi].strip()
        standalone = not before.strip() and (not after or after.startswith('//'))
        start, end = (lo, hi) if standalone else (d.start, d.end)
        fragment = raw[d.start:d.end]
        if d.kind == 'macro':
            fragment = fragment.lstrip()[1:]
        comments = [m[0] for m in LEX.finditer(fragment) if m[0].startswith(('//', '/*'))]
        if standalone and after:
            comments.append(after)
        nl = '\r\n' if '\r\n' in raw else '\n'
        indent = before if standalone else ''
        preserved = ''.join(indent + comment + nl for comment in comments)
        edits.append((start, end, preserved))
    if headers:
        conditional, insert = 0, None
        limit = min(start for _, start in needed)
        for m in tokens(raw[:limit]):
            directive = GUARD.match(m[0])
            if directive:
                op = directive[1]
                conditional += 1 if op.startswith('if') else -1 if op == 'endif' else 0
            elif INCLUDE.match(m[0]) and not conditional:
                insert = line_end(raw, m.end())
        if insert is None:
            insert = next((raw.rfind('\n', 0, m.start()) + 1 for m in tokens(raw) if INCLUDE.match(m[0])), 0)
        nl = '\r\n' if '\r\n' in raw else '\n'
        edits.append((insert, insert, ''.join(f'#include "{h}"{nl}' for h in headers)))
    for start, end, new in sorted(edits, reverse=True):
        raw = raw[:start] + new + raw[end:]
    return raw.encode('latin-1')


def delta(pieces):
    files = dict(charge for p in pieces for charge in p.charges)
    return sum(cost for _, cost in files.values()) + len({name for name, _ in files.values()}) - sum(p.cost for p in pieces)


class Trial:
    def __init__(self, survey, stack, workers, seconds):
        self.s = survey
        self.end = time.monotonic() + seconds
        self.db = stack.enter_context(sqlite3.connect(TRIAL / 'localdecl.sqlite3'))
        self.db.execute('create table if not exists trials (key text primary key, verdict text)')
        self.db.execute('create table if not exists applied (key text primary key, mode text)')
        self.db.execute('create table if not exists owners (suite text, name text, kind text, owner text, '
                        'primary key (suite, name, kind, owner))')
        self.db.execute('create table if not exists settings (key text primary key, value text)')
        self.cache = {k: json.loads(v) for k, v in self.db.execute('select * from trials')}
        self.names = self.baseline_names()
        if not self.db.execute("select 1 from settings where key = 'baseline_names'").fetchone():
            renamed = R.renamer(self.names)
            affected = {(mod, src) for result in self.cache.values() for mod, src, fn, status in result['lost']
                        if status == 'gone' and fn != renamed(fn)}
            stale = [key for key, result in self.cache.items()
                     if any(status == 'gone' or (mod, src) in affected or fn != renamed(fn)
                            for mod, src, fn, status in result['lost'])]
            self.db.executemany('delete from trials where key = ?', ((key,) for key in stale))
            for key in stale:
                del self.cache[key]
            self.db.execute("insert into settings values ('baseline_names', '1')")
            self.db.commit()
        self.acc = R.accepted()
        self.base = R.BaseTree()
        self.base()
        self.base_cache = R.base_cache()
        self.base_keys = R.base_keys()
        self.context = hashlib.sha256(R.git('rev-parse', 'base').encode())
        for folder in ('recon/manifests', 'recon/state'):
            for p in sorted((W / folder).iterdir()):
                if p.is_file():
                    self.context.update(p.read_bytes())
        self.trees = []
        self.free = SimpleQueue()
        for i in range(workers):
            root = Path(stack.enter_context(tempfile.TemporaryDirectory(prefix='localdecl_', dir=TRIAL)))
            self.trees.append(root)
            self.free.put(root)
        self.words = {root: {} for root in self.trees}
        # Copy project support files once per worker. Only edited paths differ in trials.
        self.pool = stack.enter_context(ThreadPoolExecutor(workers))
        list(self.pool.map(lambda root: shutil.copytree(W / 'src', root / 'src'), self.trees))

    def baseline_names(self):
        # HEAD predates this tool's declaration edits. Its earlier restoration
        # may already have renamed a function recorded under a base symbol.
        revision = R.git('rev-parse', 'base', 'HEAD')
        saved = self.db.execute("select value from settings where key = 'head_renames'").fetchone()
        if saved:
            old, names = json.loads(saved[0])
            if old == revision:
                return names
        files = R.git('diff', '--name-only', 'base', 'HEAD', '--', 'src').splitlines()
        names = R.renames_of([(R.base_text(f), R.base_text(f, 'HEAD')) for f in files])
        self.db.execute("insert or replace into settings values ('head_renames', ?)",
                        (json.dumps([revision, names]),))
        return names

    @lru_cache(maxsize=None)
    def baseline(self, key):
        job = self.jobs[key]
        return R.functions(R.base_object(job, self.base_cache, self.base)) if key in self.base_keys else {}

    @lru_cache(maxsize=None)
    def file_bytes(self, key):
        file = self.s.paths.get(key, key)
        if file in self.s.raw:
            return self.s.raw[file].encode('latin-1')
        path = W / file
        return path.read_bytes() if path.is_file() else None

    @lru_cache(maxsize=None)
    def context_key(self, source, owners):
        deps = set()
        for j in self.s.unit_jobs[source]:
            deps.update(self.s.reach[R.job_key(j)])
        for owner in owners:
            deps.update(f.lower() for f, _ in self.s.header_costs(source, owner))
        digest = self.context.copy()
        for f in sorted(deps):
            raw = self.file_bytes(f)
            if raw is not None:
                digest.update(f.encode() + b'\0' + raw + b'\0')
        return digest.digest()

    def request(self, source, pieces):
        body = edit_source(self.s.raw[source], pieces)
        if body is None:
            return None
        owners = tuple(sorted({p.owner for p in pieces if p.add}))
        return self.request_files({source: body}, self.s.affected[source.lower()], self.context_key(source, owners))

    def request_files(self, files, jobs, context=None):
        if not jobs:
            return None
        digest = hashlib.sha256(context or self.context.digest())
        for f, raw in sorted(files.items()):
            digest.update(f.encode() + b'\0' + raw + b'\0')
        if context is None:
            deps = set().union(*(self.s.reach[R.job_key(j)] for j in jobs))
            for f in sorted(deps - {f.lower() for f in files}):
                raw = self.file_bytes(f)
                if raw is not None:
                    digest.update(f.encode() + b'\0' + raw + b'\0')
        return digest.hexdigest(), files, jobs

    def measure(self, requests):
        self.jobs = {R.job_key(j): j for j in self.s.jobs}
        todo = {r[0]: r for r in requests if r and r[0] not in self.cache}
        width = len(self.trees)
        items = iter(todo.values())
        pending = set()
        while True:
            while len(pending) < width and time.monotonic() < self.end:
                request = next(items, None)
                if request is None:
                    break
                pending.add(self.pool.submit(self.one, request))
            if not pending:
                break
            done, pending = wait(pending, return_when=FIRST_COMPLETED)
            for future in done:
                key, verdict = future.result()
                self.cache[key] = verdict
                self.db.execute('insert into trials values (?, ?)', (key, json.dumps(verdict)))
            self.db.commit()
        return todo.keys() <= self.cache.keys()

    def one(self, request):
        key, files, jobs = request
        root = self.free.get()
        words = self.words[root]
        lost, failed = [], []
        try:
            for file, body in files.items():
                target = root / file
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(body)
                words.pop(file.lower(), None)
            for job in jobs:
                obj_name = R.suites.object_name(job[2])
                obj, err = R.compile_job(job, root, root / 'objects' / obj_name)
                if obj is None:
                    failed.append([R.job_key(job), err])
                    if len(files) > 1:
                        break
                    continue
                base, new = self.baseline(R.job_key(job)), R.functions(obj)
                have = {*new, *(n for _, relocs in new.values() for _, _, n in relocs if isinstance(n, str))}
                rename = R.unit_renamer(self.names, job, root, have, cache=words)
                previous = {rename(fn): fn for fn in base}
                old = {fn: (base[original][0], [(o, t, rename(n) if isinstance(n, str) else n)
                                               for o, t, n in base[original][1]])
                       for fn, original in previous.items()}
                diff = {k for k in old.keys() | new.keys() if old.get(k) != new.get(k)}
                diff.update(k.replace('.@', '@') for k in list(diff) if '.@' in k and k.replace('.@', '@') in new)
                checked = [k for k in sorted(diff) if R.is_accepted(self.acc, job[3], obj_name, previous.get(k, k))]
                if checked:
                    now = R.judge(job, obj, rename, self.acc, checked)
                    lost.extend([job[3], job[2]['source'], fn, now.get(fn, {}).get('status', 'gone')]
                                for fn in checked if fn not in new or now.get(fn, {}).get('status') not in R.STRICT)
                    if lost and len(files) > 1:
                        break
        finally:
            for file in files:
                words.pop(file.lower(), None)
                if (W / file).exists():
                    shutil.copyfile(W / file, root / file)
                else:
                    (root / file).unlink(missing_ok=True)
            self.free.put(root)
        return key, {'lost': lost, 'failed': failed}

    def neutral(self, request):
        result = self.cache.get(request[0]) if request else None
        return result is not None and not result['lost'] and not result['failed']

    def record(self, decl, owner, mode):
        key = f'{decl.file}:{decl.line}:{decl.name}'
        self.db.execute('insert or replace into applied values (?, ?)', (key, mode))
        self.db.execute('insert or ignore into owners values (?, ?, ?, ?)',
                        (decl.file.split('/')[1], decl.name, decl.kind, owner))


def search_units(t, choices, apply):
    """Measure singles, grow neutral sets, then test bounded counter-cancelling subsets."""
    best = {unit: () for unit in choices}
    singles = {p: t.request(unit, [p]) for unit, ps in choices.items() for p in ps}
    pending = sum(r is not None and r[0] not in t.cache for r in singles.values())
    print(f'{len(choices)} units, {len(singles)} single replacements, {pending} awaiting measurement', flush=True)
    complete = t.measure(singles.values())
    if not complete:
        return False

    def evaluate(options):
        tasks = []
        for unit, sets in options.items():
            for ps in dict.fromkeys(sets):
                if len(ps) > len(best[unit]):
                    tasks.append((unit, ps, t.request(unit, ps)))
        done = t.measure(r for _, _, r in tasks)
        for unit, ps, request in tasks:
            if len(ps) > len(best[unit]) and t.neutral(request):
                best[unit] = ps
        return done

    all_sets = {}
    for unit, ps in choices.items():
        by_span = {}
        for p in ps:
            if t.neutral(singles[p]):
                by_span.setdefault(p.declarations[0].start, p)
        neutral = tuple(by_span.values())
        if neutral:
            best[unit] = neutral[:1]
        unique = tuple({p.declarations[0].start: p for p in reversed(ps)}.values())[::-1]
        owners = {p.owner for p in ps if p.add}
        all_sets[unit] = [neutral, unique, *[tuple(p for p in ps if p.owner == h) for h in sorted(owners)]]
    if not evaluate(all_sets):
        return False

    def additions(widths, bound):
        options = defaultdict(list)
        for unit, ps in choices.items():
            used = {p.declarations[0].start for p in best[unit]}
            rest = [p for p in ps if p.declarations[0].start not in used]
            old = delta(best[unit])
            for width in widths:
                sets = (best[unit] + combo for combo in combinations(rest, width)
                        if len({p.declarations[0].start for p in combo}) == width)
                if width > 1:
                    sets = (items for items in sets if delta(items) in (0, old))
                options[unit].extend(islice(sets, bound))
        return evaluate(options)

    for _ in range(3):
        before = sum(map(len, best.values()))
        if not additions([1], 96):
            return False
        if before == sum(map(len, best.values())):
            break
    if not additions([2, 3], 96):
        return False
    if not additions([1], 96):
        return False
    passing = {unit: ps for unit, ps in best.items() if ps}
    if passing:
        files = {f: edit_source(t.s.raw[f], ps) for f, ps in passing.items()}
        # Check the final set jointly, including sources reached by inclusion in other TUs.
        reused = {f for f in files if any(f != j[2]['source'] and f.lower() in t.s.reach[R.job_key(j)]
                                          for j in t.s.jobs)}
        if reused:
            jobs = [j for j in t.s.jobs if any(f.lower() in t.s.reach[R.job_key(j)] for f in files)]
            joint = t.request_files(files, jobs)
            if not t.measure([joint]):
                return False
            if not t.neutral(joint):
                print('Joint trial failed for included source files. Keeping independent winners.')
                passing = {f: ps for f, ps in passing.items() if f not in reused}
        for unit, ps in passing.items():
            count = sum(len(p.declarations) for p in ps)
            alone = sum(len(p.declarations) for p in ps if t.neutral(singles[p]))
            print(f'{unit}: {count} replacements ({alone} neutral alone, {count - alone} in combination)')
            if apply:
                (W / unit).write_bytes(files[unit])
                for p in ps:
                    for d in p.declarations:
                        t.record(d, p.owner, 'alone' if t.neutral(singles[p]) else 'combination')
        t.db.commit()
    print(f'{len(passing)} units with neutral replacements; {len(t.cache)} cached trials')
    return True


def object_type(d):
    """Compare the type of one name even when an extern declares several names."""
    parts = list(groups(list(d.form[:-1])))
    if parts[0][0] == 'extern':
        parts[0].pop(0)
    first = parts[0]
    stop = min((first.index(k) for k in ('[', '=') if k in first), default=len(first))
    prefix = first[:stop - 1]
    while prefix and prefix[-1] in ('*', '&'):
        prefix.pop()
    for i, part in enumerate(parts):
        if '=' in part:
            part = part[:part.index('=')]
        if d.name in part:
            j = part.index(d.name)
            return canonical((prefix if i else []) + part[:j] + part[j + 1:])
    return ()


def existing_owner(s, definition):
    p = Path(definition.file)
    exact = [f for f in s.by_file if Path(f).stem.lower() == p.stem.lower()
             and Path(f).suffix.lower() in HEADERS and f.split('/')[1] == definition.file.split('/')[1]]
    if exact:
        return min(exact, key=lambda f: (Path(f).parent != p.parent, f))
    structural_owners = {
        'SMoveAbstract.cpp': 'src/engine/physics/smoveabstract_lt1.h',
        'drawobjects.cpp': 'src/renderer/common/r_object_queues.h',
    }
    if p.name == 'common_draw.cpp' and ('LitPoly' in definition.name or 'LightLink' in definition.name):
        return 'src/renderer/common/r_lit_polys.h'
    if p.name == 'd3d_renderer_tables.cpp' and definition.name.startswith('g_CV_'):
        return 'src/renderer/common/r_console_vars.h'
    if p.name in structural_owners:
        return structural_owners[p.name]
    for f in s.by_file:
        if Path(f).parent == p.parent and Path(f).suffix.lower() in HEADERS:
            if re.search(r'declarations for ' + re.escape(p.name) + r'\b', s.raw[f][:1000], re.I):
                return f
    return None


def relocations(s):
    """Collect declarations with a unique external definition and an appropriate owner."""
    possible = defaultdict(list)
    for d, peers in s.sites():
        if d.kind not in ('prototype', 'extern') or d.conditional or 'static' in d.form[:3]:
            continue
        if any(p.header and (equivalent(d, p) or p.kind == d.kind) for p in peers):
            continue
        if d.kind == 'prototype':
            defs = [p for p in peers if p.kind == 'function' and d.signature == p.signature and '=' not in d.form]
        else:
            defs = [p for p in peers if p.kind == 'global' and object_type(d) == object_type(p)]
        if len(defs) == 1:
            possible[defs[0]].append(d)

    owners = defaultdict(list)
    for definition, ds in possible.items():
        owner = existing_owner(s, definition)
        if owner is None:
            if len({d.file for d in ds}) < 3:
                continue
            owner = Path(definition.file).with_suffix('.h').as_posix()
        if s.resolve(definition.file, owner):
            ds = [d for d in ds if s.resolve(d.file, owner)]
            if ds and (owner in s.raw or len({d.file for d in ds}) >= 3):
                owners[owner].append((definition, ds))
    return owners


def relocation_files(s, owner, entries):
    entries = sorted(entries, key=lambda entry: (entry[0].file, entry[0].start))
    names = {defn.name for defn, _ in entries}
    definitions = {defn.file: defn for defn, _ in entries}
    spans = defaultdict(set)
    for f in {d.file for _, ds in entries for d in ds}:
        for d in s.by_file[f]:
            spans[f, d.start].add(d.name)
    units, lines, covered = defaultdict(dict), [], set()
    for _, ds in entries:
        for d in ds:
            span = spans[d.file, d.start]
            if span <= names:
                units[d.file][d.start] = d
                if not span & covered:
                    fragment = s.raw[d.file][d.start:d.end]
                    lines.append(fragment.strip())
                    covered.update(span)
    if names != covered or (owner not in s.raw and len(units) < 3):
        return None
    files = {}
    for f in units.keys() | definitions.keys():
        ps = [Piece(f, (d,), owner, not all(s.includes(f, owner)), ()) for d in units.get(f, {}).values()]
        include_only = [(owner, definitions[f].start)] if f in definitions and not all(s.includes(f, owner)) else []
        files[f] = edit_source(s.raw[f], ps, include_only)
    if owner in s.raw:
        header = s.raw[owner]
    else:
        guard = re.sub(r'\W', '_', owner.upper())
        hints = {
            'model_construct.h': 'typedef struct Model_t Model;\nclass DStream;\n',
        }
        dependencies = hints.get(Path(owner).name, '')
        header = (f'// OURS: shared declarations for {Path(next(iter(definitions))).name}.\n'
                  f'#ifndef {guard}\n#define {guard}\n\n{dependencies}\n#endif\n')
    nl = '\r\n' if '\r\n' in header else '\n'
    end = header.rfind('#endif')
    end = header.rfind('\n', 0, end) + 1 if end >= 0 else len(header)
    declarations = nl.join(line for fragment in lines for line in fragment.splitlines())
    files[owner] = (header[:end] + declarations + nl + nl + header[end:]).encode('latin-1')
    return files, {f: tuple(ds.values()) for f, ds in units.items()}


def search_relocations(t, apply):
    s = t.s
    pool, outcomes = [], defaultdict(list)
    owners = relocations(s)
    passing = defaultdict(list)
    log = TRIAL / 'localdecl-relocations.json'
    blockers = Counter()
    if log.is_file():
        for *_, measured in json.loads(log.read_text(encoding='utf-8')):
            for owner, result in measured:
                for mod, source, _, _ in result['lost']:
                    blockers[owner, mod, source] += 1
                for key, _ in result['failed']:
                    _, source, mod, *_ = key.split('|')
                    blockers[owner, mod, source] += 1

    def evaluate(variants):
        tasks = []
        for owner, entries in variants:
            proposed = relocation_files(s, owner, entries)
            if proposed is None:
                continue
            files, removed = proposed
            paths = {f.lower() for f in files}
            jobs = [j for j in s.jobs if paths & s.reach[R.job_key(j)]]
            jobs.sort(key=lambda j: (-blockers[owner, j[3], j[2]['source']], j[2]['source'] not in files))
            req = t.request_files(files, jobs)
            if req:
                tasks.append((owner, entries, removed, req))
        pending = {req[0] for _, _, _, req in tasks if req[0] not in t.cache}
        if pending:
            print(f'{len(pending)} uncached header variants', flush=True)
        done = t.measure(req for _, _, _, req in tasks)
        for owner, entries, removed, req in tasks:
            if req[0] in t.cache:
                for f, ds in removed.items():
                    for d in ds:
                        outcomes[f, d.line, d.name].append((owner, t.cache[req[0]]))
            if t.neutral(req):
                passing[owner].append(entries)
                pool.append((owner, removed, req))
        log.write_text(json.dumps(
            [[f, line, n, rs] for (f, line, n), rs in outcomes.items()]), encoding='utf-8')
        return done

    full = sorted(owners.items())
    print(f'{len(full)} owner headers to measure', flush=True)
    if not evaluate(full):
        return False
    # A passing full bundle already proves every move for that header together.
    singles = [(owner, [entry]) for owner, entries in full if len(entries) > 1 and not passing.get(owner)
               for entry in entries]
    if not evaluate(singles):
        return False
    merged = [(owner, [entry for entry in owners[owner] if any(entry in v for v in accepted)])
              for owner, accepted in passing.items()]
    if not evaluate(merged):
        return False
    for _ in range(2):
        add = []
        for owner, accepted in passing.items():
            best = max(accepted, key=len)
            add.extend((owner, best + [entry]) for entry in owners[owner] if entry not in best)
        if not evaluate(add):
            return False
    used, winners = set(), []
    def weight(item):
        return sum(len(ds) for ds in item[1].values())
    for owner, removed, req in sorted(pool, key=weight, reverse=True):
        if not t.neutral(req) or used.intersection(req[1]):
            continue
        winners.append((owner, removed, req))
        used.update(req[1])
    if len(winners) > 1:
        files = {f: raw for _, _, req in winners for f, raw in req[1].items()}
        jobs = [j for j in s.jobs if s.reach[R.job_key(j)].intersection(f.lower() for f in files)]
        joint = t.request_files(files, jobs)
        if not t.measure([joint]):
            return False
        if not t.neutral(joint):
            selected, seen = [], set()
            for item in winners:
                touches = {R.job_key(j) for j in item[2][2]}
                if not seen.intersection(touches):
                    selected.append(item)
                    seen.update(touches)
            winners = selected
    for owner, removed, req in winners:
        print(f'{owner}: {sum(map(len, removed.values()))} declarations moved')
        if apply:
            for f, body in req[1].items():
                (W / f).write_bytes(body)
            for f, ds in removed.items():
                for d in ds:
                    t.record(d, owner, 'moved')
    t.db.commit()
    return True


def write_rows(path, columns, rows):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('w', encoding='utf-8', newline='') as stream:
        stream.write('\t'.join(columns.split()) + '\n')
        for row in rows:
            stream.write('\t'.join(re.sub(r'[\t\r\n]+', ' ', str(value)) for value in row) + '\n')


def describe_difference(local, shared):
    a, b = local.form, shared.form
    i = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
    left = ' '.join(map(str, a[max(0, i - 2):i + 9]))
    right = ' '.join(map(str, b[max(0, i - 2):i + 9]))
    return f'local line {local.line} {local.kind} [{left}] | {shared.file}:{shared.line} {shared.kind} [{right}]'


def update_tables(t, choices):
    s = t.s
    results = defaultdict(list)
    for f, pieces in choices.items():
        for p in pieces:
            request = t.request(f, [p])
            if request and request[0] in t.cache:
                for d in p.declarations:
                    results[f, d.line, d.name].append((p.owner, t.cache[request[0]]))
    relocation_log = TRIAL / 'localdecl-relocations.json'
    if relocation_log.is_file():
        for *site, measured in json.loads(relocation_log.read_text(encoding='utf-8')):
            results[tuple(site)].extend(measured)

    pending = {(f, d.line, d.name) for f, pieces in choices.items() for p in pieces for d in p.declarations
               if not results[f, d.line, d.name]}
    if pending:
        print(f'{len(pending)} declarations still require measurements in the current tree')
        return False

    rows = []
    for d, peers in s.sites():
        suite = d.file.split('/')[1]
        measured = results[d.file, d.line, d.name] or results[d.file, d.name]
        losses = [(owner, r['lost']) for owner, r in measured if r['lost'] and not r['failed']]
        failures = [(owner, r['failed']) for owner, r in measured if r['failed']]
        neutral = [owner for owner, r in measured if not r['failed'] and not r['lost']]
        header_peers = [p for p in peers if p.header]
        if neutral:
            reason, count, evidence = 'incompatible with selected set', 0, Path(neutral[0]).name
        elif losses:
            owner, lost = min(losses, key=lambda x: (len(x[1]), x[0]))
            reason, count = 'changes code', len(lost)
            evidence = Path(owner).name + ' | ' + ' | '.join(f'{mod} {fn} ({status})'
                                                            for mod, _, fn, status in lost[:4])
        elif failures:
            owner, failed = min(failures, key=lambda x: (len(x[1]), x[0]))
            unit, err = failed[0]
            errors = re.findall(r'(?im)\b(?:fatal )?error(?: [A-Z]\d+)?:.*$', err)
            evidence = ' | '.join((Path(owner).name, unit.split('|')[2],
                                   (errors[0] if errors else ' '.join(err.split()))[:240]))
            reason, count = 'does not compile', 0
        elif not s.unit_jobs[d.file]:
            reason, count, evidence = 'no build configuration', 0, 'No accepted compiler profile for this unit'
        elif any(equivalent(d, p) for p in header_peers):
            reached = [p for p in header_peers if equivalent(d, p)]
            if all(local_switch(s, d, p.file) for p in reached):
                why = 'file-specific preprocessor switch'
            elif d.kind != 'macro' and any(part.lstrip().startswith('#') for part in d.form):
                why = 'declaration contains preprocessor directives'
            elif any(s.resolve(d.file, p.file) for p in reached):
                why = 'declaration group needs other names'
            else:
                why = 'owner is outside include paths'
            reason, count, evidence = why, 0, ', '.join(dict.fromkeys(p.file for p in reached))
        elif header_peers:
            peer = min(header_peers, key=lambda p: (d.kind != p.kind, not any(s.includes(d.file, p.file)),
                                                   p.file.split('/')[1] != suite, p.file, p.line))
            reason, count, evidence = 'different declaration', 0, describe_difference(d, peer)
        else:
            definitions = [p for p in peers if p.kind in ('function', 'global')]
            reason = 'no eligible defining header' if definitions else 'no shared owner'
            count, evidence = 0, ', '.join(dict.fromkeys(p.file for p in (definitions or peers)))
        rows.append((suite, d.name, d.file, reason, count, f'line {d.line} | {evidence}'))
    write_rows(TABLES / 'local_declarations.tsv', 'suite name unit why_local strict_rows_lost first_rows',
               sorted(rows, key=lambda row: row[:3]))

    # Keep the existing history under the spellings already restored in the
    # owner headers. The signatures survived these changes unchanged.
    renamed = {
        ('d3d_ApplyGouraudPolyLights', 'src/renderer/d3d/d3d_gouraud_light_api.h'): 'r_LightVerts',
        ('d3d_GetPolyVertices', 'src/renderer/d3d/d3d_poly_vertices.h'): 'r_GetPolyVertices',
        ('r_TransformFlatClipVertex', 'src/renderer/common/r_clip_transform.h'): 'r_TransformPoint',
    }
    redirected = {
        ('FastNode_t', 'src/engine/world/world_fast_node.h'): 'src/engine/world/world_node.h',
        ('DObject', 'src/renderer/common/r_dynamic_light.h'): 'src/engine/objects/dobject_lt1.h',
    }
    known = {}
    for r in read_rows(TABLES / 'owners.tsv'):
        name, owner = r['name'], r['owner']
        r['name'] = renamed.get((name, owner), name)
        r['owner'] = redirected.get((name, owner), owner)
        known[r['suite'], r['name'], r['kind']] = r
    for suite, name, kind, owner in t.db.execute('select * from owners'):
        owned = [p.kind for p in s.by_name[name] if p.file == owner]
        kind = 'record' if kind == 'forward' and 'record' in owned else kind
        key = suite, name, kind
        if key in known:
            r = known[key]
            r['owner'] = ', '.join(sorted(set(r['owner'].split(', ')) | {owner}))
        else:
            known[key] = {'owner': owner, 'sites_before': ''}
    ownership = []
    for (suite, name, kind), r in sorted(known.items()):
        symbol = name.split('::')[-1]
        good = [f for f in r['owner'].split(', ') if re.search(r'\b' + re.escape(symbol) + r'\b', s.raw.get(f, ''))]
        if not good:
            good = sorted({d.file for d in s.by_name[name] if d.header and d.file.split('/')[1] == suite})
        if good:
            kinds = {'function', 'inline', 'prototype'} if kind == 'member' else {kind}
            count = sum((d.file.split('/')[1] == suite or d.file in good) and d.kind in kinds
                        for d in s.by_name[name])
            after = count if count else r.get('sites_after', len(good))
            before = r['sites_before'] or count + t.db.execute(
                'select count(*) from applied where key like ?', (f'src/{suite}/%:{name}',)).fetchone()[0]
            ownership.append((suite, name, kind, ', '.join(good), before, after))
    write_rows(TABLES / 'owners.tsv', 'suite name kind owner sites_before sites_after', ownership)

    new_headers = [f for f in R.changed_files('HEAD') if Path(f).suffix.lower() in HEADERS
                   and R.base_text(f, 'HEAD') is None]
    if new_headers:
        rel = 'recon/knowledge/licensing/source_origins.tsv'
        original = (Path(json.loads(R.CONF.read_text())['main']) / rel).read_text(encoding='utf-8')
        path = W / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        entries = original.splitlines()
        body = next(i for i, line in enumerate(entries) if line.startswith('file\t')) + 1
        entries[body:] = sorted(entries[body:] + [
            f'{f}\tproject\tGPL-2.0-or-later\t\t0\t0\t0'
            for f in new_headers if not any(row.startswith(f + '\t') for row in entries[body:])])
        path.write_text('\n'.join(entries) + '\n', encoding='utf-8')
    print(f'{len(rows)} remaining declarations: {dict(Counter(r[3] for r in rows))}')
    print('Applied:', dict(t.db.execute('select mode, count(*) from applied group by mode')))
    return True


def main():
    from contextlib import ExitStack

    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest='command', required=True)
    sub.add_parser('survey')
    sub.add_parser('self-check')
    sub.add_parser('tables')
    for cmd in ('try', 'relocate'):
        attempt = sub.add_parser(cmd)
        if cmd == 'try':
            attempt.add_argument('unit')
        attempt.add_argument('--jobs', type=int, choices=range(1, 7), default=6)
        attempt.add_argument('--seconds', type=int, choices=range(1, 56), default=48, metavar='1..55')
        attempt.add_argument('--apply', action='store_true')
    args = parser.parse_args()
    if args.command == 'self-check':
        self_check()
        return
    s = Survey()
    if args.command == 'survey':
        survey(s)
        return
    choices = candidates(s)
    if args.command == 'try' and args.unit.lower() != 'all':
        unit = args.unit.replace('\\', '/').lower()
        matches = [f for f in s.unit_jobs if unit in {f.lower(), Path(f).name.lower(), Path(f).stem.lower()}]
        if len(matches) != 1:
            parser.error(f'{args.unit}: expected one translation unit, found {len(matches)}')
        choices = {f: choices[f] for f in matches if f in choices}
    if args.command == 'tables':
        args.jobs, args.seconds = 1, 1
    os.environ['BLOOD2_COMPILE_SLOTS'] = str(args.jobs)
    R.scratch_environment()
    with ExitStack() as stack:
        trial = Trial(s, stack, args.jobs, args.seconds)
        if args.command == 'tables':
            return 0 if update_tables(trial, choices) else 1
        done = search_units(trial, choices, args.apply) if args.command == 'try' else search_relocations(trial, args.apply)
        if not done:
            print('Time limit reached. Measurements saved. Repeat the command to resume.')


if __name__ == '__main__':
    sys.exit(main())
