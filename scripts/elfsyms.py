"""Symbol and structure extraction for the unstripped x86 ELF32 LithTech modules of the Shogo Linux port
(Hyperion/Titan 2001, GCC 2.95.2): server.dll, soft.ren, glx.ren, cdaudio.dll, de_msg.dll.

Usage:
  python scripts/elfsyms.py [MODULE ...]        (default: server.dll soft.ren de_msg.dll cdaudio.dll glx.ren)
Input:  build/candidates/shogo_linux/bin/<MODULE>   (see docs/debug_artifact_search.md section 2)
Output: build/sibling_symbols/elf_<MODULE>.json      (generated working data; build/ is git-ignored)
Library: load(module) -> dict (runs the extraction when the cache is missing or older than the script)

Per function (STT_FUNC symbols with size > 0 inside .text; aliases at one address are merged):
  addr, size, names (all symbols at addr), name (preferred: global > weak > local), bind, demangled,
  sig (scripts/gcc2demangle.py record or null for C names), order (index by address),
  strings      C strings referenced (in reference order; .rodata/.data, through absolute relocations,
               GOT-relative addressing or GOT slots)
  floats       floating constants loaded from memory (value rounded to 6 significant digits) and 32-bit
               immediates whose float reading is "round"
  consts       integer immediates without relocation (|v| >= 16; stack adjustments excluded)
  disps        memory displacements off non-stack base registers (structure offsets)
  ext_calls    calls to symbols not defined in the module (libc, libm, SDL, ...), in order
  calls        direct calls / tail jumps to functions of the module (addresses, in order)
  data_syms    data symbols referenced (defined: name; undefined: name)
  data_refs    referenced data addresses (defined in the module)
  globals      referenced addresses in .data/.bss (global variables)
  fnptrs       addresses of functions of the module taken as data (callbacks, interface tables)
Module level: data_words (relocated dwords in .data/.rodata: [addr, target, F(unction)/S(tring)/D(ata),
string]), vtables (gcc2 `__vt_<class>` objects: [symbol, addr, size]), sections.
Addressing: server.dll is non-PIC code in a shared object (DT_TEXTREL: R_386_32 / R_386_PC32 /
R_386_RELATIVE relocations in .rel.text identify every address operand); soft.ren/glx.ren are mostly PIC
(call/pop/add GOT prologue: [ebx+d] = GOT+d; GOT slots resolved through .rel.got; calls through the PLT
resolved through .rel.plt). Immediates without relocation are constants (a shared object cannot hold an
absolute address without one).
"""
import collections, json, math, os, struct, sys

sys.path.insert(0, os.path.dirname(__file__))
from gcc2demangle import demangle
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_IMM, X86_OP_MEM, X86_OP_REG, X86_REG_EBX, X86_REG_ESP, X86_REG_EBP, X86_REG_INVALID
from elftools.elf.elffile import ELFFile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
BIN = os.path.join(ROOT, 'build', 'candidates', 'shogo_linux', 'bin')
OUT = os.path.join(ROOT, 'build', 'sibling_symbols')
MODULES = ['server.dll', 'soft.ren', 'de_msg.dll', 'cdaudio.dll', 'glx.ren']
R_386_32, R_386_PC32, R_386_GLOB_DAT, R_386_JUMP_SLOT, R_386_RELATIVE = 1, 2, 6, 7, 8
FPU_MEM = ('fld', 'fadd', 'fsub', 'fsubr', 'fmul', 'fdiv', 'fdivr', 'fcom', 'fcomp', 'fucom', 'fucomp')


def fround(v):
    if v != v or v in (float('inf'), float('-inf')):
        return None
    return '%.6g' % v


def round_float_imm(v):
    """Float reading of a 32-bit immediate if it is a 'round' value (few mantissa bits, sane exponent)."""
    v &= 0xffffffff
    if v in (0, 0x80000000):
        return None
    exp = (v >> 23) & 0xff
    mant = v & 0x7fffff
    if not (0x70 <= exp <= 0x98):          # ~1e-5 .. 3e7
        return None
    if mant & 0x3ff:                        # more than 13 significant mantissa bits -> not a literal-looking float
        return None
    return fround(struct.unpack('<f', struct.pack('<I', v))[0])


class Elf:
    def __init__(self, path):
        self.path = path
        self.f = open(path, 'rb')
        self.e = ELFFile(self.f)
        self.raw = open(path, 'rb').read()
        self.secs = [(s.name, s['sh_addr'], s['sh_addr'] + s['sh_size'], s['sh_offset'], s['sh_type'])
                     for s in self.e.iter_sections() if s['sh_addr']]
        self.text = self.e.get_section_by_name('.text')
        self.got = self.e.get_section_by_name('.got')
        self.plt = self.e.get_section_by_name('.plt')
        dsym = self.e.get_section_by_name('.dynsym')
        self.dyn = [(s.name, s['st_value'], s['st_shndx'], s['st_info']['type']) for s in dsym.iter_symbols()] if dsym else []
        self.rel_text, self.got_slot, self.plt_sym = {}, {}, {}
        for sec in self.e.iter_sections():
            if sec['sh_type'] != 'SHT_REL':
                continue
            symtab = self.e.get_section(sec['sh_link'])
            for r in sec.iter_relocations():
                t, si = r['r_info_type'], r['r_info_sym']
                sym = symtab.get_symbol(si) if si else None
                ent = (t, sym.name if sym else None, sym['st_value'] if sym else 0,
                       (sym['st_shndx'] != 'SHN_UNDEF') if sym else True)
                off = r['r_offset']
                if self.text and self.text['sh_addr'] <= off < self.text['sh_addr'] + self.text['sh_size']:
                    self.rel_text[off] = ent
                elif self.got and self.got['sh_addr'] <= off < self.got['sh_addr'] + self.got['sh_size']:
                    self.got_slot[off] = ent
        # PLT entries: decode `jmp [abs]` or `jmp [ebx+d]`
        if self.plt:
            md = Cs(CS_ARCH_X86, CS_MODE_32); md.detail = True
            pa, ps = self.plt['sh_addr'], self.plt['sh_size']
            code = self.bytes_at(pa, ps)
            for i in md.disasm(code, pa):
                if i.mnemonic == 'jmp' and i.operands and i.operands[0].type == X86_OP_MEM:
                    m = i.operands[0].mem
                    slot = (self.got['sh_addr'] + m.disp) if m.base == X86_REG_EBX else (m.disp & 0xffffffff)
                    ent = self.got_slot.get(slot)
                    if ent:
                        # the PLT entry starts at the 16-byte boundary containing this jmp
                        self.plt_sym[pa + ((i.address - pa) // 16) * 16] = ent

    def sec_of(self, a):
        for s in self.secs:
            if s[1] <= a < s[2]:
                return s
        return None

    def bytes_at(self, a, n):
        s = self.sec_of(a)
        if not s or s[4] == 'SHT_NOBITS':
            return None
        o = s[3] + (a - s[1])
        return self.raw[o:o + n]

    def dword(self, a):
        b = self.bytes_at(a, 4)
        return struct.unpack('<I', b)[0] if b and len(b) == 4 else None

    def cstring(self, a, maxlen=512):
        s = self.sec_of(a)
        if not s or s[0] not in ('.rodata', '.data') or s[4] == 'SHT_NOBITS':
            return None
        o = s[3] + (a - s[1])
        end = self.raw.find(b'\0', o, o + maxlen)
        if end <= o:
            return None
        b = self.raw[o:end]
        if len(b) >= 2 and all(32 <= c < 127 or c in (9, 10, 13) for c in b):
            return b.decode('latin-1')
        return None

    def fconst(self, a, size):
        b = self.bytes_at(a, size)
        if not b or len(b) != size:
            return None
        if size == 4:
            return fround(struct.unpack('<f', b)[0])
        if size == 8:
            return fround(struct.unpack('<d', b)[0])
        return None


def functions(elf):
    st = elf.e.get_section_by_name('.symtab') or elf.e.get_section_by_name('.dynsym')
    ta, te = elf.text['sh_addr'], elf.text['sh_addr'] + elf.text['sh_size']
    by = collections.defaultdict(list)
    data_syms = {}
    for s in st.iter_symbols():
        t, v, sz = s['st_info']['type'], s['st_value'], s['st_size']
        if t == 'STT_FUNC' and ta <= v < te and s.name:
            by[v].append((s.name, s['st_info']['bind'], sz))
        elif t == 'STT_OBJECT' and s.name and s['st_shndx'] != 'SHN_UNDEF':
            data_syms[v] = s.name
    rank = {'STB_GLOBAL': 0, 'STB_WEAK': 1, 'STB_LOCAL': 2}
    out = []
    for a in sorted(by):
        names = sorted(by[a], key=lambda x: (rank.get(x[1], 3), x[0]))
        size = max(x[2] for x in by[a])
        out.append({'addr': a, 'size': size, 'names': [x[0] for x in names], 'name': names[0][0],
                    'bind': names[0][1].replace('STB_', '').lower()})
    # fill zero sizes up to the next symbol
    for i, f in enumerate(out):
        if not f['size']:
            nxt = out[i + 1]['addr'] if i + 1 < len(out) else te
            f['size'] = nxt - f['addr']
    return out, data_syms


def analyze(elf, funcs, data_syms):
    md = Cs(CS_ARCH_X86, CS_MODE_32); md.detail = True
    starts = {f['addr']: f for f in funcs}
    got = elf.got['sh_addr'] if elf.got else None
    for f in funcs:
        a, n = f['addr'], f['size']
        code = elf.bytes_at(a, n)
        rec = collections.defaultdict(list)
        pic = None
        insns = list(md.disasm(code, a))
        f['ninsn'] = len(insns)
        for k, i in enumerate(insns):
            m = i.mnemonic
            relocs = [(o, elf.rel_text[o]) for o in range(i.address, i.address + i.size) if o in elf.rel_text]
            # PIC prologue: call next; pop ebx; add ebx, imm
            if m == 'call' and i.operands and i.operands[0].type == X86_OP_IMM and i.operands[0].imm == i.address + i.size \
                    and k + 2 < len(insns) and insns[k + 1].mnemonic == 'pop' and insns[k + 2].mnemonic == 'add':
                p, ad = insns[k + 1], insns[k + 2]
                if ad.operands[1].type == X86_OP_IMM:
                    pic = (p.address + (ad.operands[1].imm & 0xffffffff)) & 0xffffffff
                continue
            handled = set()
            for o, (t, sname, sval, defined) in relocs:
                inplace = elf.dword(o)
                handled.add(o)
                if t == R_386_PC32:
                    if defined and sval in starts:
                        rec['calls'].append(sval)
                    elif defined:
                        rec['calls'].append(sval)
                    else:
                        rec['ext_calls'].append(sname)
                    continue
                if t == R_386_RELATIVE:
                    addr = inplace
                elif t == R_386_32:
                    if not defined:
                        if m in ('call', 'jmp'):
                            rec['ext_calls'].append(sname)
                        else:
                            rec['data_syms'].append(sname)
                        continue
                    addr = (sval + inplace) & 0xffffffff
                else:
                    continue
                ref(elf, rec, i, addr, data_syms, starts)
            if m in ('call', 'jmp') or (m.startswith('j') and m != 'jmp'):
                if i.operands and i.operands[0].type == X86_OP_IMM and not relocs:
                    tgt = i.operands[0].imm & 0xffffffff
                    if elf.plt and elf.plt['sh_addr'] <= tgt < elf.plt['sh_addr'] + elf.plt['sh_size']:
                        ent = elf.plt_sym.get(tgt)
                        if ent:
                            t, sname, sval, defined = ent
                            if defined and sval in starts:
                                rec['calls'].append(sval)
                            else:
                                rec['ext_calls'].append(sname)
                    elif m == 'call' or (m == 'jmp' and not (a <= tgt < a + n)):
                        if tgt in starts:
                            rec['calls'].append(tgt)
                elif m in ('call', 'jmp') and i.operands and i.operands[0].type == X86_OP_MEM and pic is not None \
                        and i.operands[0].mem.base == X86_REG_EBX and not relocs:
                    slot = (pic + i.operands[0].mem.disp) & 0xffffffff
                    ent = elf.got_slot.get(slot)
                    if ent and ent[1]:
                        if ent[3] and ent[2] in starts:
                            rec['calls'].append(ent[2])
                        else:
                            rec['ext_calls'].append(ent[1])
                continue
            imm_rel = bool(i.imm_offset) and (i.address + i.imm_offset) in handled
            disp_rel = bool(i.disp_offset) and (i.address + i.disp_offset) in handled
            for op in i.operands:
                if op.type == X86_OP_IMM and not imm_rel:
                    v = op.imm
                    if m in ('add', 'sub') and i.operands[0].type == X86_OP_REG and i.operands[0].reg == X86_REG_ESP:
                        continue
                    if m == 'ret':
                        continue
                    sv = v - (1 << 32) if v & 0x80000000 and v > 0 else v
                    if abs(sv) >= 16:
                        rec['consts'].append(sv & 0xffffffff)
                    if op.size == 4 or abs(sv) > 0xffff:
                        fv = round_float_imm(v)
                        if fv:
                            rec['floats'].append(fv)
                elif op.type == X86_OP_MEM:
                    mm = op.mem
                    if disp_rel:
                        continue
                    if pic is not None and mm.base == X86_REG_EBX and mm.index == X86_REG_INVALID:
                        addr = (pic + mm.disp) & 0xffffffff
                        if elf.got and elf.got['sh_addr'] <= addr < elf.got['sh_addr'] + elf.got['sh_size'] and m != 'lea':
                            ent = elf.got_slot.get(addr)
                            if ent and ent[1]:
                                if ent[3]:
                                    rec['data_syms'].append(ent[1])
                                    rec['data_refs'].append(ent[2])
                                    s = elf.cstring(ent[2])
                                    if s:
                                        rec['strings'].append(s)
                                else:
                                    rec['data_syms'].append(ent[1])
                            elif ent and ent[0] == R_386_RELATIVE:
                                ref(elf, rec, i, elf.dword(addr) or 0, data_syms, starts, slot=True)
                        else:
                            ref(elf, rec, i, addr, data_syms, starts, memsize=op.size if m != 'lea' else 0)
                        continue
                    if mm.base not in (X86_REG_ESP, X86_REG_EBP, X86_REG_INVALID) and mm.disp:
                        rec['disps'].append(mm.disp)
            # FPU constants through relocated addresses were handled in ref(); record mem size there
        for k2 in ('strings', 'floats', 'consts', 'disps', 'ext_calls', 'calls', 'fnptrs', 'data_syms', 'data_refs', 'globals'):
            f[k2] = rec.get(k2, [])
        f['pic'] = pic is not None


def ref(elf, rec, insn, addr, data_syms, starts, memsize=None, slot=False):
    m = insn.mnemonic
    if addr in starts:
        if m in ('call', 'jmp'):
            rec['calls'].append(addr)
        else:
            rec['fnptrs'].append(addr)
        return
    s = elf.cstring(addr)
    if s is not None and m in ('push', 'mov', 'lea') or (s is not None and slot):
        rec['strings'].append(s)
        return
    rec['data_refs'].append(addr)
    sec = elf.sec_of(addr)
    if sec and sec[0] in ('.data', '.bss'):
        rec['globals'].append(addr)
    if addr in data_syms:
        rec['data_syms'].append(data_syms[addr])
    # floating constant loads
    if any(m.startswith(p) for p in FPU_MEM):
        size = memsize
        if size is None:
            for op in insn.operands:
                if op.type == X86_OP_MEM:
                    size = op.size
        sec = elf.sec_of(addr)
        if size in (4, 8) and sec and sec[0] == '.rodata':
            v = elf.fconst(addr, size)
            if v:
                rec['floats'].append(v)


def extract(module):
    path = os.path.join(BIN, module)
    elf = Elf(path)
    funcs, data_syms = functions(elf)
    analyze(elf, funcs, data_syms)
    starts_all = {f['addr'] for f in funcs}
    callers = collections.defaultdict(set)
    for k, f in enumerate(funcs):
        f['order'] = k
        d = demangle(f['name'])
        f['sig'] = d
        f['demangled'] = d['demangled'] if d else f['name']
        for c in f['calls']:
            callers[c].add(f['addr'])
    for f in funcs:
        f['callers'] = sorted(callers.get(f['addr'], ()))
    # relocated words in data sections (function-pointer tables, vtables, string tables)
    words = []
    for sec in elf.e.iter_sections():
        if sec['sh_type'] != 'SHT_REL':
            continue
        tgt = elf.e.get_section(sec['sh_info']) if sec['sh_info'] else None
        symtab = elf.e.get_section(sec['sh_link'])
        for r in sec.iter_relocations():
            off = r['r_offset']
            ds = elf.sec_of(off)
            if not ds or ds[0] not in ('.data', '.rodata'):
                continue
            t = r['r_info_type']
            inplace = elf.dword(off) or 0
            if t == R_386_RELATIVE:
                v = inplace
            elif t == R_386_32 and r['r_info_sym']:
                sy = symtab.get_symbol(r['r_info_sym'])
                if sy['st_shndx'] == 'SHN_UNDEF':
                    continue
                v = (sy['st_value'] + inplace) & 0xffffffff
            else:
                continue
            kind = 'F' if v in starts_all else ('S' if elf.cstring(v) is not None else 'D')
            words.append([off, v, kind, elf.cstring(v) if kind == 'S' else None])
    words.sort()
    vtables = []
    st = elf.e.get_section_by_name('.symtab')
    if st:
        for sy in st.iter_symbols():
            if sy['st_info']['type'] == 'STT_OBJECT' and (sy.name.startswith('__vt_') or sy.name.startswith('_vt.')):
                vtables.append([sy.name, sy['st_value'], sy['st_size']])
    comment = elf.e.get_section_by_name('.comment')
    comp = sorted(set(x for x in comment.data().split(b'\0') if x)) if comment else []
    res = {'module': module, 'path': os.path.relpath(path, ROOT).replace('\\', '/'),
           'compilers': [c.decode('latin-1') for c in comp],
           'text': [elf.text['sh_addr'], elf.text['sh_size']], 'functions': funcs, 'data_words': words,
           'vtables': sorted(vtables, key=lambda v: v[1]),
           'sections': [[s[0], s[1], s[2]] for s in elf.secs]}
    os.makedirs(OUT, exist_ok=True)
    json.dump(res, open(os.path.join(OUT, 'elf_%s.json' % module), 'w'), indent=0)
    return res


def load(module):
    p = os.path.join(OUT, 'elf_%s.json' % module)
    if not os.path.exists(p) or os.path.getmtime(p) < max(os.path.getmtime(__file__),
                                                          os.path.getmtime(os.path.join(os.path.dirname(__file__), 'gcc2demangle.py'))):
        return extract(module)
    return json.load(open(p))


def main(argv):
    mods = argv or MODULES
    for m in mods:
        r = extract(m)
        F = r['functions']
        print('%-12s functions %4d  bytes %7d  demangled %4d  with strings %4d  ext calls %4d  internal call edges %5d  pic %d  %s' % (
            m, len(F), sum(f['size'] for f in F), sum(1 for f in F if f['sig']),
            sum(1 for f in F if f['strings']), sum(1 for f in F if f['ext_calls']),
            sum(len(f['calls']) for f in F), sum(1 for f in F if f['pic']), '; '.join(r['compilers'])[:80]))


if __name__ == '__main__':
    main(sys.argv[1:])
