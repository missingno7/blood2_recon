"""Intel C/C++ code-generation idiom census (which Intel compiler built a renderer?).

Usage:
  python scripts/iclidioms.py FILE [FILE...]        # PE images (.ren/.dll/.exe) or COFF objects (.obj)
  python scripts/iclidioms.py --json FILE...

Counts over the executable sections (linear capstone sweep; good enough for a census, not a disassembly):
  calls_mem_reg   call dword ptr [reg+disp]  (memory-operand indirect call through a non-esp register base; ICL 2.4: 0)
  calls_mem_esp   call dword ptr [esp+disp]  (call through a stack slot; ICL 2.4 emits these)
  calls_reg       call reg
  calls_mem_abs   call dword ptr [abs]      (IAT calls)
  lea_esp         lea r32,[esp+N]
  mov_add_esp     mov r,imm ; add r,esp     (ICL 2.4 form of a stack address)
  pad_lea7        8D B4 26 00 00 00 00      (lea esi,[esi+0] padding)
  add_esp_neg     add esp,-N
  push4           push edi/esi/ebp/ebx prologue
  movsx           movsx
  shl_sar24       shl r,24 ; sar r,24
  fldcw           fldcw
For PE images it also prints the PE timestamp, linker version and the Rich header entries (scripts/peinfo.py).
"""
import json, os, struct, sys
import capstone
from capstone import x86

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import coff

KEYS = ['calls_mem_reg', 'calls_mem_esp', 'calls_reg', 'calls_mem_abs', 'lea_esp', 'mov_add_esp', 'pad_lea7', 'add_esp_neg', 'push4',
        'movsx', 'shl_sar24', 'fldcw', 'insns']


def census(code):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    c = dict.fromkeys(KEYS, 0)
    c['pad_lea7'] = code.count(b'\x8d\xb4\x26\x00\x00\x00\x00')
    c['push4'] = code.count(b'\x57\x56\x55\x53')
    prev = None
    off = 0
    n = len(code)
    while off < n:
        got = False
        for i in md.disasm(code[off:off + 4096], off):
            got = True
            off = i.address + i.size
            c['insns'] += 1
            m = i.mnemonic
            ops = i.operands
            if m == 'call' and ops:
                o = ops[0]
                if o.type == x86.X86_OP_REG:
                    c['calls_reg'] += 1
                elif o.type == x86.X86_OP_MEM:
                    if o.mem.base == x86.X86_REG_ESP:
                        c['calls_mem_esp'] += 1
                    elif o.mem.base:
                        c['calls_mem_reg'] += 1
                    else:
                        c['calls_mem_abs'] += 1
            elif m == 'lea' and len(ops) == 2 and ops[1].type == x86.X86_OP_MEM and ops[1].mem.base == x86.X86_REG_ESP:
                c['lea_esp'] += 1
            elif m == 'add' and len(ops) == 2 and ops[0].type == x86.X86_OP_REG:
                if ops[0].reg == x86.X86_REG_ESP and ops[1].type == x86.X86_OP_IMM and ops[1].imm < 0:
                    c['add_esp_neg'] += 1
                elif (ops[1].type == x86.X86_OP_REG and ops[1].reg == x86.X86_REG_ESP and prev is not None
                      and prev.mnemonic == 'mov' and prev.operands[0].type == x86.X86_OP_REG
                      and prev.operands[0].reg == ops[0].reg and prev.operands[1].type == x86.X86_OP_IMM):
                    c['mov_add_esp'] += 1
            elif m.startswith('movsx'):
                c['movsx'] += 1
            elif m == 'sar' and len(ops) == 2 and ops[1].type == x86.X86_OP_IMM and ops[1].imm == 24 and prev is not None \
                    and prev.mnemonic == 'shl' and len(prev.operands) == 2 and prev.operands[1].type == x86.X86_OP_IMM \
                    and prev.operands[1].imm == 24:
                c['shl_sar24'] += 1
            elif m == 'fldcw':
                c['fldcw'] += 1
            prev = i
        if not got:
            off += 1
            prev = None
    return c


def pe_code(data):
    import pefile
    pe = pefile.PE(data=data, fast_load=True)
    code = b''.join(s.get_data() for s in pe.sections if s.Characteristics & 0x20000020)
    meta = {'timestamp': pe.FILE_HEADER.TimeDateStamp,
            'linker': '%d.%02d' % (pe.OPTIONAL_HEADER.MajorLinkerVersion, pe.OPTIONAL_HEADER.MinorLinkerVersion)}
    try:
        import peinfo
        d = peinfo.describe(data)
        meta['rich'] = d.get('rich')
        meta['utc'] = d.get('timestamp_utc') or d.get('utc')
    except Exception as e:  # noqa
        meta['rich'] = 'n/a (%s)' % e
    return code, meta


def obj_code(data):
    o = coff.CoffObj(data)
    code = b''.join(data[s['ptr']:s['ptr'] + s['size']] for s in o.sections if s['flags'] & 0x20 and s['ptr'])
    return code, {'comp_id': o.comp_id}


def main(argv):
    as_json = '--json' in argv
    files = [a for a in argv if a != '--json']
    out = {}
    for f in files:
        data = open(f, 'rb').read()
        if data[:2] == b'MZ':
            code, meta = pe_code(data)
        else:
            code, meta = obj_code(data)
        c = census(code)
        c.update(meta)
        c['code_bytes'] = len(code)
        out[f] = c
        if not as_json:
            print('%s  code %d B' % (f, len(code)))
            print('   ' + '  '.join('%s %d' % (k, c[k]) for k in KEYS))
            if 'linker' in meta:
                print('   ts %s linker %s rich %s' % (meta.get('utc') or meta['timestamp'], meta['linker'], meta.get('rich')))
    if as_json:
        print(json.dumps(out, indent=1, default=str))


if __name__ == '__main__':
    main(sys.argv[1:])
