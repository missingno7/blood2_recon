"""Structure extraction for the symbolised Shogo Mac (PowerPC, Metrowerks CodeWarrior) PEF fragments:
build/candidates/shogo_mac/engine/*.pef (one statically linked application: client + server + engine + Shogo game
code) and *_SW-Renderer.out.pef (software renderer). Same per-function schema as scripts/elfsyms.py so that
scripts/sibling_symbols.py can align either sibling to Blood II.

Usage:
  python scripts/pefsyms.py [BUILD ...]     (default: retail10_2000-11_Shogo retail10_2000-10_SW-Renderer.out)
Input:  build/candidates/shogo_mac/engine/<BUILD>.pef; function boundaries and names from the PPC traceback
        tables (same scan as scripts/pef_tbnames.py, start = end-of-code - code length).
Output: build/sibling_symbols/pef_<BUILD>.json (generated working data).
Library: load(build) -> dict.

PEF handling: container header and section table; pattern-initialised data (pidata) unpacked; loader section:
imported libraries/symbols, relocation instruction stream interpreted (RelocBySectC/D, TVector12/8, VTable8,
ImportRun, SmByImport, SmSetSectC/D, SmBySection, IncrPosition, SmRepeat, SetPosition, LgByImport, LgRepeat,
LgSetOrBySection) so that every relocated data word is known to be a code pointer, a data pointer or an import.
The TOC (r2) is the second word of the main transition vector. Features per function:
  strings  `lwz rX,d(r2)` loads a TOC entry pointing at a C string (also string pools: `addi rY,rX,k` from such
           a register); data-pointer entries at a transition vector -> fnptrs; other data pointers -> globals
  floats   `lfs/lfd` from a TOC entry (or via a register holding a data pointer)
  consts   li / lis+ori/addi (combined) / cmpwi / cmplwi / andi. / mulli / subfic immediates (|v| >= 16)
  disps    load/store displacements off registers other than r1/r2
  calls    `bl` / tail `b` to function starts (MSL C library functions are reported as ext_calls by name)
  ext_calls  imports reached through cross-TOC glue (`lwz r12,d(r2) ... bctr`) and MSL C functions
  tu       source file of the __sinit-delimited segment (see `segments`)
Segments: CodeWarrior emits `__sinit_<file>` (static initialiser) after a translation unit's functions; the
functions between the previous marker and `__sinit_<file>` therefore belong to <file> or to an earlier TU of the
segment that has no static initialiser (TU attribution is a segment-level hypothesis: evidence `mac_sinit_tu`).
"""
import collections, json, os, re, struct, sys

sys.path.insert(0, os.path.dirname(__file__))
from gcc2demangle import demangle_cw
import elfsyms
from capstone import Cs, CS_ARCH_PPC, CS_MODE_32, CS_MODE_BIG_ENDIAN
from capstone import ppc

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
SRC = os.path.join(ROOT, 'build', 'candidates', 'shogo_mac', 'engine')
OUT = os.path.join(ROOT, 'build', 'sibling_symbols')
BUILDS = ['retail10_2000-11_Shogo', 'retail10_2000-10_SW-Renderer.out']
R = lambda n: 87 + n           # capstone PPC register id of rN
R1, R2 = R(1), R(2)
CRT = set('''abs atan atan2 atof atoi atol bsearch calloc ceil cos cosh exit exp fabs fclose feof ferror fflush fgetc fgets
floor fmod fopen fprintf fputc fputs fread free frexp fscanf fseek ftell fwrite getc getenv isalnum isalpha isdigit islower
isspace isupper ldexp log log10 malloc memchr memcmp memcpy memmove memset modf pow printf putc qsort rand realloc remove
rename rewind scanf setvbuf sin sinh sprintf sqrt srand sscanf strcat strchr strcmp strcpy strcspn strdup stricmp strlen
strncat strncmp strncpy strnicmp strpbrk strrchr strspn strstr strtod strtok strtol strtoul tan tanh time tolower toupper
vfprintf vprintf vsprintf atexit abort clock asin acos sqrtf atan2f strcasecmp strncasecmp snprintf vsnprintf'''.split())


# ----------------------------------------------------------------------------- PEF container
class PEF:
    def __init__(self, path):
        d = self.d = open(path, 'rb').read()
        assert d[:8] == b'Joy!peff'
        nsec = struct.unpack_from('>H', d, 32)[0]
        self.secs = []
        for i in range(nsec):
            f = struct.unpack_from('>iIIIIIBBBBi', d, 40 + 28 * i)
            self.secs.append({'total': f[2], 'unpacked': f[3], 'packed': f[4], 'off': f[5], 'kind': f[6]})
        self.code_i = next(i for i, s in enumerate(self.secs) if s['kind'] == 0)
        self.data_i = next(i for i, s in enumerate(self.secs) if s['kind'] in (1, 2))
        cs, ds = self.secs[self.code_i], self.secs[self.data_i]
        self.code = d[cs['off']:cs['off'] + cs['packed']]
        raw = d[ds['off']:ds['off'] + ds['packed']]
        data = self.unpack(raw) if ds['kind'] == 2 else bytearray(raw)
        self.data = bytes(data) + b'\0' * max(0, ds['total'] - len(data))
        self.loader()

    @staticmethod
    def unpack(raw):
        out = bytearray()
        p = 0

        def arg():
            nonlocal p
            v = 0
            while True:
                b = raw[p]; p += 1
                v = (v << 7) | (b & 0x7f)
                if not b & 0x80:
                    return v
        while p < len(raw):
            b = raw[p]; p += 1
            op, cnt = b >> 5, b & 0x1f
            if cnt == 0:
                cnt = arg()
            if op == 0:
                out += b'\0' * cnt
            elif op == 1:
                out += raw[p:p + cnt]; p += cnt
            elif op == 2:
                rep = arg() + 1
                blk = raw[p:p + cnt]; p += cnt
                out += blk * rep
            elif op == 3:
                common = cnt
                custom = arg(); rep = arg()
                cb = raw[p:p + common]; p += common
                for _ in range(rep):
                    out += cb
                    out += raw[p:p + custom]; p += custom
                out += cb
            elif op == 4:
                common = cnt
                custom = arg(); rep = arg()
                for _ in range(rep):
                    out += b'\0' * common
                    out += raw[p:p + custom]; p += custom
                out += b'\0' * common
            else:
                raise ValueError('pidata opcode %d' % op)
        return out

    def loader(self):
        d = self.d
        li = next(i for i, s in enumerate(self.secs) if s['kind'] == 4)
        lo = self.secs[li]['off']
        h = struct.unpack_from('>iIiIiIIIIIIIII', d, lo)
        self.main = (h[0], h[1])
        nlib, nsym, nrel, relinstr, stroff = h[6], h[7], h[8], h[9], h[10]
        strs = lo + stroff

        def cstr(o):
            e = d.index(b'\0', strs + o)
            return d[strs + o:e].decode('latin-1')
        p = lo + 56
        self.libs = []
        for i in range(nlib):
            f = struct.unpack_from('>IIIIIBBH', d, p + 24 * i)
            self.libs.append((cstr(f[0]), f[4], f[3]))
        sp = p + 24 * nlib
        self.imports = []
        for i in range(nsym):
            v = struct.unpack_from('>I', d, sp + 4 * i)[0]
            self.imports.append(cstr(v & 0xffffff))
        rp = sp + 4 * nsym
        self.reloc = {}                      # data offset -> ('C'|'D'|'I', import name or None)
        for i in range(nrel):
            sec, _, cnt, first = struct.unpack_from('>HHII', d, rp + 12 * i)
            if sec != self.data_i:
                continue
            ins = [struct.unpack_from('>H', d, lo + relinstr + first + 2 * k)[0] for k in range(cnt)]
            self.run_relocs(ins)
        # TOC from the main transition vector
        if self.main[0] == self.data_i:
            self.toc = self.word(self.main[1] + 4)
        else:                                # shared library: most common TOC word of the transition vectors
            c = collections.Counter(self.word(o + 4) for o, (k, _) in self.reloc.items()
                                    if k == 'C' and (self.reloc.get(o + 4) or ('',))[0] == 'D')
            self.toc = c.most_common(1)[0][0] if c else None

    def run_relocs(self, ins):
        pos = 0
        imp = 0
        secC, secD = self.code_i, self.data_i
        rel = self.reloc

        def mark(off, kind, name=None):
            rel[off] = (kind, name)

        def by_sec(off, s):
            mark(off, 'C' if s == self.code_i else 'D')
        k = 0
        n = len(ins)
        while k < n:
            w = ins[k]
            top = w >> 12
            if w >> 14 == 0:                         # RelocBySectDWithSkip
                skip, cnt = (w >> 6) & 0xff, w & 0x3f
                pos += 4 * skip
                for _ in range(cnt):
                    mark(pos, 'D'); pos += 4
                k += 1
            elif w >> 13 == 0b010:                  # RelocRun group
                sub, run = (w >> 9) & 0xf, (w & 0x1ff) + 1
                for _ in range(run):
                    if sub == 0:
                        by_sec(pos, secC); pos += 4
                    elif sub == 1:
                        by_sec(pos, secD); pos += 4
                    elif sub == 2:
                        by_sec(pos, secC); by_sec(pos + 4, secD); pos += 12
                    elif sub == 3:
                        by_sec(pos, secC); by_sec(pos + 4, secD); pos += 8
                    elif sub == 4:
                        by_sec(pos, secD); pos += 8
                    elif sub == 5:
                        mark(pos, 'I', self.imports[imp] if imp < len(self.imports) else None); imp += 1; pos += 4
                k += 1
            elif w >> 13 == 0b011:                  # RelocSmIndex group
                sub, idx = (w >> 9) & 0xf, w & 0x1ff
                if sub == 0:
                    mark(pos, 'I', self.imports[idx] if idx < len(self.imports) else None); imp = idx + 1; pos += 4
                elif sub == 1:
                    secC = idx
                elif sub == 2:
                    secD = idx
                elif sub == 3:
                    by_sec(pos, idx); pos += 4
                k += 1
            elif top == 0b1000:                     # RelocIncrPosition
                pos += (w & 0xfff) + 1
                k += 1
            elif top == 0b1001:                     # RelocSmRepeat
                blocks, rep = ((w >> 8) & 0xf) + 1, (w & 0xff) + 1
                sub = ins[k - blocks:k]
                ins[k:k + 1] = sub * rep
                n = len(ins)
            elif w >> 10 == 0b101000:               # RelocSetPosition
                pos = ((w & 0x3ff) << 16) | ins[k + 1]
                k += 2
            elif w >> 10 == 0b101001:               # RelocLgByImport
                idx = ((w & 0x3ff) << 16) | ins[k + 1]
                mark(pos, 'I', self.imports[idx] if idx < len(self.imports) else None); imp = idx + 1; pos += 4
                k += 2
            elif w >> 10 == 0b101100:               # RelocLgRepeat
                blocks = ((w >> 6) & 0xf) + 1
                rep = (((w & 0x3f) << 16) | ins[k + 1]) + 1
                sub = ins[k - blocks:k]
                ins[k:k + 2] = sub * rep
                n = len(ins)
            elif w >> 10 == 0b101101:               # RelocLgSetOrBySection
                sub = (w >> 6) & 0xf
                idx = ((w & 0x3f) << 16) | ins[k + 1]
                if sub == 0:
                    by_sec(pos, idx); pos += 4
                elif sub == 1:
                    secC = idx
                elif sub == 2:
                    secD = idx
                k += 2
            else:
                raise ValueError('unknown PEF relocation opcode %04x' % w)

    def word(self, off):
        if 0 <= off and off + 4 <= len(self.data):
            return struct.unpack_from('>I', self.data, off)[0]
        return None

    def cstring(self, off, maxlen=512):
        if not (0 <= off < len(self.data)):
            return None
        e = self.data.find(b'\0', off, off + maxlen)
        if e <= off:
            return None
        b = self.data[off:e]
        if len(b) >= 2 and all(32 <= c < 127 or c in (9, 10, 13) for c in b):
            return b.decode('latin-1')
        return None

    def tvector_code(self, off):
        """Code offset if `off` is a transition vector (code-relocated word followed by a data-relocated word)."""
        r0, r1 = self.reloc.get(off), self.reloc.get(off + 4)
        if r0 and r0[0] == 'C' and r1 and r1[0] == 'D':
            return self.word(off)
        return None


def tbnames(code):
    res = []
    for m in re.finditer(b'\x4e\x80\x00\x20\x00\x00\x00\x00', code):
        p = m.end()
        for q in range(p + 8, p + 28, 2):
            if q + 2 > len(code):
                break
            L = struct.unpack_from('>H', code, q)[0]
            if 2 <= L <= 300:
                s = code[q + 2:q + 2 + L]
                if re.fullmatch(rb'[\x21-\x7e]+', s) and re.match(rb'[.A-Za-z_~]', s):
                    clen = struct.unpack_from('>I', code, q - 4)[0]
                    if 0 < clen < 0x100000:
                        res.append((m.start() + 4 - clen, clen, s.decode()))
                    break
    return res


def plain_name(n):
    n = n.lstrip('.')
    if n.endswith('__3stdFf') or n.endswith('__3stdFff'):
        n = n.split('__')[0]
    return n


# ----------------------------------------------------------------------------- feature extraction
def extract(build):
    pef = PEF(os.path.join(SRC, build + '.pef'))
    code = pef.code
    names = tbnames(code)
    funcs = []
    for start, size, nm in sorted(names):
        if start < 0:
            continue
        funcs.append({'addr': start, 'size': size, 'name': nm.lstrip('.'), 'names': [nm.lstrip('.')], 'bind': 'global'})
    starts = {f['addr']: f for f in funcs}
    crt = {f['addr']: plain_name(f['name']) for f in funcs if plain_name(f['name']) in CRT}
    # glue stubs: lwz r12,d(r2) ; stw r2,20(r1) ; lwz r0,0(r12) ; lwz r2,4(r12) ; mtctr r0 ; bctr
    glue = {}
    for m in re.finditer(b'\x81\x82..\x90\x41\x00\x14\x80\x0c\x00\x00\x80\x4c\x00\x04\x7c\x09\x03\xa6\x4e\x80\x04\x20', code, re.S):
        if m.start() % 4:
            continue
        d = struct.unpack_from('>h', code, m.start() + 2)[0]
        ent = pef.reloc.get((pef.toc + d) & 0xffffffff) if pef.toc is not None else None
        glue[m.start()] = ent[1] if ent and ent[0] == 'I' else None
    md = Cs(CS_ARCH_PPC, CS_MODE_32 | CS_MODE_BIG_ENDIAN); md.detail = True
    toc = pef.toc
    for f in funcs:
        a, n = f['addr'], f['size']
        rec = collections.defaultdict(list)
        regs = {}          # reg -> data offset (from TOC entry)
        pend = {}          # reg -> [string offset, used_as_base]
        lis = {}
        for i in md.disasm(code[a:a + n], a):
            m = i.mnemonic
            ops = i.operands
            # pending string registers: a read other than `addi rY,rX,k` uses the pool start itself
            if pend:
                for rg in list(pend):
                    if m == 'addi' and len(ops) == 3 and ops[1].type == ppc.PPC_OP_REG and ops[1].reg == rg:
                        continue
                    srcs = ops[1:] if (ops and ops[0].type == ppc.PPC_OP_REG and m not in ('stw', 'cmpw', 'cmplw', 'cmpwi', 'cmplwi')) else ops
                    used = any(o.type == ppc.PPC_OP_REG and o.reg == rg for o in srcs) or                         any(o.type == ppc.PPC_OP_MEM and o.mem.base == rg for o in ops) or                         (m == 'bl' and rg in (R(3), R(4), R(5), R(6), R(7), R(8), R(9), R(10)))
                    if used:
                        if not pend[rg][1]:
                            rec['strings'].append(pef.cstring(pend[rg][0]))
                        del pend[rg]
                    elif ops and ops[0].type == ppc.PPC_OP_REG and ops[0].reg == rg and m not in ('stw', 'cmpw', 'cmplw', 'cmpwi', 'cmplwi'):
                        del pend[rg]
            if m in ('bl', 'b') and ops and ops[0].type == ppc.PPC_OP_IMM:
                t = ops[0].imm
                if m == 'b' and a <= t < a + n:
                    continue
                if t in crt:
                    rec['ext_calls'].append(crt[t])
                elif t in starts:
                    rec['calls'].append(t)
                elif t in glue:
                    if glue[t]:
                        rec['ext_calls'].append(glue[t])
                if m == 'bl':
                    for rg in list(regs):
                        if rg in (R(3), R(4), R(5), R(6), R(7), R(8), R(9), R(10), R(11), R(12), R(0)):
                            regs.pop(rg, None)
                continue
            if m.startswith('b'):
                continue
            if m in ('lwz', 'lfs', 'lfd') and len(ops) == 2 and ops[1].type == ppc.PPC_OP_MEM:
                base, disp = ops[1].mem.base, ops[1].mem.disp
                if base == R2 and toc is not None:
                    ent_off = (toc + disp) & 0xffffffff
                    if m == 'lwz':
                        rl = pef.reloc.get(ent_off)
                        dst = ops[0].reg
                        regs.pop(dst, None); pend.pop(dst, None)
                        if rl and rl[0] == 'D':
                            v = pef.word(ent_off)
                            tv = pef.tvector_code(v)
                            if tv is not None:
                                if tv in starts:
                                    rec['fnptrs'].append(tv)
                            elif pef.cstring(v) is not None:
                                pend[dst] = [v, False]
                                regs[dst] = v
                            else:
                                rec['globals'].append(v)
                                rec['data_refs'].append(v)
                                regs[dst] = v
                        elif rl and rl[0] == 'I':
                            rec['data_syms'].append(rl[1])
                        elif rl and rl[0] == 'C':
                            pass
                    else:
                        size = 4 if m == 'lfs' else 8
                        b = pef.data[ent_off:ent_off + size]
                        if len(b) == size:
                            fv = elfsyms.fround(struct.unpack('>f' if size == 4 else '>d', b)[0])
                            if fv:
                                rec['floats'].append(fv)
                    continue
                if base in regs and m in ('lfs', 'lfd'):
                    size = 4 if m == 'lfs' else 8
                    off = regs[base] + disp
                    b = pef.data[off:off + size]
                    if len(b) == size:
                        fv = elfsyms.fround(struct.unpack('>f' if size == 4 else '>d', b)[0])
                        if fv:
                            rec['floats'].append(fv)
                    continue
                if base not in (R1, R2) and disp:
                    rec['disps'].append(disp)
                if ops[0].type == ppc.PPC_OP_REG:
                    regs.pop(ops[0].reg, None)
                continue
            if m == 'addi' and len(ops) == 3 and ops[1].type == ppc.PPC_OP_REG and ops[1].reg in pend:
                base = pend[ops[1].reg][0]
                s = pef.cstring(base + ops[2].imm)
                if s is not None:
                    rec['strings'].append(s)
                pend[ops[1].reg][1] = True
                continue
            if m == 'li' and len(ops) == 2 and ops[1].type == ppc.PPC_OP_IMM:
                v = ops[1].imm
                if abs(v) >= 16:
                    rec['consts'].append(v & 0xffffffff)
                lis.pop(ops[0].reg, None)
                continue
            if m == 'lis' and len(ops) == 2:
                lis[ops[0].reg] = (ops[1].imm & 0xffff) << 16
                continue
            if m in ('ori', 'addi', 'addic') and len(ops) == 3 and ops[1].type == ppc.PPC_OP_REG and ops[1].reg in lis \
                    and ops[2].type == ppc.PPC_OP_IMM:
                hi = lis.pop(ops[1].reg)
                lo_ = ops[2].imm & 0xffff if m == 'ori' else ops[2].imm
                v = (hi + lo_) & 0xffffffff
                rec['consts'].append(v)
                fv = elfsyms.round_float_imm(v)
                if fv:
                    rec['floats'].append(fv)
                continue
            if m in ('cmpwi', 'cmplwi', 'andi.', 'mulli', 'subfic', 'cmpw', 'cmplw') and ops and ops[-1].type == ppc.PPC_OP_IMM:
                v = ops[-1].imm
                if abs(v) >= 16:
                    rec['consts'].append(v & 0xffffffff)
                continue
            if ops and ops[0].type == ppc.PPC_OP_REG and m not in ('stw', 'stb', 'sth', 'stfs', 'stfd', 'cmpw', 'cmplw'):
                regs.pop(ops[0].reg, None)
                lis.pop(ops[0].reg, None)
            for o in ops:
                if o.type == ppc.PPC_OP_MEM and o.mem.base not in (R1, R2) and o.mem.disp:
                    rec['disps'].append(o.mem.disp)
        for rg, (off, used) in pend.items():
            if not used:
                rec['strings'].append(pef.cstring(off))
        for k in ('strings', 'floats', 'consts', 'disps', 'ext_calls', 'calls', 'fnptrs', 'data_syms', 'data_refs', 'globals'):
            f[k] = [x for x in rec.get(k, []) if x is not None]
        f['pic'] = False
    # names, signatures, segments
    seg_file = None
    segs = []
    cur = []
    for k, f in enumerate(funcs):
        f['order'] = k
        d = demangle_cw(f['name'])
        f['sig'] = d
        f['demangled'] = d['demangled'] if d else f['name']
        f['crt'] = f['addr'] in crt
        cur.append(f)
        if f['name'].startswith('__sinit_'):
            fname = f['name'][len('__sinit_'):]
            fname = re.sub(r'_(cpp|CPP|c|C)$', lambda mm: '.' + mm.group(1), fname)
            segs.append([fname, cur[0]['addr'], f['addr'] + f['size'], len(cur)])
            for g in cur:
                g['tu'] = fname
            cur = []
    # TU attribution: own assert __FILE__ strings > interpolation between equal files in a segment > segment
    fre = re.compile(r'^[A-Za-z0-9_\-]+\.(cpp|c|CPP|C)$')
    for f in funcs:
        fl = sorted({s for s in f['strings'] if fre.match(s)})
        f['assert_files'] = fl
    seg_of = {}
    k0 = 0
    for si, sg in enumerate(segs):
        seg_of.update({k: si for k in range(k0, k0 + sg[3])})
        k0 += sg[3]
    for si, sg in enumerate(segs):
        members = [f for f in funcs if seg_of.get(f['order']) == si]
        marks = [(i, f['assert_files'][0]) for i, f in enumerate(members) if len(f['assert_files']) == 1]
        for i, f in enumerate(members):
            if len(f['assert_files']) == 1:
                f['tu'], f['tu_evidence'], f['tu_confidence'] = f['assert_files'][0], 'mac_assert_file', 'high'
                continue
            prev = [m for m in marks if m[0] < i]
            nxt = [m for m in marks if m[0] > i]
            pf = prev[-1][1] if prev else None
            nf = nxt[0][1] if nxt else (sg[0] if True else None)
            if pf and pf.lower() == nf.lower():
                f['tu'], f['tu_evidence'], f['tu_confidence'] = pf, 'mac_assert_interpolated', 'medium'
            elif not prev and not nxt:
                f['tu'], f['tu_evidence'], f['tu_confidence'] = sg[0], 'mac_sinit_tu', 'low'
            elif not nxt and pf and pf.lower() != sg[0].lower():
                f['tu'], f['tu_evidence'], f['tu_confidence'] = pf + ' | ' + sg[0], 'mac_sinit_tu', 'low'
            else:
                f['tu'], f['tu_evidence'], f['tu_confidence'] = ((pf + ' | ') if pf else '') + nf, 'mac_sinit_tu', 'low'
    callers = collections.defaultdict(set)
    for f in funcs:
        for c in f['calls']:
            callers[c].add(f['addr'])
    for f in funcs:
        f['callers'] = sorted(callers.get(f['addr'], ()))
    # data words (function-pointer tables, vtables): data pointers to transition vectors / strings
    words = []
    for off, (kind, nm) in sorted(pef.reloc.items()):
        if kind != 'D':
            continue
        v = pef.word(off)
        tv = pef.tvector_code(v) if v is not None else None
        if tv is not None and tv in starts:
            words.append([off, tv, 'F', None])
        elif v is not None and pef.cstring(v) is not None:
            words.append([off, v, 'S', pef.cstring(v)])
        elif pef.tvector_code(off) is None and not (pef.reloc.get(off - 4, ('',))[0] == 'C'):
            words.append([off, v, 'D', None])
    res = {'module': build, 'path': os.path.relpath(os.path.join(SRC, build + '.pef'), ROOT).replace('\\', '/'),
           'toc': pef.toc, 'imports_libraries': [l[0] for l in pef.libs], 'functions': funcs, 'data_words': words,
           'vtables': [], 'segments': segs, 'glue_stubs': len(glue)}
    os.makedirs(OUT, exist_ok=True)
    json.dump(res, open(os.path.join(OUT, 'pef_%s.json' % build), 'w'), indent=0)
    return res


def load(build):
    p = os.path.join(OUT, 'pef_%s.json' % build)
    deps = [__file__, os.path.join(os.path.dirname(__file__), 'gcc2demangle.py')]
    if not os.path.exists(p) or os.path.getmtime(p) < max(os.path.getmtime(x) for x in deps):
        return extract(build)
    return json.load(open(p))


def main(argv):
    for b in argv or BUILDS:
        r = extract(b)
        F = r['functions']
        print('%-36s functions %5d bytes %8d demangled %5d strings-fns %5d ext-fns %4d call edges %6d fnptr-fns %4d segments %d '
              'glue %d toc %s data words %d' % (
                  b, len(F), sum(f['size'] for f in F), sum(1 for f in F if f['sig']), sum(1 for f in F if f['strings']),
                  sum(1 for f in F if f['ext_calls']), sum(len(f['calls']) for f in F), sum(1 for f in F if f['fnptrs']),
                  len(r['segments']), r['glue_stubs'], hex(r['toc']) if r['toc'] is not None else None, len(r['data_words'])))


if __name__ == '__main__':
    main(sys.argv[1:])
