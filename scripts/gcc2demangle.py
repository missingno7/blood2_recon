"""Demangler for the pre-ABI-v3 GNU C++ mangling of GCC 2.x (g++ 2.95.2; "gnu" style of the old
libiberty cplus-dem.c), sufficient for the LithTech modules of the Shogo Linux port
(build/candidates/shogo_linux/bin/*.dll, *.ren).

Usage:
  python scripts/gcc2demangle.py SYMBOL...           demangle symbols
  python scripts/gcc2demangle.py --test NMFILE...    demangle every text symbol of `nm` dumps, report failures
Library:
  demangle(sym) -> dict or None   {'name' qualified name, 'class', 'method', 'kind' (function / method /
                                   ctor / dtor / operator / conversion / template_function / thunk / static_init),
                                   'params' [rendered types], 'variadic', 'const', 'demangled' full text,
                                   'nparams' explicit parameters (without this), 'is_member'}
  None for plain C names (and anything that does not parse completely).

Grammar handled: `name__[C|V|S]<class><args>` methods, `name__F<args>` free functions, `__<class><args>`
constructors, `_._<class>` / `_$_<class>` destructors, `__<op>__...` operators (incl. `__op<type>`
conversions), `name__H<n><targs>_[<class>]<args>_<ret>` template functions, `_GLOBAL_.I.` / `.D.` static
init/fini, `__thunk_<n>_<sym>`, `__tf<type>` / `__ti<type>` type-info functions; types: builtins with
U/S/C/V modifiers, P/R pointers and references, A<n>_ arrays, F<args>_<ret> function types, M pointers to
members, G (skipped), length-prefixed names, Q<n> / Q_<n>_ qualified names, t<len><name><n><args>
template classes (Z<type> type args, integral value args), X<i><l> template-parameter references, and the
argument back-references T<n> and N<count><n> (every argument, including expanded back-references, is
remembered; class of a member function is type 0, as in cplus-dem.c).
"""
import re
import sys

BUILTIN = {'v': 'void', 'c': 'char', 's': 'short', 'i': 'int', 'l': 'long', 'x': 'long long', 'f': 'float',
           'd': 'double', 'r': 'long double', 'b': 'bool', 'w': 'wchar_t', 'e': '...'}
OPS = {
    'nw': 'new', 'dl': 'delete', 'vn': 'new []', 'vd': 'delete []', 'as': '=', 'eq': '==', 'ne': '!=',
    'pl': '+', 'mi': '-', 'ml': '*', 'dv': '/', 'md': '%', 'apl': '+=', 'ami': '-=', 'aml': '*=', 'adv': '/=',
    'amd': '%=', 'vc': '[]', 'cl': '()', 'rf': '->', 'rm': '->*', 'lt': '<', 'gt': '>', 'le': '<=', 'ge': '>=',
    'nt': '!', 'aa': '&&', 'oo': '||', 'ad': '&', 'or': '|', 'er': '^', 'co': '~', 'ls': '<<', 'rs': '>>',
    'als': '<<=', 'ars': '>>=', 'aad': '&=', 'aor': '|=', 'aer': '^=', 'pp': '++', 'mm': '--', 'cm': ',',
    'min': '<?', 'max': '>?', 'cn': '?:', 'sz': 'sizeof',
}


class Fail(Exception):
    pass


class P:
    def __init__(self, s):
        self.s, self.i = s, 0
        self.typevec = []        # remembered argument types (rendered nodes)
        self.tparams = []        # template-function parameters (for X refs)

    def peek(self, n=1):
        return self.s[self.i:self.i + n]

    def eat(self, c):
        if self.s.startswith(c, self.i):
            self.i += len(c)
            return True
        return False

    def need(self, c):
        if not self.eat(c):
            raise Fail('expected %r at %d in %s' % (c, self.i, self.s))

    def number(self):
        m = re.match(r'\d+', self.s[self.i:])
        if not m:
            raise Fail('number expected at %d in %s' % (self.i, self.s))
        self.i += m.end()
        return int(m.group())

    def count(self):
        """cplus-dem get_count: one digit, or several digits terminated by '_'."""
        m = re.match(r'(\d)(\d+_)?', self.s[self.i:])
        if not m:
            raise Fail('count expected')
        if m.group(2):
            self.i += m.end()
            return int(m.group(1) + m.group(2)[:-1])
        self.i += 1
        return int(m.group(1))

    # ---- names
    def simple_name(self):
        n = self.number()
        name = self.s[self.i:self.i + n]
        if len(name) != n:
            raise Fail('short name')
        self.i += n
        return name

    def template_name(self):
        self.need('t')
        name = self.simple_name()
        n = self.count()
        args = []
        for _ in range(n):
            if self.eat('Z'):
                args.append(render(self.type()))
            else:
                t = self.type()              # value parameter: type code then value
                neg = self.eat('m')
                m = re.match(r'\d+_?', self.s[self.i:])
                if not m:
                    raise Fail('template value')
                self.i += m.end()
                v = m.group().rstrip('_')
                args.append(('-' if neg else '') + v)
        return '%s<%s>' % (name, ', '.join(args))

    def class_name(self):
        """<len><name> | t... | Q<n>... ; returns list of components."""
        c = self.peek()
        if c.isdigit():
            return [self.simple_name()]
        if c == 't':
            return [self.template_name()]
        if c == 'Q':
            self.i += 1
            if self.eat('_'):
                n = self.number(); self.need('_')
            else:
                n = int(self.peek()); self.i += 1
            comps = []
            for _ in range(n):
                comps.extend(self.class_name())
            return comps
        raise Fail('class name expected at %d in %s' % (self.i, self.s))

    # ---- types (nodes: ('b',name) ('cv',q,t) ('P',t) ('R',t) ('A',n,t) ('F',args,ret) ('M',cls,t))
    def type(self):
        c = self.peek()
        if c == '':
            raise Fail('eof in type')
        if c in 'CV' and self.peek(2)[1:] not in ('',):
            quals = []
            while self.peek() in ('C', 'V') and self.peek():
                quals.append('const' if self.peek() == 'C' else 'volatile'); self.i += 1
            return ('cv', ' '.join(quals), self.type())
        if c == 'P':
            self.i += 1
            return ('P', self.type())
        if c == 'R':
            self.i += 1
            return ('R', self.type())
        if c == 'A':
            self.i += 1
            m = re.match(r'(\d*)_', self.s[self.i:])
            if not m:
                raise Fail('array')
            self.i += m.end()
            return ('A', m.group(1), self.type())
        if c == 'F':
            self.i += 1
            args, var = self.arglist(func_type=True)
            self.need('_')
            return ('F', args + (['...'] if var else []), self.type())
        if c == 'M':
            self.i += 1
            cls = '::'.join(self.class_name())
            return ('M', cls, self.type())
        if c == 'O':
            self.i += 1
            cls = '::'.join(self.class_name()); self.need('_')
            return ('M', cls, self.type())
        if c == 'G':
            self.i += 1
            return self.type()
        if c == 'U':
            self.i += 1
            b = self.peek(); self.i += 1
            if b not in BUILTIN:
                raise Fail('unsigned')
            return ('b', 'unsigned ' + BUILTIN[b])
        if c == 'S':
            self.i += 1
            b = self.peek(); self.i += 1
            if b not in BUILTIN:
                raise Fail('signed')
            return ('b', 'signed ' + BUILTIN[b])
        if c == 'X':
            self.i += 1
            idx = int(self.peek()); self.i += 1
            lvl = int(self.peek()); self.i += 1
            if idx < len(self.tparams):
                return ('b', self.tparams[idx])
            return ('b', 'T%d' % idx)
        if c.isdigit() or c in 'tQ':
            return ('b', '::'.join(self.class_name()))
        if c in BUILTIN:
            self.i += 1
            return ('b', BUILTIN[c])
        raise Fail('type code %r at %d in %s' % (c, self.i, self.s))

    def arglist(self, func_type=False, stop=None):
        """Arguments up to end of string or `stop` ('_' for function types and template functions).
        Returns (rendered list, variadic)."""
        if func_type:
            stop = '_'
        out, var = [], False
        vec = [] if func_type else self.typevec
        while self.i < len(self.s) and (stop is None or self.peek() != stop):
            c = self.peek()
            if c in 'TN':
                self.i += 1
                r = self.count() if c == 'N' else 1
                t = self.count()
                src = vec if t < len(vec) else self.typevec
                if t >= len(src):
                    raise Fail('backref %d out of range in %s' % (t, self.s))
                for _ in range(r):
                    out.append(render(src[t])); vec.append(src[t])
                continue
            if c == 'e':
                self.i += 1
                var = True
                continue
            if c == 'v' and not out:
                self.i += 1
                continue
            t = self.type()
            vec.append(t)
            out.append(render(t))
        return out, var


def render(t, decl=''):
    k = t[0]
    if k == 'b':
        return t[1] + decl
    if k == 'cv':
        inner = t[2]
        if inner[0] == 'b':
            return '%s %s' % (t[1], inner[1]) + decl
        return render(inner, ' %s%s' % (t[1], decl))
    if k in ('P', 'R'):
        sym = '*' if k == 'P' else '&'
        if t[1][0] in ('A', 'F'):
            return render(t[1], '(%s%s)' % (sym, decl))
        return render(t[1], sym + decl)
    if k == 'A':
        return render(t[2], '%s[%s]' % (decl, t[1]))
    if k == 'F':
        return render(t[2], '%s(%s)' % (decl, ', '.join(t[1]) or 'void'))
    if k == 'M':
        return render(t[2], '(%s::*%s)' % (t[1], decl.lstrip('*')))
    raise Fail('render')


def _signature(p, name, kind):
    """Parse after the `__` separator."""
    const = volatile = static = False
    tparams = []
    if p.eat('H'):                       # template function
        n = p.count()
        for _ in range(n):
            if p.eat('Z'):
                tparams.append(render(p.type()))
            else:
                p.type(); m = re.match(r'm?\d+_?', p.s[p.i:]); p.i += m.end() if m else 0
                tparams.append(m.group() if m else '?')
        p.need('_')
        p.tparams = tparams
        kind = 'template_function' if kind == 'function' else kind
    while p.peek() in ('C', 'V', 'S') and p.peek():
        q = p.peek(); p.i += 1
        const |= q == 'C'; volatile |= q == 'V'; static |= q == 'S'
    cls = None
    if p.eat('F'):
        pass
    elif p.peek().isdigit() or p.peek() in ('t', 'Q'):
        comps = p.class_name()
        cls = '::'.join(comps)
        p.typevec.append(('b', cls))
    elif tparams:
        pass                              # free template function: args follow directly
    else:
        raise Fail('signature start %r in %s' % (p.peek(), p.s))
    if tparams:
        args, var = p.arglist(stop='_')
        # template functions end in _<return type>
        if not p.eat('_'):
            raise Fail('template ret')
        ret = render(p.type())
    else:
        args, var = p.arglist()
        ret = None
    if p.i != len(p.s):
        raise Fail('trailing %r' % p.s[p.i:])
    return cls, args, var, const, ret, tparams


def demangle(sym):
    try:
        return _demangle(sym)
    except (Fail, ValueError, IndexError, RecursionError):
        return None


def _finish(kind, cls, method, args, var, const, ret=None, tparams=None, extra=''):
    qual = (cls + '::' if cls else '') + method
    params = list(args)
    full = '%s%s(%s%s)%s' % (qual, '<%s>' % ', '.join(tparams) if tparams else '', ', '.join(params),
                              (', ...' if params else '...') if var else '', ' const' if const else '')
    if ret:
        full = ret + ' ' + full
    return {'name': qual, 'class': cls, 'method': method, 'kind': kind, 'params': params, 'variadic': var,
            'const': const, 'nparams': len(params), 'is_member': cls is not None, 'demangled': extra + full}


def _demangle(sym):
    s = sym.split('@')[0]
    for pre, what in (('_GLOBAL_.I.', 'global constructors keyed to '), ('_GLOBAL_$I$', 'global constructors keyed to '),
                      ('_GLOBAL_.D.', 'global destructors keyed to '), ('_GLOBAL_$D$', 'global destructors keyed to ')):
        if s.startswith(pre):
            inner = demangle(s[len(pre):])
            nm = inner['demangled'] if inner else s[len(pre):]
            return {'name': what + (inner['name'] if inner else nm), 'class': None, 'method': None, 'kind': 'static_init',
                    'params': [], 'variadic': False, 'const': False, 'nparams': 0, 'is_member': False, 'demangled': what + nm}
    m = re.match(r'__thunk_(\d+)_(.*)$', s)
    if m:
        inner = demangle(m.group(2))
        if not inner:
            return None
        d = dict(inner); d['kind'] = 'thunk'
        d['demangled'] = 'virtual function thunk (delta:-%s) for %s' % (m.group(1), inner['demangled'])
        return d
    if s.startswith('_._') or s.startswith('_$_'):
        p = P(s[3:])
        comps = p.class_name()
        if p.i != len(p.s):
            raise Fail('dtor trailing')
        cls = '::'.join(comps)
        base = comps[-1].split('<')[0]
        return _finish('dtor', cls, '~' + base, [], False, False)
    for pre, what in (('__tf', 'type_info function'), ('__ti', 'type_info node')):
        if s.startswith(pre) and len(s) > 4:
            p = P(s[4:])
            try:
                t = p.type()
            except (Fail, ValueError, IndexError):
                continue
            if p.i == len(p.s):
                r = render(t)
                return {'name': '%s for %s' % (what, r), 'class': None, 'method': None, 'kind': 'typeinfo', 'params': [],
                        'variadic': False, 'const': False, 'nparams': 0, 'is_member': False,
                        'demangled': '%s for %s' % (what, r)}
    if s.startswith('__'):
        rest = s[2:]
        # constructor: __<class><args>
        if rest[:1].isdigit() or rest[:1] in ('Q', 't'):
            try:
                p = P(rest)
                comps = p.class_name()
                cls = '::'.join(comps)
                p.typevec.append(('b', cls))
                args, var = p.arglist()
                if p.i != len(p.s):
                    raise Fail('ctor trailing')
                return _finish('ctor', cls, comps[-1].split('<')[0], args, var, False)
            except (Fail, ValueError, IndexError):
                pass
        # operators
        m = re.match(r'op(.*?)__(.*)$', rest)
        if m and rest.startswith('op'):
            # conversion operator: __op<type>__<sig>
            p = P(rest[2:])
            t = p.type()
            if p.s[p.i:p.i + 2] == '__':
                tname = render(t)
                p2 = P(p.s[p.i + 2:])
                cls, args, var, const, ret, tp = _signature(p2, 'operator ' + tname, 'conversion')
                return _finish('conversion', cls, 'operator ' + tname, args, var, const)
        for code in sorted(OPS, key=len, reverse=True):
            if rest.startswith(code + '__'):
                p = P(rest[len(code) + 2:])
                cls, args, var, const, ret, tp = _signature(p, 'operator' + OPS[code], 'operator')
                return _finish('operator', cls, 'operator' + (' ' if OPS[code][0].isalpha() else '') + OPS[code],
                               args, var, const, ret, tp)
    # general name__signature: try each "__" occurrence from the left (position > 0)
    idx = s.find('__', 1)
    while idx != -1:
        name = s[:idx]
        sig = s[idx + 2:]
        if sig and (sig[0].isdigit() or sig[0] in 'QtFCVSH'):
            try:
                p = P(sig)
                cls, args, var, const, ret, tp = _signature(p, name, 'function')
                kind = 'template_function' if tp else ('method' if cls else 'function')
                return _finish(kind, cls, name, args, var, const, ret, tp)
            except (Fail, ValueError, IndexError):
                pass
        idx = s.find('__', idx + 1)
    return None


def _test(paths):
    tot = ok = 0
    bad = []
    for path in paths:
        for line in open(path, encoding='latin-1'):
            parts = line.split()
            if len(parts) < 4 or parts[2] not in 'TtWw':
                continue
            sym = parts[3]
            if '__' not in sym[1:] and not sym.startswith('_._') and not sym.startswith('_$_'):
                continue                  # plain C name
            tot += 1
            d = demangle(sym)
            if d:
                ok += 1
            else:
                bad.append(sym)
    print('mangled text symbols %d, demangled %d, failed %d' % (tot, ok, len(bad)))
    for b in bad:
        print('  FAIL', b)


if __name__ == '__main__':
    if sys.argv[1:2] == ['--test']:
        _test(sys.argv[2:])
    else:
        for a in sys.argv[1:]:
            d = demangle(a)
            print(a, '->', d['demangled'] if d else '(not mangled / unparsed)')


# ----------------------------------------------------------------------------- CodeWarrior (PPC) variant
# Metrowerks CodeWarrior (Shogo Mac 2000/2001, build/candidates/shogo_mac) uses the cfront/ARM-style scheme
# with the same type codes: `name__<class>[C]F<args>` (methods; C = const), `name__F<args>` (free), `__ct__` /
# `__dt__` constructors/destructors, `__op<type>__` conversions, namespaces as classes (`atan2__3stdFff`),
# template arguments written inside the length-prefixed name (`27CMoArray<Uc,12DefaultCache>`), argument
# back-references T<n> / N<count><n> 1-based over the arguments only. Traceback names carry a leading '.'.

def _split_top(inner):
    parts, depth, cur = [], 0, ''
    for ch in inner:
        if ch == '<':
            depth += 1
        elif ch == '>':
            depth -= 1
        if ch == ',' and depth == 0:
            parts.append(cur); cur = ''
        else:
            cur += ch
    parts.append(cur)
    return parts


def cw_render_name(name):
    i = name.find('<')
    if i < 0 or not name.endswith('>'):
        return name
    out = []
    for p in _split_top(name[i + 1:-1]):
        try:
            q = PCW(p)
            t = q.type()
            out.append(render(t) if q.i == len(p) else p)
        except (Fail, ValueError, IndexError):
            out.append(p)
    return '%s<%s>' % (name[:i], ', '.join(out))


class PCW(P):
    def simple_name(self):
        return cw_render_name(P.simple_name(self))

    def arglist(self, func_type=False, stop=None):
        if func_type:
            stop = '_'
        out, var = [], False
        vec = []
        while self.i < len(self.s) and (stop is None or self.peek() != stop):
            c = self.peek()
            if c in 'TN':
                self.i += 1
                r = int(self.peek()) if c == 'N' else 1
                if c == 'N':
                    self.i += 1
                t = int(self.peek()) - 1; self.i += 1
                if not 0 <= t < len(vec):
                    raise Fail('cw backref')
                for _ in range(r):
                    out.append(render(vec[t])); vec.append(vec[t])
                continue
            if c == 'e':
                self.i += 1; var = True; continue
            if c == 'v' and not out:
                self.i += 1; continue
            t = self.type()
            vec.append(t); out.append(render(t))
        return out, var


def _split_cw(s):
    """name / signature split at the first '__' (outside template brackets) after the name."""
    start = 2 if s.startswith('__') else 1
    depth = 0
    for k in range(start, len(s) - 1):
        ch = s[k]
        if ch == '<':
            depth += 1
        elif ch == '>':
            depth -= 1
        elif depth == 0 and s[k:k + 2] == '__' and k > 0:
            sig = s[k + 2:]
            if sig[:1].isdigit() or sig[:1] in ('Q', 'F', 'C'):
                return s[:k], sig
    return None, None


def demangle_cw(sym):
    try:
        return _demangle_cw(sym)
    except (Fail, ValueError, IndexError, RecursionError):
        return None


def _demangle_cw(sym):
    s = sym.lstrip('.')
    if s.startswith('__sinit_'):
        return {'name': s, 'class': None, 'method': s, 'kind': 'static_init', 'params': [], 'variadic': False, 'const': False,
                'nparams': 0, 'is_member': False, 'demangled': 'static initialisation of ' + s[8:]}
    name, sig = _split_cw(s)
    if name is None:
        return None
    p = PCW(sig)
    cls = None
    if p.peek().isdigit() or p.peek() == 'Q':
        cls = '::'.join(p.class_name())
    const = p.eat('C')
    if not p.eat('F'):
        return None                        # data member or unsupported
    args, var = p.arglist()
    if p.i != len(p.s):
        raise Fail('trailing')
    base = cls.split('::')[-1].split('<')[0] if cls else None
    kind = 'method' if cls else 'function'
    if name == '__ct' and cls:
        method, kind = base, 'ctor'
    elif name == '__dt' and cls:
        method, kind = '~' + base, 'dtor'
    elif name.startswith('__op') and len(name) > 4:
        q = PCW(name[4:]); method, kind = 'operator ' + render(q.type()), 'conversion'
    elif name.startswith('__') and name[2:] in OPS:
        op = OPS[name[2:]]
        method, kind = 'operator' + (' ' if op[0].isalpha() else '') + op, 'operator'
    else:
        method = cw_render_name(name)
        if '<' in name and not cls:
            kind = 'template_function'
    if cls == 'std':                       # namespace, not a class
        d = _finish(kind if kind != 'method' else 'function', None, 'std::' + method, args, var, const)
        d['is_member'] = False
        return d
    return _finish(kind, cls, method, args, var, const)
