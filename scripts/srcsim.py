"""Source-tree ancestry vs binary modules: which string literals of a source tree occur in each
Blood II engine binary, per file and per directory, and how much of the binary's own text-like
string set the tree explains.

Usage:
  python scripts/srcsim.py SOURCE_DIR [SOURCE_DIR ...] [--bin assets/b2.1/Client.exe ...] [--top 25] [--json OUT]

Binary strings that also occur in Microsoft CRT/MFC libraries are discarded first (they would be
explained by any C/C++ program). Literal length >= 8 with >= 3 letters. Evidence of ancestry
(shared messages, console variables, file names), not of code identity.
"""
import argparse, collections, glob, json, os, re, sys

sys.path.insert(0, os.path.dirname(__file__))
from strcheck import bin_strings

LIT = re.compile(r'"((?:[^"\\\n]|\\.){8,})"')
DEFAULT_BINS = ['assets/b2.1/' + m for m in ('Client.exe', 'Server.dll', 'd3d.ren', 'soft.ren',
                                             'softsnd.dll', 'ima.dll', 'DE_Msg.dll')]
LIBS = [r'C:\tools\msvc5_sp3\VC\LIB\LIBCMT.LIB', r'C:\tools\msvc5_sp3\VC\MFC\LIB\NAFXCW.LIB']


def unesc(s):
    return re.sub(r'\\(.)', lambda m: {'n': '\n', 't': '\t', 'r': '\r'}.get(m.group(1), m.group(1)), s)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('src', nargs='+'); ap.add_argument('--bin', action='append')
    ap.add_argument('--top', type=int, default=25); ap.add_argument('--json')
    a = ap.parse_args(argv)
    libstr = set()
    for l in LIBS:
        if os.path.exists(l):
            libstr |= bin_strings(l)
    bins = {}
    for b in a.bin or DEFAULT_BINS:
        s = {x for x in bin_strings(b) if re.search(r'[A-Za-z]{3}', x) and len(x) >= 8 and x not in libstr}
        bins[os.path.basename(b)] = s
    blobs = {k: '\x00'.join(v) for k, v in bins.items()}
    explained = {k: set() for k in bins}
    rows = []
    for root in a.src:
        for dp, dn, fn in os.walk(root):
            for n in fn:
                if not n.lower().endswith(('.cpp', '.c', '.h', '.hpp', '.inl', '.cxx')):
                    continue
                p = os.path.join(dp, n)
                t = re.sub(r'//[^\n]*', '', open(p, encoding='latin-1').read())
                L = {unesc(m.group(1)) for m in LIT.finditer(t)}
                L = {l for l in L if re.search(r'[A-Za-z]{3}', l)}
                hit = {}
                for k, blob in blobs.items():
                    h = {l for l in L if l in blob}
                    if h:
                        hit[k] = len(h)
                        explained[k] |= {s for s in bins[k] if any(l in s for l in h)}
                if hit:
                    rows.append((max(hit.values()), len(L), os.path.relpath(p, root).replace(os.sep, '/'), hit))
    rows.sort(reverse=True)
    summary = {k: {'binary_strings': len(bins[k]), 'explained': len(explained[k]),
                   'explained_pct': round(100.0 * len(explained[k]) / max(len(bins[k]), 1), 1)} for k in bins}
    print('binary first-party strings explained by the tree:')
    for k, v in summary.items():
        print('  %-12s %4d / %4d = %5.1f%%' % (k, v['explained'], v['binary_strings'], v['explained_pct']))
    print('files with overlap: %d' % len(rows))
    for r in rows[:a.top]:
        print('  %3d/%3d %-64s %s' % (r[0], r[1], r[2][-64:], r[3]))
    if a.json:
        json.dump({'src': a.src, 'summary': summary, 'files': rows}, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main(sys.argv[1:])
