"""Diagnostic: print the Shogo 2.2 beta DEBUG server.dll body of an engine function (statement-form oracle).

The Jan 1999 -Od build (build/engine_evidence/shogo22beta/server.dll, extracted by scripts/engine_inventory.py)
keeps every inline method/operator out of line, so inline arithmetic in its body marks a macro; statement order,
return placement and named locals ([ebp-N]) are literal. Release bytes stay the only proof.

usage:
  debug_sibling.py SERVER_RVA          body of the mapped debug sibling (analysis/engine_functions.json)
  debug_sibling.py --raw DEBUG_ADDR    body at any debug address
  debug_sibling.py --range SERVER_RVA  debug functions between the mapped neighbours of an unmapped function
                                       (link order is preserved): address, size, call and x87 counts
"""
import json, sys
import pefile, capstone

DEBUG_DLL = 'build/engine_evidence/shogo22beta/server.dll'
FUNCTIONS = 'analysis/engine_functions.json'


def server_functions():
    fs = [r for r in json.load(open(FUNCTIONS))['functions'] if r['module'] == 'Server.dll']
    return sorted(fs, key=lambda r: int(r['rva'], 16))


def body(pe, addr):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    prev = ''
    for i in md.disasm(pe.get_data(addr, 0x4000), addr):
        print('%5x %s %s' % (i.address, i.mnemonic, i.op_str))
        if i.mnemonic == 'ret' and prev in ('pop ebp', 'leave'):
            return
        prev = ('%s %s' % (i.mnemonic, i.op_str)).strip()


def candidates(pe, rva):
    mapped = [(int(r['rva'], 16), int(r['debug_sibling']['rva'], 16), r['debug_sibling']['confidence'])
              for r in server_functions() if 'debug_sibling' in r]
    lo = [m for m in mapped if m[0] < rva][-1]
    hi = [m for m in mapped if m[0] > rva][0]
    rel = [r for r in server_functions() if lo[0] <= int(r['rva'], 16) <= hi[0]]
    print('# release neighbours %x->debug %x (%s) .. %x->debug %x (%s)' % (lo[0], lo[1], lo[2], hi[0], hi[1], hi[2]))
    for r in rel:
        print('#   release %s size %d%s' % (r['rva'], r['size'], '  <== target' if int(r['rva'], 16) == rva else ''))
    a, b = min(lo[1], hi[1]), max(lo[1], hi[1])
    data = pe.get_data(a, b - a + 16)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    starts = [i for i in range(len(data) - 3) if data[i:i + 3] == b'\x55\x8b\xec']
    for k, s in enumerate(starts):
        e = starts[k + 1] if k + 1 < len(starts) else len(data)
        ins = list(md.disasm(data[s:e], a + s))
        print('debug %x size %4d calls %3d x87 %3d' % (a + s, e - s, sum(i.mnemonic == 'call' for i in ins),
                                                      sum(i.mnemonic.startswith('f') for i in ins)))


def main(argv):
    if len(argv) < 2:
        sys.exit(__doc__)
    pe = pefile.PE(DEBUG_DLL, fast_load=True)
    if argv[1] == '--raw':
        return body(pe, int(argv[2], 16))
    if argv[1] == '--range':
        return candidates(pe, int(argv[2], 16))
    rva = '0x%x' % int(argv[1], 16)
    rec = [r for r in server_functions() if r['rva'] == rva]
    if not rec or 'debug_sibling' not in rec[0]:
        sys.exit('no mapped debug sibling for Server.dll %s; try --range' % rva)
    ds = rec[0]['debug_sibling']
    print('# debug sibling %s confidence %s (%s)' % (ds['rva'], ds['confidence'], ds['evidence']))
    body(pe, int(ds['rva'], 16))


if __name__ == '__main__':
    main(sys.argv)
