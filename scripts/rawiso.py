"""Minimal ISO9660/Joliet reader for raw 2352-byte (Mode1 or Mode2/XA Form1) or 2048-byte images.

Usage:
  python scripts/rawiso.py list IMAGE
  python scripts/rawiso.py extract IMAGE OUTDIR [--glob PATTERN]
"""
import fnmatch, os, struct, sys, datetime

class RawIso:
    def __init__(self, path):
        self.f = open(path, 'rb')
        size = os.path.getsize(path)
        self.f.seek(0); head = self.f.read(16)
        if head[:12] == b'\x00' + b'\xff' * 10 + b'\x00':
            self.sec = 2352
            self.f.seek(15); mode = self.f.read(1)[0]
            self.off = 24 if mode == 2 else 16
        else:
            self.sec, self.off = 2048, 0
        self.joliet = False
        root = None
        for lba in range(16, 32):
            d = self.sector(lba)
            t = d[0]
            if d[1:6] != b'CD001' or t == 255: break
            if t == 1 and root is None:
                root = d[156:156 + 34]
            if t == 2 and d[88:91] in (b'%/@', b'%/C', b'%/E'):
                root, self.joliet = d[156:156 + 34], True
        self.root = root

    def sector(self, lba, n=1):
        out = bytearray()
        for i in range(n):
            self.f.seek((lba + i) * self.sec + self.off)
            out += self.f.read(2048)
        return bytes(out)

    def read_extent(self, lba, size):
        nsec = (size + 2047) // 2048
        return self.sector(lba, nsec)[:size]

    def walk(self, rec=None, prefix=''):
        rec = rec or self.root
        lba, size = struct.unpack_from('<I', rec, 2)[0], struct.unpack_from('<I', rec, 10)[0]
        data = self.read_extent(lba, size)
        o = 0
        while o < len(data):
            ln = data[o]
            if ln == 0:
                o = (o // 2048 + 1) * 2048; continue
            r = data[o:o + ln]; o += ln
            nl = r[32]; name = r[33:33 + nl]
            if name in (b'\x00', b'\x01'): continue
            name = name.decode('utf-16-be') if self.joliet else name.decode('latin-1')
            name = name.split(';')[0]
            flags = r[25]
            y, mo, d, h, mi, s = r[18:24]
            ts = datetime.datetime(1900 + y, mo, d, h, mi, s) if mo else None
            elba, esz = struct.unpack_from('<I', r, 2)[0], struct.unpack_from('<I', r, 10)[0]
            if flags & 2:
                yield from self.walk(r, prefix + name + '/')
            else:
                yield prefix + name, elba, esz, ts

def main(argv):
    if len(argv) < 2: print(__doc__); return 2
    iso = RawIso(argv[1])
    pat = argv[argv.index('--glob') + 1] if '--glob' in argv else None
    for path, lba, size, ts in iso.walk():
        if pat and not fnmatch.fnmatch(path.lower(), pat.lower()): continue
        if argv[0] == 'list':
            print('%10d %s %s' % (size, ts.strftime('%Y-%m-%d %H:%M:%S') if ts else '-', path))
        elif argv[0] == 'extract':
            dst = os.path.join(argv[2], *path.split('/'))
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            with open(dst, 'wb') as g: g.write(iso.read_extent(lba, size))
            if ts:
                t = ts.timestamp(); os.utime(dst, (t, t))
    return 0

if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
