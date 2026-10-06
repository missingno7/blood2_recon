"""LithTech 1.x RezMgr (REZ v1) archive reader/extractor.

Usage:
  python scripts/rez.py list FILE.REZ [--filter EXT]
  python scripts/rez.py extract FILE.REZ OUTDIR [--filter EXT,EXT]

Format (from on-disk evidence, RezMgr Version 1):
  header: CR LF FileType[60] CR LF UserTitle[60] CR LF EOF(0x1A)   (127 bytes)
          u32 FileFormatVersion, RootDirPos, RootDirSize, RootDirTime,
              NextWritePos, Time, LargestKeyAry, LargestDirNameSize,
              LargestRezNameSize, LargestCommentSize; u8 IsSorted
  dir entry: u32 Type(0=resource,1=dir), Pos, Size, Time, then
    dir:      name\0                  (Pos/Size -> child entry block)
    resource: u32 ID, char ext[4] (reversed, NUL padded), u32 NumKeys,
              name\0, comment\0, NumKeys*u32
"""
import os, struct, sys, datetime

HDR = 127

def _cstr(b, o):
    e = b.index(b'\0', o)
    return b[o:e].decode('latin-1'), e + 1

class Rez:
    def __init__(self, path):
        self.path = path
        self.f = open(path, 'rb')
        h = self.f.read(HDR + 41)
        if h[2:8] != b'RezMgr':
            raise ValueError('not a RezMgr file: %s' % path)
        f = struct.unpack_from('<10IB', h, HDR)
        (self.version, self.root_pos, self.root_size, self.root_time, self.next_write,
         self.time, self.largest_keys, self.largest_dirname, self.largest_rezname,
         self.largest_comment, self.is_sorted) = f
        self.entries = []          # (path, id, ext, pos, size, time)
        self._walk(self.root_pos, self.root_size, '')

    def _walk(self, pos, size, prefix):
        self.f.seek(pos)
        b = self.f.read(size)
        o = 0
        subdirs = []
        while o < len(b):
            typ, p, s, t = struct.unpack_from('<4I', b, o); o += 16
            if typ == 1:
                name, o = _cstr(b, o)
                subdirs.append((p, s, prefix + name + '/'))
            elif typ == 0:
                rid, ext, nkeys = struct.unpack_from('<I4sI', b, o); o += 12
                name, o = _cstr(b, o)
                _comment, o = _cstr(b, o)
                o += 4 * nkeys
                ext = ext.rstrip(b'\0')[::-1].decode('latin-1')
                fn = name + ('.' + ext if ext else '')
                self.entries.append((prefix + fn, rid, ext, p, s, t))
            else:
                raise ValueError('bad entry type %d at dir %#x+%#x' % (typ, pos, o - 16))
        for p, s, pre in subdirs:
            self._walk(p, s, pre)

    def read(self, entry):
        self.f.seek(entry[3])
        return self.f.read(entry[4])

def _match(e, filt):
    return not filt or e[2].lower() in filt

def main(argv):
    if len(argv) < 2:
        print(__doc__); return 2
    cmd, path = argv[0], argv[1]
    filt = None
    if '--filter' in argv:
        filt = set(x.lower() for x in argv[argv.index('--filter') + 1].split(','))
    r = Rez(path)
    if cmd == 'list':
        for e in r.entries:
            if _match(e, filt):
                ts = datetime.datetime.utcfromtimestamp(e[5]).strftime('%Y-%m-%d %H:%M:%S') if e[5] else '-'
                print('%10d %s %s' % (e[4], ts, e[0]))
    elif cmd == 'extract':
        out = argv[2]
        for e in r.entries:
            if not _match(e, filt): continue
            dst = os.path.join(out, *e[0].split('/'))
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            with open(dst, 'wb') as g:
                g.write(r.read(e))
            if e[5]:
                os.utime(dst, (e[5], e[5]))
    else:
        print(__doc__); return 2

if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
