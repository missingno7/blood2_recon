"""Optional sanitized-export copy-range primitives, retained from materialize_seeded.py.
Not used by historical builds or promotion.
"""
import difflib, glob, os, re

def wsnorm(l):
    return re.sub(r'\s+', ' ', l.strip())


def lines(path):
    """Split on \n only (str.splitlines would also split on \v, \f, \x1c...)."""
    t = open(path, encoding='latin-1', newline='').read()
    parts = t.split(chr(10))
    out = [p + chr(10) for p in parts[:-1]]
    if parts[-1]:
        out.append(parts[-1])
    return out


def udiff(a, b, fa, fb):
    """Unified diff that is valid for patch(1) also when a file lacks a final newline."""
    out = []
    for line in difflib.unified_diff(a, b, fa, fb):
        if line.startswith(('---', '+++', '@@')) or line.endswith('\n'):
            out.append(line)
        else:
            out.append(line + '\n')
            out.append('\\ No newline at end of file\n')
    return out


def find_base(repo, fname):
    hits = [p for p in glob.glob(os.path.join(repo, '**', '*'), recursive=True)
            if os.path.basename(p).lower() == fname.lower() and os.path.isfile(p)]
    return hits


def substantive(l):
    s = wsnorm(l)
    return len(s) >= 25 and not s.startswith(('//', '/*', '*'))


def copy_ops(a, b, extras=None):
    """Copy-range ops building b from base a: ["copy", i, j] copies base lines [i, j); ["copy", i, j, P]
    copies lines of the extra base file P (same base repository); ["text", [...]] is our text. Lines are
    matched modulo whitespace; matched lines take the base's exact text. No base text is stored (unlike
    a unified diff, whose context and '-' lines would carry it). A first, monotonic pass aligns b with a;
    a second pass replaces runs of our text that occur elsewhere in a (reordered code) or in an extra
    base by copies, so that our text holds only our own lines."""
    extras = extras or {}
    na, nb = [wsnorm(x) for x in a], [wsnorm(x) for x in b]
    ops = []
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, na, nb, autojunk=False).get_opcodes():
        if tag == 'equal':
            ops.append(['copy', i1, i2, j1])
        elif j2 > j1:
            ops.append(['text', j1, j2])
    # second pass over our text: longest runs found anywhere in the base or an extra base
    srcs = [(None, a)] + sorted(extras.items())
    where = {}
    for key, src in srcs:
        for i, x in enumerate(src):
            n = wsnorm(x)
            if n:
                where.setdefault(n, []).append((key, i))
    srcmap = dict(srcs)
    refined = []
    for op in ops:
        if op[0] == 'copy':
            refined.append(op)
            continue
        k, end, pend = op[1], op[2], op[1]
        while k < end:
            best = None
            for key, i in where.get(nb[k], ()):
                src = srcmap[key]
                r = 0
                while k + r < end and i + r < len(src) and wsnorm(src[i + r]) == nb[k + r]:
                    r += 1
                if best is None or r > best[2]:
                    best = (key, i, r)
            if best and any(substantive(x) for x in b[k:k + best[2]]):
                if pend < k:
                    refined.append(['text', pend, k])
                refined.append(['copyx', best[0], best[1], best[1] + best[2], k])
                k += best[2]
                pend = k
            else:
                k += 1
        if pend < end:
            refined.append(['text', pend, end])
    out = []
    for op in refined:
        if op[0] == 'text':
            t = list(b[op[1]:op[2]])
            if out and out[-1][0] == 'text':
                out[-1][1] += t
            else:
                out.append(['text', t])
            continue
        if op[0] == 'copy':
            key, i1, i2, j = None, op[1], op[2], op[3]
        else:
            key, i1, i2, j = op[1], op[2], op[3], op[4]
        src = srcmap[key]
        jend = j + (i2 - i1)
        # a base line without a final newline can only end the file
        tail = None
        if not src[i2 - 1].endswith('\n') and jend < len(b):
            x = b[jend - 1]
            tail = x if x.endswith('\n') else x + '\n'
            i2 -= 1
        if i2 > i1:
            out.append(['copy', i1, i2] + ([key] if key else []))
        if tail is not None:
            if out and out[-1][0] == 'text':
                out[-1][1].append(tail)
            else:
                out.append(['text', [tail]])
    return out


def apply_ops(a, ops, extras=None):
    out = []
    for op in ops:
        if op[0] == 'copy':
            src = a if len(op) == 3 else extras[op[3]]
            out += src[op[1]:op[2]]
        else:
            out += op[1]
    return out


