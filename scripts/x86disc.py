"""Recursive-descent function discovery for 32-bit PE images (MSVC 5 era), capstone based.

Usage (debug):  python scripts/x86disc.py IMAGE [--list]

As a module:
  img = PEImg(path)
  funcs = discover(img)            -> {start_rva: Func}
  masked_bytes(img, f)             -> function bytes with address-bearing fields zeroed

Boundary methods (Func.method, strongest first):
  entry      PE entry point
  export     export table
  call       target of a direct call (rel32) from discovered code
  data_ptr   pointer into .text from a data section (relocated dword; for images without relocations:
             aligned dword scan, validated) -- vtables, function tables, callbacks
  code_ptr   immediate operand in code pointing into .text (push offset f / mov [x], offset f)
  tailjmp    target of a jmp leaving another function's range, not inside any discovered body
  gap        first non-padding byte after a function's extent, before the next known start
             (code reached by none of the above, e.g. referenced only through computed addresses)
Function extent = reachable instructions (following intra-function jumps and jump tables) plus
jump/byte tables, bounded by the next discovered start; trailing 0x90/0xCC padding is excluded.
Assumes contiguous functions (true for VC5 output; no hot/cold splitting).
"""
import bisect, collections, hashlib, struct, sys
import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32, CS_GRP_JUMP, CS_GRP_CALL, CS_GRP_RET, CS_GRP_INT
from capstone.x86 import (X86_OP_IMM, X86_OP_MEM, X86_OP_REG, X86_INS_JMP, X86_INS_CALL, X86_INS_INT3,
                          X86_INS_CMP, X86_INS_MOVZX, X86_INS_MOV, X86_INS_HLT, X86_INS_LJMP)

METHOD_RANK = {'entry': 0, 'export': 1, 'call': 2, 'data_ptr': 3, 'code_ptr': 4, 'tailjmp': 5, 'gap': 6}
PAD = (0x90, 0xCC)
NOP_FORMS = (bytes.fromhex('8da42400000000'), bytes.fromhex('8d642400'), bytes.fromhex('8d4900'),
             bytes.fromhex('8d4000'), bytes.fromhex('8bc0'), bytes.fromhex('8bff'), bytes.fromhex('8bc9'),
             bytes.fromhex('8bd2'), bytes.fromhex('8bdb'), bytes.fromhex('8bf6'), bytes.fromhex('8bed'))


class PEImg:
    def __init__(self, path):
        self.path = path
        self.raw = open(path, 'rb').read()
        self.pe = pefile.PE(data=self.raw)
        self.mem = self.pe.get_memory_mapped_image()
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.size = self.pe.OPTIONAL_HEADER.SizeOfImage
        self.entry = self.pe.OPTIONAL_HEADER.AddressOfEntryPoint
        self.sections = []
        for s in self.pe.sections:
            self.sections.append((s.Name.rstrip(b'\0').decode('latin-1'), s.VirtualAddress,
                                  s.VirtualAddress + max(s.Misc_VirtualSize, 1), s.Characteristics))
        ts = [s for s in self.sections if s[3] & 0x20]
        self.text_name, self.text_start, self.text_end = ts[0][0], ts[0][1], ts[0][2]
        self.relocs = set()
        for b in getattr(self.pe, 'DIRECTORY_ENTRY_BASERELOC', []):
            for e in b.entries:
                if e.type == 3:
                    self.relocs.add(e.rva)
        self.has_relocs = bool(self.relocs)
        self.iat = {}
        self.import_dlls = {}
        for d in getattr(self.pe, 'DIRECTORY_ENTRY_IMPORT', []):
            dll = d.dll.decode('latin-1').lower()
            for i in d.imports:
                nm = i.name.decode('latin-1') if i.name else '#%d' % i.ordinal
                self.iat[i.address - self.base] = '%s!%s' % (dll, nm)
        self.exports = collections.defaultdict(list)
        if hasattr(self.pe, 'DIRECTORY_ENTRY_EXPORT'):
            for e in self.pe.DIRECTORY_ENTRY_EXPORT.symbols:
                self.exports[e.address].append(e.name.decode('latin-1') if e.name else '#%d' % e.ordinal)

    def is_text(self, rva):
        return self.text_start <= rva < self.text_end

    def in_image_va(self, va):
        return self.base <= va < self.base + self.size

    def section_of(self, rva):
        for s in self.sections:
            if s[1] <= rva < s[2]:
                return s
        return None

    def dword(self, rva):
        if 0 <= rva and rva + 4 <= len(self.mem):
            return struct.unpack_from('<I', self.mem, rva)[0]
        return None

    def cstring(self, rva, maxlen=256):
        if not (0 <= rva < len(self.mem)):
            return None
        e = self.mem.find(b'\0', rva, rva + maxlen)
        if e <= rva:
            return None
        s = self.mem[rva:e]
        if all(32 <= c < 127 or c in (9, 10, 13) for c in s) and len(s) >= 2:
            return s.decode('latin-1')
        return None


Insn = collections.namedtuple('Insn', 'addr size kind target imms disps cmpimm mnem bytesz')
# kind: ret, jmp, jcc, call, jmp_ind, call_ind, int3, other, bad
# imms: [(field_off, value)] 4-byte immediates; disps: [(field_off, value, index_reg, scale, base_reg, memsize)]


class Disasm:
    def __init__(self, img):
        self.img = img
        self.md = Cs(CS_ARCH_X86, CS_MODE_32)
        self.md.detail = True
        self.cache = {}

    def decode(self, rva):
        c = self.cache.get(rva)
        if c is not None:
            return c
        img = self.img
        code = img.mem[rva:rva + 16]
        ins = None
        try:
            for i in self.md.disasm(code, rva, 1):
                ins = i
        except Exception:
            ins = None
        if ins is None:
            r = Insn(rva, 1, 'bad', None, (), (), None, '', 1)
            self.cache[rva] = r
            return r
        g = set(ins.groups)
        kind, target = 'other', None
        imms, disps, cmpimm = [], [], None
        for op in ins.operands:
            if op.type == X86_OP_IMM and ins.imm_size == 4:
                imms.append((ins.imm_offset, op.imm & 0xFFFFFFFF))
            elif op.type == X86_OP_MEM and ins.disp_size == 4:
                disps.append((ins.disp_offset, op.mem.disp & 0xFFFFFFFF, op.mem.index, op.mem.scale, op.mem.base, op.size))
        if ins.id == X86_INS_CMP and len(ins.operands) == 2 and ins.operands[0].type == X86_OP_REG \
                and ins.operands[1].type == X86_OP_IMM:
            cmpimm = (ins.operands[0].reg, ins.operands[1].imm)
        if CS_GRP_RET in g:
            kind = 'ret'
        elif ins.id == X86_INS_INT3 or ins.id == X86_INS_HLT:
            kind = 'int3'
        elif CS_GRP_JUMP in g:
            op = ins.operands[0]
            if op.type == X86_OP_IMM:
                kind = 'jmp' if ins.id == X86_INS_JMP else 'jcc'
                target = op.imm & 0xFFFFFFFF
                imms = []
            elif ins.id == X86_INS_LJMP:
                kind = 'bad'
            else:
                kind = 'jmp_ind'
        elif CS_GRP_CALL in g:
            op = ins.operands[0]
            if op.type == X86_OP_IMM:
                kind = 'call'
                target = op.imm & 0xFFFFFFFF
                imms = []
            else:
                kind = 'call_ind'
        elif CS_GRP_INT in g:
            kind = 'other'
        r = Insn(rva, ins.size, kind, target, tuple(imms), tuple(disps), cmpimm, ins.mnemonic,
                 ins.operands[1].size if (ins.id in (X86_INS_MOVZX, X86_INS_MOV) and len(ins.operands) == 2
                                          and ins.operands[1].type == X86_OP_MEM) else 0)
        self.cache[rva] = r
        return r


class Func:
    __slots__ = ('start', 'end', 'method', 'methods', 'insns', 'calls', 'tailjmps', 'tables', 'imports',
                 'code_ptrs', 'data_refs', 'bad', 'code_end', 'iat_jump')

    def __init__(self, start, method):
        self.start, self.method, self.methods = start, method, {method}


def _strip_tail_padding(img, a, b):
    while b > a and img.mem[b - 1] in PAD:
        b -= 1
    return b


def analyze(d, start, limit, starts_set):
    """Reachable body of the function at start, bounded to [start, limit)."""
    img = d.img
    f = Func(start, None)
    reached = {}
    calls, tailjmps, imports, code_ptrs, data_refs, tables = set(), set(), set(), set(), set(), []
    bad = False
    iat_jump = None
    work = [start]
    while work:
        a = work.pop()
        last_cmp = None
        bytetab = None
        while True:
            if a in reached or not (start <= a < limit):
                break
            ins = d.decode(a)
            if ins.kind == 'bad' or a + ins.size > limit:
                bad = True
                break
            reached[a] = ins
            # operand references
            for off, v in ins.imms:
                rva = (v - img.base) & 0xFFFFFFFF
                if img.in_image_va(v) and (not img.has_relocs or a + off in img.relocs):
                    if img.is_text(rva):
                        if ins.kind not in ('jmp', 'call', 'jcc'):
                            code_ptrs.add(rva)
                    else:
                        data_refs.add(rva)
            for off, v, idx, scale, base, msize in ins.disps:
                rva = (v - img.base) & 0xFFFFFFFF
                if not img.in_image_va(v) or (img.has_relocs and a + off not in img.relocs):
                    continue
                if rva in img.iat:
                    if ins.kind in ('call_ind', 'jmp_ind'):
                        imports.add(img.iat[rva])
                        if ins.kind == 'jmp_ind' and a == start:
                            iat_jump = img.iat[rva]
                    else:
                        imports.add(img.iat[rva])
                    continue
                if img.is_text(rva):
                    if ins.kind == 'jmp_ind' and idx and scale == 4:
                        pass                       # jump table, handled below
                    elif ins.bytesz == 1 and (idx or base):
                        bytetab = (rva, last_cmp)
                    # other text-pointing disps are treated as data references into code
                else:
                    data_refs.add(rva)
            if ins.cmpimm is not None:
                last_cmp = ins.cmpimm[1]
            k = ins.kind
            if k == 'ret' or k == 'int3':
                break
            if k == 'jmp':
                t = ins.target
                if t > a and t % 16 == 0 and img.mem[t - 1] in PAD and t != start:
                    tailjmps.add(t)                # jump to an aligned, padded address: tail call
                elif start <= t < limit and (t == start or t not in starts_set):
                    work.append(t)
                elif img.is_text(t):
                    tailjmps.add(t)
                break
            if k == 'jcc':
                t = ins.target
                if start <= t < limit and (t == start or t not in starts_set):
                    work.append(t)
                elif img.is_text(t):
                    tailjmps.add(t)
            elif k == 'call':
                if img.is_text(ins.target):
                    calls.add(ins.target)
            elif k == 'jmp_ind':
                jt = None
                for off, v, idx, scale, base, msize in ins.disps:
                    rva = (v - img.base) & 0xFFFFFFFF
                    if idx and scale == 4 and img.is_text(rva):
                        jt = rva
                if jt is not None:
                    n = None
                    if bytetab is not None:
                        bt, bnd = bytetab
                        if bnd is not None and 0 <= bnd < 4096:
                            tb = img.mem[bt:bt + bnd + 1]
                            tables.append((bt, bt + bnd + 1, 'byte'))
                            n = max(tb) + 1 if tb else None
                        else:
                            tables.append((bt, None, 'byte'))
                    elif last_cmp is not None and 0 <= last_cmp < 4096:
                        n = last_cmp + 1
                    ents = []
                    k2 = 0
                    while True:
                        if n is not None and k2 >= n:
                            break
                        ea = jt + 4 * k2
                        if img.has_relocs and ea not in img.relocs:
                            break
                        v = img.dword(ea)
                        if v is None:
                            break
                        tr = (v - img.base) & 0xFFFFFFFF
                        if not (start <= tr < limit) or (n is None and ea in reached):
                            break
                        ents.append(tr)
                        k2 += 1
                        if k2 > 4096:
                            break
                    tables.append((jt, jt + 4 * len(ents), 'jump'))
                    for tr in ents:
                        work.append(tr)
                break
            a += ins.size
    f.insns = reached
    f.calls, f.tailjmps, f.imports, f.code_ptrs, f.data_refs = calls, tailjmps, imports, code_ptrs, data_refs
    f.bad = bad
    f.iat_jump = iat_jump
    code_end = max((a + i.size for a, i in reached.items()), default=start)
    end = code_end
    tabs = []
    for t0, t1, kind in tables:
        if t1 is None:          # byte table of unknown length: up to the limit, minus padding
            t1 = _strip_tail_padding(img, t0, limit)
        tabs.append((t0, t1, kind))
        if start <= t0 < limit:
            end = max(end, min(t1, limit))
    f.tables = tabs
    f.code_end = code_end
    f.end = end
    return f


def _plausible_start(d, rva, n=3):
    """Decodes n instructions without hitting bad bytes / padding."""
    img = d.img
    if not img.is_text(rva) or img.mem[rva] in PAD:
        return False
    a = rva
    for _ in range(n):
        ins = d.decode(a)
        if ins.kind == 'bad':
            return False
        if ins.kind in ('ret', 'jmp', 'jmp_ind'):
            return True
        if ins.kind == 'int3':
            return False
        a += ins.size
    return True


def _skip_padding(img, a, b):
    while a < b:
        if img.mem[a] in PAD:
            a += 1
            continue
        for nf in NOP_FORMS:
            if img.mem[a:a + len(nf)] == nf and a + len(nf) <= b:
                a += len(nf)
                break
        else:
            return a
    return a


def data_pointer_seeds(img):
    """Pointers into .text stored in non-code sections."""
    out = set()
    if img.has_relocs:
        for r in img.relocs:
            if img.is_text(r):
                continue
            v = img.dword(r)
            if v is not None and img.is_text((v - img.base) & 0xFFFFFFFF):
                out.add((v - img.base) & 0xFFFFFFFF)
    else:
        for name, s, e, ch in img.sections:
            if ch & 0x20 or name in ('.rsrc', '.reloc'):
                continue
            for r in range(s, min(e, len(img.mem)) - 3, 4):
                v = img.dword(r)
                if img.is_text((v - img.base) & 0xFFFFFFFF) and v >= img.base:
                    out.add((v - img.base) & 0xFFFFFFFF)
    return out


def discover(img, verbose=False):
    d = Disasm(img)
    starts = {}

    def add(rva, method):
        if not img.is_text(rva):
            return False
        if rva in starts:
            if METHOD_RANK[method] < METHOD_RANK[starts[rva].method]:
                starts[rva].method = method
            starts[rva].methods.add(method)
            return False
        starts[rva] = Func(rva, method)
        return True

    if img.is_text(img.entry):
        add(img.entry, 'entry')
    for rva in img.exports:
        add(rva, 'export')
    dptrs = data_pointer_seeds(img)
    bodies = {}
    cache = {}

    def run_bodies():
        ss = sorted(starts)
        sset = set(ss)
        for k, s in enumerate(ss):
            lim = ss[k + 1] if k + 1 < len(ss) else img.text_end
            key = (s, lim)
            b = cache.get(key)
            if b is None:
                b = analyze(d, s, lim, sset)
                cache[key] = b
            b.method, b.methods = starts[s].method, starts[s].methods
            bodies[s] = b
        for s in list(bodies):
            if s not in sset:
                del bodies[s]
        return ss

    def inside_body(rva, ss):
        k = bisect.bisect_right(ss, rva) - 1
        if k < 0:
            return False
        b = bodies.get(ss[k])
        return b is not None and rva in b.insns and rva != ss[k]

    phase = 0
    while True:
        # phase 0: strong seeds closure (calls); phase 1: + pointers; phase 2: + tail jumps, gaps
        changed = True
        while changed:
            changed = False
            ss = run_bodies()
            for s in ss:
                for t in bodies[s].calls:
                    if _plausible_start(d, t, 1):
                        changed |= add(t, 'call')
        if phase >= 1:
            ss = sorted(starts)
            new = False
            for t in dptrs:
                if t in starts:
                    starts[t].methods.add('data_ptr')
                    continue
                strong = t % 16 == 0 and img.mem[t - 1] in PAD
                if (not inside_body(t, ss) or strong) and _plausible_start(d, t, 3 if img.has_relocs else 4):
                    if img.has_relocs or _boundary_like(img, t):
                        new |= add(t, 'data_ptr')
            for s in ss:
                for t in bodies[s].code_ptrs:
                    if t in starts:
                        starts[t].methods.add('code_ptr')
                        continue
                    if not inside_body(t, ss) and _plausible_start(d, t, 3) and _boundary_like(img, t):
                        new |= add(t, 'code_ptr')
            if new:
                continue
        if phase >= 2:
            ss = run_bodies()
            new = False
            for s in ss:
                for t in bodies[s].tailjmps:
                    if t not in starts and not inside_body(t, ss) and _plausible_start(d, t, 2):
                        new |= add(t, 'tailjmp')
            if new:
                continue
            # gaps
            ss = run_bodies()
            prev_end = img.text_start
            for k, s in enumerate(ss + [img.text_end]):
                g = _skip_padding(img, prev_end, s)
                if g < s and _plausible_start(d, g, 2):
                    new |= add(g, 'gap')
                elif g < s:
                    # undecodable: try the next 16-aligned address that decodes
                    a = (g + 16) & ~15
                    while a < s:
                        a2 = _skip_padding(img, a, s)
                        if a2 < s and _plausible_start(d, a2, 3):
                            new |= add(a2, 'gap')
                            break
                        a += 16
                if s < img.text_end:
                    prev_end = bodies[s].end
            if new:
                continue
            break
        phase += 1
    run_bodies()
    return bodies, d


def _boundary_like(img, t):
    """Address looks like a function start: preceded by padding / ret / 16-alignment."""
    if t % 16 == 0:
        return True
    p = img.mem[t - 1]
    if p in PAD or p == 0xC3:
        return True
    if img.mem[t - 3] == 0xC2 and img.mem[t - 1] == 0x00:
        return True
    return False


def masked_bytes(img, f):
    """Function bytes [start, end) with address-bearing fields zeroed: relocated dwords (or, without
    relocations, imm/disp fields holding an in-image address), jump-table entries, and rel32 operands
    of branches/calls leaving the function."""
    s, e = f.start, f.end
    b = bytearray(img.mem[s:e])
    def z(o, n=4):
        for k in range(n):
            if 0 <= o + k < len(b):
                b[o + k] = 0
    if img.has_relocs:
        for r in range(s - 3, e):
            if r in img.relocs:
                z(r - s)
    for a, ins in f.insns.items():
        if not img.has_relocs:
            for off, v in ins.imms:
                if img.in_image_va(v):
                    z(a - s + off)
            for off, v, idx, sc, bs, ms in ins.disps:
                if img.in_image_va(v):
                    z(a - s + off)
        if ins.kind in ('call', 'jmp', 'jcc') and ins.size >= 5 and not (s <= ins.target < e):
            z(a - s + ins.size - 4)
    if not img.has_relocs:
        for t0, t1, kind in f.tables:
            if kind == 'jump':
                for o in range(t0, t1, 4):
                    z(o - s)
    return bytes(b)


def fhash(img, f):
    return hashlib.sha1(masked_bytes(img, f)).hexdigest()[:20]


if __name__ == '__main__':
    import time
    t = time.time()
    img = PEImg(sys.argv[1])
    bodies, d = discover(img)
    cnt = collections.Counter(b.method for b in bodies.values())
    tot = sum(b.end - b.start for b in bodies.values())
    print(len(bodies), 'functions', tot, 'bytes of', img.text_end - img.text_start, dict(cnt), '%.1fs' % (time.time() - t))
    print('bad', sum(1 for b in bodies.values() if b.bad))
    cov = bytearray(img.text_end - img.text_start)
    for b in bodies.values():
        cov[b.start - img.text_start:b.end - img.text_start] = b'\x01' * (b.end - b.start)
    unc = [(img.text_start + i) for i in range(len(cov)) if not cov[i] and img.mem[img.text_start + i] not in PAD]
    print('uncovered non-pad bytes', len(unc), [hex(x) for x in unc[:20]])
    if '--list' in sys.argv:
        for s in sorted(bodies):
            b = bodies[s]
            print('%08x %6d %-8s %s' % (s, b.end - s, b.method, 'BAD' if b.bad else ''))
