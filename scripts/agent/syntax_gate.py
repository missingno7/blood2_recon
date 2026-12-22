"""Source admissibility for evidence-sensitive VC5/ICL constructs.

This is a lexical gate. The historical compiler and the strict binary gate
still decide what a submission builds and proves.
"""
from collections import Counter, defaultdict
from dataclasses import dataclass, field, replace
from functools import lru_cache
import hashlib
import json
from pathlib import Path, PurePosixPath
import re


REGISTER = 'recon/syntax_evidence.json'
ASM = {'asm', '_asm', '__asm', '__asm__'}
ASM_DIRECTIVES = {';', '_emit', '__emit', 'db', 'dw', 'dd', 'df', 'dq', 'dt', 'incbin', 'align', 'even', 'org'}
PRAGMA_OPERATORS = {'__pragma', '_Pragma'}
SPECIAL = ASM | PRAGMA_OPERATORS | {'volatile', '__volatile', '__volatile__', '__declspec', '__attribute__'}
IMPORT_EXPORT = {('__declspec', '(', kind, ')') for kind in ('dllimport', 'dllexport')}
WORD = re.compile(r'[A-Za-z_$][\w$]*', re.ASCII)
TOKEN = re.compile(r'(?P<space>\s+)|(?P<comment>//[^\n]*|/\*.*?\*/)|'
                   r'''(?P<literal>L?(?:"(?:\\[^\n]|[^"\\\n])*"|'(?:\\[^\n]|[^'\\\n])*'))|'''
                   r'(?P<word>[A-Za-z_$][\w$]*)|(?:\d|\.\d)(?:[eEpP][+-]|[\w.])*|'
                   r'%:%:|%:|<%|%>|<:|:>|##|::|\+\+|--|->|&&|\|\||.', re.S | re.ASCII)
TRIGRAPHS = dict(zip("=/'()!<>-", "#\\^[]|{}~"))
DIGRAPHS = dict(zip(('%:%:', '%:', '<%', '%>', '<:', ':>'), ('##', '#', '{', '}', '[', ']')))
MACRO_LINE = re.compile(r'^[ \t]*(?:#|%:)[ \t]*define\b[^\n]*', re.M)
INCLUDE_LINE = re.compile(r'^[ \t]*(?:#|%:)[ \t]*include\b[ \t]*(?:"([^"\n]+)"|<([^>\n]+)>)', re.M)
MODE_LINE = re.compile(r'^[ \t]*(?:#|%:)[ \t]*pragma[ \t]+(?:pack|optimize)\b', re.M)
COMMENTS_OR_LITERALS = re.compile(r'''/\*.*?\*/|//[^\n]*|L?"(?:\\[^\n]|[^"\\\n])*"|L?'(?:\\[^\n]|[^'\\\n])*' ''',
                                 re.S | re.X)
DELIMITERS = {'(': ')', '[': ']', '{': '}'}
CONTROL = {'if', 'else', 'for', 'while', 'do', 'switch', 'catch', 'try', '__try', '__except', '__finally'}
TYPE = {'class', 'struct', 'union', 'enum', 'namespace'}


class Review(ValueError):
    """The lexical gate cannot establish admissibility."""


def sha(data):
    return hashlib.sha256(data).hexdigest()


def serial(value):
    return json.dumps(value, ensure_ascii=True, separators=(',', ':'), sort_keys=True)


def digest(value):
    return sha(serial(value).encode('ascii'))


def logical_source(text):
    text = re.sub(r"\?\?([=/'()!<>-])", lambda m: TRIGRAPHS[m[1]], text)
    return re.sub(r'\\\n', '', text.replace('\r\n', '\n').replace('\r', '\n'))


def without_comments(text):
    return COMMENTS_OR_LITERALS.sub(lambda m: ' ' if m[0].startswith('/') else m[0], logical_source(text))


def include_names(text):
    return [(('"', quoted) if quoted else ('<', angled)) for quoted, angled in INCLUDE_LINE.findall(without_comments(text))]


@dataclass(frozen=True)
class Token:
    value: str
    line: int
    start: int
    end: int


def lex(text):
    line, offset, previous, in_asm = 1, 0, '', False
    while offset < len(text):
        match = TOKEN.match(text, offset)
        offset = match.end()
        value = match[0]
        if match['comment'] and value.startswith('/*'):
            # VC5 replaces the whole comment with a space, including internal
            # newlines. A directive or assembler instruction can span it.
            continue
        if in_asm and value == ';':
            eol = text.find('\n', offset)
            offset = len(text) if eol < 0 else eol
            continue
        if not (match['space'] or match['comment']):
            if value in ('"', "'") or text.startswith('/*', match.start()) or value in ('\x00', '\x1a'):
                # DOS EOF is only tolerated as an actual end-of-file marker.
                if value != '\x1a' or text[match.end():].strip():
                    raise Review(f'line {line}: unterminated literal/comment or invalid source byte')
            else:
                value = DIGRAPHS.get(value, value)
                if previous in ASM and value == '{':
                    in_asm = True
                elif value == '}':
                    in_asm = False
                previous = value
                yield Token(value, line, match.start(), match.end())
        line += value.count('\n')


def values(tokens):
    return tuple(t.value for t in tokens)


def is_word(value):
    return WORD.fullmatch(value) is not None


def opaque_literals(words):
    return tuple('<literal>' if word.startswith(('"', "'", 'L"', "L'")) else word for word in words)


@dataclass(frozen=True)
class Directive:
    kind: str
    args: tuple
    branch: tuple
    line: int
    index: int


@dataclass(frozen=True)
class Macro:
    name: str
    head: tuple
    body: tuple


@dataclass(frozen=True)
class StatefulInclude:
    name: str


def macro(args):
    if not args or not is_word(args[0].value):
        raise Review('malformed #define')
    n = 1
    if len(args) > 1 and args[1].value == '(' and args[0].end == args[1].start:
        while n < len(args) and args[n].value != ')':
            n += 1
        if n == len(args):
            raise Review('unterminated #define parameter list')
        n += 1
    return Macro(args[0].value, values(args[:n]), args[n:])


def preprocess(text):
    """Collect directive ranges and preserve the identity of every conditional arm."""
    code, directives, branches, stack = [], [], [], []
    bindings = defaultdict(list)

    def condition(kind, args):
        spelling = values(args)
        pending = list(set(spelling) - {'defined'})
        seen = set()
        while pending:
            name = pending.pop()
            if name in bindings and name not in seen:
                seen.add(name)
                pending.extend(t for _, _, replacement in bindings[name] for t in replacement)
        return kind, spelling, tuple((name, tuple(bindings[name])) for name in sorted(seen))

    tokens = list(lex(logical_source(text)))
    i = 0
    while i < len(tokens):
        token = tokens[i]
        branch = tuple(tuple(frame) for frame in stack)
        if token.value != '#' or (i and tokens[i - 1].line == token.line):
            code.append(token)
            branches.append(branch)
            i += 1
            continue
        end = i + 1
        while end < len(tokens) and tokens[end].line == token.line:
            end += 1
        if end > i + 1:
            kind, args = tokens[i + 1].value, tuple(tokens[i + 2:end])
            directives.append(Directive(kind, args, branch, token.line, len(code)))
            if kind == 'define':
                m = macro(args)
                bindings[m.name].append((branch, m.head, values(m.body)))
            elif kind == 'undef' and len(args) == 1:
                bindings[args[0].value].append((branch, ('undef',), ()))
            elif kind in ('if', 'ifdef', 'ifndef'):
                stack.append([condition(kind, args)])
            elif kind in ('elif', 'else', 'endif'):
                if not stack or (kind != 'endif' and stack[-1][-1][0] == 'else'):
                    raise Review(f'line {token.line}: unmatched #{kind}')
                if kind == 'endif':
                    stack.pop()
                else:
                    stack[-1].append(condition(kind, args))
        i = end
    if stack:
        raise Review('unterminated preprocessor conditional')
    return code, branches, directives


class Groups:
    """Balanced lexical delimiters and the declaration at a brace boundary."""

    def __init__(self, tokens):
        self.tokens = tokens
        self.words = values(tokens)
        self.matches, self.parents = {}, []
        stack = []
        for i, word in enumerate(self.words):
            self.parents.append(stack[-1] if stack else -1)
            if word in DELIMITERS:
                stack.append(i)
            elif word in DELIMITERS.values():
                if not stack or DELIMITERS[self.words[stack[-1]]] != word:
                    raise Review(f'line {tokens[i].line}: ambiguous or unbalanced {word} scope')
                start = stack.pop()
                self.matches[start], self.matches[i] = i, start
        if stack:
            raise Review(f'line {tokens[stack[-1]].line}: unterminated {self.words[stack[-1]]} scope')
        self.heads = {}
        repeats = Counter()
        for i, word in enumerate(self.words):
            if word == '{':
                start = self.start(i)
                head = self.words[start:i]
                key = self.parents[i], head
                repeats[key] += 1
                self.heads[i] = start, head, repeats[key]

    def start(self, index):
        i = index - 1
        while i >= 0 and self.words[i] not in (';', '{', '}'):
            if self.words[i] in (')', ']'):
                i = self.matches[i]
            i -= 1
        return i + 1

    def flat(self, start, stop):
        i = start
        while i < stop:
            yield i
            i = self.matches[i] + 1 if self.words[i] in DELIMITERS else i + 1

    def symbol(self, start, stop, allow_object=False):
        words = self.words
        indices = list(self.flat(start, stop))
        flat = tuple(words[i] for i in indices)
        if not indices or flat[0] in CONTROL or flat[0] in ASM or flat[0] == 'extern' and len(flat) == 2:
            return None
        # A class return type is possible. Prefer an actual function declarator.
        function = None
        for pos, i in enumerate(indices):
            if words[i] in ('=', ':'):
                break
            if words[i] != '(' or pos == 0 or not is_word(words[i - 1]) or words[i - 1] in SPECIAL | {'throw'}:
                continue
            j = i - 1
            if j > start and words[j - 1] == '~':
                j -= 1
            while j >= start + 2 and words[j - 1] == '::' and is_word(words[j - 2]):
                j -= 2
            if j == start and not allow_object and words[j:i] == (words[i - 1],) and flat[-1] not in ('(', 'const'):
                continue
            function = 'function', ''.join(words[j:i])
        if function:
            return function
        first = 1 if flat[0] == 'typedef' and len(flat) > 1 else 0
        if flat[first] in TYPE:
            type_pos = first + (3 if flat[first + 1:first + 3] == ('__declspec', '(') else 1)
            if len(flat) > type_pos and is_word(flat[type_pos]):
                return 'type', flat[type_pos]
        if allow_object:
            decl = flat[:flat.index('=')] if '=' in flat else flat
            while decl[-1:] == ('[',):
                decl = decl[:-1]
            if decl and is_word(decl[-1]) and decl[-1] not in SPECIAL:
                return 'object', decl[-1]
        return None

    def enclosing(self, index):
        i = self.parents[index] if index < len(self.words) else -1
        # A directive between tokens at a closing brace is still inside it.
        chain = []
        while i >= 0:
            if self.words[i] == '{':
                start, head, repetition = self.heads[i]
                extent = head if repetition == 1 else (head, repetition)
                chain.append((self.symbol(start, i), extent))
            i = self.parents[i]
        return list(reversed(chain))

    def scope(self, index):
        chain = self.enclosing(index)
        owner = '::'.join(sym[1] for sym, _ in chain if sym) or '<file>'
        return owner, tuple(head for _, head in chain)

    def statement(self, index):
        i = index
        while self.parents[i] >= 0 and self.words[self.parents[i]] != '{':
            i = self.parents[i]
        start = self.start(i)
        stop = next((j for j in self.flat(start, len(self.words)) if self.words[j] in (';', '{', '}')), len(self.words))
        return start, stop

    def anchor(self, start, end):
        """Adjacent token spans identify a move within the same lexical owner."""
        left = self.start(start)
        previous = self.words[self.start(left - 1):left] if left > 0 and self.words[left - 1] == ';' else ()
        if previous:
            parent = self.parents[start] if start < len(self.words) else -1
            width = len(previous)
            repetition = sum(self.words[i:i + width] == previous for i in range(parent + 1, left - width + 1))
            previous = opaque_literals(previous)
            if repetition > 1:
                previous = previous, repetition
        stop = next((j for j in self.flat(end, len(self.words)) if self.words[j] in (';', '{', '}')), len(self.words))
        return previous, opaque_literals(self.words[left:start]), opaque_literals(self.words[end:stop])


@dataclass(frozen=True)
class Construct:
    kind: str
    owner: str
    construct: str
    range_sha256: str
    dependencies: frozenset = field(default_factory=frozenset, compare=False, repr=False)
    declaration_sha256: str = field(default='', compare=False, repr=False)
    macro_owner: str = field(default='', compare=False, repr=False)


def construct(kind, owner, spelling, scope, branch, span=()):
    def identifiers(node):
        for value in node:
            if isinstance(value, tuple):
                yield from identifiers(value)
            elif isinstance(value, str) and is_word(value):
                yield value

    content = (spelling, scope, branch, span)
    return Construct(kind, owner, serial(spelling), digest(content), frozenset(identifiers(content)), digest(span))


def paste_patterns(m):
    """Spelling patterns produced by token pastes, with variables for parameters."""
    body = values(m.body)
    params = set(m.head[2:-1])
    for i, token in enumerate(body):
        if token != '##' or (i >= 2 and body[i - 2] == '##'):
            continue
        lo, hi = i - 1, i + 2
        while hi < len(body) and body[hi] == '##':
            hi += 2
        if lo < 0 or hi > len(body):
            yield re.compile(r'.*')
            continue
        parts = body[lo:hi:2]
        pattern = ''.join(r'\w*' if v in params else re.escape(v) for v in parts)
        yield re.compile(pattern)


def macro_consumers(definitions):
    consumers = defaultdict(set)
    patterns = set()
    for m in definitions:
        patterns.update((m.name, pattern) for pattern in paste_patterns(m))
        for word in set(values(m.body)) - set(m.head[2:-1]):
            if is_word(word):
                consumers[word].add(m.name)
    return consumers, patterns


def propagate(names, consumers, patterns):
    affected = set(names)
    pending = list(affected)
    while pending:
        word = pending.pop()
        new = (consumers[word] | {name for name, pattern in patterns if pattern.fullmatch(word)}) - affected
        pending.extend(new)
        affected.update(new)
    return affected


def macro_definitions(data):
    # Most source/header files contain no macro or continuation. The prefilter
    # only skips files where a directive cannot exist.
    if not any(mark in data for mark in (b'#', b'%:', b'??', b'\\')):
        return
    text = without_comments(data.decode('latin-1'))
    for line in MACRO_LINE.finditer(text):
        try:
            yield macro(tuple(lex(line[0]))[2:])
        except Review:
            # Edited files are parsed by inspect(). Preserve visible aliases
            # from opaque definitions in dependencies as unresolved bindings.
            match = re.search(r'define[ \t]+([A-Za-z_$][\w$]*)', line[0], re.ASCII)
            if match:
                name = match[1]
                yield Macro(name, (name,), (Token('_Pragma', 0, 0, 0),))


@lru_cache(maxsize=8192)
def dependency_syntax(path, size, mtime_ns):
    data = path.read_bytes()
    definitions = tuple(macro_definitions(data))
    if b'pragma' not in data or not MODE_LINE.search(without_comments(data.decode('latin-1'))):
        return definitions
    try:
        code, branches, directives = preprocess(data.decode('latin-1'))
        modes = [d for d in directives if d.kind == 'pragma' and values(d.args)[:1] in (('pack',), ('optimize',))]
        states = scan_pragmas(Groups(code), branches, modes)
        if all(item.kind in ('pack-pair', 'optimize-island') or
               item.kind == 'optimize-unit' and json.loads(item.construct)[1] != 'end of file' for item in states):
            return definitions
    except Review:
        pass  # The observed pragma may affect its caller. Keep the include unresolved.
    return (*definitions, StatefulInclude(path.name.casefold()))


def source_syntax(paths):
    seen = set()
    for root in paths:
        root = Path(root)
        for path in root.rglob('*'):
            if path.suffix.lower() not in ('.h', '.hpp', '.hxx', '.inl', '.c', '.cpp', '.cxx', '.inc') or not path.is_file():
                continue
            path = path.resolve()
            if path not in seen:
                seen.add(path)
                stat = path.stat()
                yield from dependency_syntax(path, stat.st_size, stat.st_mtime_ns)


def scan_code(groups, branches, risky, origin=()):
    """Read lexical constructs, including constructs inside macro replacement lists."""
    words = groups.words
    out = []
    i = 0
    while i < len(words):
        word = words[i]
        if word not in SPECIAL | risky:
            i += 1
            continue
        branch = branches[i]
        owner, scope = groups.scope(i)
        scope = (origin, scope)
        end = i + 1
        span = ()
        if word in ASM:
            kind = 'asm'
            braced = words[end:end + 1] == ('{',)
            if not braced:
                kind = 'unresolved asm syntax'
                while end < len(words) and groups.tokens[end].line == groups.tokens[i].line and words[end] != '}':
                    end += 1
            else:
                end = groups.matches[end] + 1
                if end == i + 3 or not any(sym and sym[0] == 'function' for sym, _ in groups.enclosing(i)):
                    kind = 'unresolved or empty asm block'
                elif any(v.lower() in ASM_DIRECTIVES for v in words[i + 2:end - 1]):
                    kind = 'unsupported asm byte directive or separator'
            # Bind a block to its point in the enclosing statement list.
            span = groups.anchor(i, end)
            lines = []
            body = groups.tokens[i + 2:end - 1] if braced else groups.tokens[i + 1:end]
            for token in body:
                if not lines or token.line != lines[-1][0]:
                    lines.append((token.line, []))
                lines[-1][1].append(token.value)
            spelling = (word, tuple(tuple(line) for _, line in lines))
        elif word in PRAGMA_OPERATORS or word in risky:
            kind = 'unresolved macro expansion' if word in risky else 'unresolved pragma operator'
            if words[end:end + 1] == ('(',):
                end = groups.matches[end] + 1
            spelling = words[i:end]
            start, stop = groups.statement(i)
            span = words[start:stop]
        else:
            start, stop = groups.statement(i)
            stop = next((j for j in groups.flat(start, stop) if words[j] == '='), stop)
            sym = groups.symbol(start, stop, allow_object=True)
            if word in ('__declspec', '__attribute__') and words[end:end + 1] == ('(',):
                end = groups.matches[end] + 1
            kind = 'volatile' if word == 'volatile' else 'declspec' if word == '__declspec' else 'unsupported attribute'
            if sym and (sym[0] in ('function', 'type') or owner == '<file>'):
                owner = (owner + '::' if owner != '<file>' else '') + sym[1]
            if not sym or stop < end:
                kind = 'unresolved ' + kind + ' declaration'
            span = words[start:stop]
            spelling = (word, i - start, span) if word == 'volatile' else words[i:end]
        if origin and owner == '<file>':
            owner = 'macro ' + origin[0]
        if any(other != branch for other in branches[i:end]):
            raise Review(f'line {groups.tokens[i].line}: {word} crosses preprocessor branches')
        item = construct(kind, owner, spelling, scope, branch, span)
        out.append(replace(item, macro_owner=origin[0]) if origin else item)
        i = end
    return out


def pragma_shape(args):
    if not args or not is_word(args[0]):
        raise Review('malformed #pragma')
    if len(args) > 1 and args[1] == '(':
        # Strings are tokens here because they are part of the pragma's ABI.
        balance = 0
        for i, arg in enumerate(args[1:], 1):
            balance += (arg == '(') - (arg == ')')
            if balance == 0:
                if i != len(args) - 1:
                    raise Review('extra tokens after #pragma arguments')
                break
        else:
            raise Review('unterminated #pragma arguments')
    return args[0], args[2:-1] if len(args) > 2 and args[1] == '(' else ()


def pack_stack_key(inner, push):
    if inner[:1] != (('push' if push else 'pop'),):
        return None
    if len(inner) == 1:
        return ''
    if inner[1:2] != (',',):
        return None
    tail = inner[2:]
    if push and len(tail) == 1 and tail[0] in ('1', '2', '4', '8', '16'):
        return ''
    if push and len(tail) == 3 and tail[1] == ',' and tail[2] in ('1', '2', '4', '8', '16') and is_word(tail[0]):
        return tail[0]
    if len(tail) == 1 and is_word(tail[0]):
        return tail[0]
    return None


def optimize_unit(groups, branches, directives):
    """An optimization setting of a whole source file: (construct, its directives), or (None, ()).

    optimize("", off), at once followed by optimize("<flags>", on) or not, up to optimize("", on) or the end of the file, with
    every function that the file defines inside. One function alone is an 'optimize-island'.
    """
    modes = [(pos, d, pragma_shape(values(d.args))) for pos, d in enumerate(directives)
             if d.kind == 'pragma' and values(d.args)[:1] == ('optimize',)]
    if not modes or modes[0][2][1] != ('""', ',', 'off'):
        return None, ()
    start, used = modes[0][1], [modes[0][1]]
    if len(modes) > 1 and modes[1][0] == modes[0][0] + 1 and modes[1][1].index == start.index and \
            re.fullmatch(r'"[a-z]+"', modes[1][2][1][0]) and modes[1][2][1][1:] == (',', 'on'):
        used.append(modes[1][1])
    rest = [(d, inner) for _, d, (_, inner) in modes[len(used):]]
    if len(rest) > 1 or rest and rest[0][1] != ('""', ',', 'on'):
        return None, ()
    lo, hi = start.index, rest[0][0].index if rest else len(groups.words)
    used += [d for d, _ in rest]
    if any(groups.scope(d.index)[0] != '<file>' or d.branch != start.branch for d in used):
        return None, ()
    functions = []
    for i in groups.flat(0, len(groups.words)):
        if groups.words[i] != '{':
            continue
        sym = groups.symbol(groups.start(i), i)
        if sym and sym[0] == 'type':
            continue
        if groups.words[i - 1:i] == ('=',) or groups.words[i - 1:i] == (']',):
            continue                                        # the initial values of a variable
        if not sym or sym[0] != 'function' or not lo <= i < hi or branches[i] != start.branch:
            return None, ()
        functions.append(sym[1])
    if len(functions) < 2:
        return None, ()
    settings = tuple(values(d.args) for d in used)
    end = 'optimize("", on)' if rest else 'end of file'
    return construct('optimize-unit', '<file>', (settings, end, tuple(functions)), (), start.branch), tuple(used)


def scan_pragmas(groups, branches, directives):
    out, pending = [], defaultdict(list)
    paired_pack = set()
    unit, unit_directives = optimize_unit(groups, branches, directives)
    if unit:
        out.append(unit)
    for pos, d in enumerate(directives):
        if d.kind != 'pragma' or any(d is u for u in unit_directives):
            continue
        args = values(d.args)
        name, inner = pragma_shape(args)
        owner, scope = groups.scope(d.index)
        key = (name, owner, scope, d.branch)
        if name == 'pack':
            opening, closing = pack_stack_key(inner, True), pack_stack_key(inner, False)
        elif name == 'optimize':
            opening = '' if len(inner) == 3 and inner[0].startswith('"') and inner[1:] == (',', 'off') else None
            closing = '' if inner == ('""', ',', 'on') else None
        else:
            opening = closing = None
        if opening is not None:
            pending[key].append((opening, d))
        elif closing is not None and pending[key] and (closing == '' or pending[key][-1][0] == closing):
            _, start = pending[key].pop()
            lo, hi = start.index, d.index
            affected = [p for p in directives if start.line < p.line < d.line]
            span = (groups.words[lo:hi], tuple((p.kind, values(p.args), p.index - lo) for p in affected))
            kind = 'pack-pair' if name == 'pack' else 'optimize-island'
            if kind == 'optimize-island':
                top = list(groups.flat(lo, hi))
                bodies = [i for i in top if groups.words[i] == '{']
                if (len(bodies) == 1 and groups.matches[bodies[0]] == hi - 1 and
                        owner == '<file>' and not any(groups.words[i] == ';' for i in top)):
                    body = bodies[0]
                    sym = groups.symbol(lo, body)
                    if sym and sym[0] == 'function' and not affected and all(b == d.branch for b in branches[lo:hi]):
                        owner, span = sym[1], groups.words[lo:body]
                    else:
                        kind = 'unresolved optimization island scope'
                else:
                    kind = 'unresolved optimization island scope'
            elif any(p.kind == 'pragma' and values(p.args)[:1] == ('pack',) and p.line not in paired_pack
                     for p in affected):
                kind = 'unresolved nested packing scope'
            else:
                paired_pack.update((start.line, d.line))
                types = [groups.symbol(groups.start(i), i) for i in groups.flat(lo, hi) if groups.words[i] == '{']
                if len(types) == 1 and types[0] and types[0][0] == 'type':
                    owner = types[0][1] if owner == '<file>' else owner + '::' + types[0][1]
            out.append(construct(kind, owner, (values(start.args), args), scope, d.branch, span))
        else:
            adjacent = tuple((p.kind, values(p.args)) for p in directives[max(0, pos - 1):pos + 2]
                             if p != d and p.index == d.index and p.kind in ('pragma', 'include'))
            at = ('start-of-file',) if d.index == 0 else groups.anchor(d.index, d.index)
            anchor = (at, adjacent)
            out.append(construct('pragma ' + name, owner, args, scope, d.branch, anchor))
    for (name, owner, scope, branch), entries in pending.items():
        for _, d in entries:
            out.append(construct('unrestored pragma ' + name, owner, values(d.args), scope, branch))
    return out


def definitions_in(directives):
    definitions = defaultdict(list)
    for d in directives:
        if d.kind == 'define':
            m = macro(d.args)
            definitions[m.name].append((d.branch, m.head, values(m.body)))
        elif d.kind == 'undef' and len(d.args) == 1:
            definitions[d.args[0].value].append((d.branch, ('undef',), ()))
    return definitions


def without_import_export_bindings(history):
    """Keep the macro body other than attributes checked at their declarations."""
    normalized = []
    for branch, head, body in history:
        retained = []
        i = 0
        while i < len(body):
            if body[i:i + 4] in IMPORT_EXPORT:
                i += 4
            else:
                retained.append(body[i])
                i += 1
        normalized.append((branch, head, tuple(retained)))
    return tuple(normalized)


def bind_local(item, definitions):
    pending = list(item.dependencies & definitions.keys())
    used = set()
    while pending:
        name = pending.pop()
        if name in used or name == item.macro_owner:
            continue
        used.add(name)
        pending.extend(token for _, _, body in definitions[name] for token in body if token in definitions)
    if not used:
        return item
    bindings = tuple((name, without_import_export_bindings(definitions[name]) if item.kind == 'unresolved macro expansion'
                      else definitions[name]) for name in sorted(used))
    return replace(item, range_sha256=digest((item.range_sha256, bindings)), dependencies=item.dependencies | used)


def include_target(args):
    if len(args) == 1 and args[0].startswith('"'):
        return args[0][1:-1]
    if args[:1] == ('<',) and args[-1:] == ('>',):
        return ''.join(args[1:-1])
    return ''


def inspect(parsed, risky, stateful_includes=()):
    code, branches, directives = parsed
    selected = [d for d in directives if d.kind == 'pragma']
    out = []
    mode_includes = [d for d in directives if d.kind == 'include' and
                     PurePosixPath(include_target(values(d.args)).replace('\\', '/')).name.casefold() in stateful_includes]
    if selected or mode_includes or any(t.value in SPECIAL | risky for t in code):
        groups = Groups(code)
        out.extend(scan_code(groups, branches, risky))
        out.extend(scan_pragmas(groups, branches, directives))
        for d in mode_includes:
            owner, scope = groups.scope(d.index)
            at = ('start-of-file',) if d.index == 0 else groups.anchor(d.index, d.index)
            adjacent_modes = tuple(values(p.args) for p in mode_includes if p.index == d.index)
            span = at, adjacent_modes
            out.append(construct('unresolved stateful include', owner, values(d.args), scope, d.branch, span))
    for d in directives:
        args = values(d.args)
        if d.kind == 'define':
            m = macro(d.args)
            if m.name in SPECIAL or any(p.fullmatch(s) for p in paste_patterns(m) for s in SPECIAL | risky):
                out.append(construct('unresolved macro definition', 'macro ' + m.name, (m.head, values(m.body)), (), d.branch))
            elif any(t.value in SPECIAL | risky for t in m.body):
                try:
                    groups = Groups(m.body)
                except Review as err:
                    out.append(construct('unresolved macro replacement list', 'macro ' + m.name,
                                         (m.head, values(m.body), str(err).split(': ', 1)[-1]), (), d.branch))
                else:
                    out.extend(scan_code(groups, [d.branch] * len(m.body), risky, m.head))
        elif d.kind in ('include_next', 'import') or d.kind == 'include' and not include_target(args):
            out.append(construct('unresolved computed include', '<file>', args, (), d.branch))
        elif d.kind == 'line' or d.kind.isdigit():
            out.append(construct('unresolved source line directive', '<file>', (d.kind, args), (), d.branch))
        elif d.kind == 'undef' and any(a in SPECIAL | risky for a in args):
            out.append(construct('unresolved macro undef', '<file>', args, (), d.branch))
    definitions = definitions_in(directives)
    return Counter(bind_local(item, definitions) for item in out)


def require_body(body):
    code, _, directives = preprocess(body)
    groups = Groups(code)
    if any(d.kind not in ('if', 'ifdef', 'ifndef', 'elif', 'else', 'endif') for d in directives) or any(t.value == '#' for t in code):
        raise Review('Body may affect preprocessing outside its scope; submit a scoped TU patch for review')
    if not groups.words or groups.words[0] != '{' or groups.matches[0] != len(code) - 1:
        raise Review('Expected exactly one braced body with its signature in the enclosing TU')


def reference(root, oracle_root, ref):
    name = ref['path']
    rel = PurePosixPath(name)
    if rel.is_absolute() or '..' in rel.parts or '\\' in name or ':' in name:
        raise Review('Evidence references require an in-tree path: ' + name)
    base = {'repo': root, 'oracle': oracle_root}[ref['root']].resolve()
    if ref['root'] == 'repo':
        import suites
        rel = PurePosixPath(suites.migrated_path(name, base))
    path = (base / rel).resolve()
    if not path.is_relative_to(base):
        raise Review('Evidence reference escapes its root: ' + name)
    data = path.read_bytes()
    if sha(data) != ref['sha256']:
        raise Review('Evidence reference hash mismatch: ' + name)
    return data


def nonempty(row, key):
    return isinstance(row.get(key), str) and bool(row[key].strip())


def record_key(row):
    return row['path'].replace('\\', '/').casefold(), Construct(row['kind'], row['owner'],
            serial(row['construct']), row['range_sha256'])


def load_register(path, root=None):
    import suites
    try:
        value = json.loads(path.read_bytes())
        if value['version'] != 1 or not isinstance(value['records'], list):
            raise Review('Unknown syntax evidence register format')
        records = {}
        for row in value['records']:
            rel = suites.migrated_path(row['path'], root or path.parent.parent)
            row = dict(row, path=rel)
            key = record_key(row)
            if key in records:
                raise Review('Duplicate syntax evidence authority for ' + row['path'] + ' ' + row['owner'])
            if (not all(nonempty(row, x) for x in ('path', 'kind', 'owner', 'reviewer', 'negative_control')) or
                    not re.fullmatch('[a-f0-9]{64}', row['range_sha256']) or
                    type(row['multiplicity']) is not int or row['multiplicity'] < 1 or
                    not isinstance(row['images'], list) or not row['images'] or
                    any(not isinstance(image, str) or not image for image in row['images']) or
                    len(set(row['images'])) != len(row['images'])):
                raise Review('Invalid syntax evidence metadata for ' + row['path'])
            records[key] = row
        return records
    except (OSError, KeyError, TypeError, AttributeError, json.JSONDecodeError) as err:
        raise Review(f'Cannot read syntax evidence register {path}: {err}') from err


def historical_construct(root, oracle_root, witness, item):
    data = reference(root, oracle_root, witness['artifact'])
    parsed = preprocess(data.decode('latin-1'))
    matches = inspect(parsed, set())
    if not any(w.kind == item.kind and w.construct == item.construct and w.owner == item.owner and
               (item.kind not in ('volatile', 'pack-pair') or w.declaration_sha256 == item.declaration_sha256)
               for w in matches):
        raise Review('Pinned historical header lacks the corresponding ' + item.kind)


def native_binding(item, attribute, witness, images):
    from pecompare import Image
    import pefile

    declaration = item.owner.rsplit('::', 1)[-1]
    for config, path in images.items():
        binding = witness['bindings'][config]
        name, ordinal = binding.get('name'), binding.get('ordinal')
        if name:
            base = name.lstrip('_?@').split('@', 1)[0]
            if base != declaration:
                raise Review(f'{config}: native binding {name} does not name {declaration}')
        elif type(ordinal) is not int or binding.get('declaration') != item.owner:
            raise Review(f'{config}: ordinal binding needs its corresponding declaration')
        try:
            image = Image(str(path))
        except pefile.PEFormatError as err:
            raise Review(f'{config}: invalid native image for {attribute}: {err}') from err
        if sha(image.data) != binding['image_sha256']:
            raise Review(f'{config}: native image hash differs from the binding witness')
        if attribute == 'dllexport':
            found = any((name is None or n == name) and (ordinal is None or o == ordinal) for o, n in image.exports())
        else:
            native = name if name else f'#{ordinal}'
            found = any(dll == binding['dll'].lower() and native in names for dll, names in image.imports())
        if not found:
            raise Review(f'{config}: native {attribute} binding is absent for {item.owner}')


class NativeImage(str):
    """The path of a shipped program, with the compiler flags that the source file has in its build."""
    cflags = None


FRAME = b'\x55\x8b\xec'                                     # push ebp; mov ebp, esp


def unit_optimization(item, row, witness, images):
    """Prove from the shipped programs that a whole source file was compiled with an optimization setting.

    Without optimization, and with any flag set that lacks 'y', Visual C++ gives every function a frame pointer. Each function
    that the setting covers must show it in every program, trivial functions included, while functions of other files in the same program
    do without. A setting that only helps one function to match has no such trace.
    """
    from pecompare import Image

    settings, end, functions = json.loads(item.construct)
    if not row['path'].lower().endswith(('.c', '.cpp', '.cxx')):
        raise Review('An optimization setting of a whole file belongs to a source file, not to a header')
    if len(settings) > 1 and settings[1][0] == 'optimize' and settings[1][2:3] and 'y' in settings[1][2]:
        raise Review('Frame pointers cannot prove an optimization setting that omits them (y)')
    if set(row['images']) != set(images) or set(witness['native']) != set(images):
        raise Review('An optimization setting needs evidence for exactly the programs that the file is built for')
    for name, path in images.items():
        proof = witness['native'][name]
        if path is None:
            raise Review(f'{name}: no shipped program to check the optimization setting against')
        if getattr(path, 'cflags', None) != proof['cflags']:
            raise Review(f'{name}: the evidence is for other compiler flags ({proof["cflags"]})')
        image = Image(str(path))
        if sha(image.data) != proof['image_sha256']:
            raise Review(f'{name}: shipped program differs from the one in the evidence')
        expanded = proof.get('expanded', {})
        if any(not isinstance(why, str) or not why.strip() for why in expanded.values()):
            raise Review(f'{name}: a function without its own code needs a reason')
        framed, control = proof['functions'], proof['control']
        if set(framed) & set(expanded) or set(framed) | set(expanded) != set(functions):
            raise Review(f'{name}: the evidence covers other functions than the setting: ' +
                         ', '.join(sorted(set(functions) ^ (set(framed) | set(expanded)))))
        if len(framed) < 3 or len(control) < 3 or len(set(framed.values())) != len(framed):
            raise Review(f'{name}: needs at least three functions with the setting and three of other files without')
        for symbol, rva in framed.items():
            if bytes(image.get(int(rva, 16), 3)) != FRAME:
                raise Review(f'{name}: {symbol} at {rva} was compiled with optimization; the setting did not cover the whole file')
        for symbol, rva in control.items():
            code = bytes(image.get(int(rva, 16), 3))
            if len(code) != 3 or code == FRAME or symbol in functions:
                raise Review(f'{name}: {symbol} at {rva} is no control: it must be optimized code of another file')


def check_record(item, row, images, count, root, oracle_root):
    if not images or set(images) - set(row['images']):
        raise Review('Evidence does not cover affected image/configuration(s): ' + ', '.join(sorted(images)))
    if row['multiplicity'] != count:
        raise Review(f'Evidence multiplicity {row["multiplicity"]} differs from final count {count}')
    try:
        witness = row['witness']
        basis = witness['kind']
        kind = item.kind
        spelling = tuple(json.loads(item.construct))
        reference(root, oracle_root, row['receipt'])
        if not nonempty(witness, 'detail'):
            raise Review('Evidence is missing its witness details')
        if kind in ('asm', 'optimize-island'):
            if basis not in ('ancestry', 'native') or not nonempty(witness, 'scope_and_effects'):
                raise Review('Reviewed assembly or optimization needs a native/ancestry witness and scoped effects')
            reference(root, oracle_root, witness['artifact'])
        elif kind == 'optimize-unit':
            if basis not in ('ancestry', 'native') or not nonempty(witness, 'scope_and_effects'):
                raise Review('An optimization setting needs a native/ancestry witness and scoped effects')
            data = reference(root, oracle_root, witness['artifact'])
            if basis == 'ancestry':                         # the related source must have this very setting
                old = [values(d.args) for d in preprocess(data.decode('latin-1'))[2] if d.kind == 'pragma']
                if any(tuple(setting) not in [tuple(v) for v in old] for setting in spelling[0]):
                    raise Review('The related source does not have this optimization setting')
            unit_optimization(item, row, witness, images)
        elif kind == 'declspec' and spelling in IMPORT_EXPORT and basis == 'native':
            native_binding(item, spelling[2], witness, images)
        elif kind in ('pack-pair', 'volatile', 'pragma once', 'pragma warning', 'pragma comment') and basis == 'historical-header':
            if kind == 'pack-pair' and not nonempty(witness, 'restoration'):
                raise Review('Packing evidence must prove restoration in its affected configurations')
            if kind == 'pragma once' and (spelling != ('once',) or item.owner != '<file>'):
                raise Review('#pragma once requires file scope and no arguments')
            if kind == 'pragma warning' and spelling[1:2] != ('(',):
                raise Review('Unrecognized #pragma warning arguments')
            if kind == 'pragma comment':
                if (spelling[:4] != ('comment', '(', 'lib', ',') or len(spelling) != 6 or
                        not re.fullmatch(r'"[\w.+-]+\.lib"', spelling[4], re.I) or
                        Path(witness['dependency']['path']).name.casefold() != spelling[4][1:-1].casefold()):
                    raise Review('#pragma comment requires a pinned, corresponding lib dependency')
                reference(root, oracle_root, witness['dependency'])
            historical_construct(root, oracle_root, witness, item)
        elif kind == 'volatile' and basis == 'external-declaration':
            historical_construct(root, oracle_root, witness, item)
        else:
            raise Review('No evidence category authorizes ' + kind + ' with witness ' + basis)
    except (KeyError, OSError, TypeError, AttributeError, ValueError) as err:
        if isinstance(err, Review):
            raise
        raise Review('Invalid or unavailable syntax witness: ' + str(err)) from err


def compare(changes, *, root, oracle_root, register, configurations, macro_sources=(), bodies=(),
            related_sources=None, new_configurations=None, reconfigured=False, binding_proof=None, ordinary_code=None, absent_code=None,
            retired=None):
    """Check final file snapshots. Return accounted removals/introductions for callers that report them.

    CHANGES maps logical source paths to (before, final) byte pairs. CONFIGURATIONS
    resolves a path to the affected {image/config ID: native image path} map.
    Evidence lives in the reviewed register, never in the submission itself.
    BINDING_PROOF(path, (before, final), macro names) returns '' when a changed include provably rebinds nothing on the
    file's unchanged lines (expansion.py), else the reason; without it such a change needs review.
    ORDINARY_CODE(path, final, macro names) returns '' when the historical compiler expands every use of these macros in the
    file to ordinary code; then a new or changed call of a macro that is something special elsewhere needs no evidence.
    ABSENT_CODE(path, text, word, images) returns '' when WORD never reaches the compiler in the units of IMAGES that contain
    the file; then an unchanged declspec of a header that those images start to include needs no evidence for them.
    RETIRED(path) is true when the change deletes the file, no build reaches it afterwards and nothing but its own unit
    contained it before; then its unconditional empty macros bound nothing outside it. Files that remain are never exempt.
    """
    for body in bodies:
        require_body(body)
    changes = {rel: (before, after) for rel, (before, after) in changes.items() if before != after}
    before_after = changes
    if not changes and not reconfigured:
        return {}
    def parse(rel, data):
        try:
            return preprocess(data.decode('latin-1'))
        except Review as err:
            raise Review(f'Syntax review required for {rel}: {err}') from err

    parsed = {rel: (parse(rel, before), parse(rel, after)) for rel, (before, after) in changes.items()}
    dependencies = list(macro_sources)
    definitions = [item for item in dependencies if isinstance(item, Macro)]
    stateful_includes = {item.name for item in dependencies if isinstance(item, StatefulInclude)}
    definitions.extend(macro(d.args) for pair in parsed.values() for _, _, dirs in pair for d in dirs if d.kind == 'define')
    defined_names = {m.name for m in definitions}
    # Definitions by files outside the submission. The macro sources include the old text of the changed files themselves.
    shape = lambda m: (m.name, m.head, values(m.body))
    others = Counter(shape(item) for item in dependencies if isinstance(item, Macro))
    others.subtract(shape(macro(d.args)) for old, _ in parsed.values() for d in old[2] if d.kind == 'define')
    defined_in = defaultdict(set)
    for (name, *_), n in others.items():
        if n > 0:
            defined_in[name].add(None)
    for rel, pair in parsed.items():
        for _, _, dirs in pair:
            for d in dirs:
                if d.kind == 'define':
                    defined_in[macro(d.args).name].add(rel)
    consumers, patterns = macro_consumers(definitions)
    risky = propagate(SPECIAL, consumers, patterns) - SPECIAL
    snapshots = {}
    changed_bindings = {}
    includes_changed = False
    for rel, (before, after) in parsed.items():
        try:
            old, final = inspect(before, risky, stateful_includes), inspect(after, risky, stateful_includes)
            snapshots[rel] = old, final
            old_defs, new_defs = definitions_in(before[2]), definitions_in(after[2])
            # Direct import/export changes inside a replacement list are scoped
            # and checked individually above. Other binding changes can affect
            # unchanged invocations in consumers and need separate review.
            changed = {n for n in old_defs.keys() | new_defs.keys()
                       if without_import_export_bindings(old_defs.get(n, ())) !=
                       without_import_export_bindings(new_defs.get(n, ()))}
            if not before_after[rel][0]:
                # A new file has no earlier binding, and an unconditional empty macro (a release ASSERT) adds no tokens.
                changed = {n for n in changed if any(branch or body for branch, _, body in new_defs[n])}
            elif not before_after[rel][1] and retired and retired(rel):
                # A deleted file that only its own unit contained: its unconditional empty macros go with their only user.
                changed = {n for n in changed if any(branch or body for branch, _, body in old_defs[n])}
            # A removed alias of plain words that nothing else defines: the name means itself again, as in every other file.
            changed = {n for n in changed if new_defs.get(n) or n in SPECIAL | risky or defined_in[n] - {rel} or
                       consumers[n] or any(set(body) & (SPECIAL | risky | defined_names) for _, _, body in old_defs[n])}
            if changed:
                changed_bindings[rel] = propagate(changed, consumers, patterns)
            old_includes, new_includes = [tuple((d.kind, values(d.args), d.branch) for d in dirs if d.kind == 'include')
                                          for _, _, dirs in (before, after)]
            if old_includes != new_includes:
                includes_changed = True
                reason = None
                for item in old.keys() & final.keys():
                    bound = item.dependencies & defined_names
                    if bound:
                        if reason is None:
                            reason = binding_proof(rel, before_after[rel], risky) if binding_proof else 'no candidate tree to measure'
                        if reason:
                            raise Review(f'include context changed for {item.kind} at {item.owner} '
                                         f'(possible macro binding: {", ".join(sorted(bound))}; {reason})')
        except Review as err:
            raise Review(f'Syntax review required for {rel}: {err}') from err

    if related_sources and changed_bindings:
        for origin, names in changed_bindings.items():
            for path, data in related_sources(origin):
                if path == origin or not any(name.encode('ascii') in data for name in names):
                    continue
                try:
                    old, final = snapshots.get(path, (None, None))
                    items = old.keys() | final.keys() if old is not None else inspect(parse(path, data), risky, stateful_includes)
                    for item in items:
                        affected = names & item.dependencies
                        if affected:
                            raise Review(f'macro binding changed in {origin} for {item.kind} at {item.owner} '
                                         f'({", ".join(sorted(affected))})')
                except Review as err:
                    raise Review(f'Syntax review required for {path}: {err}') from err

    records, report = None, {}

    def evidence(rel, item, count, reason, images):
        nonlocal records
        unmeasured = ''
        if item.kind == 'unresolved macro expansion' and ordinary_code and rel in before_after:
            unmeasured = ordinary_code(rel, before_after[rel][1], item.dependencies & risky)
            if not unmeasured:
                return
        if item.kind.startswith(('unresolved', 'unrestored', 'unsupported')):
            raise Review(f'{item.kind} at {item.owner}: {item.construct}' + (unmeasured and f' ({unmeasured})'))
        if records is None:
            records = load_register(register, root)
        row = records.get((rel.casefold(), item))
        if row is None:
            raise Review(f'{reason} of {item.kind} at {item.owner} requires scoped evidence '
                         f'({item.construct}, range {item.range_sha256})')
        check_record(item, row, images(), count, root, oracle_root)

    removals = [(path, item) for path, (old, final) in snapshots.items() for item in old - final]
    for rel, (old, final) in snapshots.items():
        removed, introduced = old - final, final - old
        if not removed and not introduced:
            continue
        report[rel] = {'removed': removed, 'introduced': introduced}
        try:
            for item in removed:
                if item.kind == 'unresolved stateful include':
                    raise Review(f'change or removal of stateful include at {item.owner} requires review of restoration: '
                                 f'{item.construct}')
            for item in introduced:
                moved = any((old_path, old_item.owner) != (rel, item.owner) and
                            (old_item.kind, old_item.construct) == (item.kind, item.construct)
                            for old_path, old_item in removals)
                change = 'move' if moved else 'replacement' if any(r.owner == item.owner for r in removed) else 'addition'
                evidence(rel, item, final[item], change, lambda: configurations(rel))
        except Review as err:
            raise Review(f'Syntax review required for {rel}: {err}') from err

    if new_configurations and (includes_changed or reconfigured):
        for rel, data, images in new_configurations():
            try:
                if rel in snapshots:
                    old, final = snapshots[rel]
                    unchanged = old & final
                else:
                    unchanged = final = inspect(parse(rel, data), risky, stateful_includes)
                for item in unchanged:
                    found = absent_code(rel, data, '__declspec', images) if item.kind == 'declspec' and absent_code else None
                    if found != '':
                        evidence(rel, item, final[item], 'new configuration use' + (found and f' ({found})' or ''), lambda: images)
            except Review as err:
                raise Review(f'Syntax review required for {rel}: {err}') from err
    return report
