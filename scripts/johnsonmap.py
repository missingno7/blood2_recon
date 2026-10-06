"""Differential map of the Sudden Attack "Johnson" engine tree against Jupiter and AVP2-Reconstructed.

Usage: python scripts/johnsonmap.py [--out analysis/suddenattack_johnson.json] [--roots Johnson_Engine Johnson_Libs]

Evidence tool only; reads assets/external/gh_suddenattack (unclear provenance), gh_jupiter, jupiter_jsj2008
(Jupiter descendants) and gh_avp2_recon (LT2.2). It stores *no* source text: output is paths, counts and
similarity numbers.

Per Johnson source file (.cpp/.c/.h/.inl) the best counterpart is searched in the Jupiter set and in the
AVP2 set, by base name and by shared-line index (so renamed/moved files are found too). Similarity is the
difflib ratio of comment-stripped, whitespace-normalised, blank/brace-only-dropped line sequences.

Classes:
  IDENTICAL_TO_JUPITER   normalised line sequence equal to some Jupiter file
  NEAR_JUPITER           best Jupiter ratio >= 0.85 (small diff)
  DIVERGENT              counterpart(s) exist (best ratio >= 0.25) but nothing >= 0.85 in Jupiter
  JOHNSON_ONLY           no counterpart >= 0.25 in either set
Flag closer_to_avp2: AVP2 ratio exceeds the Jupiter ratio by >= 0.05 (Johnson keeps an older form).
"""
import argparse, collections, difflib, hashlib, json, os, re, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
EXT = ('.cpp', '.c', '.h', '.hpp', '.inl')
EXT_ASSETS = os.path.join(ROOT, 'assets', 'external')
SA = os.path.join(EXT_ASSETS, 'gh_suddenattack', 'code')
JUP = [os.path.join(EXT_ASSETS, 'gh_jupiter', 'Jupiter'), os.path.join(EXT_ASSETS, 'jupiter_jsj2008')]
AVP = [os.path.join(EXT_ASSETS, 'gh_avp2_recon', 'src'), os.path.join(EXT_ASSETS, 'gh_avp2_recon', 'include')]

COMMENT = re.compile(r'//[^\n]*|/\*.*?\*/', re.S)


def norm_lines(text):
    text = COMMENT.sub(' ', text)
    out = []
    for l in text.split('\n'):
        l = re.sub(r'\s+', ' ', l.strip())
        if len(l) <= 1:  # blank, '{', '}'
            continue
        out.append(l)
    return out


def read(p):
    with open(p, 'rb') as f:
        return f.read().decode('latin-1')


def walk(roots):
    for r in roots:
        for dp, dn, fn in os.walk(r):
            dn[:] = [d for d in dn if d != '.git']
            for n in fn:
                if n.lower().endswith(EXT):
                    yield os.path.join(dp, n)


class Corpus:
    def __init__(self, roots, label):
        self.label = label
        self.files = []       # (path, lines)
        self.byname = collections.defaultdict(list)
        self.index = collections.defaultdict(set)   # line -> file ids
        self.sig = {}         # hash of full normalised content -> id
        for p in walk(roots):
            L = norm_lines(read(p))
            i = len(self.files)
            self.files.append((p, L))
            self.byname[os.path.basename(p).lower()].append(i)
            self.sig.setdefault(hashlib.md5('\n'.join(L).encode('latin-1')).hexdigest(), i)
            for l in set(L):
                if len(l) >= 24:
                    self.index[l].add(i)

    def candidates(self, name, lines, topn=4):
        c = set(self.byname.get(name.lower(), []))
        votes = collections.Counter()
        for l in set(lines):
            if len(l) >= 24:
                ids = self.index.get(l)
                if ids and len(ids) <= 40:
                    for i in ids:
                        votes[i] += 1
        for i, _ in votes.most_common(topn):
            c.add(i)
        return c

    def best(self, name, lines):
        h = hashlib.md5('\n'.join(lines).encode('latin-1')).hexdigest()
        if h in self.sig and lines:
            return 1.0, self.files[self.sig[h]][0], True
        best = (0.0, None)
        for i in self.candidates(name, lines):
            p, L = self.files[i]
            if not L or not lines:
                continue
            # cheap upper bound before the quadratic matcher
            sm = difflib.SequenceMatcher(None, lines, L, autojunk=False)
            if sm.real_quick_ratio() < best[0] or sm.quick_ratio() < best[0]:
                continue
            r = sm.ratio() if len(lines) * len(L) < 4e7 else sm.quick_ratio()
            if r > best[0]:
                best = (r, p)
        return best[0], best[1], False


def rel(p):
    return os.path.relpath(p, EXT_ASSETS).replace(os.sep, '/')


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=os.path.join(ROOT, 'analysis', 'suddenattack_johnson.json'))
    ap.add_argument('--roots', nargs='*', default=['Johnson_Engine', 'Johnson_Libs'])
    a = ap.parse_args(argv)
    print('indexing Jupiter ...', flush=True)
    jc = Corpus(JUP, 'jupiter')
    print('  %d files' % len(jc.files), flush=True)
    ac = Corpus(AVP, 'avp2')
    print('indexing AVP2: %d files' % len(ac.files), flush=True)
    rows = []
    for r in a.roots:
        for p in walk([os.path.join(SA, r)]):
            text = read(p)
            L = norm_lines(text)
            name = os.path.basename(p)
            jr, jp, jident = jc.best(name, L)
            ar, ap_, _ = ac.best(name, L)
            size = os.path.getsize(p)
            if jident:
                cls = 'IDENTICAL_TO_JUPITER'
            elif jr >= 0.85:
                cls = 'NEAR_JUPITER'
            elif max(jr, ar) >= 0.25:
                cls = 'DIVERGENT'
            else:
                cls = 'JOHNSON_ONLY'
            rows.append({'path': os.path.relpath(p, SA).replace(os.sep, '/'), 'bytes': size, 'lines': len(L),
                         'cls': cls, 'jup': round(jr, 3), 'jup_path': rel(jp) if jp else None,
                         'avp2': round(ar, 3), 'avp2_path': rel(ap_) if ap_ else None,
                         'closer_to_avp2': bool(ar - jr >= 0.05 and ar >= 0.25)})
    summ = collections.OrderedDict()
    for ext_kind, exts in (('source', ('.cpp', '.c')), ('headers', ('.h', '.hpp', '.inl')), ('all', EXT)):
        t = collections.OrderedDict()
        for c in ('IDENTICAL_TO_JUPITER', 'NEAR_JUPITER', 'DIVERGENT', 'JOHNSON_ONLY'):
            sel = [x for x in rows if x['cls'] == c and x['path'].lower().endswith(exts)]
            t[c] = {'files': len(sel), 'bytes': sum(x['bytes'] for x in sel),
                    'closer_to_avp2': sum(1 for x in sel if x['closer_to_avp2'])}
        summ[ext_kind] = t
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    json.dump({'source': 'gh_suddenattack 05ff49c', 'summary': summ, 'files': rows}, open(a.out, 'w'), indent=1)
    for k, t in summ.items():
        print(k)
        for c, v in t.items():
            print('  %-22s %5d files %9d B  closer_to_avp2=%d' % (c, v['files'], v['bytes'], v['closer_to_avp2']))


if __name__ == '__main__':
    main(sys.argv[1:])
