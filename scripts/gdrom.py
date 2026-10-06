"""Read the ISO9660 file system of a Dreamcast GD-ROM image (Redump .cue/.bin set or TOSEC/.gdi set).

Usage:
  python scripts/gdrom.py info    IMAGE.(cue|gdi)
  python scripts/gdrom.py list    IMAGE.(cue|gdi) [--glob PATTERN]
  python scripts/gdrom.py extract IMAGE.(cue|gdi) OUTDIR [--glob PATTERN]

A GD-ROM has a low-density area (tracks 1-2, an ordinary CD session with a warning file system) and the
high-density area starting at physical LBA 45000 (track 3 onward). The game's ISO9660 volume lives in the
HD area; its directory records hold *absolute* LBAs (the PVD sits at 45016), and large games split data
over track 3 and a last data track (audio/padding tracks in between). This reader therefore maps each
absolute LBA to (track file, sector) using the physical start of every track file:
  .gdi : "N start_lba type sector_size file offset" per track (start_lba = first sector of the file)
  .cue : Redump layout -- track 3 file starts at LBA 45000 (the "HIGH-DENSITY AREA" marker), every later
         file starts where the previous one ends (pregaps are stored inside the files).
Sectors: 2352-byte raw Mode 1 (user data at +16) or Mode 2 XA (+24), or 2048-byte cooked.
Also reads the IP.BIN boot header (first 256 bytes of the HD area) for the product number/version/date.
"""
import fnmatch, os, re, struct, sys, datetime

HD_START = 45000


def cue_tracks(path):
    base = os.path.dirname(path)
    files, cur, hd = [], None, False
    for line in open(path, encoding='latin-1'):
        s = line.strip()
        if s.upper().startswith('REM') and 'HIGH-DENSITY' in s.upper():
            hd = True
        m = re.match(r'FILE\s+"(.*)"\s+(\S+)', s)
        if m:
            cur = {'file': os.path.join(base, m.group(1)), 'hd': hd, 'mode': None, 'track': None}
            files.append(cur)
            continue
        m = re.match(r'TRACK\s+(\d+)\s+(\S+)', s)
        if m and cur is not None:
            cur['track'], cur['mode'] = int(m.group(1)), m.group(2).upper()
    out, lba = [], 0
    for f in files:
        n = os.path.getsize(f['file']) // 2352
        if f['hd'] and lba < HD_START:
            lba = HD_START
        out.append({'track': f['track'], 'lba': lba, 'sectors': n, 'mode': f['mode'], 'secsize': 2352, 'file': f['file']})
        lba += n
    return out


def gdi_tracks(path):
    base = os.path.dirname(path)
    lines = [l for l in open(path, encoding='latin-1').read().splitlines() if l.strip()]
    out = []
    for l in lines[1:]:
        m = re.match(r'\s*(\d+)\s+(\d+)\s+(\d+)\s+(\d+)\s+("[^"]+"|\S+)\s+(-?\d+)', l)
        if not m:
            continue
        fn = m.group(5).strip('"')
        ss = int(m.group(4))
        mode = 'AUDIO' if m.group(3) == '0' else 'MODE1/%d' % ss
        out.append({'track': int(m.group(1)), 'lba': int(m.group(2)), 'mode': mode, 'secsize': ss,
                    'file': os.path.join(base, fn), 'sectors': os.path.getsize(os.path.join(base, fn)) // ss})
    return out


class GdRom:
    def __init__(self, path):
        self.tracks = gdi_tracks(path) if path.lower().endswith('.gdi') else cue_tracks(path)
        self.fh = {}
        self.root = None
        self.joliet = False
        for lba in range(HD_START + 16, HD_START + 32):
            d = self.sector(lba)
            if d[1:6] != b'CD001' or d[0] == 255:
                break
            if d[0] == 1 and self.root is None:
                self.root = d[156:156 + 34]
                self.volume_id = d[40:72].decode('latin-1').strip()
                self.pvd_dates = {'created': d[813:830].decode('latin-1'), 'modified': d[830:847].decode('latin-1')}
                self.app_id = d[574:702].decode('latin-1').strip()
                self.publisher = d[318:446].decode('latin-1').strip()
                self.preparer = d[446:574].decode('latin-1').strip()
            if d[0] == 2 and d[88:91] in (b'%/@', b'%/C', b'%/E'):
                self.root, self.joliet = d[156:156 + 34], True

    def locate(self, lba):
        for t in self.tracks:
            if t['lba'] <= lba < t['lba'] + t['sectors'] and not t['mode'].startswith('AUDIO'):
                return t
        return None

    def sector(self, lba):
        t = self.locate(lba)
        if t is None:
            return b'\0' * 2048
        f = self.fh.get(t['file'])
        if f is None:
            f = self.fh[t['file']] = open(t['file'], 'rb')
        if t['secsize'] == 2048:
            f.seek((lba - t['lba']) * 2048)
            return f.read(2048)
        f.seek((lba - t['lba']) * 2352)
        raw = f.read(2352)
        return raw[24:24 + 2048] if raw[15] == 2 else raw[16:16 + 2048]

    def read_extent(self, lba, size):
        out = bytearray()
        for i in range((size + 2047) // 2048):
            out += self.sector(lba + i)
        return bytes(out[:size])

    def ip_bin(self):
        d = self.sector(HD_START)
        if d[:16] != b'SEGA SEGAKATANA ':
            return None
        f = lambda a, b: d[a:b].decode('latin-1').strip()
        return {'hardware_id': f(0, 16), 'maker_id': f(16, 32), 'device_info': f(32, 48), 'area': f(48, 56),
                'peripherals': f(56, 64), 'product_no': f(64, 74), 'version': f(74, 80), 'release_date': f(80, 96),
                'boot_file': f(96, 112), 'company': f(112, 128), 'title': f(128, 256)}

    def walk(self, rec=None, prefix=''):
        rec = rec or self.root
        lba, size = struct.unpack_from('<I', rec, 2)[0], struct.unpack_from('<I', rec, 10)[0]
        data = self.read_extent(lba, size)
        o = 0
        while o < len(data):
            ln = data[o]
            if ln == 0:
                o = (o // 2048 + 1) * 2048
                continue
            r = data[o:o + ln]
            o += ln
            nl = r[32]
            name = r[33:33 + nl]
            if name in (b'\x00', b'\x01'):
                continue
            name = (name.decode('utf-16-be') if self.joliet else name.decode('latin-1')).split(';')[0]
            y, mo, d, h, mi, s = r[18:24]
            ts = datetime.datetime(1900 + y, mo, d, h, mi, s) if mo else None
            elba, esz = struct.unpack_from('<I', r, 2)[0], struct.unpack_from('<I', r, 10)[0]
            if r[25] & 2:
                yield from self.walk(r, prefix + name + '/')
            else:
                yield prefix + name, elba, esz, ts


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    g = GdRom(argv[1])
    pat = argv[argv.index('--glob') + 1] if '--glob' in argv else None
    if argv[0] == 'info':
        for t in g.tracks:
            print('track %2d lba %7d sectors %7d %-12s %s' % (t['track'] or 0, t['lba'], t['sectors'], t['mode'], os.path.basename(t['file'])))
        print('IP.BIN', g.ip_bin())
        print('volume', getattr(g, 'volume_id', None), getattr(g, 'pvd_dates', None), 'app', getattr(g, 'app_id', None),
              'publisher', getattr(g, 'publisher', None), 'preparer', getattr(g, 'preparer', None))
        return 0
    for path, lba, size, ts in g.walk():
        if pat and not fnmatch.fnmatch(path.lower(), pat.lower()):
            continue
        if argv[0] == 'list':
            t = g.locate(lba)
            print('%10d %s lba %7d trk %s %s' % (size, ts.strftime('%Y-%m-%d %H:%M:%S') if ts else '-', lba,
                                                 t['track'] if t else '?', path))
        elif argv[0] == 'extract':
            dst = os.path.join(argv[2], *path.split('/'))
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            with open(dst, 'wb') as h:
                h.write(g.read_extent(lba, size))
            if ts:
                t = ts.timestamp()
                os.utime(dst, (t, t))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
