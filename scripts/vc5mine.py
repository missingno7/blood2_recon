"""Perturbation mining of the strict VC5 corpus (diagnostic only; nothing here is ever promoted).

Every strict engine function is a known (source, flags, machine code) triple. Applying one mechanical source
transformation to it, recompiling the TU in scratch and verifying against the oracle measures what VC5 does with
that construct in real code: whether the transformation is inert, which asm symptom it produces (compiler_kb
symptom tags), and which OTHER functions of the TU move (TU-context coupling). Inverting a transformation is the
matching lever for that symptom. Results feed recon/knowledge/compiler/vc5.json (corpus measurements) and the
held-out retrieval test (scripts/compiler_kb_eval.py).

  python scripts/vc5mine.py run [--tu SUBSTR ...] [--transform NAME ...] [--jobs N] [--max-sites 2] [--out FILE]
  python scripts/vc5mine.py summary [FILE]          per transform x optimisation mode table
  python scripts/vc5mine.py list                    transformations and what they test
  python scripts/vc5mine.py repair [--tu SUBSTR ...] [--transform NAME ...] [--func SUBSTR ...]
      apply KB transformations to functions that are NOT strict yet: per variant and image, differing bytes
      before -> after, strictness, and strict peers gained/lost in the same object (scratch only; search.py and
      promote.py remain the regression-checked steps)
  python scripts/vc5mine.py publish [FILE]          compact derived facts -> recon/knowledge/compiler/vc5_corpus.json

Output rows (JSONL, ignored build/vc5mine/): tu, module, opt, split (train/test by TU hash), transform, target,
site, compiled, target_strict (after), target_symptoms, collateral (other functions whose strict status changed).
Transformations are applied only to bodies of functions strict in the baseline compile of that TU and module.
Semantic transformations (const_bump, cmp_relax) are negative controls, count_shift is the TU-context control.
"""
import argparse, collections, hashlib, json, os, re, shutil, subprocess, sys, tempfile, time
from multiprocessing import Pool

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..'))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, 'agent'))
OUT = os.path.join(ROOT, 'build', 'vc5mine', 'perturb.jsonl')
STRICT = ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')

IDENT = r'[A-Za-z_]\w*'
CHAIN = r'[A-Za-z_]\w*(?:\s*(?:->|\.)\s*[A-Za-z_]\w*)+'
SIMPLE = r'(?:' + CHAIN + r'|[A-Za-z_]\w*|\d+(?:\.\d*)?f?)'
KEYWORDS = {'return', 'delete', 'goto', 'else', 'case', 'break', 'continue', 'throw', 'if', 'for', 'while', 'do',
            'switch', 'sizeof', 'new', 'default', 'typedef', 'static'}
SCALARS = {'int', 'unsigned', 'DWORD', 'WORD', 'BYTE', 'float', 'short', 'char', 'long', 'uint32', 'uint16', 'uint8',
           'int32', 'int16', 'BOOL', 'DBOOL', 'LTBOOL', 'DFLOAT', 'uint', 'HOBJECT', 'DRESULT', 'LTRESULT', 'double'}
DECL = re.compile(r'^(\s*)((?:const\s+|unsigned\s+|signed\s+|struct\s+|class\s+)*[A-Za-z_][\w:]*(?:<[^;=()]*>)?'
                  r'(?:\s*\*+\s*|\s+))([A-Za-z_]\w*)\s*(\[[^\]]*\])?\s*(=\s*([^;]*))?;\s*$')

TRANSFORMS = {
    'swap_adjacent_assign': 'two adjacent independent assignment statements swapped (statement/store order)',
    'local_to_direct': 'a cached local initialised from a member chain replaced by the chain at every use',
    'direct_to_local': 'a member read repeated in the body cached in a new local before its first use',
    'decl_swap': 'two adjacent local declarations swapped',
    'rename_local': 'a local renamed (same length)',
    'rename_local_longer': 'a local renamed (longer name)',
    'not_to_eq0': 'if (!x) -> if (x == 0)',
    'if_to_ne0': 'if (x) -> if (x != 0)',
    'postinc_to_preinc': 'x++; -> ++x;',
    'incr_to_addassign': 'x++; -> x += 1;',
    'compound_expand': 'x op= y; -> x = x op (y);',
    'commute_operands': 'a * b -> b * a, a + b -> b + a (simple operands)',
    'eq_operand_swap': 'a == b -> b == a in a condition',
    'ternary_to_if': 'x = c ? a : b; -> if (c) x = a; else x = b;',
    'if_else_swap': 'if (c) {A} else {B} -> if (!(c)) {B} else {A}',
    'for_to_while': 'for (i; c; s) {B} -> i; while (c) {B s;}',
    'else_after_return': 'if (c) {...return;} REST -> if (c) {...return;} else {REST}',
    'index_to_ptr': 'p[i] -> *(p + (i))',
    'vec_copy_to_assign': 'member-wise copy macro (a.x = b.x; a.y = b.y; a.z = b.z) -> a = b; (struct assignment)',
    'vec_init_split': 'chained zeroing v.x = v.y = v.z = 0 -> three separate statements',
    'split_or_guard': 'if (a || b) EXIT; -> if (a) EXIT; if (b) EXIT; (EXIT = return / RETURN_ERROR / goto / break / continue)',
    'merge_guards': 'if (a) EXIT; if (b) EXIT; (same exit) -> if ((a) || (b)) EXIT;',
    'const_bump': 'NEGATIVE CONTROL (semantic): an integer literal >= 2 incremented',
    'cmp_relax': 'NEGATIVE CONTROL (semantic): a < b -> a <= b in a condition',
    'count_shift': 'TU-CONTEXT CONTROL: K extern declarations before the TU (forced include)',
}
COUNT_KS = (1, 2, 3, 5, 8, 16, 64)


# ------------------------------------------------------------------------------------------------
# body model

def _lines(s):
    """[(start, end, depth_at_start)] for each line of sanitized body S (S starts with '{')."""
    out, depth, pos = [], 0, 0
    for line in s.split('\n'):
        end = pos + len(line)
        out.append((pos, end, depth))
        depth += line.count('{') - line.count('}')
        pos = end + 1
    return out


def _sub_positions(s, pattern, start=0):
    return [m for m in re.finditer(pattern, s[start:])]


def _apply(t, edits):
    """edits: [(lo, hi, text)] non-overlapping, on body text t."""
    for lo, hi, new in sorted(edits, reverse=True):
        t = t[:lo] + new + t[hi:]
    return t


def _norm(x):
    return re.sub(r'\s+', '', x)


def _calls(x):
    return [m for m in re.finditer(r'\b(' + IDENT + r')\s*\(', x) if m.group(1) not in ('sizeof',)]


def _assigned(s, name, start=0):
    pat = r'(?<![\w.>])' + re.escape(name) + r'\s*(=(?!=)|\+\+|--|[-+*/|&^%]=|<<=|>>=)|(\+\+|--)\s*' + re.escape(name) + r'\b|&\s*' + re.escape(name) + r'\b(?!\s*[.\-[])'
    return re.search(pat, s[start:]) is not None


ASSIGN = re.compile(r'^(\s*)((?:\*\s*)?' + r'(?:' + CHAIN + r'|' + IDENT + r')(?:\s*\[[^\]\n]*\])?)\s*(=|[-+*|&^]=)\s*([^;=\n][^;\n]*);\s*$')


def t_swap_adjacent_assign(s, t, ctx):
    L = _lines(s)
    for (a0, a1, d0), (b0, b1, d1) in zip(L, L[1:]):
        if d0 != d1 or d0 < 1:
            continue
        x, y = ASSIGN.match(s[a0:a1]), ASSIGN.match(s[b0:b1])
        if not x or not y:
            continue
        if any(w in KEYWORDS for w in re.findall(IDENT, x.group(2) + y.group(2))):
            continue
        if _calls(x.group(4)) or _calls(y.group(4)) or '++' in x.group(4) + y.group(4) or '--' in x.group(4) + y.group(4):
            continue
        l1, l2, r1, r2 = _norm(x.group(2)), _norm(y.group(2)), _norm(x.group(4)), _norm(y.group(4))
        if l1 == l2 or l1 in r2 or l2 in r1 or l1 in l2 or l2 in l1:
            continue
        # lvalue roots used by the other statement (aliasing through the same base is fine; values are not)
        if re.search(r'\b' + re.escape(re.split(r'->|\.|\[', l1)[-1]) + r'\b', r2) or \
                re.search(r'\b' + re.escape(re.split(r'->|\.|\[', l2)[-1]) + r'\b', r1):
            continue
        yield (a0, b1, t[b0:b1] + '\n' + t[a0:a1]), '%s <-> %s' % (l1, l2)


def t_local_to_direct(s, t, ctx):
    L = _lines(s)
    for a0, a1, d in L:
        if d != 1:
            continue
        m = re.match(r'^(\s*)((?:const\s+)?' + IDENT + r'(?:\s*\*+\s*|\s+))(' + IDENT + r')\s*=\s*(' + CHAIN + r')\s*;\s*$', s[a0:a1])
        if not m or m.group(3) in KEYWORDS or re.match(r'\s*(return|delete|else)\b', s[a0:a1]):
            continue
        name, chain = m.group(3), m.group(4)
        rest = s[a1:]
        if _assigned(s, name, a1) or not re.search(r'\b' + name + r'\b', rest):
            continue
        parts = re.findall(IDENT, chain)
        if any(_assigned(s, p_, 0) for p_ in parts[1:]) or _assigned(s, parts[0], a1):
            continue
        edits = [(a0, a1 + 1 if a1 < len(s) else a1, '')]
        for u in re.finditer(r'(?<![\w.>])' + name + r'\b', rest):
            edits.append((a1 + u.start(), a1 + u.end(), chain))
        yield edits, '%s = %s' % (name, _norm(chain))
    # separate declaration + single assignment
    for a0, a1, d in L:
        if d != 1:
            continue
        m = re.match(r'^\s*' + IDENT + r'\s*\*+\s*(' + IDENT + r')\s*;\s*$', s[a0:a1])
        if not m:
            continue
        name = m.group(1)
        asg = [x for x in L if x[2] == 1 and re.match(r'^\s*' + name + r'\s*=\s*(' + CHAIN + r')\s*;\s*$', s[x[0]:x[1]])]
        if len(asg) != 1:
            continue
        b0, b1, _ = asg[0]
        chain = re.match(r'^\s*' + name + r'\s*=\s*(' + CHAIN + r')\s*;', s[b0:b1]).group(1)
        between = s[a1:b0]
        after = s[b1:]
        if re.search(r'\b' + name + r'\b', between) or _assigned(s, name, b1) or not re.search(r'\b' + name + r'\b', after):
            continue
        parts = re.findall(IDENT, chain)
        if any(_assigned(s, p_, 0) for p_ in parts[1:]) or _assigned(s, parts[0], b1):
            continue
        edits = [(a0, a1 + 1, ''), (b0, b1 + 1, '')]
        for u in re.finditer(r'(?<![\w.>])' + name + r'\b', after):
            edits.append((b1 + u.start(), b1 + u.end(), chain))
        yield edits, '%s = %s (separate decl)' % (name, _norm(chain))


def _member_type(ctx, member):
    hits = set()
    for text in ctx['headers']:
        for m in re.finditer(r'^[ \t]*((?:const\s+)?[A-Za-z_][\w:]*(?:\s*\*+\s*|\s+))' + re.escape(member) + r'\s*;', text, re.M):
            hits.add(_norm(m.group(1)).replace('const', 'const '))
    if len(hits) != 1:
        return None
    ty = hits.pop()
    base = ty.replace('const ', '').rstrip('*')
    if '*' in ty or base in SCALARS:
        return ty if '*' not in ty else ty.replace('*', ' *', 1)
    return None


def t_direct_to_local(s, t, ctx):
    if ctx['is_c']:
        return
    seen = set()
    for m in re.finditer(r'(?<![\w.>])(' + IDENT + r')\s*->\s*(' + IDENT + r')(?!\s*(?:->|\.|\(|\[))', s):
        head, member = m.group(1), m.group(2)
        key = head + '->' + member
        if key in seen or head in KEYWORDS:
            continue
        seen.add(key)
        pat = r'(?<![\w.>])' + head + r'\s*->\s*' + member + r'\b(?!\s*(?:->|\.|\(|\[))'
        uses = list(re.finditer(pat, s))
        if len(uses) < 2:
            continue
        if any(re.match(r'\s*(=(?!=)|\+\+|--|[-+*/|&^]=)', s[u.end():]) or re.search(r'(&|\+\+|--)\s*$', s[:u.start()]) for u in uses):
            continue
        ty = _member_type(ctx, member)
        if not ty:
            continue
        L = _lines(s)
        first = next(x for x in L if x[0] <= uses[0].start() <= x[1])
        prev = s[:first[0]].rstrip()
        if not prev.endswith((';', '{', '}')) or re.match(r'\s*(else|case|default)\b', s[first[0]:first[1]]):
            continue
        d = first[2]
        lo, hi = first[0], uses[-1].end()
        depth, ok = d, True
        for c in s[lo:hi]:
            depth += (c == '{') - (c == '}')
            if depth < d: ok = False; break
        if not ok or _assigned(s, head, lo):
            continue
        # writes through any pointer of the member's name between first and last use would alias: skip
        if re.search(r'->\s*' + member + r'\s*=(?!=)', s):
            continue
        indent = re.match(r'\s*', t[first[0]:first[1]]).group(0)
        edits = [(first[0], first[0], indent + ty + ' kbc = ' + head + '->' + member + ';\n')]
        for u in uses:
            edits.append((u.start(), u.end(), 'kbc'))
        yield edits, key + ' (%d uses)' % len(uses)


def t_decl_swap(s, t, ctx):
    L = _lines(s)
    for (a0, a1, d0), (b0, b1, d1) in zip(L, L[1:]):
        if d0 != 1 or d1 != 1:
            continue
        x, y = DECL.match(s[a0:a1]), DECL.match(s[b0:b1])
        if not x or not y:
            continue
        if any(w.strip().split()[0] in KEYWORDS for w in (x.group(2), y.group(2))):
            continue
        if (x.group(6) and (_calls(x.group(6)) or y.group(3) in x.group(6))) or \
                (y.group(6) and (_calls(y.group(6)) or x.group(3) in y.group(6))):
            continue
        if ctx['is_c'] and (x.group(6) or y.group(6)):
            pass
        yield (a0, b1, t[b0:b1] + '\n' + t[a0:a1]), '%s <-> %s' % (x.group(3), y.group(3))


def _locals(s):
    for a0, a1, d in _lines(s):
        if d != 1:
            continue
        x = DECL.match(s[a0:a1])
        if x and x.group(2).strip().split()[0] not in KEYWORDS and len(x.group(3)) >= 2:
            yield x.group(3)


def _rename(s, t, ctx, longer):
    for name in _locals(s):
        new = ('kb_' + name) if longer else (name[:-1] + ('Q' if name[-1] != 'Q' else 'Z'))
        if re.search(r'\b' + new + r'\b', ctx['text']):
            continue
        edits = [(m.start(), m.end(), new) for m in re.finditer(r'(?<![\w.>])' + name + r'\b(?!\s*::)', s)]
        # skip member accesses written without this-> (a local shadowing nothing is the common case)
        yield edits, '%s -> %s' % (name, new)


def t_rename_local(s, t, ctx):
    return _rename(s, t, ctx, False)


def t_rename_local_longer(s, t, ctx):
    return _rename(s, t, ctx, True)


def t_not_to_eq0(s, t, ctx):
    for m in re.finditer(r'\b(if|while)\s*\(\s*!\s*(' + CHAIN + r'|' + IDENT + r')\s*\)', s):
        x = m.group(2)
        yield [(m.start(), m.end(), '%s (%s == 0)' % (m.group(1), t[m.start(2):m.end(2)]))], _norm(x)


def t_if_to_ne0(s, t, ctx):
    for m in re.finditer(r'\b(if|while)\s*\(\s*(' + CHAIN + r'|' + IDENT + r')\s*\)', s):
        if m.group(2) in ('TRUE', 'FALSE', 'true', 'false', '1', '0'):
            continue
        yield [(m.start(), m.end(), '%s (%s != 0)' % (m.group(1), t[m.start(2):m.end(2)]))], _norm(m.group(2))


def t_postinc_to_preinc(s, t, ctx):
    for m in re.finditer(r'(?m)^(\s*)(' + CHAIN + r'|' + IDENT + r')\s*(\+\+|--)\s*;', s):
        yield [(m.start(2), m.end(), m.group(3) + t[m.start(2):m.end(2)] + ';')], _norm(m.group(2))


def t_incr_to_addassign(s, t, ctx):
    for m in re.finditer(r'(?m)^(\s*)(' + CHAIN + r'|' + IDENT + r')\s*(\+\+|--)\s*;', s):
        yield [(m.start(2), m.end(), t[m.start(2):m.end(2)] + ' %s= 1;' % m.group(3)[0])], _norm(m.group(2))


def t_compound_expand(s, t, ctx):
    for m in re.finditer(r'(?m)^(\s*)(' + CHAIN + r'|' + IDENT + r')\s*([-+*|&^])=\s*([^;\n]+);', s):
        lv = t[m.start(2):m.end(2)]
        yield [(m.start(2), m.end(), '%s = %s %s (%s);' % (lv, lv, m.group(3), t[m.start(4):m.end(4)].strip()))], _norm(lv) + m.group(3)


def t_commute_operands(s, t, ctx):
    for m in re.finditer(r'(?<=[=(,?:<>!&|+\-\s])\s*(' + SIMPLE + r')\s*([*+])\s*(' + SIMPLE + r')(?=\s*[);,+\-<>=!&|?:\]])', s):
        pre = s[:m.start()].rstrip()
        post = s[m.end():].lstrip()
        op = m.group(2)
        if not pre or pre[-1] not in '=(,?:<>!&|+-' or (pre[-1] == '-' and op == '+') or pre.endswith(('->', '.')):
            continue
        if op == '+' and post[:1] in ('*', '/', '%'):
            continue
        if post.startswith(('->', '.', '[', '(')) or pre.endswith('return') and False:
            continue
        a, b = t[m.start(1):m.end(1)], t[m.start(3):m.end(3)]
        if a == b or a in KEYWORDS or b in KEYWORDS:
            continue
        yield [(m.start(1), m.end(3), '%s %s %s' % (b, op, a))], '%s%s%s' % (_norm(a), op, _norm(b))


def t_eq_operand_swap(s, t, ctx):
    for m in re.finditer(r'(?<=[(&|]\s)\s*(' + SIMPLE + r')\s*(==|!=)\s*(' + SIMPLE + r')(?=\s*[)&|])|(?<=[(&|])(' + SIMPLE + r')\s*(==|!=)\s*(' + SIMPLE + r')(?=\s*[)&|])', s):
        g = (1, 2, 3) if m.group(1) else (4, 5, 6)
        a, op, b = t[m.start(g[0]):m.end(g[0])], m.group(g[1]), t[m.start(g[2]):m.end(g[2])]
        yield [(m.start(g[0]), m.end(g[2]), '%s %s %s' % (b, op, a))], '%s%s%s' % (_norm(a), op, _norm(b))


def t_ternary_to_if(s, t, ctx):
    for m in re.finditer(r'(?m)^(\s*)(' + CHAIN + r'|' + IDENT + r')\s*=\s*([^?;=\n]+)\?([^:;?\n]+):([^;?\n]+);\s*$', s):
        if _calls(m.group(3)):
            pass
        g = lambda k: t[m.start(k):m.end(k)].strip()
        new = '%sif (%s) %s = %s; else %s = %s;' % (t[m.start(1):m.end(1)], g(3), g(2), g(4), g(2), g(5))
        yield [(m.start(), m.end(), new)], _norm(m.group(2))


def _match(s, i, o, c):
    d = 0
    for k in range(i, len(s)):
        if s[k] == o: d += 1
        elif s[k] == c:
            d -= 1
            if d == 0: return k
    return -1


def t_if_else_swap(s, t, ctx):
    for m in re.finditer(r'(?<![\w])if\s*\(', s):
        if re.search(r'else\s*$', s[:m.start()]):
            continue
        pc = _match(s, m.end() - 1, '(', ')')
        if pc < 0: continue
        k = pc + 1
        while k < len(s) and s[k].isspace(): k += 1
        if k >= len(s) or s[k] != '{': continue
        b1 = _match(s, k, '{', '}')
        e = re.match(r'\s*else\s*\{', s[b1 + 1:])
        if b1 < 0 or not e: continue
        k2 = b1 + 1 + e.end() - 1
        b2 = _match(s, k2, '{', '}')
        if b2 < 0: continue
        cond = t[m.end():pc]
        new = 'if (!(%s)) %s else %s' % (cond, t[k2:b2 + 1], t[k:b1 + 1])
        yield [(m.start(), b2 + 1, new)], _norm(cond)[:40]


def t_for_to_while(s, t, ctx):
    for m in re.finditer(r'(?<![\w])for\s*\(', s):
        pc = _match(s, m.end() - 1, '(', ')')
        if pc < 0: continue
        head = s[m.end():pc]
        parts = head.split(';')
        if len(parts) != 3 or not parts[0].strip() or not parts[1].strip() or not parts[2].strip():
            continue
        if re.match(r'\s*' + IDENT + r'\s+' + IDENT, parts[0]):
            continue                                  # declaration in the init clause
        k = pc + 1
        while k < len(s) and s[k].isspace(): k += 1
        if k >= len(s) or s[k] != '{': continue
        b = _match(s, k, '{', '}')
        if b < 0 or re.search(r'\bcontinue\b', s[k:b]): continue
        a0 = m.end()
        th = t[a0:pc].split(';')
        new = '%s; while (%s) %s %s; }' % (th[0].strip(), th[1].strip(), t[k:b].rstrip(), th[2].strip())
        yield [(m.start(), b + 1, new)], _norm(head)[:40]


def t_else_after_return(s, t, ctx):
    end = len(s) - 1                                 # final '}' of the body
    for m in re.finditer(r'(?<![\w])if\s*\(', s):
        pc = _match(s, m.end() - 1, '(', ')')
        if pc < 0: continue
        k = pc + 1
        while k < len(s) and s[k].isspace(): k += 1
        if k >= len(s) or s[k] != '{': continue
        b = _match(s, k, '{', '}')
        if b < 0 or b >= end: continue
        if not re.search(r'\breturn\b[^;]*;\s*$', s[k + 1:b]):
            continue
        depth = s[:m.start()].count('{') - s[:m.start()].count('}')
        if depth != 1 or re.match(r'\s*else\b', s[b + 1:]):
            continue
        rest = t[b + 1:end]
        if not rest.strip() or re.search(r'^\s*(' + IDENT + r'(?:\s*\*+\s*|\s+))' + IDENT + r'\s*[=;\[]', s[b + 1:end], re.M):
            continue                                  # declarations after the if would change scope
        yield [(b + 1, end, ' else {' + rest + '}\n')], _norm(t[m.end():pc])[:40]


def t_index_to_ptr(s, t, ctx):
    for m in re.finditer(r'(?<![\w.>\]])(' + IDENT + r')\s*\[\s*(' + IDENT + r'|\d+)\s*\](?!\s*\[)', s):
        if m.group(1) in KEYWORDS: continue
        yield [(m.start(), m.end(), '*(%s + (%s))' % (m.group(1), m.group(2)))], '%s[%s]' % (m.group(1), m.group(2))


ARG = r'(?:\*\s*)?' + r'(?:' + CHAIN + r'|' + IDENT + r')(?:\s*\[[^\]\n]*\])?'


def t_vec_copy_to_assign(s, t, ctx):
    for m in re.finditer(r'\bVEC_COPY\s*\(\s*(' + ARG + r')\s*,\s*(' + ARG + r')\s*\)\s*;?', s):
        a, b = t[m.start(1):m.end(1)], t[m.start(2):m.end(2)]
        yield [(m.start(), m.end(), '%s = %s;' % (a, b))], '%s=%s' % (_norm(a), _norm(b))


def t_vec_init_split(s, t, ctx):
    for m in re.finditer(r'\bVEC_INIT\s*\(\s*(' + ARG + r')\s*\)\s*;?', s):
        a = t[m.start(1):m.end(1)]
        yield [(m.start(), m.end(), '(%s).x = 0.0f; (%s).y = 0.0f; (%s).z = 0.0f;' % (a, a, a))], _norm(a)


EXIT = re.compile(r'\s*(?:return\b|RETURN_ERROR\w*\s*\(|goto\b|break\b|continue\b)')


def _if_stmt(s, k):
    """Parse `if (COND) STMT` at s[k] (sanitized). -> (cond_lo, cond_hi, stmt_lo, stmt_hi) or None.
    STMT is one exit statement, optionally in braces; no else may follow."""
    m = re.match(r'if\s*\(', s[k:])
    if not m:
        return None
    po = k + m.end() - 1
    pc = _match(s, po, '(', ')')
    if pc < 0:
        return None
    j = pc + 1
    while j < len(s) and s[j].isspace(): j += 1
    if j < len(s) and s[j] == '{':
        b = _match(s, j, '{', '}')
        inner = s[j + 1:b]
        if b < 0 or inner.count(';') != 1 or not EXIT.match(inner):
            return None
        end = b + 1
    else:
        if not EXIT.match(s[j:]):
            return None
        depth, e = 0, j
        while e < len(s):
            if s[e] == '(': depth += 1
            elif s[e] == ')': depth -= 1
            elif s[e] == ';' and depth == 0: break
            e += 1
        end = e + 1
    if re.match(r'\s*else\b', s[end:]):
        return None
    return po + 1, pc, j, end


def _top_or(s, lo, hi):
    """Split s[lo:hi] at top-level || -> list of (a, b) spans, or [] when there is no top-level ||."""
    parts, depth, start, k = [], 0, lo, lo
    while k < hi:
        c = s[k]
        if c == '(': depth += 1
        elif c == ')': depth -= 1
        elif c == '|' and s[k + 1:k + 2] == '|' and depth == 0:
            parts.append((start, k)); start = k + 2; k += 2; continue
        elif c == '&' and s[k + 1:k + 2] == '&' and depth == 0:
            return []                                # mixed && / || at top level: precedence makes splitting unsafe
        elif c == '?' and depth == 0:
            return []
        k += 1
    parts.append((start, hi))
    return parts if len(parts) > 1 else []


def t_split_or_guard(s, t, ctx):
    for m in re.finditer(r'(?<![\w])if\s*\(', s):
        if re.search(r'else\s*$', s[:m.start()]):
            continue
        p = _if_stmt(s, m.start())
        if not p:
            continue
        clo, chi, slo, shi = p
        parts = _top_or(s, clo, chi)
        if not parts:
            continue
        line = s.rfind('\n', 0, m.start()) + 1
        indent = re.match(r'[ \t]*', t[line:m.start()]).group(0) if t[line:m.start()].strip() == '' else ''
        stmt = t[slo:shi].strip()
        new = ('\n' + indent).join('if (%s)\n%s    %s' % (t[a:b].strip(), indent, stmt) for a, b in parts)
        yield [(m.start(), shi, new)], _norm(t[clo:chi])[:50]


def t_merge_guards(s, t, ctx):
    for m in re.finditer(r'(?<![\w])if\s*\(', s):
        if re.search(r'else\s*$', s[:m.start()]):
            continue
        p = _if_stmt(s, m.start())
        if not p:
            continue
        clo, chi, slo, shi = p
        n = re.match(r'\s*', s[shi:]).end() + shi
        q = _if_stmt(s, n)
        if not q:
            continue
        if _norm(s[slo:shi]).strip('{}') != _norm(s[q[2]:q[3]]).strip('{}'):
            continue
        new = 'if ((%s) || (%s))\n    %s' % (t[clo:chi].strip(), t[q[0]:q[1]].strip(), t[slo:shi].strip())
        yield [(m.start(), q[3], new)], _norm(t[clo:chi])[:25] + '|' + _norm(t[q[0]:q[1]])[:25]


def t_const_bump(s, t, ctx):
    for m in re.finditer(r'(?<=[=(,+\-*<>\s])([2-9]|[1-9]\d{1,3})(?=\s*[);,+\-*<>&|])', s):
        line_start = s.rfind('\n', 0, m.start()) + 1
        line = s[line_start:s.find('\n', m.start())]
        if re.match(r'\s*case\b', line) or '[' in line:
            continue
        yield [(m.start(), m.end(), str(int(m.group(1)) + 1))], m.group(1)


def t_cmp_relax(s, t, ctx):
    for m in re.finditer(r'(?<=[(&|\s])(' + SIMPLE + r')\s*<\s*(' + SIMPLE + r')(?=\s*[)&|;])', s):
        if re.search(r'<\s*$', s[:m.start()]): continue
        yield [(m.start(), m.end(), '%s <= %s' % (t[m.start(1):m.end(1)], t[m.start(2):m.end(2)]))], _norm(m.group(0))


FUNCS = {k: globals()['t_' + k] for k in TRANSFORMS if k != 'count_shift'}


# ------------------------------------------------------------------------------------------------
# compile + verify (process pool)

_W = {}


def _winit():
    import engverify, suites, agentlib as A
    engverify.ROOT = str(suites.oracle_root())
    A.configure('engine')
    _W['ev'] = engverify


def _compile_verify(job):
    """job: (tu_source, module, text_bytes, forced_include_text|None, expected, absent, ignore, want_symptoms)."""
    import compiler_kb as KB
    from vc5phase import _cmdline, _tu
    tu_src, module, text, fi, expected, absent, ignore, want = job
    man, tu = _tu(module, tu_src)
    env, cmd = _cmdline(man, tu, module)
    src = os.path.join(ROOT, tu['source'])
    d = tempfile.mkdtemp(prefix='vc5mine_')
    try:
        s = os.path.join(d, os.path.basename(src)); open(s, 'wb').write(text)
        extra = []
        if fi:
            fp = os.path.join(d, 'kbfill.h'); open(fp, 'w').write(fi); extra = ['/FI' + fp]
        obj = os.path.join(d, os.path.splitext(os.path.basename(src))[0] + '.obj')
        from build import run_compiler
        r = run_compiler(cmd + extra + ['/c', '/Fo' + obj, s], env=env, cwd=os.path.dirname(src),
                           capture_output=True, text=True, errors='replace')
        if r.returncode or not os.path.exists(obj):
            return {'compiled': False, 'error': r.stdout[-300:]}
        ob = os.path.basename(obj)
        image = _W['image'] if 'image' in _W and _W.get('module') == module else None
        import suites
        image = suites.input_path(man['modules'][module]['image'])
        res, _, _ = _W['ev'].verify(image, module, [obj], {(ob, f): v for f, v in expected.items()},
                                    {(ob, f) for f in absent}, {(ob, f) for f in ignore})
        status = {x['func']: x['status'] in STRICT for x in res if x['func'] not in ignore}
        rvas = {x['func']: int(x['rva'], 16) if isinstance(x.get('rva'), str) else x.get('rva')
                for x in res if x['status'] in STRICT and x.get('rva') is not None}
        sym = {}
        if isinstance(want, tuple):                  # repair mode: (rvas for symptoms, functions to measure bytes for)
            want, measure = want
            import scratch as S
            sym['_bytes'] = {}
            for f, rv in measure.items():
                if rv is not None and not status.get(f, False):
                    try:
                        sym['_bytes'][f] = S.compare(module, image, obj, f, rv, with_delta=False).get('differing_bytes')
                    except Exception:
                        sym['_bytes'][f] = None
        for f, rv in (want or {}).items():
            if rv is not None and not status.get(f, False):
                try:
                    sm = KB.symptoms_for(module, image, obj, f, rv)
                    if sm: sym[f] = sm
                except Exception as e:
                    sym[f] = {'error': str(e)[:200]}
        return {'compiled': True, 'status': status, 'symptoms': sym, 'rvas': rvas}
    finally:
        shutil.rmtree(d, ignore_errors=True)


# ------------------------------------------------------------------------------------------------
# driver

def _headers(man, tu):
    import agentlib as A
    try:
        inc = A.include_closure(A.ROOT, A.ROOT / tu['source'], A.tu_include_dirs(A.ROOT, man, tu))
    except Exception:
        inc = []
    out = []
    for h in inc:
        p = A.ROOT / h if not os.path.isabs(h) else h
        try: out.append(open(p, 'rb').read().decode('latin-1'))
        except OSError: pass
    return out


def split_of(tu_source):
    return 'test' if int(hashlib.sha256(tu_source.encode()).hexdigest(), 16) % 5 == 0 else 'train'


def plan(tus, transforms, max_sites):
    import agentlib as A, suites
    from compiler_kb import opt_of
    man = suites.manifest('engine', ROOT)
    jobs, meta = [], []
    for tu in man['translation_units']:
        if tus and not any(x.lower() in tu['source'].lower() for x in tus):
            continue
        path = os.path.join(ROOT, tu['source'])
        if not os.path.exists(path):
            continue
        raw = open(path, 'rb').read()
        text = raw.decode('latin-1')
        ctx = {'text': text, 'is_c': tu['source'].lower().endswith('.c'), 'headers': None}
        for module in tu['modules']:
            expected = {f: int(v, 16) for f, v in tu.get('functions', {}).get(module, {}).items()}
            if not expected:
                continue
            absent = list(tu.get('not_linked', {}).get(module, []))
            ignore = list(tu.get('ignore', {}).get(module, []))
            base = dict(tu=tu['source'], module=module, opt=opt_of(man['modules'][module]['cflags'] if not tu.get('cflags') else tu['cflags'].get(module, man['modules'][module]['cflags'])),
                        split=split_of(tu['source']))
            meta.append(dict(base, transform='baseline', target=None, site=None))
            jobs.append((tu['source'], module, raw, None, expected, absent, ignore, {}))
    return man, jobs, meta


def bodies(tu_source, expected):
    import agentlib as A
    text = open(os.path.join(ROOT, tu_source), 'rb').read().decode('latin-1')
    out = {}
    for f in expected:
        try:
            sp = A.function_spans(text, f)
        except Exception:
            sp = []
        if len(sp) == 1:
            out[f] = sp[0]
    return text, out


def run(a):
    import agentlib as A
    A.configure('engine')
    transforms = a.transform or list(TRANSFORMS)
    man, jobs, meta = plan(a.tu, transforms, a.max_sites)
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    t0 = time.time()
    with Pool(a.jobs, initializer=_winit) as pool:
        # 1. baselines, then count shifts (symptoms at the baseline-located RVAs)
        res = pool.map(_compile_verify, jobs, chunksize=1)
        baseline = {(m['tu'], m['module']): r for m, r in zip(meta, res)}
        rows, cj, cm = [], [], []
        if 'count_shift' in transforms:
            for m, j in zip(meta, jobs):
                if not baseline[(m['tu'], m['module'])].get('compiled'):
                    continue
                for k in COUNT_KS:
                    fi = ''.join('extern int kb_fill_%d;\n' % i for i in range(k))
                    cm.append(dict(m, transform='count_shift', site='K=%d' % k))
                    cj.append(j[:3] + (fi,) + j[4:7] + (baseline[(m['tu'], m['module'])]['rvas'],))
        res = pool.map(_compile_verify, cj, chunksize=1)
        for m, r, j in zip(cm, res, cj):
            b = baseline.get((m['tu'], m['module']))
            if not b or not b.get('compiled') or not r.get('compiled'):
                continue
            lost = [f for f, ok in b['status'].items() if ok and not r['status'].get(f)]
            gained = [f for f, ok in r['status'].items() if ok and not b['status'].get(f)]
            rows.append(dict(m, compiled=True, strict_before=sum(b['status'].values()), lost=lost, gained=gained,
                             symptoms={f: r['symptoms'][f] for f in lost if f in r['symptoms']}))
        print('baselines/count shifts: %d jobs, %.0fs' % (len(jobs), time.time() - t0), flush=True)
        # 2. source perturbations of baseline-strict function bodies
        pj, pm = [], []
        src_cache = {}
        for (tu_src, module), b in baseline.items():
            if not b.get('compiled'):
                continue
            tu = A.find_tu(man, tu_src) if False else next(t for t in man['translation_units'] if t['source'] == tu_src)
            expected = {f: int(v, 16) for f, v in tu.get('functions', {}).get(module, {}).items()}
            if tu_src not in src_cache:
                text, spans = bodies(tu_src, expected)
                ctx = {'text': text, 'is_c': tu_src.lower().endswith('.c'), 'headers': None}
                src_cache[tu_src] = (text, spans, ctx)
            text, spans, ctx = src_cache[tu_src]
            absent = list(tu.get('not_linked', {}).get(module, []))
            ignore = list(tu.get('ignore', {}).get(module, []))
            for f, (lo, hi) in spans.items():
                if not b['status'].get(f):
                    continue
                body = text[lo:hi]
                sb = A.sanitized(body)
                for name in transforms:
                    if name == 'count_shift':
                        continue
                    if name == 'direct_to_local' and ctx['headers'] is None:
                        ctx['headers'] = _headers(man, tu) + [text]
                    n = 0
                    try:
                        sites = list(FUNCS[name](sb, body, ctx))
                    except Exception as e:
                        sites = []
                    for edits, note in sites:
                        if n >= a.max_sites:
                            break
                        if isinstance(edits, tuple):
                            edits = [edits]
                        new_body = _apply(body, edits)
                        if new_body == body:
                            continue
                        n += 1
                        new_text = (text[:lo] + new_body + text[hi:]).encode('latin-1')
                        pm.append(dict(tu=tu_src, module=module, opt=None, split=split_of(tu_src), transform=name,
                                       target=f, site=note))
                        pj.append((tu_src, module, new_text, None, expected, absent, ignore, b['rvas']))
        opts = {(m['tu'], m['module']): m['opt'] for m in meta}
        for m in pm:
            m['opt'] = opts[(m['tu'], m['module'])]
        print('perturbations: %d' % len(pj), flush=True)
        done = 0
        with open(a.out, 'w') as out:
            for r in rows:
                out.write(json.dumps(r) + '\n')
            for m, r in zip(pm, pool.imap(_compile_verify, pj, chunksize=1)):
                done += 1
                if done % 500 == 0:
                    print('  %d/%d %.0fs' % (done, len(pj), time.time() - t0), flush=True)
                b = baseline[(m['tu'], m['module'])]
                row = dict(m, compiled=r.get('compiled', False))
                if r.get('compiled'):
                    st = r['status']
                    row['target_strict'] = bool(st.get(m['target']))
                    row['target_symptoms'] = r['symptoms'].get(m['target'])
                    lost = [g for g, ok in b['status'].items() if ok and g != m['target'] and not st.get(g)]
                    gained = [g for g, ok in st.items() if ok and not b['status'].get(g)]
                    row['collateral_lost'] = lost
                    row['collateral_gained'] = gained
                    row['collateral_symptoms'] = {g: r['symptoms'][g] for g in lost[:4] if g in r['symptoms']}
                else:
                    row['error'] = r.get('error')
                out.write(json.dumps(row) + '\n')
    print('done %.0fs -> %s' % (time.time() - t0, a.out))


def summary(path):
    rows = [json.loads(l) for l in open(path)]
    tab = collections.OrderedDict()
    for r in rows:
        if r['transform'] == 'count_shift':
            k = ('count_shift', r['opt'])
            t = tab.setdefault(k, collections.Counter())
            t['tu_runs'] += 1
            t['strict_funcs'] += r['strict_before']
            t['lost'] += len(r['lost'])
            for f, sm in r.get('symptoms', {}).items():
                for tag in sm.get('tags', []): t['tag:' + tag] += 1
            continue
        k = (r['transform'], r['opt'])
        t = tab.setdefault(k, collections.Counter())
        t['sites'] += 1
        if not r.get('compiled'):
            t['compile_fail'] += 1
            continue
        t['compiled'] += 1
        if r['target_strict']:
            t['inert_target'] += 1
        else:
            t['changed_target'] += 1
            for tag in (r.get('target_symptoms') or {}).get('tags', []): t['tag:' + tag] += 1
        if r.get('collateral_lost'):
            t['collateral'] += 1
    print('%-22s %-3s %6s %6s %7s %6s  top symptoms' % ('transform', 'opt', 'sites', 'cmpld', 'changed', 'coll'))
    for (name, opt), t in sorted(tab.items()):
        tags = sorted(((v, k[4:]) for k, v in t.items() if k.startswith('tag:')), reverse=True)[:6]
        if name == 'count_shift':
            print('%-22s %-3s runs=%d strict=%d lost=%d  %s' % (name, opt, t['tu_runs'], t['strict_funcs'], t['lost'],
                                                                ' '.join('%s:%d' % (k, v) for v, k in tags)))
            continue
        print('%-22s %-3s %6d %6d %6.1f%% %5.1f%%  %s' % (name, opt, t['sites'], t['compiled'],
              100.0 * t['changed_target'] / max(1, t['compiled']), 100.0 * t['collateral'] / max(1, t['compiled']),
              ' '.join('%s:%d' % (k, v) for v, k in tags)))


REPAIR_OUT = os.path.join(ROOT, 'build', 'vc5mine', 'repair.jsonl')
REPAIR_SKIP = ('count_shift', 'const_bump', 'cmp_relax')


def repair(a):
    """Apply KB transformations to functions that are NOT strict yet and measure byte deltas and TU side effects."""
    import agentlib as A
    A.configure('engine')
    transforms = a.transform or [t for t in TRANSFORMS if t not in REPAIR_SKIP]
    man, jobs, meta = plan(a.tu, [], a.max_sites)
    t0 = time.time()
    with Pool(a.jobs, initializer=_winit) as pool:
        res = pool.map(_compile_verify, [j[:7] + (({}, dict(j[4])),) for j in jobs], chunksize=1)
        base = {(m['tu'], m['module']): (r, j) for m, r, j in zip(meta, res, jobs)}
        pj, pm = [], []
        for tu_src in sorted({k[0] for k in base}):
            mods = [m for (t, m) in base if t == tu_src and base[(t, m)][0].get('compiled')]
            if not mods:
                continue
            targets = {}
            for mod in mods:
                r, j = base[(tu_src, mod)]
                for f, rv in j[4].items():
                    if not r['status'].get(f) and (a.func is None or any(x in f for x in a.func)):
                        targets.setdefault(f, {})[mod] = rv
            if not targets:
                continue
            text, spans = bodies(tu_src, targets)
            ctx = {'text': text, 'is_c': tu_src.lower().endswith('.c'), 'headers': None}
            tu = next(t for t in man['translation_units'] if t['source'] == tu_src)
            for f, per in targets.items():
                if f not in spans:
                    continue
                lo, hi = spans[f]
                body = text[lo:hi]
                sb = A.sanitized(body)
                for name in transforms:
                    if name == 'direct_to_local' and ctx['headers'] is None:
                        ctx['headers'] = _headers(man, tu) + [text]
                    try:
                        sites = list(FUNCS[name](sb, body, ctx))
                    except Exception:
                        sites = []
                    for n, (edits, note) in enumerate(sites[:a.max_sites]):
                        new_body = _apply(body, edits if isinstance(edits, list) else [edits])
                        if new_body == body:
                            continue
                        new_text = (text[:lo] + new_body + text[hi:]).encode('latin-1')
                        for mod in mods:
                            j = base[(tu_src, mod)][1]
                            pm.append(dict(tu=tu_src, module=mod, function=f, transform=name, site=note, variant='%s#%d' % (name, n)))
                            pj.append(j[:2] + (new_text,) + j[3:7] + (({}, {f: per[mod]} if mod in per else {}),))
        print('repair variants x images: %d (%.0fs)' % (len(pj), time.time() - t0), flush=True)
        with open(a.out, 'w') as out:
            for m, r in zip(pm, pool.imap(_compile_verify, pj, chunksize=1)):
                b = base[(m['tu'], m['module'])][0]
                row = dict(m, compiled=r.get('compiled', False))
                if r.get('compiled'):
                    st = r['status']
                    row['before'] = b['symptoms'].get('_bytes', {}).get(m['function']) if not b['status'].get(m['function']) else 0
                    row['after'] = 0 if st.get(m['function']) else r['symptoms'].get('_bytes', {}).get(m['function'])
                    row['strict'] = bool(st.get(m['function']))
                    row['lost'] = [g for g, ok in b['status'].items() if ok and not st.get(g)]
                    row['gained'] = [g for g, ok in st.items() if ok and not b['status'].get(g) and g != m['function']]
                out.write(json.dumps(row) + '\n')
    repair_summary(a.out)


def repair_summary(path, top=40):
    rows = [json.loads(l) for l in open(path)]
    var = collections.OrderedDict()
    for r in rows:
        if r.get('compiled'):
            var.setdefault((r['tu'], r['function'], r['variant']), []).append(r)
    scored = []
    for k, rr in var.items():
        if any(r['lost'] for r in rr):
            continue
        gain = sum((r['before'] or 0) - (r['after'] or 0) for r in rr if r.get('before') is not None and r.get('after') is not None)
        strict = sum(1 for r in rr if r['strict'] and r['before'])
        if gain > 0 or strict:
            scored.append((-strict, -gain, k, rr))
    scored.sort(key=lambda x: (x[0], x[1]))
    by_t = collections.Counter()
    for s, g, k, rr in scored:
        by_t[k[2].split('#')[0]] += 1
    print('improving variants without peer losses: %d; by transform %s' % (len(scored), dict(by_t)))
    for s, g, k, rr in scored[:top]:
        print('%2d strict %5d B  %-34s %-44s %s' % (-s, -g, k[2], k[1][:44], ' '.join('%s:%s->%s' % (r['module'][:6], r['before'], r['after']) for r in rr)))


CORPUS = os.path.join(ROOT, 'recon', 'knowledge', 'compiler', 'vc5_corpus.json')


def publish(path, out=CORPUS):
    """Compact derived corpus facts: per transform x mode counts (all splits) and the tag model (train split only)."""
    rows = [json.loads(l) for l in open(path)]
    stats, model = {}, {}
    for r in rows:
        if r['transform'] == 'count_shift':
            s = stats.setdefault('count_shift', {}).setdefault(r['opt'], collections.Counter())
            s['probes'] += 1; s['strict_functions'] += r['strict_before']; s['lost'] += len(r['lost'])
            for f, sm in (r.get('symptoms') or {}).items():
                if not sm.get('tags'): continue
                if r['split'] == 'train':
                    m = model.setdefault('count_shift', {}).setdefault(r['opt'], {'n': 0, 'tags': collections.Counter()})
                    m['n'] += 1; m['tags'].update(set(sm['tags']))
            continue
        s = stats.setdefault(r['transform'], {}).setdefault(r['opt'], collections.Counter())
        s['sites'] += 1
        if not r.get('compiled'):
            continue
        s['compiled'] += 1
        if r.get('collateral_lost'): s['collateral'] += 1
        if r.get('target_strict'):
            continue
        s['changed'] += 1
        tags = (r.get('target_symptoms') or {}).get('tags') or []
        if tags and r['split'] == 'train':
            m = model.setdefault(r['transform'], {}).setdefault(r['opt'], {'n': 0, 'tags': collections.Counter()})
            m['n'] += 1; m['tags'].update(set(tags))
    doc = {'kind': 'compiler-corpus', 'compiler': 'vc5',
           'generator': 'python scripts/vc5mine.py run && python scripts/vc5mine.py publish',
           'source': 'perturbations of strict engine functions (Client.exe /O2, Server.dll /O1); derived, regenerate rather than edit',
           'split': 'model = train TUs only (vc5mine.split_of); stats = all TUs',
           'transforms': TRANSFORMS,
           'stats': {t: {o: dict(c) for o, c in v.items()} for t, v in sorted(stats.items())},
           'model': {t: {o: {'n': m['n'], 'tags': dict(sorted(m['tags'].items()))} for o, m in v.items()} for t, v in sorted(model.items())}}
    with open(out, 'w', encoding='utf-8', newline='\n') as f:
        f.write(json.dumps(doc, indent=1, sort_keys=False) + '\n')
    print(out)


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest='cmd', required=True)
    s = sp.add_parser('run'); s.add_argument('--tu', nargs='*'); s.add_argument('--transform', nargs='*')
    s.add_argument('--jobs', type=int, default=max(1, (os.cpu_count() or 4) - 4)); s.add_argument('--max-sites', type=int, default=2)
    s.add_argument('--out', default=OUT)
    s = sp.add_parser('summary'); s.add_argument('file', nargs='?', default=OUT)
    sp.add_parser('list')
    s = sp.add_parser('publish'); s.add_argument('file', nargs='?', default=OUT)
    s = sp.add_parser('repair'); s.add_argument('--tu', nargs='*'); s.add_argument('--transform', nargs='*')
    s.add_argument('--func', nargs='*'); s.add_argument('--jobs', type=int, default=16); s.add_argument('--max-sites', type=int, default=4)
    s.add_argument('--out', default=REPAIR_OUT)
    s = sp.add_parser('repair-summary'); s.add_argument('file', nargs='?', default=REPAIR_OUT)
    a = ap.parse_args(argv)
    if a.cmd == 'run': run(a)
    elif a.cmd == 'summary': summary(a.file)
    elif a.cmd == 'publish': publish(a.file)
    elif a.cmd == 'repair': repair(a)
    elif a.cmd == 'repair-summary': repair_summary(a.file)
    else:
        for k, v in TRANSFORMS.items(): print('%-22s %s' % (k, v))


if __name__ == '__main__':
    main(sys.argv[1:])
