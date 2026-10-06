"""Diff one COFF function (from an .obj/.lib) against code at an RVA in a PE image.

Usage:
  python scripts/imgfuncdiff.py IMAGE RVA OBJ|LIB[:MEMBER] FUNC_SUBSTRING [--size N]

The object function is disassembled with objdis; relocated operands become <reloc>, rel32 calls/
jumps print as <ext>.  The image bytes at RVA (default: the object function's size) are
disassembled the same way, with operands that hold absolute addresses inside the image normalised to
<reloc>.  A unified-style diff of the two instruction streams is printed.  Useful to see how a
shipping function differs from a library object (e.g. a different header or source revision).
"""
import argparse, difflib, os, re, struct, sys

sys.path.insert(0, os.path.dirname(__file__))
import objdis, pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32


def norm(insn_txt):
    return insn_txt


def image_listing(pe, rva, size, md):
    data = pe.get_data(rva, size)
    base = pe.OPTIONAL_HEADER.ImageBase
    hi = base + pe.OPTIONAL_HEADER.SizeOfImage
    out = []
    for i in md.disasm(data, rva):
        b = i.bytes
        txt = '%s %s' % (i.mnemonic, i.op_str)
        if (b[0] in (0xE8, 0xE9) and i.size == 5) or (b[0] == 0x0F and 0x80 <= b[1] <= 0x8F and i.size == 6):
            tgt = i.address + i.size + struct.unpack_from('<i', b, i.size - 4)[0]
            txt = i.mnemonic + (' +%#x' % (tgt - rva) if rva <= tgt < rva + size else ' <ext>')
        elif 0x70 <= b[0] <= 0x7F or b[0] == 0xEB:
            tgt = i.address + i.size + struct.unpack_from('<b', b, 1)[0]
            txt = i.mnemonic + ' +%#x' % (tgt - rva)
        else:
            def rep(m):
                v = int(m.group(0), 16)
                return '<reloc>' if base <= v < hi else m.group(0)
            txt = re.sub(r'0x[0-9a-f]{5,8}', rep, txt)
        out.append((i.address - rva, txt.strip()))
    while out and out[-1][1] in ('nop', 'int3'):
        out.pop()
    return out


def obj_listing(o, sec, md):
    out = []
    rel = objdis.reloc_map(o, sec)
    for off, sz, b, txt in objdis.disasm_section(o, sec, md):
        hit = [k for k in range(off, off + sz) if k in rel]
        if hit and (b[0] in (0xE8, 0xE9)) and sz == 5:
            txt = '%s <ext>' % ('call' if b[0] == 0xE8 else 'jmp')
        elif (b[0] in (0xE8, 0xE9) and sz == 5) or (b[0] == 0x0F and sz == 6 and 0x80 <= b[1] <= 0x8F) or 0x70 <= b[0] <= 0x7F or b[0] == 0xEB:
            m = re.match(r'(\w+) (0x[0-9a-f]+|\d+)$', txt)
            if m:
                txt = '%s +%#x' % (m.group(1), int(m.group(2), 0))
        elif hit:
            txt = txt.split('    ;')[0]
            txt = re.sub(r'(?<![\w+])0(?=\]|$)|\b0x0\b', '<reloc>', txt)
            txt = re.sub(r'\[0\]', '[<reloc>]', txt)
            txt = re.sub(r', 0$', ', <reloc>', txt)
            txt = re.sub(r'^push 0$', 'push <reloc>', txt)
            txt = re.sub(r'\+ 0\]', '+ <reloc>]', txt)
        out.append((off, txt.split('    ;')[0].strip()))
    while out and out[-1][1] == 'nop':
        out.pop()
    return out


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('image'); ap.add_argument('rva'); ap.add_argument('obj'); ap.add_argument('func')
    ap.add_argument('--size', type=lambda x: int(x, 0))
    a = ap.parse_args(argv)
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    (name, o), = objdis.load(a.obj)[:1]
    sec = None
    for s in o.symbols:
        if s['section'] > 0 and a.func in s['name'] and s['type'] == 0x20:
            sec = s['section'] - 1
            print('object function:', s['name'], 'in', name)
            break
    if sec is None:
        sys.exit('function not found')
    ol = obj_listing(o, sec, md)
    size = a.size or o.sections[sec]['size']
    pe = pefile.PE(a.image, fast_load=True)
    il = image_listing(pe, int(a.rva, 0), size, md)
    L1 = ['%s' % t for _, t in il]
    L2 = ['%s' % t for _, t in ol]
    for line in difflib.unified_diff(L1, L2, 'image@' + a.rva, 'object', n=2, lineterm=''):
        print(line)


if __name__ == '__main__':
    main(sys.argv[1:])
