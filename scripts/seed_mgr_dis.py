"""Seed pass (client/server/network managers): annotated disassembly of Blood II engine functions.

Usage:
  python scripts/seed_mgr_dis.py MODULE RVA [RVA ...] [--size N] [--fields]
  (MODULE = Server.dll | Client.exe, image from assets/b2.1; or a path to any PE image, e.g. the
   Shogo 2.2 debug server.dll in build/engine_evidence/shogo22beta -- no atlas names then)

Prints each function (extent from analysis/engine_functions.json, or --size) with:
  call/jmp targets  -> atlas name (analysis/atlas.json) or IAT import name
  absolute operands -> string literal contents (if they point at a C string) or a global label from
                       GLOBALS below (names there are hypotheses of this seed pass unless marked)
--fields: also prints a summary of [reg+disp] displacements per base register (layout recovery aid).
Read-only helper; proves nothing by itself.
"""
import argparse, collections, json, os, re, struct, sys

sys.path.insert(0, os.path.dirname(__file__))
import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))

# Global labels (RVA -> name). Provenance: LOG = recon/engine/LOG.md; MGR = this pass (see
# docs/seed_pass/managers.md for proof of each).
GLOBALS = {
    'Server.dll': {0x4f5c0: 'g_pServerMgr[LOG]', 0x4f5c8: 'g_StringHead[LOG]', 0x4eea0: 'g_bDebugStrings[LOG]'},
    'Client.exe': {},
}


def load_names(module):
    names = {}
    p = os.path.join(ROOT, 'analysis', 'atlas.json')
    for f in json.load(open(p))['functions']:
        if f['module'] == module:
            names[int(f['rva'], 16)] = (f['name'] or ('fn_%x' % int(f['rva'], 16)), f['size'], f['tu'])
    return names


class Img:
    def __init__(self, module):
        self.module = module
        path = module if os.path.exists(module) else os.path.join(ROOT, 'assets', 'b2.1', module)
        self.pe = pefile.PE(path)
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.iat = {}
        for imp in getattr(self.pe, 'DIRECTORY_ENTRY_IMPORT', []):
            for i in imp.imports:
                self.iat[i.address - self.base] = i.name.decode() if i.name else '#%d' % i.ordinal
        self.names = load_names(module)
        self.globals = dict(GLOBALS.get(module, {}))
        extra = os.path.join(ROOT, 'build', 'seedpass', 'managers', 'globals_%s.json' % module.split('.')[0])
        if os.path.exists(extra):
            for k, v in json.load(open(extra)).items():
                self.globals[int(k, 16)] = v

    def get(self, rva, n):
        try:
            return self.pe.get_data(rva, n)
        except Exception:
            return b''

    def cstr(self, rva):
        d = self.get(rva, 96)
        if not d:
            return None
        z = d.find(b'\0')
        s = d[:z] if z >= 0 else d
        if len(s) >= 2 and all(32 <= c < 127 or c in (9, 10, 13) for c in s):
            return s.decode('latin1')
        return None

    def label(self, rva):
        if rva in self.iat:
            return '[IAT %s]' % self.iat[rva]
        if rva in self.names:
            return self.names[rva][0]
        if rva in self.globals:
            return self.globals[rva]
        s = self.cstr(rva)
        if s is not None:
            return repr(s)
        return None


def disasm(img, rva, size, fields=None):
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = False
    code = img.get(rva, size)
    out = []
    for i in md.disasm(code, rva):
        txt = '%s %s' % (i.mnemonic, i.op_str)
        b = i.bytes
        note = []
        if (b[0] in (0xE8, 0xE9) and i.size == 5) or (b[0] == 0x0F and 0x80 <= b[1] <= 0x8F and i.size == 6) \
                or (0x70 <= b[0] <= 0x7F or b[0] == 0xEB) and i.size == 2:
            tgt = int(i.op_str, 16) if i.op_str.startswith('0x') else None
            if tgt is not None:
                if rva <= tgt < rva + size:
                    txt = '%s +%#x' % (i.mnemonic, tgt - rva)
                else:
                    note.append(img.label(tgt) or 'fn_%x' % tgt)
        for m in re.finditer(r'0x([0-9a-f]{5,8})', i.op_str):
            v = int(m.group(1), 16) - img.base
            if 0 <= v < img.pe.OPTIONAL_HEADER.SizeOfImage and not (rva <= v < rva + size):
                lab = img.label(v)
                if lab and lab not in note:
                    note.append(lab)
                elif not lab:
                    note.append('g_%x' % v)
        if fields is not None:
            for m in re.finditer(r'\[(e[a-z]{2})(?: \+ (0x[0-9a-f]+|\d+))?\]', i.op_str):
                fields[m.group(1)].add(int(m.group(2), 0) if m.group(2) else 0)
        out.append('  %6x  %-44s %s' % (i.address, txt, ('; ' + ', '.join(note)) if note else ''))
    return out


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('module'); ap.add_argument('rvas', nargs='+')
    ap.add_argument('--size', type=int); ap.add_argument('--fields', action='store_true')
    a = ap.parse_args(argv)
    img = Img(a.module)
    for r in a.rvas:
        rva = int(r, 16)
        nm = img.names.get(rva)
        size = a.size or (nm[1] if nm else 64)
        print('== %s %#x size %d  %s  [%s]' % (a.module, rva, size, nm[0] if nm else '?',
                                               (nm[2] or '').split('\\')[-1] if nm else ''))
        fl = collections.defaultdict(set) if a.fields else None
        print('\n'.join(disasm(img, rva, size, fl)))
        if fl:
            for reg, ds in sorted(fl.items()):
                print('   fields %s: %s' % (reg, ' '.join('%#x' % d for d in sorted(ds))))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
