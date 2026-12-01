"""Small, conservative source rewrites for one C/C++ function body."""
import re

import agentlib as A


FAMILY_TAGS = {
    'stack': ('stack_slot_differs', 'frame_differs', 'native_more_stack', 'native_fewer_stack'),
    'x87': ('x87_operand_order', 'x87_sign_form'),
    'regalloc': ('sib_order', 'regalloc_only', 'reorder_regalloc', 'reorder_only', 'saved_regs_differ'),
    'inlining': ('native_calls_more', 'ours_calls_more', 'native_calls_tu_function', 'ours_calls_tu_function'),
    'control': ('branch_flip', 'condition_mirrored', 'branch_count_differs', 'ret_count_differs',
                'block_reorder', 'bool_idiom', 'condition_differs'),
}
IDENT = r'[A-Za-z_]\w*'
H = r'[ \t]'
ATOM = rf'(?:{IDENT}|[0-9]+[uU]?)'
INTS = ('int', 'unsigned', 'unsigned int', 'short', 'unsigned short', 'long', 'unsigned long',
        'char', 'signed char', 'unsigned char', 'bool')
FLOATS = ('float', 'double')
RELATIONS = {'<': '>', '>': '<', '<=': '>=', '>=': '<=', '==': '==', '!=': '!='}


def family(tags):
    return next((name for name, known in FAMILY_TAGS.items() if set(tags).intersection(known)), None)


def _types(names):
    return '|'.join(re.escape(t) for t in sorted(names, key=len, reverse=True))


def _clean_match(raw, match):
    # Sanitized text hides comments and directives. Never remove one through a rewrite.
    return raw[match.start():match.end()] == match[0]


def _locals(clean, types):
    """Recognize simple outermost primitive declarations, before a local's first use."""
    decl = rf'(?m)^{H}*(?P<type>{_types(types)}){H}+(?P<items>[^;{{}}\r\n]+);'
    out = {}
    for m in re.finditer(decl, clean):
        # Local names are checked against the whole body at each use below.
        if clean[:m.start()].count('{') - clean[:m.start()].count('}') != 1:
            continue
        items = m['items'].strip()
        if re.fullmatch(rf'{IDENT}(?:{H}*,{H}*{IDENT})*', items):
            names = re.findall(IDENT, items)
        elif one := re.fullmatch(rf'({IDENT}){H}*=.*', items):
            names = [one[1]]
        else:
            continue
        for name in names:
            if re.search(rf'\b{name}\b', clean[:m.start()]):
                continue
            out[name] = m['type'], m.end()
    return out


def _shadows(clean, name):
    # Decline ambiguous uses, including nested declarations of user-defined types.
    typ = rf'{IDENT}(?:::{IDENT})*(?:<[^;{{}}\r\n]*?>)?'
    declaration = (rf'(?m)(?:^|[;{{(]){H}*(?!return\b|case\b)(?:{typ}{H}+)+'
                   rf'(?:[*&]*{H}*{IDENT}[^;{{}}\r\n]*?,{H}*)?[*&]*{H}*{name}\b(?={H}*[,=;[(])')
    # The outer declaration itself can consume one hit. Refuse potential declarators with an unknown type.
    return len(re.findall(declaration, clean)) > 1


def _local(name, pos, locals_, clean):
    return name in locals_ and locals_[name][1] <= pos and not _shadows(clean, name)


def _scalar_edits(raw, clean, locals_, types, selected, fresh):
    for m in re.finditer(rf'\bif{H}*\({H}*({ATOM}){H}*(<=|>=|==|!=|<|>){H}*({ATOM}){H}*\)', clean):
        a, op, b = m.groups()
        operands = [v for v in (a, b) if re.fullmatch(IDENT, v)]
        if not operands or not all(_local(v, m.start(), locals_, clean) and locals_[v][0] in types for v in operands):
            continue
        if _clean_match(raw, m) and a != b:
            yield 'mirror comparison', m.start(1), m.end(3), f'{b} {RELATIONS[op]} {a}'

    if selected == 'regalloc':
        # Increment result is discarded in this clause. Keep initialization and test in place.
        for m in re.finditer(rf'\bfor{H}*\([^;\r\n]*;[^;\r\n]*;{H}*(?:({IDENT})(\+\+|--)|(\+\+|--)({IDENT})){H}*\)', clean):
            name, after, before, other = m.groups()
            local = name or other
            if _clean_match(raw, m) and _local(local, m.start(), locals_, clean) and locals_[local][0] in types:
                lo, hi = (m.start(1), m.end(2)) if name else (m.start(3), m.end(4))
                yield 'discarded increment spelling', lo, hi, after + name if name else other + before

        # Only commutative built-in integer operators on unchanged scalar loads.
        ops = r'[+&|^]'
        for m in re.finditer(rf'(?m)^{H}*({IDENT}){H}*={H}*({ATOM}){H}*({ops}){H}*({ATOM}){H}*;', clean):
            target, a, op, b = m.groups()
            names = [v for v in (target, a, b) if re.fullmatch(IDENT, v)]
            if _clean_match(raw, m) and a != b and all(_local(v, m.start(), locals_, clean) and
                                                       locals_[v][0] in types for v in names):
                yield 'reverse integer operands', m.start(2), m.end(4), f'{b} {op} {a}'
                # The expression type is known here, so the extra integer assignment cannot narrow it.
                if fresh and a in locals_ and b in locals_ and locals_[a][0] == locals_[b][0] and locals_[a][0] in (
                        'int', 'unsigned', 'unsigned int', 'long', 'unsigned long'):
                    typ = locals_[a][0]
                    replacement = f'{{ {typ} {fresh} = {a} {op} {b}; {target} = {fresh}; }} /* OURS: temporary */'
                    yield 'stage integer expression', m.start(1), m.end(), replacement


def _declaration_edits(raw, clean, locals_, types, selected):
    primitive = _types(types)
    for m in re.finditer(rf'(?m)^(?P<indent>{H}*)(?P<type>{primitive}){H}+(?P<names>{IDENT}(?:{H}*,{H}*{IDENT})+);', clean):
        names = re.findall(IDENT, m['names'])
        if not _clean_match(raw, m) or not all(n in locals_ and locals_[n][1] == m.end() and
                                               not re.search(rf'&\s*\b{n}\b', clean) for n in names):
            continue
        if selected == 'stack':
            for i in range(len(names) - 1):
                ordered = names.copy()
                ordered[i:i+2] = ordered[i:i+2][::-1]
                yield f'swap declarators {names[i]} and {names[i+1]}', m.start('names'), m.end('names'), ', '.join(ordered)
        eol = '\r\n' if raw[m.end():].startswith('\r\n') else '\n'
        replacement = (eol + m['indent']).join(f'{m["type"]} {n};' for n in names)
        yield 'split scalar declaration', m.start('type'), m.end(), replacement

    # A primitive initialized from an atomic value keeps its type and conversion point.
    # Do not split calls, compound FP expressions, const, references, or macro-expanded expressions.
    for m in re.finditer(rf'(?m)^(?P<indent>{H}*)(?P<type>{primitive}){H}+(?P<name>{IDENT}){H}*={H}*(?P<init>{ATOM}){H}*;', clean):
        if not _clean_match(raw, m) or locals_.get(m['name'], (None, None))[1] != m.end():
            continue
        if re.fullmatch(IDENT, m['init']) and not _local(m['init'], m.start(), locals_, clean):
            continue
        eol = '\r\n' if raw[m.end():].startswith('\r\n') else '\n'
        replacement = f'{m["type"]} {m["name"]};{eol}{m["indent"]}{m["name"]} = {m["init"]};'
        yield 'split scalar initialization', m.start('type'), m.end(), replacement

    for m in re.finditer(rf'(?m)^{H}*(?P<type>{primitive}){H}+(?P<name>{IDENT});\r?\n{H}*(?P=name){H}*={H}*(?P<init>{ATOM}){H}*;', clean):
        decl_end = clean.index(';', m.start()) + 1
        if not _clean_match(raw, m) or locals_.get(m['name'], (None, None))[1] != decl_end:
            continue
        if re.fullmatch(IDENT, m['init']) and not _local(m['init'], m.start(), locals_, clean):
            continue
        yield 'initialize scalar at declaration', m.start('type'), m.end(), f'{m["type"]} {m["name"]} = {m["init"]};'

    if selected == 'stack':
        # A terminal scalar used only for the return cannot escape its new scope.
        terminal = (rf'(?m)^{H}*(?P<type>{primitive}){H}+(?P<name>{IDENT}){H}*={H}*{ATOM}{H}*;'
                    rf'\r?\n{H}*return{H}+(?P=name){H}*;(?=\s*\}})')
        for m in re.finditer(terminal, clean):
            name = m['name']
            if _clean_match(raw, m) and name in locals_ and len(re.findall(rf'\b{name}\b', clean)) == 2:
                yield 'scope terminal scalar', m.start('type'), m.end(), '{ ' + raw[m.start('type'):m.end()] + ' }'


def _control_edits(raw, clean, locals_, int_types):
    # Empty init and iteration clauses give while identical continue semantics.
    for m in re.finditer(r'\bfor\s*\(\s*;([^;\r\n()]+);\s*\)(?=\s*\{)', clean):
        if _clean_match(raw, m) and m[1].strip():
            yield 'while with identical loop test', m.start(), m.end(), f'while ({m[1].strip()})'
    # Keep both scopes. The outer block preserves grouping under an unbraced control statement.
    guard = r'\bif\s*\([^;{}\r\n()]+\)\s*\{\s*return\b[^;{}]+;\s*\}\s*(else)(?=\s*\{)'
    for m in re.finditer(guard, clean):
        start = clean.index('{', m.end())
        end = A._match(clean, start, '{', '}')
        if end >= 0 and not clean[end+1:].lstrip().startswith('else'):
            yield 'return before fallthrough block', m.start(), end+1, '{ ' + raw[m.start():m.start(1)] + raw[m.end(1):end+1] + ' }'
    for array in re.finditer(rf'(?m)^{H}*(?:{_types(int_types)}){H}+({IDENT}){H}*\[{H}*[1-9][0-9]*{H}*\]{H}*;', clean):
        name = array[1]
        prefix = clean[:array.start()]
        if prefix.count('{')-prefix.count('}') != 1 or re.search(rf'\b{name}\b', prefix) or _shadows(clean, name) or not _clean_match(raw, array):
            continue
        access = rf'({name}{H}*\[{H}*({ATOM}){H}*\])'
        for m in re.finditer(rf'(?:\breturn{H}+{access}{H}*;|\bif{H}*\({H}*{access}{H}*\))', clean[array.end():]):
            group = 1 if m[1] else 3
            idx, offset = m[group+1], array.end()
            if _clean_match(raw[offset:], m) and (not re.fullmatch(IDENT, idx) or (
                    _local(idx, offset+m.start(), locals_, clean) and locals_[idx][0] in int_types)):
                yield 'use built-in pointer addition', offset+m.start(group), offset+m.end(group), f'*({name} + {idx})'


def _wrapper_edits(raw, clean, prefix, outside, locals_, types):
    # A fully visible global wrapper either returns the scalar or forwards it unchanged.
    wrapper = (rf'\bstatic\s+inline\s+(?P<type>{_types(types)})\s+(?P<fn>{IDENT})\s*'
               rf'\(\s*(?P=type)\s+(?P<arg>{IDENT})\s*\)\s*\{{\s*return\s+'
               rf'(?:(?P=arg)|::(?P<callee>{IDENT})\s*\(\s*(?P=arg)\s*\))\s*;\s*\}}')
    visible = A.sanitized(prefix)

    def global_at(pos):
        prior = prefix[:pos]
        directives = re.findall(r'(?m)^[ \t]*#[ \t]*(if|ifdef|ifndef|endif)\b', prior)
        return (visible[:pos].count('{') == visible[:pos].count('}') and
                len(directives) == 2 * directives.count('endif'))

    def macro(name):
        return re.search(rf'(?m)^\s*#\s*(?:define|undef)\s+{name}\b', outside)

    for d in re.finditer(wrapper, visible):
        name, callee, typ = d['fn'], d['callee'], d['type']
        if (not global_at(d.start()) or not _clean_match(prefix, d) or
                len(re.findall(rf'\b{name}\s*\(', outside)) != 1):
            continue
        if len(re.findall(rf'\b{name}\b', clean)) != 1 or macro(name):
            continue
        if callee:
            signature = rf'\bstatic\s+(?:inline\s+)?{re.escape(typ)}\s+{callee}\s*\(\s*{re.escape(typ)}\s+{IDENT}\s*\)\s*\{{'
            target = re.search(signature, visible[:d.start()])
            if not target or not global_at(target.start()) or macro(callee) or len(re.findall(rf'\b{callee}\s*\(', outside)) != 2:
                continue
        for m in re.finditer(rf'\breturn{H}+::({name}{H}*\({H}*({IDENT}){H}*\)){H}*;', clean):
            arg = m[2]
            if _clean_match(raw, m) and _local(arg, m.start(), locals_, clean) and locals_[arg][0] == typ:
                direct = f'::{callee}({arg})' if callee else arg
                yield 'return exact scalar directly', m.start()+len('return'), m.end(1), ' ' + direct


def variants(source, span, selected, limit, line=None, integer_aliases=()):
    """Yield at most LIMIT distinct full sources and keep offsets outside this body identical."""
    text = source.decode('latin-1')
    lo, hi = span
    raw = text[lo:hi]
    if limit <= 0 or re.search(r'(?m)^[ \t]*#', raw):
        return
    clean = A.sanitized(raw)
    fresh = 'oursScalarValue'
    if re.search(rf'\b{fresh}\b', text):
        fresh = None
    int_types = (*INTS, *integer_aliases)
    locals_ = _locals(clean, (*int_types, *FLOATS))
    edits = []
    if selected in ('regalloc', 'x87', 'control'):
        edits.extend(_scalar_edits(raw, clean, locals_, FLOATS if selected == 'x87' else int_types, selected, fresh))
    if selected in ('regalloc', 'stack', 'x87'):
        types = FLOATS if selected == 'x87' else (*int_types, *FLOATS) if selected == 'stack' else int_types
        edits.extend(_declaration_edits(raw, clean, locals_, types, selected))
    if selected == 'control':
        edits.extend(_control_edits(raw, clean, locals_, int_types))
    if selected == 'inlining':
        edits.extend(_wrapper_edits(raw, clean, text[:lo], text[:lo] + text[hi:], locals_, INTS))
    first = text.count('\n', 0, lo) + 1
    seen = {source}
    for label, start, end, replacement in edits:
        at = first + raw.count('\n', 0, start)
        if line is not None and not at <= line <= first + raw.count('\n', 0, end):
            continue
        candidate = (text[:lo+start] + replacement + text[lo+end:]).encode('latin-1')
        if candidate in seen:
            continue
        seen.add(candidate)
        yield f'L{at}: {label}', candidate
        if len(seen) > limit:
            break
