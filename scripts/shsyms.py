"""Feature extraction for Windows CE / Hitachi SH-4 PE images (machine 0x1a6), e.g. the KISS Psycho Circus
Dreamcast build (CLIENTDC.EXE: LithTech client + "MiniServ" server). Same feature vocabulary as
scripts/elfsyms.py / scripts/pefsyms.py so scripts/sibling_symbols.Aligner can align it to Blood II.

Usage:
  python scripts/shsyms.py [IMAGE ...]     (default: the KISS DC engine/game modules)
Output: build/sibling_symbols/sh_<name>.json (generated, git-ignored).

Function boundaries: the .pdata exception table (WinCE compressed entries: BeginAddress; PrologLen:8,
FuncLen:22 in 16-bit instructions, 32-bit flag, exception flag) -- every function the compiler emitted gets an
entry; call targets without an entry become extra starts.
Per function (linear sweep; PC-relative literal-pool words are skipped once referenced):
  strings    `mov.l @(d,PC),Rn` literal that points to an ASCII C string (or a UTF-16 string, decoded)
  calls      `bsr`/`bra` to a function start; `jsr/jmp @Rn` with Rn loaded from a literal = a function start
  fnptrs     literal = function start not used as a call target
  ext_calls  `jsr @Rm` where Rm = [IAT slot] (imports; COREDLL ordinals resolved through the disc's own
             0WINCEOS.BIN coredll export table, build/candidates/kiss_dc/coredll_ordinals.json); W-suffixed Win32
             names are mapped to their A form (Blood II is ANSI)
  globals    other in-image literal addresses in writable sections; data_refs: all of them
  consts     literal-pool words / `mov.w @(d,PC)` halfwords / `mov #imm` (|v| >= 16) that are not addresses
  floats     literal words moved to FPUL (`lds Rn,fpul`), `fmov.s @Rm` through a literal/mova address, and
             32-bit literals whose float reading is round (elfsyms.round_float_imm)
  files      __FILE__-style source paths referenced (X:\\...\\*.cpp|h, NAME.CPP prefixes) -> TU evidence
  errnames   identifier-like strings co-referenced with an LT/DE error token (RETURN_ERROR fnName)
TU per function: own path string (`dc_assert_file`, high); between two functions of the same file in link order
(`dc_assert_interpolated`, medium). The image has no symbols: `name` is synthetic (dc_<va>) unless a unique
RETURN_ERROR name is printed (then `errname`, still a Blood II-independent hypothesis).
"""
import collections, json, os, re, struct, sys

sys.path.insert(0, os.path.dirname(__file__))
import pefile
import elfsyms

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
DC = os.path.join(ROOT, 'build', 'candidates', 'kiss_dc')
OUT = os.path.join(ROOT, 'build', 'sibling_symbols')
DEFAULT = [os.path.join(DC, 'fs', 'APPLICATIONS', 'CLIENTDC.EXE'), os.path.join(DC, 'fs', 'APPLICATIONS', 'CSHELL.DLL'),
           os.path.join(DC, 'fs', 'APPLICATIONS', 'OBJECT.LTO'), os.path.join(DC, 'fs', 'DCMOVIE.DLL')]
PATHRE = re.compile(r'^(?:[A-Za-z]:\\|\.\.\\)[^:*?"<>|]*\.(?:cpp|c|h|hpp)$', re.I)
PREFRE = re.compile(r'^([A-Za-z_][A-Za-z0-9_]*\.(?:CPP|C|H))\s*[:\-]', re.I)
ERRTOK = re.compile(r'^(DE|LT|DD|DSERR|DERR|BIND|RES)_[A-Z0-9_]+$')
IDENT = re.compile(r'^[A-Za-z_~][A-Za-z0-9_]*(::[A-Za-z_~][A-Za-z0-9_]*)*$')


def coredll_ordinals(os_image):
    """COREDLL ordinal -> name from a WinCE ROM image (0WINCEOS.BIN): locate the export-name pointer array (longest
    run of pointers, at one constant file/VA delta, to identifier strings, found around the name 'memchr'), then
    the IMAGE_EXPORT_DIRECTORY whose AddressOfNames is that array."""
    d = open(os_image, 'rb').read()
    a = d.find(b'memchr\0')

    def name_at(off):
        if off < 0 or off >= len(d):
            return None
        e = d.find(b'\0', off)
        s = d[off:e]
        return s.decode() if re.fullmatch(rb'[A-Za-z_?@$][A-Za-z0-9_?@$]{0,80}', s) else None
    b = d.find(b'memcmp\0', a)
    c = d.find(b'memcpy\0', b)
    best = None
    w = lambda o: struct.unpack_from('<I', d, o)[0]
    for i in range(0, len(d) - 12, 4):          # pointers to memchr, memcmp, memcpy in a row
        x = w(i)
        if w(i + 4) - x != b - a or w(i + 8) - w(i + 4) != c - b:
            continue
        delta = x - a
        near = lambda o: abs(w(o) - x) < 0x20000     # the name strings are stored together
        j = i
        while j >= 4 and near(j - 4) and name_at(w(j - 4) - delta):
            j -= 4
        k, n = j, 0
        while k + 4 <= len(d) and near(k) and name_at(w(k) - delta):
            k += 4; n += 1
        if best is None or n > best[2]:
            best = (j, delta, n)
    if best is None:
        return {}
    j, delta, n = best
    for i in range(0, len(d) - 40, 4):
        if struct.unpack_from('<I', d, i + 32)[0] == j + delta:
            ch, ts, mj, mn, name, base, nf, nn, af, an, ao = struct.unpack_from('<IIHHIIIIIII', d, i)
            if nn != n:
                continue
            out = {}
            for q in range(nn):
                p = struct.unpack_from('<I', d, an - delta + 4 * q)[0] - delta
                out[struct.unpack_from('<H', d, ao - delta + 2 * q)[0] + base] = d[p:d.find(b'\0', p)].decode()
            return out
    return {}


def load_ordinals():
    p = os.path.join(DC, 'coredll_ordinals.json')
    if not os.path.exists(p) and os.path.exists(os.path.join(DC, 'fs', '0WINCEOS.BIN')):
        m = coredll_ordinals(os.path.join(DC, 'fs', '0WINCEOS.BIN'))
        json.dump({str(k): v for k, v in sorted(m.items())}, open(p, 'w'), indent=0)
    return {int(k): v for k, v in json.load(open(p)).items()} if os.path.exists(p) else {}


def ansi(name):
    if re.match(r'^[A-Z][A-Za-z0-9]+W$', name) and not name.endswith('NOW'):
        return name[:-1] + 'A'
    return name


def sx(v, bits):
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


def extract(path):
    pe = pefile.PE(path)
    base = pe.OPTIONAL_HEADER.ImageBase
    mem = pe.get_memory_mapped_image()
    size_img = pe.OPTIONAL_HEADER.SizeOfImage
    ords = load_ordinals()
    secs = [(s.Name.rstrip(b'\0').decode('latin-1'), s.VirtualAddress, s.VirtualAddress + max(s.Misc_VirtualSize, s.SizeOfRawData),
             s.Characteristics) for s in pe.sections]

    def sec(rva):
        for s in secs:
            if s[1] <= rva < s[2]:
                return s
        return None

    def in_img(va):
        return base + 0x1000 <= va < base + size_img

    def word(va):
        r = va - base
        return struct.unpack_from('<I', mem, r)[0] if 0 <= r <= len(mem) - 4 else None

    def cstring(va):
        r = va - base
        s = sec(r)
        if not s or s[3] & 0x20 or r >= len(mem):
            return None
        e = mem.find(b'\0', r, r + 512)
        if e > r + 1 and all(32 <= c < 127 or c in (9, 10, 13) for c in mem[r:e]):
            return mem[r:e].decode('latin-1')
        # UTF-16LE
        out = []
        q = r
        while q + 1 < len(mem) and len(out) < 256:
            ch = mem[q] | (mem[q + 1] << 8)
            if ch == 0:
                break
            if not (32 <= ch < 127 or ch in (9, 10, 13)):
                return None
            out.append(chr(ch))
            q += 2
        return ''.join(out) if len(out) >= 2 else None

    iat = {}
    for d in getattr(pe, 'DIRECTORY_ENTRY_IMPORT', []):
        dll = d.dll.decode('latin-1').lower()
        for i in d.imports:
            n = i.name.decode('latin-1') if i.name else (ords.get(i.ordinal) if dll == 'coredll.dll' else None) or '#%d' % i.ordinal
            iat[i.address] = '%s!%s' % (dll, ansi(n))
    exports = {}
    if hasattr(pe, 'DIRECTORY_ENTRY_EXPORT'):
        for s in pe.DIRECTORY_ENTRY_EXPORT.symbols:
            if s.name:
                exports[base + s.address] = s.name.decode('latin-1')

    # --- boundaries from .pdata
    pd = pe.OPTIONAL_HEADER.DATA_DIRECTORY[3]
    raw = pe.get_data(pd.VirtualAddress, pd.Size)
    pdata = {}
    for k in range(0, len(raw) - 7, 8):
        b, w = struct.unpack_from('<II', raw, k)
        if b:
            pdata[b] = {'prolog': w & 0xff, 'len': ((w >> 8) & 0x3fffff) * 2, 'exc': (w >> 31) & 1}
    text = next(s for s in secs if s[3] & 0x20)
    tstart, tend = base + text[1], base + text[1] + next(s.Misc_VirtualSize for s in pe.sections if s.Characteristics & 0x20)
    starts = set(pdata)
    # extra starts: bsr targets and literal words that point into .text at even addresses after a pdata function end
    for b, e in list(pdata.items()):
        pass

    def sweep(a0, a1):
        """Decoded instruction stream [(va, word)] skipping literal-pool entries referenced earlier."""
        lits, out = set(), []
        a = a0
        while a + 1 < a1:
            if a in lits:
                a += 2
                continue
            w = mem[a - base] | (mem[a - base + 1] << 8)
            out.append((a, w))
            hi = w >> 12
            if hi == 0xD:
                la = ((a & ~3) + 4 + (w & 0xff) * 4)
                lits.update((la, la + 2))
            elif hi == 0x9:
                lits.add(a + 4 + (w & 0xff) * 2)
            elif (w & 0xff00) == 0xC700:
                la = ((a & ~3) + 4 + (w & 0xff) * 4)
                lits.update((la, la + 2))
            a += 2
        return out

    # discover additional starts from direct call targets
    order = sorted(starts)
    bounds = {}
    for k, b in enumerate(order):
        e = b + pdata[b]['len']
        bounds[b] = e
    extra = set()
    for b in order:
        for a, w in sweep(b, bounds[b]):
            if w >> 12 == 0xB:
                t = a + 4 + sx(w & 0xfff, 12) * 2
                if tstart <= t < tend and t not in starts:
                    extra.add(t)
    # gaps between pdata functions also start functions (leaf code without entries)
    for k, b in enumerate(order):
        e = bounds[b]
        nxt = order[k + 1] if k + 1 < len(order) else tend
        g = (e + 3) & ~3
        while g < nxt and mem[g - base:g - base + 2] in (b'\x09\x00', b'\x00\x00'):
            g += 2
        if g + 4 <= nxt and e < nxt:
            extra.add(g)
    allst = sorted(starts | extra)
    funcs = []
    for k, b in enumerate(allst):
        nxt = allst[k + 1] if k + 1 < len(allst) else tend
        e = min(b + pdata[b]['len'], nxt) if b in pdata else nxt
        funcs.append([b, e])
    fstart = {b for b, _ in funcs}

    recs = {}
    callees_used = set()

    def string_start(v):
        r = v - base
        return r > 0 and mem[r - 1] == 0

    def addr_ref(rec, v, derived=False):
        if v in fstart:
            rec['_fnlits'].append(v)
            return
        if v in iat:
            return
        s = cstring(v) if string_start(v) else None
        if s is not None:
            rec['strings'].append(s)
            rec['string_addrs'].append(v)
            return
        if not derived:
            rec['data_refs'].append(v)
            st = sec(v - base)
            if st and st[3] & 0x80000000:
                rec['globals'].append(v)

    for b, e in funcs:
        rec = collections.defaultdict(list)
        reg = {}                     # register -> ('lit', value) | ('imp', name) | ('addr', literal address)
        ins = sweep(b, e)
        for a, w in ins:
            hi, n, m, lo = w >> 12, (w >> 8) & 0xf, (w >> 4) & 0xf, w & 0xf
            if hi == 0x7:            # add #imm,Rn: string pools are addressed as literal base + offset
                src = reg.get(n)
                if src and src[0] == 'lit' and in_img(src[1]):
                    v = (src[1] + sx(w & 0xff, 8)) & 0xffffffff
                    reg[n] = ('lit', v)
                    if in_img(v):
                        addr_ref(rec, v, derived=True)
                else:
                    reg.pop(n, None)
                continue
            if hi == 0x3 and lo == 0xC:   # add Rm,Rn
                s1, s2 = reg.get(n), reg.get(m)
                if s1 and s2 and s1[0] == 'lit' and s2[0] == 'lit' and (in_img(s1[1]) != in_img(s2[1])):
                    v = (s1[1] + s2[1]) & 0xffffffff
                    reg[n] = ('lit', v)
                    if in_img(v):
                        addr_ref(rec, v, derived=True)
                else:
                    reg.pop(n, None)
                continue
            if hi == 0xD:            # mov.l @(disp,PC),Rn
                la = (a & ~3) + 4 + (w & 0xff) * 4
                v = word(la)
                if v is None:
                    reg.pop(n, None)
                    continue
                reg[n] = ('lit', v)
                if in_img(v):
                    addr_ref(rec, v)
                else:
                    sv = sx(v, 32)
                    if abs(sv) >= 16:
                        rec['consts'].append(v & 0xffffffff)
                    fv = elfsyms.round_float_imm(v)
                    if fv:
                        rec['floats'].append(fv)
                continue
            if hi == 0x9:            # mov.w @(disp,PC),Rn
                v = sx(struct.unpack_from('<H', mem, a + 4 + (w & 0xff) * 2 - base)[0], 16)
                reg[n] = ('lit', v & 0xffffffff)
                if abs(v) >= 16:
                    rec['consts'].append(v & 0xffffffff)
                continue
            if hi == 0xE:            # mov #imm,Rn
                v = sx(w & 0xff, 8)
                reg[n] = ('lit', v & 0xffffffff)
                if abs(v) >= 16:
                    rec['consts'].append(v & 0xffffffff)
                continue
            if (w & 0xff00) == 0xC700:   # mova @(disp,PC),R0
                reg[0] = ('addr', (a & ~3) + 4 + (w & 0xff) * 4)
                continue
            if hi == 0x6 and lo == 0x2:  # mov.l @Rm,Rn
                src = reg.get(m)
                if src and src[0] == 'lit' and src[1] in iat:
                    reg[n] = ('imp', iat[src[1]])
                else:
                    reg.pop(n, None)
                continue
            if hi == 0x6 and lo == 0x3:  # mov Rm,Rn
                if m in reg:
                    reg[n] = reg[m]
                else:
                    reg.pop(n, None)
                continue
            if hi == 0x4 and (w & 0xff) in (0x0B, 0x2B):     # jsr / jmp @Rn
                src = reg.get(n)
                if src and src[0] == 'imp':
                    rec['ext_calls'].append(src[1])
                elif src and src[0] == 'lit' and src[1] in fstart:
                    if not (w & 0xff == 0x2B and b <= src[1] < e):
                        rec['calls'].append(src[1])
                        callees_used.add((b, src[1]))
                if (w & 0xff) == 0x0B:
                    for r_ in range(8):
                        reg.pop(r_, None)
                continue
            if hi == 0x4 and (w & 0xff) == 0x5A:   # lds Rm,FPUL
                src = reg.get(n)
                if src and src[0] == 'lit':
                    fv = elfsyms.fround(struct.unpack('<f', struct.pack('<I', src[1] & 0xffffffff))[0])
                    if fv and fv not in ('0', '1', '-1'):
                        rec['floats'].append(fv)
                continue
            if hi == 0xF and lo == 0x8:            # fmov.s @Rm,FRn
                src = reg.get(m)
                addr = src[1] if src and src[0] in ('addr', 'lit') else None
                if addr is not None and in_img(addr):
                    v = word(addr)
                    if v is not None:
                        fv = elfsyms.fround(struct.unpack('<f', struct.pack('<I', v))[0])
                        if fv:
                            rec['floats'].append(fv)
                continue
            if hi == 0xB:                          # bsr
                t = a + 4 + sx(w & 0xfff, 12) * 2
                if t in fstart:
                    rec['calls'].append(t)
                    callees_used.add((b, t))
                for r_ in range(8):
                    reg.pop(r_, None)
                continue
            if hi == 0xA:                          # bra (tail call when it leaves the function)
                t = a + 4 + sx(w & 0xfff, 12) * 2
                if t in fstart and not (b <= t < e):
                    rec['calls'].append(t)
                continue
            # destination-register clobber (coarse)
            if hi in (0x3, 0x5, 0x7) or (hi == 0x6) or (hi == 0x4 and lo not in (0x2, 0x3, 0x6, 0x7, 0xA, 0xE)) or \
                    (hi == 0x0 and lo in (0x2, 0x9, 0xA, 0xC, 0xD, 0xE)):
                reg.pop(n, None)
            elif hi in (0x8, 0xC):
                reg.pop(0, None)
        used_as_call = {t for (bb, t) in callees_used if bb == b}
        for v in rec.pop('_fnlits', []):
            if v not in used_as_call:
                rec['fnptrs'].append(v)
        recs[b] = (e, rec)

    # data words (function-pointer tables, command tables, vtables)
    words = []
    for sname, s0, s1, ch in secs:
        if ch & 0x20 or sname in ('.pdata', '.reloc'):
            continue
        for p in range(s0, min(s1, len(mem)) - 3, 4):
            v = struct.unpack_from('<I', mem, p)[0]
            if in_img(v):
                if v in fstart:
                    words.append([base + p, v, 'F', None])
                else:
                    s = cstring(v)
                    if s is not None:
                        words.append([base + p, v, 'S', s])

    F = []
    for b, e in funcs:
        _, rec = recs[b]
        f = {k: rec.get(k, []) for k in ('strings', 'string_addrs', 'floats', 'consts', 'ext_calls', 'calls', 'fnptrs', 'data_refs', 'globals')}
        f.update({'addr': b, 'size': e - b, 'pdata': b in pdata, 'name': exports.get(b) or 'dc_%x' % b, 'sig': None, 'bind': 'global'})
        f['demangled'] = f['name']
        f['names'] = [f['name']]
        f['disps'], f['data_syms'] = [], []
        f['files'] = sorted({s for s in f['strings'] if PATHRE.match(s)} |
                            {PREFRE.match(s).group(1).upper() for s in f['strings'] if PREFRE.match(s)})
        toks = [s for s in f['strings'] if ERRTOK.match(s)]
        f['errnames'] = sorted({s for s in f['strings'] if IDENT.match(s) and not ERRTOK.match(s) and len(s) > 3}) if toks else []
        F.append(f)
    # RETURN_ERROR names printed by exactly one function
    cnt = collections.Counter(n for f in F for n in f['errnames'])
    for f in F:
        u = [n for n in f['errnames'] if cnt[n] == 1]
        if len(f['errnames']) == 1 and u:
            f['errname'] = u[0]
            if f['name'].startswith('dc_'):
                f['name'] = f['demangled'] = u[0]
                f['names'] = [u[0]]
                f['name_evidence'] = 'dc_return_error_fnname'
    # TU: own path string, then interpolation between same-file functions in link order
    def norm_file(s):
        s = s.replace('/', '\\')
        m = re.search(r'\\Code\\(.*)$', s, re.I)
        return (m.group(1) if m else s.split('\\')[-1]).replace('..\\', '')
    own = [(k, {norm_file(x) for x in f['files'] if not x.lower().endswith('.h')}) for k, f in enumerate(F)]
    for k, fs in own:
        if len(fs) == 1:
            F[k]['tu'], F[k]['tu_evidence'], F[k]['tu_confidence'] = next(iter(fs)), 'dc_assert_file', 'high'
    marked = [(k, F[k]['tu']) for k in range(len(F)) if F[k].get('tu')]
    for (k1, t1), (k2, t2) in zip(marked, marked[1:]):
        if t1 == t2:
            for k in range(k1 + 1, k2):
                if not F[k].get('tu'):
                    F[k]['tu'], F[k]['tu_evidence'], F[k]['tu_confidence'] = t1, 'dc_assert_interpolated', 'medium'
    out = {'image': os.path.relpath(path, ROOT).replace('\\', '/'), 'base': base, 'functions': F, 'data_words': words,
           'vtables': [], 'imports': sorted(set(iat.values())), 'exports': exports,
           'n_pdata': len(pdata), 'n_extra_starts': len(extra)}
    os.makedirs(OUT, exist_ok=True)
    json.dump(out, open(os.path.join(OUT, 'sh_%s.json' % os.path.basename(path).lower()), 'w'))
    return out


def load(name):
    p = os.path.join(OUT, 'sh_%s.json' % name.lower())
    src = next((x for x in DEFAULT if os.path.basename(x).lower() == name.lower()), None)
    if not os.path.exists(p) or (src and os.path.getmtime(p) < max(os.path.getmtime(__file__), os.path.getmtime(src))):
        return extract(src)
    return json.load(open(p))


def main(argv):
    for p in argv or DEFAULT:
        r = extract(p)
        F = r['functions']
        print('%-14s functions %5d (pdata %d, extra %d) bytes %7d  strings-fns %4d ext-fns %4d call edges %6d fnptr-fns %4d '
              'files %d tu(high/med) %d/%d errnames %d data words %d' % (
                  os.path.basename(p), len(F), r['n_pdata'], r['n_extra_starts'], sum(f['size'] for f in F),
                  sum(1 for f in F if f['strings']), sum(1 for f in F if f['ext_calls']), sum(len(f['calls']) for f in F),
                  sum(1 for f in F if f['fnptrs']), len({x for f in F for x in f['files']}),
                  sum(1 for f in F if f.get('tu_confidence') == 'high'), sum(1 for f in F if f.get('tu_confidence') == 'medium'),
                  sum(1 for f in F if f.get('errname')), len(r['data_words'])))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
