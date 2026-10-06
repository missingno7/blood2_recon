"""Seed pass helper (utility / math / model / packet strand): fast compile-and-locate loop for
back-evolving a candidate source under a chosen toolchain and flags.

Usage:
  python scripts/seed_util_try.py SRC --module Server.dll|Client.exe [--toolchain msvc5_sp3]
         [--cflags "..."] [--inc DIR ...] [--at FUNCSUBSTR=0xRVA ...] [--only SUBSTR]

For every function (COMDAT) of the object: relocation-wildcarded hits in the module's .text
(EXACT_MASKED when found), and for --at targets the number of differing unmasked bytes at the given
RVA (0 = byte-identical apart from relocated fields; strict verification is scripts/seed_util_verify.py).
Objects go to build/seedpass/util/try/.
"""
import argparse, json, os, subprocess, sys

sys.path.insert(0, os.path.dirname(__file__))
import coff, pefile
from build import toolchain_env, tool
from objmatch import patterns, find_all

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('source'); ap.add_argument('--module', required=True)
    ap.add_argument('--toolchain'); ap.add_argument('--cflags')
    ap.add_argument('--inc', action='append', default=[]); ap.add_argument('--define', action='append', default=[])
    ap.add_argument('--at', action='append', default=[]); ap.add_argument('--only')
    a = ap.parse_args(argv)
    man = json.load(open(os.path.join(ROOT, 'recon', 'engine', 'manifest.json')))
    mcfg = man['modules'][a.module]
    env = toolchain_env(a.toolchain or mcfg['toolchain'], None)
    out = os.path.join(ROOT, 'build', 'seedpass', 'util', 'try')
    os.makedirs(out, exist_ok=True)
    obj = os.path.join(out, os.path.splitext(os.path.basename(a.source))[0] + '_' + a.module.split('.')[0] + '.obj')
    incs = []
    for d in a.inc + man['include_dirs']:
        incs += ['/I', os.path.join(ROOT, d) if not os.path.isabs(d) else d]
    defs = []
    for d in a.define:
        defs += ['/D', d]
    cmd = [tool(env, 'cl')] + (a.cflags or mcfg['cflags']).split() + incs + defs + ['/c', '/Fo' + obj, a.source]
    r = subprocess.run(cmd, env=env, capture_output=True, text=True, errors='replace')
    if r.returncode:
        print(r.stdout[-3000:]); return 1
    pe = pefile.PE(os.path.join(ROOT, 'assets', 'b2.1', a.module), fast_load=True)
    ts = next(s for s in pe.sections if s.Characteristics & 0x20)
    text = ts.get_data()[:ts.Misc_VirtualSize]
    trva = ts.VirtualAddress
    at = {}
    for x in a.at:
        k, v = x.rsplit('=', 1)
        at[k] = int(v, 16)
    o = coff.CoffObj(open(obj, 'rb').read())
    n_ok = n_all = 0
    for i, sname, funcs, data, mask in patterns(o):
        for fname, s0, e0 in (funcs or [('%s#%d' % (sname, i + 1), 0, len(data))]):
            if a.only and a.only not in fname:
                continue
            d, m = data[s0:e0], mask[s0:e0]
            hits = find_all(text, d, m, limit=4) if len(d) >= 6 else []
            extra = ''
            for k, rv in at.items():
                if k in fname:
                    off = rv - trva
                    nd = sum(1 for j in range(len(d)) if m[j] and (off + j >= len(text) or text[off + j] != d[j]))
                    extra = ' @%#x: %d of %d unmasked bytes differ' % (rv, nd, sum(m))
            n_all += 1
            n_ok += bool(hits)
            print('  %-13s %5d %-70s %s%s' % ('EXACT_MASKED' if hits else '-', len(d), fname[:70],
                                             [hex(trva + h) for h in hits], extra))
    print('%d/%d functions EXACT_MASKED' % (n_ok, n_all))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
