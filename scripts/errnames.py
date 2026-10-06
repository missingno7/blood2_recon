"""Harvest original function names from RETURN_ERROR / error-print sites in engine modules.

Usage: python scripts/errnames.py [MODULE ...]      (default: all runtime engine modules)

The LT1 macro RETURN_ERROR(level, fnName, err) expands (verified by the exact reconstruction of
DE\\win\\bindmgr.cpp, docs/STATUS.md) to
    dsi_OnReturnError(err); if (g_DebugLevel >= level) dsi_PrintToConsole(g_ReturnErrString, "fnName", "ERR", " ");
so each site carries the *original* name of its enclosing function as a string literal.
Per module, the (print function, format global) pair is identified as the most frequent
`push [G]; call P` preceded by two string-literal pushes whose second is an error-code-like token.
Every function containing such sites gets the fnName(s) it prints; a function printing exactly one
distinct name gets it as an original-symbol name (copy-pasted wrong names show up as conflicts).
Output: analysis/engine_errnames.json (generated, git-ignored).
"""
import collections, json, os, re, sys

sys.path.insert(0, os.path.dirname(__file__))
import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_IMM, X86_OP_MEM

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
MODULES = ['Client.exe', 'Server.dll', 'd3d.ren', 'soft.ren', 'softsnd.dll', 'ima.dll']
ERRTOK = re.compile(r'^(DE|LT|DD|DSERR|DERR|BIND|RES)_?[A-Z0-9_]+$|^[A-Z][A-Z0-9_]{3,}$')
IDENT = re.compile(r'^[A-Za-z_~][A-Za-z0-9_]*(::[A-Za-z_~][A-Za-z0-9_]*)*$')


def cstr(pe, va):
    try:
        b = pe.get_data(va - pe.OPTIONAL_HEADER.ImageBase, 128)
    except Exception:
        return None
    s = b.split(b'\0')[0]
    return s.decode('latin-1') if s and all(32 <= c < 127 for c in s) else None


def scan(module, funcs):
    return scan_path(os.path.join(ROOT, 'assets', 'b2.1', module), funcs)


def scan_path(path, funcs):
    pe = pefile.PE(path)
    base = pe.OPTIONAL_HEADER.ImageBase
    md = Cs(CS_ARCH_X86, CS_MODE_32); md.detail = True
    sites = []                      # (func_rva, P, G, fnName, err)
    for f in funcs:
        rva, size = int(f['rva'], 16), f['size']
        try:
            code = pe.get_data(rva, size)
        except Exception:
            continue
        pushes = collections.deque(maxlen=4)
        regmem = {}                 # speed-optimized code loads the format global into a register first
        for insn in md.disasm(code, base + rva):
            if insn.mnemonic == 'mov' and len(insn.operands) == 2 and insn.operands[0].type == 1                     and insn.operands[1].type == X86_OP_MEM and insn.operands[1].mem.base == 0                     and insn.operands[1].mem.index == 0:
                regmem[insn.operands[0].reg] = insn.operands[1].mem.disp & 0xFFFFFFFF
                continue
            if insn.mnemonic == 'push' and insn.operands:
                op = insn.operands[0]
                if op.type == 1 and op.reg in regmem:      # X86_OP_REG
                    pushes.append(('mem', regmem[op.reg]))
                elif op.type == X86_OP_IMM:
                    pushes.append(('imm', op.imm & 0xFFFFFFFF))
                elif op.type == X86_OP_MEM and op.mem.base == 0 and op.mem.index == 0:
                    pushes.append(('mem', op.mem.disp & 0xFFFFFFFF))
                else:
                    pushes.append(('other', 0))
            elif insn.mnemonic == 'call' and insn.operands and insn.operands[0].type == X86_OP_IMM:
                if len(pushes) >= 3 and pushes[-1][0] == 'mem' and pushes[-2][0] == 'imm' and pushes[-3][0] == 'imm':
                    fn, err = cstr(pe, pushes[-2][1]), cstr(pe, pushes[-3][1])
                    if fn and err and IDENT.match(fn) and ERRTOK.match(err):
                        sites.append((rva, insn.operands[0].imm & 0xFFFFFFFF, pushes[-1][1], fn, err))
                pushes.clear()
            elif insn.mnemonic in ('ret', 'jmp'):
                pushes.clear()
    pair = collections.Counter((s[1], s[2]) for s in sites).most_common(1)
    if not pair:
        return None
    (P, G), n = pair[0]
    names = collections.defaultdict(collections.Counter)
    for rva, p, g, fn, err in sites:
        if (p, g) == (P, G):
            names[rva][fn] += 1
    # A printed name is the enclosing function's own name only if exactly one function prints it;
    # a name printed by several functions belongs to an inlined callee (e.g. CPacket::WriteType
    # templates inlined into dozens of callers) and is reported separately as a hint.
    holders = collections.Counter(fn for c in names.values() for fn in c)
    own = {hex(r): {fn: k for fn, k in c.items() if holders[fn] == 1} for r, c in names.items()}
    inl = {hex(r): sorted(fn for fn in c if holders[fn] > 1) for r, c in names.items()}
    return {'print_fn_rva': hex(P - base), 'fmt_global_rva': hex(G - base), 'sites': n,
            'functions': {r: c for r, c in own.items() if c},
            'inlined_callee_names': {r: v for r, v in inl.items() if v}}


def main(argv):
    mods = argv or MODULES
    funcs = json.load(open(os.path.join(ROOT, 'analysis', 'engine_functions.json')))['functions']
    out = {}
    for m in mods:
        fs = [f for f in funcs if f['module'] == m and f['state'] != 'THIRD_PARTY_EXTERNAL']
        r = scan(m, fs)
        out[m] = r
        if r:
            uniq = sum(1 for c in r['functions'].values() if len(c) == 1)
            print('%-12s print=%s fmt=%s sites=%d functions=%d (single name: %d, conflicting: %d)' % (
                m, r['print_fn_rva'], r['fmt_global_rva'], r['sites'], len(r['functions']), uniq, len(r['functions']) - uniq))
        else:
            print('%-12s no RETURN_ERROR sites found' % m)
    json.dump(out, open(os.path.join(ROOT, 'analysis', 'engine_errnames.json'), 'w'), indent=1)


if __name__ == '__main__':
    main(sys.argv[1:])
