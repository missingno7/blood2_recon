"""String-literal ancestry of the Sudden Attack "Johnson" tree vs Jupiter and AVP2-Reconstructed, against
the Blood II 2.1 binaries (Client.exe, Server.dll, d3d.ren, soft.ren).

Usage: python scripts/johnsonstrings.py [--out analysis/suddenattack_strings.json] [--scratch DIR]

For each Blood II binary: first-party printable strings (srcsim rules: >= 8 chars, >= 3 letters, not
present in the MSVC5 CRT/MFC libs). A source literal "hits" a binary string if it is contained in it.
Per tree (Johnson_Engine+Johnson_Libs / Jupiter (both clones) / AVP2-Reconstructed src+include) we compute the
binary strings it explains, then the strings explained by Johnson and by neither of the others
(JOHNSON_ONLY candidates), re-checked against the raw text of every Jupiter/AVP2 file (any extension) to
exclude literals that are only hidden in comments, resource scripts or macros.

The repository output holds counts and file paths only; the literal strings themselves are written to
the scratch dir (default build/johnson_strings), never into the repo tree.
"""
import argparse, collections, json, os, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from strcheck import bin_strings

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
EA = os.path.join(ROOT, 'assets', 'external')
TREES = {
    'johnson': [os.path.join(EA, 'gh_suddenattack', 'code', 'Johnson_Engine'),
                os.path.join(EA, 'gh_suddenattack', 'code', 'Johnson_Libs')],
    'jupiter': [os.path.join(EA, 'gh_jupiter', 'Jupiter'), os.path.join(EA, 'jupiter_jsj2008')],
    'avp2': [os.path.join(EA, 'gh_avp2_recon')],
}
BINS = ['Client.exe', 'Server.dll', 'd3d.ren', 'soft.ren']
LIBS = [r'C:\tools\msvc5_sp3\VC\LIB\LIBCMT.LIB', r'C:\tools\msvc5_sp3\VC\MFC\LIB\NAFXCW.LIB']
CODE = ('.cpp', '.c', '.h', '.hpp', '.inl', '.rc')
LIT = re.compile(r'"((?:[^"\\\n]|\\.){8,})"')


def unesc(s):
    return re.sub(r'\\(.)', lambda m: {'n': '\n', 't': '\t', 'r': '\r'}.get(m.group(1), m.group(1)), s)


def literals(root_list):
    """-> {literal: [relative file, ...]} (first 6 files) for code files."""
    out = collections.defaultdict(list)
    for r in root_list:
        for dp, dn, fn in os.walk(r):
            dn[:] = [d for d in dn if d != '.git']
            for n in fn:
                if not n.lower().endswith(CODE):
                    continue
                p = os.path.join(dp, n)
                t = open(p, 'rb').read().decode('latin-1')
                t = re.sub(r'//[^\n]*', '', t)
                for m in LIT.finditer(t):
                    l = unesc(m.group(1))
                    if re.search(r'[A-Za-z]{3}', l):
                        f = os.path.relpath(p, r).replace(os.sep, '/')
                        if len(out[l]) < 6 and f not in out[l]:
                            out[l].append(r.split(os.sep)[-1] + ':' + f if False else f)
    return out


def raw_blob(root_list, needles):
    """which needles occur anywhere (any file type, raw bytes) in the trees."""
    found = set()
    pend = {n: n.encode('latin-1', 'replace') for n in needles}
    for r in root_list:
        for dp, dn, fn in os.walk(r):
            dn[:] = [d for d in dn if d != '.git']
            for n in fn:
                p = os.path.join(dp, n)
                try:
                    if os.path.getsize(p) > 40_000_000:
                        continue
                    b = open(p, 'rb').read()
                except OSError:
                    continue
                for k, kb in list(pend.items()):
                    if kb in b:
                        found.add(k)
                        del pend[k]
                if not pend:
                    return found
    return found


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=os.path.join(ROOT, 'analysis', 'suddenattack_strings.json'))
    ap.add_argument('--scratch', default=os.path.join(ROOT, 'build', 'johnson_strings'))
    a = ap.parse_args(argv)
    libstr = set()
    for l in LIBS:
        if os.path.exists(l):
            libstr |= bin_strings(l)
    lits = {k: literals(v) for k, v in TREES.items()}
    for k, v in lits.items():
        print('%-8s %d distinct literals' % (k, len(v)), flush=True)
    res = {}
    os.makedirs(a.scratch, exist_ok=True)
    for b in BINS:
        bs = {x for x in bin_strings(os.path.join(ROOT, 'assets', 'b2.1', b))
              if re.search(r'[A-Za-z]{3}', x) and len(x) >= 8 and x not in libstr}
        blob = '\x00'.join(sorted(bs))
        expl = {}
        hitlit = {}
        for k, L in lits.items():
            hit = {l for l in L if l in blob}
            hitlit[k] = hit
            expl[k] = {s for s in bs if any(l in s for l in hit)}
        union_other = expl['jupiter'] | expl['avp2']
        j_only_strings = expl['johnson'] - union_other
        # raw re-check: literal hits unique to johnson that exist textually in the other trees
        j_only_lits = {l for l in hitlit['johnson'] if l not in hitlit['jupiter'] and l not in hitlit['avp2']}
        n_before = len(j_only_lits)
        raw_other = raw_blob(TREES['jupiter'] + TREES['avp2'], j_only_lits)
        j_only_lits -= raw_other
        files = collections.Counter()
        for l in j_only_lits:
            for f in lits['johnson'][l]:
                files[f] += 1
        hitfiles = collections.Counter()
        for l in hitlit['johnson']:
            for f in lits['johnson'][l]:
                hitfiles[f] += 1
        res[b] = {
            'johnson_hit_files': hitfiles.most_common(30),
            'first_party_strings': len(bs),
            'explained': {k: len(v) for k, v in expl.items()},
            'explained_pct': {k: round(100.0 * len(v) / max(len(bs), 1), 1) for k, v in expl.items()},
            'jupiter_or_avp2': len(union_other), 'jupiter_or_avp2_pct': round(100.0 * len(union_other) / max(len(bs), 1), 1),
            'johnson_not_in_jupiter_or_avp2_strings': len(j_only_strings),
            'johnson_only_literals_before_raw_check': n_before,
            'johnson_only_literals_after_raw_check': len(j_only_lits),
            'unexplained_by_all': len(bs - expl['johnson'] - union_other),
            'johnson_only_files': files.most_common(40),
            'johnson_not_jupiter': len(expl['johnson'] - expl['jupiter']),
            'johnson_not_avp2': len(expl['johnson'] - expl['avp2']),
            'avp2_not_johnson_or_jupiter': len(expl['avp2'] - expl['johnson'] - expl['jupiter']),
            'jupiter_not_johnson': len(expl['jupiter'] - expl['johnson']),
            'avp2_not_johnson': len(expl['avp2'] - expl['johnson']),
        }
        with open(os.path.join(a.scratch, b + '.johnson_only.txt'), 'w', encoding='utf-8') as f:
            for l in sorted(j_only_lits):
                f.write('%s\t%s\n' % (repr(l), ','.join(lits['johnson'][l])))
        print(b, json.dumps({k: v for k, v in res[b].items() if k != 'johnson_only_files'}), flush=True)
    json.dump(res, open(a.out, 'w'), indent=1)


if __name__ == '__main__':
    main(sys.argv[1:])
