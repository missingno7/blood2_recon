"""Compare COFF objects section by section with symbolic relocations.

Usage:
  python scripts/objcompare.py REF CAND [--member SUBSTR] [--verbose] [--show-debug] [--json OUT]
     REF / CAND: .obj, .lib or a directory of .obj files.  Objects are paired by base name
     (case-insensitive, path stripped: ".\\Release\\Foo.obj" pairs with "Foo.obj").

Sections are identified independently of their index:
  * COMDAT sections by their COMDAT symbol (e.g. ?Render@CFoo@@UAEXPAUHSURFACE_t@@@Z, ??_7CFoo@@6B@,
    ??_C@_0BA@... string literals);
  * associative sections (.debug$S/.debug$F/.xdata/.pdata attached to a COMDAT) by name + owner;
  * other sections by name + ordinal among sections of that name;
  * a non-COMDAT code section holding several functions is additionally compared per function.
Every relocation is compared by (offset, type, target) where the target is normalised:
  external / global symbols by name; section symbols and compiler-local labels ($T1234, $L5678,
  $SG90 ...) by the identity of the section they live in plus their offset in it, so different
  internal counters do not count as differences.  The relocated field's bytes are masked out (the
  addend stored in them is compared separately, since it is part of the code meaning).
Classes: code (executable sections), data (.rdata/.data/.bss and COMDAT data), debug (.debug$*),
meta (.drectve).  Line-number tables are compared for code sections (reported, never decisive).

Result per section: EXACT, DIFF (with the first differing offset/reason), ONLY_REF, ONLY_CAND.
Exit status 0 if every code+data section is EXACT.

As a module: compare_objects(ref_bytes, cand_bytes) -> dict
"""
import argparse, json, os, re, struct, sys

sys.path.insert(0, os.path.dirname(__file__))
import coff

FIXLEN = {0x06: 4, 0x07: 4, 0x14: 4, 0x0A: 2, 0x0B: 4, 0x09: 4}
LOCAL_RE = re.compile(r'^\$(T|L|SG|S|E|M|_)\w*\d+$')


class Obj:
    def __init__(self, data):
        self.o = o = coff.CoffObj(data)
        self.data = data
        nsec = len(o.sections)
        self.symptr = struct.unpack_from('<I', data, 8)[0]
        self.byidx = {s['index']: s for s in o.symbols}
        # COMDAT info from the section symbols' aux records
        self.comdat = {}      # sec idx (0-based) -> (selection, assoc sec idx or None)
        for s in o.symbols:
            if s['class'] == 3 and s['naux'] and s['value'] == 0 and s['section'] > 0 and s['name'].startswith('.'):
                i = s['section'] - 1
                if not (o.sections[i]['flags'] & 0x1000):
                    continue
                aux = data[self.symptr + (s['index'] + 1) * 18:self.symptr + (s['index'] + 2) * 18]
                num, sel = struct.unpack_from('<H', aux, 12)[0], aux[14]
                self.comdat[i] = (sel, num - 1 if sel == 5 else None)
        # COMDAT symbol per section: first non-section symbol defined in it (after its section symbol)
        self.comdat_sym = {}
        for s in o.symbols:
            i = s['section'] - 1
            if s['section'] > 0 and i in self.comdat and self.comdat[i][0] != 5 and i not in self.comdat_sym:
                if not (s['class'] == 3 and s['name'].startswith('.') and s['value'] == 0):
                    self.comdat_sym[i] = s['name']
        # keys
        self.key = {}
        counts = {}
        for i, sec in enumerate(o.sections):
            if i in self.comdat and self.comdat[i][0] != 5:
                self.key[i] = self.comdat_sym.get(i, '%s#comdat%d' % (sec['name'], i))
        for i, sec in enumerate(o.sections):
            if i in self.key:
                continue
            if i in self.comdat and self.comdat[i][0] == 5:
                continue
            n = counts.get(sec['name'], 0)
            counts[sec['name']] = n + 1
            self.key[i] = '%s[%d]' % (sec['name'], n)
        for i, sec in enumerate(o.sections):
            if i in self.comdat and self.comdat[i][0] == 5:
                owner = self.key.get(self.comdat[i][1], '?')
                n = counts.get((sec['name'], owner), 0)
                counts[(sec['name'], owner)] = n + 1
                self.key[i] = '%s<%s>%s' % (sec['name'], owner, '' if n == 0 else '[%d]' % n)

    def klass(self, i):
        s = self.o.sections[i]
        if s['name'].startswith('.debug'):
            return 'debug'
        if s['name'] == '.drectve':
            return 'meta'
        if s['flags'] & 0x20:
            return 'code'
        return 'data'

    def target(self, symidx):
        s = self.byidx.get(symidx)
        if s is None:
            return '#%d' % symidx
        name = s['name']
        if s['section'] > 0 and (s['class'] == 3 or LOCAL_RE.match(name)):
            return '%s+%#x' % (self.key[s['section'] - 1], s['value'])
        return name

    def relocs(self, i):
        out = []
        data = self.o.section_data(i)
        for va, si, typ in self.o.relocs(i):
            n = FIXLEN.get(typ, 4)
            add = int.from_bytes(data[va:va + n], 'little', signed=True) if va + n <= len(data) else None
            out.append((va, typ, self.target(si), add))
        return out

    def masked(self, i):
        data = bytearray(self.o.section_data(i))
        for va, si, typ in self.o.relocs(i):
            for k in range(FIXLEN.get(typ, 4)):
                if va + k < len(data):
                    data[va + k] = 0
        return bytes(data)

    def functions(self, i):
        fn = sorted((s['value'], s['name']) for s in self.o.symbols
                    if s['section'] == i + 1 and s['type'] == 0x20 and s['class'] in (2, 3))
        return fn

    def linenos(self, i):
        sec = self.o.sections[i]
        # characteristics / line number pointer are not kept by coff.py; re-read the header
        off = 20 + struct.unpack_from('<H', self.data, 16)[0] + i * 40
        lnptr, nln = struct.unpack_from('<I', self.data, off + 28)[0], struct.unpack_from('<H', self.data, off + 34)[0]
        out = []
        for k in range(nln):
            a, ln = struct.unpack_from('<IH', self.data, lnptr + k * 6)
            out.append((a if ln else 'fn', ln))
        return out


def compare_section(A, ia, B, ib):
    sa, sb = A.o.sections[ia], B.o.sections[ib]
    res = {'size_ref': sa['size'], 'size_cand': sb['size']}
    reasons = []
    if (sa['flags'] & ~0x00000000) != sb['flags']:
        reasons.append('flags %#x != %#x' % (sa['flags'], sb['flags']))
    ma, mb = A.masked(ia), B.masked(ib)
    if sa['size'] != sb['size']:
        reasons.append('size %d != %d' % (sa['size'], sb['size']))
    n = min(len(ma), len(mb))
    first = next((k for k in range(n) if ma[k] != mb[k]), None)
    if first is not None:
        reasons.append('bytes differ at %#x' % first)
        res['first_diff'] = first
    ra, rb = A.relocs(ia), B.relocs(ib)
    if ra != rb:
        for x, y in zip(ra + [None] * len(rb), rb + [None] * len(ra)):
            if x != y:
                reasons.append('reloc %s != %s' % (fmt_rel(x), fmt_rel(y)))
                break
    if A.klass(ia) == 'code':
        la, lb = A.linenos(ia), B.linenos(ib)
        res['lines_equal'] = la == lb
    res['status'] = 'EXACT' if not reasons else 'DIFF'
    res['reasons'] = reasons
    return res


def fmt_rel(r):
    if r is None:
        return '<none>'
    va, typ, tgt, add = r
    return '@%#x %s %s%+d' % (va, {6: 'DIR32', 7: 'DIR32NB', 0x14: 'REL32', 0xA: 'SECTION', 0xB: 'SECREL'}.get(typ, typ), tgt, add or 0)


def compare_objects(ref, cand):
    A, B = Obj(ref), Obj(cand)
    ka = {A.key[i]: i for i in A.key}
    kb = {B.key[i]: i for i in B.key}
    rows = []
    for k in list(ka) + [k for k in kb if k not in ka]:
        if k in ka and k in kb:
            r = compare_section(A, ka[k], B, kb[k])
            r['class'] = A.klass(ka[k])
        elif k in ka:
            r = {'status': 'ONLY_REF', 'class': A.klass(ka[k]), 'size_ref': A.o.sections[ka[k]]['size'], 'reasons': []}
        else:
            r = {'status': 'ONLY_CAND', 'class': B.klass(kb[k]), 'size_cand': B.o.sections[kb[k]]['size'], 'reasons': []}
        r['key'] = k
        rows.append(r)
        # per-function split for multi-function non-COMDAT code sections
        if k in ka and k in kb and r['class'] == 'code' and r['status'] != 'EXACT':
            fa, fb = A.functions(ka[k]), B.functions(kb[k])
            if len(fa) > 1:
                r['functions'] = compare_functions(A, ka[k], fa, B, kb[k], fb)
    # symbol-level comparison (defined/external names, ignoring compiler-local labels)
    def names(X):
        return sorted(set(s['name'] for s in X.o.symbols if s['class'] == 2 and not LOCAL_RE.match(s['name'])))
    na, nb = names(A), names(B)
    summary = {}
    for r in rows:
        c = summary.setdefault(r['class'], {'sections': 0, 'exact': 0, 'bytes': 0, 'exact_bytes': 0})
        c['sections'] += 1
        c['bytes'] += r.get('size_ref', 0)
        if r['status'] == 'EXACT':
            c['exact'] += 1
            c['exact_bytes'] += r.get('size_ref', 0)
        if 'lines_equal' in r:
            c['lines_equal'] = c.get('lines_equal', 0) + bool(r['lines_equal'])
    return {'rows': rows, 'summary': summary, '_objs': (A, B, ka, kb),
            'symbols_only_ref': [n for n in na if n not in nb], 'symbols_only_cand': [n for n in nb if n not in na],
            'drectve_equal': A.o.section_data(0) == B.o.section_data(0) if A.o.sections and B.o.sections else None}


def compare_functions(A, ia, fa, B, ib, fb):
    out = []
    da, db = A.masked(ia), B.masked(ib)
    ends_a = {n: (v, (fa[k + 1][0] if k + 1 < len(fa) else len(da))) for k, (v, n) in enumerate(fa)}
    ends_b = {n: (v, (fb[k + 1][0] if k + 1 < len(fb) else len(db))) for k, (v, n) in enumerate(fb)}
    for n, (s0, e0) in ends_a.items():
        if n not in ends_b:
            out.append({'func': n, 'status': 'ONLY_REF'})
            continue
        s1, e1 = ends_b[n]
        ok = da[s0:e0] == db[s1:e1]
        if ok:
            ra = [(va - s0, t, g, a) for va, t, g, a in A.relocs(ia) if s0 <= va < e0]
            rb = [(va - s1, t, g, a) for va, t, g, a in B.relocs(ib) if s1 <= va < e1]
            ok = ra == rb
        out.append({'func': n, 'status': 'EXACT' if ok else 'DIFF', 'size': e0 - s0})
    return out


def listing(X, i):
    import objdis
    rel = {va: X.target(si) for va, si, typ in X.o.relocs(i)}
    out = []
    for off, sz, b, txt in objdis.disasm_section(X.o, i):
        t = txt.split('    ;')[0]
        tg = [rel[k] for k in range(off, off + sz) if k in rel]
        if tg:
            if t.startswith('call') or t.startswith('jmp'):
                t = t.split()[0] + ' ' + tg[0]
            else:
                t += '    ; ' + ', '.join(tg)
        out.append('%04x %s' % (off, t))
    while out and out[-1].endswith(' nop '):
        out.pop()
    return out


def print_diff(A, ia, B, ib):
    import difflib
    if A.o.sections[ia]['name'] == '.debug$S':
        import objdis
        la = ['     ' + l for l in objdis.cv_text(A.o.section_data(ia))]
        lb = ['     ' + l for l in objdis.cv_text(B.o.section_data(ib))]
    else:
        la = listing(A, ia)
        lb = listing(B, ib)
    strip = lambda l: l[5:]
    sm = difflib.SequenceMatcher(None, [strip(x) for x in la], [strip(x) for x in lb], autojunk=False)
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal':
            continue
        for x in la[i1:i2]:
            print('        - ' + x)
        for x in lb[j1:j2]:
            print('        + ' + x)
        print('        ' + '-' * 40)


def load(path):
    if os.path.isdir(path):
        return [(n, open(os.path.join(path, n), 'rb').read()) for n in sorted(os.listdir(path)) if n.lower().endswith('.obj')]
    data = open(path, 'rb').read()
    if data[:8] == b'!<arch>\n':
        return coff.read_archive(data)
    return [(path, data)]


def base(n):
    return os.path.basename(n.replace('\\', '/')).lower()


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('ref'); ap.add_argument('cand')
    ap.add_argument('--member'); ap.add_argument('--verbose', '-v', action='store_true')
    ap.add_argument('--show-debug', action='store_true'); ap.add_argument('--json')
    ap.add_argument('--diff', action='store_true', help='print a disassembly diff of differing code sections')
    a = ap.parse_args(argv)
    R = {base(n): (n, d) for n, d in load(a.ref)}
    C = {base(n): (n, d) for n, d in load(a.cand)}
    allres, bad = {}, 0
    tot = {}
    for k in sorted(R):
        if a.member and a.member.lower() not in k:
            continue
        if k not in C:
            print('%-28s MISSING in candidate' % k)
            bad += 1
            continue
        res = compare_objects(R[k][1], C[k][1])
        allres[k] = res
        s = res['summary']
        parts = []
        for cl in ('code', 'data', 'debug', 'meta'):
            if cl in s:
                c = s[cl]
                parts.append('%s %d/%d (%d/%d B)' % (cl, c['exact'], c['sections'], c['exact_bytes'], c['bytes']))
                if 'lines_equal' in c:
                    parts.append('lines %d/%d' % (c['lines_equal'], c['sections']))
                t = tot.setdefault(cl, [0, 0, 0, 0])
                t[0] += c['exact']; t[1] += c['sections']; t[2] += c['exact_bytes']; t[3] += c['bytes']
        ok = all(r['status'] == 'EXACT' for r in res['rows'] if r['class'] in ('code', 'data'))
        bad += not ok
        print('%-28s %-5s %s' % (k, 'EXACT' if ok else 'DIFF', ' | '.join(parts)))
        for r in res['rows']:
            if r['status'] == 'EXACT' and not a.verbose:
                continue
            if r['class'] == 'debug' and not a.show_debug:
                continue
            ln = '' if r.get('lines_equal', True) else ' [line numbers differ]'
            print('    %-6s %-9s %-60s %s%s' % (r['class'], r['status'], r['key'][:60], '; '.join(r['reasons'][:3]), ln))
            for f in r.get('functions', []):
                if f['status'] != 'EXACT' or a.verbose:
                    print('             %-9s %s' % (f['status'], f['func']))
            if a.diff and r['status'] == 'DIFF' and (r['class'] == 'code' or r['key'].startswith('.debug$S')):
                A, B, ka, kb = res['_objs']
                print_diff(A, ka[r['key']], B, kb[r['key']])
        if res['symbols_only_ref'] or res['symbols_only_cand']:
            print('    symbols only in ref: %s' % res['symbols_only_ref'][:8])
            print('    symbols only in cand: %s' % res['symbols_only_cand'][:8])
    for k in sorted(C):
        if k not in R and (not a.member or a.member.lower() in k):
            print('%-28s EXTRA in candidate' % k)
    print('TOTAL ' + ' | '.join('%s %d/%d sections, %d/%d bytes' % (cl, t[0], t[1], t[2], t[3]) for cl, t in tot.items()))
    if a.json:
        for v in allres.values():
            v.pop('_objs', None)
        json.dump(allres, open(a.json, 'w'), indent=1)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
