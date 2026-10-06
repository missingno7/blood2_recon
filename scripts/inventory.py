"""Phase 0 evidence inventory.

Walks assets/<set>/ (read-only), and produces:
  oracle/manifests/<set>.tsv               every file: size, mtime, sha256, md5
  oracle/manifests/<set>.disc.tsv          files inside raw disc images (hashed in place)
  oracle/manifests/rez/<set>__<rez>.tsv    every REZ entry: size, time, sha256
  oracle/extracted/<set>/<rez>/<file>      executable REZ entries (dll/lto/ren/exe), gitignored
  analysis/pe_metadata.json                one record per unique PE/NE (by sha256) + all locations

Usage: python scripts/inventory.py [SET ...]   (default: all sets)
"""
import datetime, hashlib, json, os, sys

sys.path.insert(0, os.path.dirname(__file__))
import peinfo, rawiso, rez

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
ASSETS = os.path.join(ROOT, 'assets')
MAN = os.path.join(ROOT, 'oracle', 'manifests')
EXTRACT = os.path.join(ROOT, 'oracle', 'extracted')
PEJSON = os.path.join(ROOT, 'analysis', 'pe_metadata.json')
SKIP_SETS = {'archives', 'external'}
CODE_EXT = {'dll', 'lto', 'ren', 'exe', 'drv', 'm3d', 'tsk', 'dle', 'bmi', '8bi', 'asi', 'flt'}
DISC_EXT = {'.bin', '.bwi', '.iso', '.img'}


def hashes(path=None, data=None):
    s, m = hashlib.sha256(), hashlib.md5()
    if data is not None:
        s.update(data); m.update(data)
    else:
        with open(path, 'rb') as f:
            for chunk in iter(lambda: f.read(1 << 22), b''):
                s.update(chunk); m.update(chunk)
    return s.hexdigest(), m.hexdigest()


def iso(ts):
    return datetime.datetime.fromtimestamp(ts, datetime.timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ') if ts else '-'


class PEDB:
    def __init__(self):
        self.db = {}
        if os.path.exists(PEJSON):
            self.db = json.load(open(PEJSON))

    def add(self, data, location, sha):
        if data[:2] != b'MZ':
            return
        rec = self.db.get(sha)
        if rec is None:
            info = peinfo.describe(data)
            if info is None:
                return
            rec = self.db[sha] = {'size': len(data), 'info': info, 'locations': []}
        if location not in rec['locations']:
            rec['locations'].append(location)
            rec['locations'].sort()

    def drop_set(self, setname):
        for sha in list(self.db):
            locs = [l for l in self.db[sha]['locations'] if not l.startswith(setname + '/')]
            if locs:
                self.db[sha]['locations'] = locs
            else:
                del self.db[sha]

    def save(self):
        os.makedirs(os.path.dirname(PEJSON), exist_ok=True)
        with open(PEJSON, 'w') as f:
            json.dump(dict(sorted(self.db.items(), key=lambda kv: kv[1]['locations'][0])), f, indent=1)


def do_rez(setname, relpath, abspath, pedb):
    r = rez.Rez(abspath)
    tag = relpath.replace('/', '_')
    os.makedirs(os.path.join(MAN, 'rez'), exist_ok=True)
    with open(os.path.join(MAN, 'rez', '%s__%s.tsv' % (setname, tag)), 'w', newline='\n') as out:
        out.write('# rez=%s version=%d time=%s entries=%d\n' % (relpath, r.version, iso(r.time), len(r.entries)))
        out.write('path\tid\tsize\ttime_utc\tsha256\n')
        for e in r.entries:
            data = r.read(e)
            sha, _ = hashes(data=data)
            out.write('%s\t%d\t%d\t%s\t%s\n' % (e[0], e[1], e[4], iso(e[5]), sha))
            if e[2].lower() in CODE_EXT:
                dst = os.path.join(EXTRACT, setname, tag, *e[0].split('/'))
                os.makedirs(os.path.dirname(dst), exist_ok=True)
                with open(dst, 'wb') as g:
                    g.write(data)
                pedb.add(data, '%s/%s!%s' % (setname, relpath, e[0]), sha)


def do_disc(setname, relpath, abspath, pedb):
    img = rawiso.RawIso(abspath)
    with open(os.path.join(MAN, '%s.disc.tsv' % setname), 'w', newline='\n') as out:
        out.write('# image=%s sector=%d joliet=%s\n' % (relpath, img.sec, img.joliet))
        out.write('path\tsize\tmtime\tsha256\tmd5\n')
        for path, lba, size, ts in sorted(img.walk()):
            data = img.read_extent(lba, size)
            sha, md5 = hashes(data=data)
            out.write('%s\t%d\t%s\t%s\t%s\n' % (path, size, ts.strftime('%Y-%m-%dT%H:%M:%S') if ts else '-', sha, md5))
            pedb.add(data, '%s/%s!%s' % (setname, relpath, path), sha)


def do_set(setname, pedb):
    base = os.path.join(ASSETS, setname)
    pedb.drop_set(setname)
    rows = []
    for dp, dn, fn in os.walk(base):
        dn.sort()
        for n in sorted(fn):
            ap = os.path.join(dp, n)
            rel = os.path.relpath(ap, base).replace('\\', '/')
            st = os.stat(ap)
            sha, md5 = hashes(ap)
            rows.append('%s\t%d\t%s\t%s\t%s' % (rel, st.st_size, iso(st.st_mtime), sha, md5))
            low = n.lower()
            ext = os.path.splitext(low)[1]
            if low.endswith('.rez'):
                do_rez(setname, rel, ap, pedb)
            elif ext in DISC_EXT and st.st_size > 10 << 20:
                do_disc(setname, rel, ap, pedb)
            elif st.st_size < 64 << 20:
                with open(ap, 'rb') as f:
                    head = f.read(2)
                if head == b'MZ':
                    pedb.add(open(ap, 'rb').read(), '%s/%s' % (setname, rel), sha)
    with open(os.path.join(MAN, setname + '.tsv'), 'w', newline='\n') as out:
        out.write('path\tsize\tmtime_utc\tsha256\tmd5\n')
        out.write('\n'.join(rows) + '\n')
    print('%-18s %5d files' % (setname, len(rows)))


def main(argv):
    os.makedirs(MAN, exist_ok=True)
    sets = argv or sorted(d for d in os.listdir(ASSETS) if os.path.isdir(os.path.join(ASSETS, d)) and d not in SKIP_SETS)
    pedb = PEDB()
    for s in sets:
        do_set(s, pedb)
        pedb.save()
    print('unique PE/NE images:', len(pedb.db))


if __name__ == '__main__':
    main(sys.argv[1:])
