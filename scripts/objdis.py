"""Disassemble a COFF object (or .lib member) with symbolic relocations and CodeView locals.

Usage:
  python scripts/objdis.py OBJ|LIB[:MEMBER_SUBSTRING] [--func SUBSTRING] [--no-data] [--no-debug]

For every code section: the function symbol(s), the instructions with relocation operands
replaced by their target symbol (``sym+addend``), and the CodeView 4 (VC5, 32-bit type index
"_ST" records) symbols from the matching per-function .debug$S section (parameters/locals with
their frame offsets or registers, blocks, labels).  Data sections (.rdata/.data/.bss and COMDAT
data such as string literals and vtables) are hex dumped with their relocations.

As a module:  disasm_section(obj, idx) -> [(offset, size, bytes, text)]
"""
import argparse, os, struct, sys

sys.path.insert(0, os.path.dirname(__file__))
import coff
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

RELTYPE = {0x06: 'DIR32', 0x07: 'DIR32NB', 0x14: 'REL32', 0x0A: 'SECTION', 0x0B: 'SECREL'}
CV_REGS = {17: 'eax', 18: 'ecx', 19: 'edx', 20: 'ebx', 21: 'esp', 22: 'ebp', 23: 'esi', 24: 'edi',
           1: 'al', 2: 'cl', 3: 'dl', 4: 'bl', 9: 'ax', 10: 'cx', 11: 'dx', 12: 'bx', 13: 'sp', 14: 'bp',
           15: 'si', 16: 'di'}


def load(spec):
    """Return [(name, CoffObj)] for 'file.obj', 'file.lib' or 'file.lib:substr'."""
    path, _, sub = spec.partition('.lib:')
    if _:
        path += '.lib'
    data = open(path, 'rb').read()
    if data[:8] == b'!<arch>\n':
        return [(n, coff.CoffObj(b)) for n, b in coff.read_archive(data) if sub.lower() in n.lower()]
    return [(path, coff.CoffObj(data))]


def sym_by_index(o):
    return {s['index']: s for s in o.symbols}


def reloc_map(o, idx):
    byidx = sym_by_index(o)
    return {va: (byidx[si]['name'] if si in byidx else '#%d' % si, typ) for va, si, typ in o.relocs(idx)}


def sym_label(o, name, secnum_hint=None):
    return name


def disasm_section(o, idx, md=None):
    md = md or Cs(CS_ARCH_X86, CS_MODE_32)
    data = o.section_data(idx)
    rel = reloc_map(o, idx)
    out = []
    pos = 0
    while pos < len(data):
        insns = list(md.disasm(data[pos:], pos, count=1))
        if not insns:
            out.append((pos, 1, data[pos:pos + 1], 'db %02x' % data[pos]))
            pos += 1
            continue
        i = insns[0]
        txt = '%s %s' % (i.mnemonic, i.op_str)
        notes = []
        for k in range(i.address, i.address + i.size):
            if k in rel:
                nm, typ = rel[k]
                add = struct.unpack_from('<i', data, k)[0] if k + 4 <= len(data) else 0
                if typ == 0x14:
                    notes.append('-> %s%s' % (nm, '' if add == 0 else '%+d' % add))
                else:
                    notes.append('[%s]%s%s' % (RELTYPE.get(typ, typ), nm, '' if add == 0 else '%+#x' % add))
        if notes:
            if i.bytes[0] == 0xE8 and i.size == 5:
                txt = 'call ' + notes[0][3:]
            else:
                txt += '    ; ' + ', '.join(notes)
        out.append((i.address, i.size, i.bytes, txt))
        pos += i.size
    return out


def parse_cv(data):
    """Yield (rectype, payload) from a CV4 .debug$S section (skips the 4-byte signature)."""
    p = 4 if data[:4] in (bytes([1, 0, 0, 0]), bytes([2, 0, 0, 0])) else 0
    while p + 4 <= len(data):
        ln, typ = struct.unpack_from('<HH', data, p)
        yield typ, data[p + 4:p + 2 + ln]
        p += 2 + ln


def pstr(b, off):
    n = b[off]
    return b[off + 1:off + 1 + n].decode('latin-1')


def cv_text(data):
    lines = []
    depth = 0
    for typ, b in parse_cv(data):
        ind = '  ' * depth
        if typ in (0x100A, 0x100B):          # S_LPROC32_ST / S_GPROC32_ST
            plen, dstart, dend, ti = struct.unpack_from('<IIII', b, 12)
            lines.append('%sPROC %s len=%d dbg=[%d,%d) type=%#x' % (ind, pstr(b, 35), plen, dstart, dend, ti))
            depth += 1
        elif typ == 0x1006:                  # S_BPREL32_ST
            off, ti = struct.unpack_from('<iI', b, 0)
            lines.append('%sBPREL [ebp%+d] %s type=%#x' % (ind, off, pstr(b, 8), ti))
        elif typ == 0x1001:                  # S_REGISTER_ST
            ti, reg = struct.unpack_from('<IH', b, 0)
            lines.append('%sREG %s %s type=%#x' % (ind, CV_REGS.get(reg, reg), pstr(b, 6), ti))
        elif typ == 0x0207 or typ == 0x1103:  # S_BLOCK32
            lines.append('%sBLOCK' % ind)
            depth += 1
        elif typ == 0x0006:
            depth = max(0, depth - 1)
        elif typ == 0x0209 or typ == 0x1105:
            lines.append('%sLABEL off=%d %s' % (ind, struct.unpack_from('<I', b, 0)[0], pstr(b, 7)))
        elif typ == 0x1007 or typ == 0x1008:
            ti = struct.unpack_from('<I', b, 0)[0]
            lines.append('%s%s %s type=%#x' % (ind, 'LDATA' if typ == 0x1007 else 'GDATA', pstr(b, 10), ti))
        elif typ == 0x1002:
            ti, = struct.unpack_from('<I', b, 0)
            lines.append('%sCONST %s' % (ind, pstr(b, 6) if b[4] < 0x80 else '?'))
        elif typ == 0x1003:
            lines.append('%sUDT %s' % (ind, pstr(b, 4)))
        elif typ == 0x0009:
            lines.append('%sOBJNAME %s' % (ind, pstr(b, 4)))
        elif typ == 0x0001:
            lines.append('%sCOMPILE machine=%d lang=%d flags=%s ver=%s' % (ind, b[0], b[1], b[2:4].hex(), pstr(b, 4)))
        else:
            lines.append('%srec %#06x %s' % (ind, typ, b[:24].hex()))
    return lines


def assoc_debug(o):
    """Map code section idx -> list of .debug$S section idx associated via COMDAT aux records."""
    out = {}
    data = o.data
    symptr = struct.unpack_from('<I', data, 8)[0]
    for s in o.symbols:
        if s['class'] == 3 and s['naux'] and s['name'] in ('.debug$S', '.debug$F'):
            aux = data[symptr + (s['index'] + 1) * 18:symptr + (s['index'] + 2) * 18]
            num, sel = struct.unpack_from('<H', aux, 12)[0], aux[14]
            if sel == 5:
                out.setdefault(num - 1, []).append(s['section'] - 1)
    return out


def line_table(o, i):
    """{offset: absolute source line} for code section i (COFF line numbers + .bf base line)."""
    data = o.data
    hdr = 20 + struct.unpack_from('<H', data, 16)[0] + i * 40
    lnptr, nln = struct.unpack_from('<I', data, hdr + 28)[0], struct.unpack_from('<H', data, hdr + 34)[0]
    symptr = struct.unpack_from('<I', data, 8)[0]
    base = None
    for sy in o.symbols:
        if sy['name'] == '.bf' and sy['section'] == i + 1 and sy['naux']:
            base = struct.unpack_from('<H', data, symptr + (sy['index'] + 1) * 18 + 4)[0]
            break
    out = {}
    for k in range(nln):
        a, ln = struct.unpack_from('<IH', data, lnptr + k * 6)
        if ln == 0x7FFF:
            continue
        if ln and base is not None:
            out.setdefault(a, []).append(base + ln)
        elif not ln and base is not None:
            out.setdefault(0, []).append(base)
    return out


def dump(o, name, func=None, data=True, debug=True):
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    print('##### %s' % name)
    dbg = assoc_debug(o)
    for i, s in enumerate(o.sections):
        syms = [sy for sy in o.symbols if sy['section'] == i + 1 and sy['class'] in (2, 3)
                and not sy['name'].startswith('.')]
        names = ' '.join('%s@%d' % (sy['name'], sy['value']) for sy in syms)
        if func and func not in names:
            continue
        if s['flags'] & 0x20:
            print('\n=== sec%d %s size=%d %s' % (i + 1, s['name'], s['size'], names))
            ins = disasm_section(o, i, md)
            while len(ins) > 1 and ins[-1][3].strip() == 'nop':
                ins.pop()
            lt = line_table(o, i)
            for off, sz, b, txt in ins:
                lbl = [sy['name'] for sy in syms if sy['value'] == off]
                for l in lbl:
                    print('  %s:' % l)
                ln = ' '.join('L%d' % x for x in lt.get(off, []))
                print('%-7s %04x  %-20s %s' % (ln, off, b.hex(), txt))
            if debug:
                for d in dbg.get(i, []):
                    if o.sections[d]['name'] == '.debug$S':
                        for l in cv_text(o.section_data(d)):
                            print('    ; ' + l)
        elif data and s['name'] in ('.rdata', '.data', '.bss', '.CRT$XCU') or (data and s['name'].startswith('.rdata')):
            body = o.section_data(i)
            rel = reloc_map(o, i)
            print('\n=== sec%d %s size=%d %s' % (i + 1, s['name'], s['size'], names))
            if s['flags'] & 0x80:
                continue
            p = 0
            while p < len(body):
                if p in rel:
                    print('    %04x  [%s]%s%+#x' % (p, RELTYPE.get(rel[p][1]), rel[p][0], struct.unpack_from('<i', body, p)[0]))
                    p += 4
                    continue
                q = p
                while q < len(body) and q not in rel and q - p < 16:
                    q += 1
                chunk = body[p:q]
                print('    %04x  %-48s %r' % (p, chunk.hex(' '), chunk))
                p = q
        elif debug and s['name'] == '.debug$S' and not (s['flags'] & 0x1000) and not func:
            print('\n=== sec%d .debug$S (object-level)' % (i + 1))
            for l in cv_text(o.section_data(i)):
                if not l.startswith('CONST') and not l.startswith('UDT'):
                    print('    ; ' + l)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('input'); ap.add_argument('--func')
    ap.add_argument('--no-data', action='store_true'); ap.add_argument('--no-debug', action='store_true')
    ap.add_argument('--outdir', help='write one <member>.txt per object into this directory')
    a = ap.parse_args(argv)
    for name, o in load(a.input):
        if a.outdir:
            import io, contextlib
            os.makedirs(a.outdir, exist_ok=True)
            base = os.path.splitext(os.path.basename(name.replace(chr(92), '/')))[0]
            buf = io.StringIO()
            with contextlib.redirect_stdout(buf):
                dump(o, name, a.func, not a.no_data, not a.no_debug)
            open(os.path.join(a.outdir, base + '.txt'), 'w').write(buf.getvalue())
        else:
            dump(o, name, a.func, not a.no_data, not a.no_debug)


if __name__ == '__main__':
    main(sys.argv[1:])
