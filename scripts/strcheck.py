"""Revision heuristic: compare C string literals in source vs printable strings in a binary.

Usage: python scripts/strcheck.py SRC_DIR[,SRC_DIR...] BINARY [--show N]
Reports: literals found in binary, literals absent (newer source / conditional / dead code),
and text-like binary strings that no source literal contains (older/newer revision evidence).
"""
import os, re, sys

LIT = re.compile(r'"((?:[^"\\\n]|\\.){6,})"')
ESC = {'n': '\n', 't': '\t', '"': '"', '\\': '\\', 'r': '\r', "'": "'"}


def unescape(s):
    return re.sub(r'\\(.)', lambda m: ESC.get(m.group(1), m.group(0)), s)


def src_literals(dirs):
    lits = set()
    for d in dirs:
        for dp, dn, fn in os.walk(d):
            for n in fn:
                if n.lower().endswith(('.cpp', '.c', '.h', '.rc')):
                    t = open(os.path.join(dp, n), encoding='latin-1').read()
                    t = re.sub(r'//[^\n]*', '', t)
                    lits.update(unescape(m.group(1)) for m in LIT.finditer(t))
    return lits


def bin_strings(path):
    d = open(path, 'rb').read()
    return set(m.group().decode('latin-1') for m in re.finditer(rb'[\x20-\x7e\t\n\r]{6,}', d))


def main(argv):
    dirs = argv[0].split(',')
    show = int(argv[argv.index('--show') + 1]) if '--show' in argv else 0
    lits = src_literals(dirs)
    bs = bin_strings(argv[1])
    blob = '\x00'.join(bs)
    found = {l for l in lits if l in blob}
    missing = sorted(lits - found)
    extra = sorted(s for s in bs if not any(s in l for l in lits) and re.search(r'[a-z]{3}', s) and ' ' in s)
    print('%-12s src_literals=%d found=%d missing=%d bin_only_textlike=%d' % (
        os.path.basename(argv[1]), len(lits), len(found), len(missing), len(extra)))
    if show:
        print(' missing-from-binary:', missing[:show])
        print(' binary-only:', extra[:show])


if __name__ == '__main__':
    main(sys.argv[1:])
