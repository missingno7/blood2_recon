"""COFF object / archive (.obj/.lib) reader.

Usage:
  python scripts/coff.py members LIB          # list members with section/symbol summary
  python scripts/coff.py symbols OBJ|LIB      # list defined/external symbols per member

As a module:
  read_archive(data) -> [(member_name, bytes)]
  CoffObj(data) -> .machine .timestamp .sections[...] .symbols[...] .comp_id
"""
import re, struct, sys


def read_archive(data):
    if data[:8] != b'!<arch>\n':
        raise ValueError('not an archive')
    o, out, longnames = 8, [], b''
    while o + 60 <= len(data):
        hdr = data[o:o + 60]
        name = hdr[:16].decode('latin-1').rstrip()
        size = int(hdr[48:58].decode().strip())
        body = data[o + 60:o + 60 + size]
        if name == '//':
            longnames = body
        elif name == '/':
            pass
        else:
            if name.startswith('/') and name[1:].isdigit():
                off = int(name[1:])
                name = longnames[off:longnames.index(b'\0', off)].decode('latin-1')
            else:
                name = name.rstrip('/')
            out.append((name, body))
        o += 60 + size + (size & 1)
    return out


class CoffObj:
    def __init__(self, data):
        self.data = data
        (self.machine, nsec, self.timestamp, symptr, nsym, opt, self.flags) = struct.unpack_from('<HHIIIHH', data, 0)
        self.is_import = self.machine == 0 and nsec == 0xFFFF
        if self.is_import:
            self.sections, self.symbols, self.comp_id = [], [], None
            return
        strtab_off = symptr + nsym * 18
        self.strtab = data[strtab_off:] if symptr else b''
        self.sections = []
        for i in range(nsec):
            o = 20 + opt + i * 40
            nm = data[o:o + 8].rstrip(b'\0').decode('latin-1')
            if nm.startswith('/'):
                nm = self._str(int(nm[1:]))
            vsize, vaddr, rsize, rptr, relptr, lnptr, nrel, nln, ch = struct.unpack_from('<IIIIIIHHI', data, o + 8)
            self.sections.append({'name': nm, 'size': rsize, 'ptr': rptr, 'relptr': relptr,
                                  'nreloc': nrel, 'flags': ch})
        self.symbols = []
        i = 0
        self.comp_id = None
        while i < nsym:
            o = symptr + i * 18
            raw = data[o:o + 8]
            name = self._str(struct.unpack_from('<I', raw, 4)[0]) if raw[:4] == b'\0\0\0\0' else raw.rstrip(b'\0').decode('latin-1')
            value, secn, typ, cls, naux = struct.unpack_from('<IhHBB', data, o + 8)
            if name == '@comp.id':
                self.comp_id = (value >> 16, value & 0xFFFF)
            self.symbols.append({'index': i, 'name': name, 'value': value, 'section': secn, 'type': typ,
                                 'class': cls, 'naux': naux})
            i += 1 + naux
        self._name_exit_callbacks()

    def _name_exit_callbacks(self):
        """Intel C++ names the exit callback of a global object '__<hex>' after an address in the compiler's own
        memory, so the name differs in every build. Several in one object become __exit_callback_<n>, counted by
        section and offset; a single one keeps its name (the manifests find it by pattern). Names only: bytes,
        relocations and places are verified as before."""
        found = [s for s in self.symbols if s['class'] == 3 and s['type'] == 0x20 and s['section'] > 0
                 and re.match(r'__[0-9a-f]{7,8}$', s['name'])]
        if len(found) > 1:
            for n, s in enumerate(sorted(found, key=lambda s: (s['section'], s['value'])), 1):
                s['name'] = '__exit_callback_%d' % n

    def _str(self, off):
        e = self.strtab.index(b'\0', off)
        return self.strtab[off:e].decode('latin-1')

    def section_data(self, idx):
        s = self.sections[idx]
        return self.data[s['ptr']:s['ptr'] + s['size']] if s['ptr'] else b''

    def relocs(self, idx):
        s = self.sections[idx]
        out = []
        for k in range(s['nreloc']):
            va, sym, typ = struct.unpack_from('<IIH', self.data, s['relptr'] + k * 10)
            out.append((va, sym, typ))
        return out

    def defined(self):
        return [s for s in self.symbols if s['section'] > 0 and s['class'] in (2, 3) and not s['name'].startswith('.')]


def _load(path):
    data = open(path, 'rb').read()
    if data[:8] == b'!<arch>\n':
        return read_archive(data)
    return [(path, data)]


def main(argv):
    cmd, path = argv[0], argv[1]
    for name, body in _load(path):
        o = CoffObj(body)
        if o.is_import:
            imp = body[20:].split(b'\0')
            print('%-40s IMPORT %s from %s' % (name, imp[0].decode('latin-1'), imp[1].decode('latin-1')))
            continue
        if cmd == 'members':
            text = sum(s['size'] for s in o.sections if s['flags'] & 0x20)
            print('%-40s ts=%08x comp_id=%s nsec=%d text=%d defs=%d' % (
                name, o.timestamp, o.comp_id, len(o.sections), text, len(o.defined())))
        elif cmd == 'symbols':
            print('==', name)
            for s in o.symbols:
                if s['class'] == 2 or (s['class'] == 3 and s['section'] > 0 and not s['name'].startswith('.')):
                    kind = 'UNDEF' if s['section'] == 0 else 'sec%d' % s['section']
                    print('   %-6s %s' % (kind, s['name']))


if __name__ == '__main__':
    main(sys.argv[1:])
