"""Instruction-level diff of one function: rebuilt (via .map) vs original.

Usage:
  python scripts/funcdiff.py ORIG REBUILT MAP SYMBOL_SUBSTRING [--orig-rva 0x1234] [--orig-size N] [--context 3]

The original function is located from --orig-rva, or bounded by the nearest rebuilt neighbours that
match the original (reloc-normalized, see pecompare.compare_functions): it starts after the previous
matched function and ends at the next matched one (link order is assumed to be the same).
Relocated operands print as <reloc>; rel32 branches leaving the function print as <ext>; branches
inside the function print as +offset.
"""
import argparse, difflib, os, re, struct, sys

sys.path.insert(0, os.path.dirname(__file__))
from pecompare import Image, parse_map, compare_functions
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

PAD = (b'\xcc', b'\x90')


def listing(img, rva, size, md):
    out = []
    code = img.get(rva, size)
    for insn in md.disasm(code, rva):
        txt = '%s %s' % (insn.mnemonic, insn.op_str)
        b = insn.bytes
        has_reloc = any(r in img.relocs for r in range(insn.address - 3, insn.address + insn.size))
        if (b[0] in (0xE8, 0xE9) and insn.size == 5) or (b[0] == 0x0F and 0x80 <= b[1] <= 0x8F and insn.size == 6):
            tgt = insn.address + insn.size + struct.unpack_from('<i', b, insn.size - 4)[0]
            txt = insn.mnemonic + (' +%#x' % (tgt - rva) if rva <= tgt < rva + size else ' <ext>')
        elif 0x70 <= b[0] <= 0x7F or b[0] == 0xEB:
            tgt = insn.address + insn.size + struct.unpack_from('<b', b, 1)[0]
            txt = insn.mnemonic + ' +%#x' % (tgt - rva)
        elif has_reloc:
            txt = re.sub(r'0x[0-9a-f]{6,8}', '<reloc>', txt)
        out.append((insn.address - rva, txt))
    return out


def locate(o, n, mapfile, rva):
    res = compare_functions(o, n, mapfile)
    prev = next((r for r in reversed(res) if r[2] < rva and r[3] is not None), None)
    nxt = next((r for r in res if r[2] > rva and r[3] is not None), None)
    orva = prev[3] + prev[4] if prev else o.sections['.text'].VirtualAddress
    while o.get(orva, 1) in PAD:
        orva += 1
    oend = nxt[3] if nxt else None
    return orva, oend, (prev[0] if prev else '-'), (nxt[0] if nxt else '-')


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('orig'); ap.add_argument('new'); ap.add_argument('map'); ap.add_argument('symbol')
    ap.add_argument('--orig-rva'); ap.add_argument('--orig-size', type=lambda x: int(x, 0))
    ap.add_argument('--context', type=int, default=3)
    a = ap.parse_args(argv)
    o, n = Image(a.orig), Image(a.new)
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    syms = parse_map(a.map, n.base)
    idx = next(i for i, s in enumerate(syms) if a.symbol in s[1])
    rva, name, obj = syms[idx]
    size = (syms[idx + 1][0] if idx + 1 < len(syms) else rva + 0x1000) - rva
    size = len(n.get(rva, size).rstrip(b'\xcc'))
    oend = None
    if a.orig_rva:
        orva = int(a.orig_rva, 0)
    else:
        orva, oend, pn, nn = locate(o, n, a.map, rva)
        print('original bounded by %s .. %s' % (pn, nn))
    osize = a.orig_size or (len(o.get(orva, oend - orva).rstrip(b'\xcc')) if oend else size + 64)
    print('%s (%s)\n  rebuilt rva %#x size %d | original rva %#x size %d' % (name, obj, rva, size, orva, osize))
    L1 = [t for _, t in listing(o, orva, osize, md)]
    L2 = [t for _, t in listing(n, rva, size, md)]
    for line in difflib.unified_diff(L1, L2, 'original', 'rebuilt', n=a.context, lineterm=''):
        print(line)


if __name__ == '__main__':
    main(sys.argv[1:])
