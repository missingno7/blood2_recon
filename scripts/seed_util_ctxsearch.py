"""Seed pass helper (utility / math / model / packet strand): TU-context search for header inline functions.

VC5 orders the operands of commutative (mostly x87) operations according to the translation unit's
symbol-table context, so the out-of-line copy of an inline header function can differ from the original
by a few operand swaps unless it is compiled after a comparable amount of preceding code. This script
compiles, for each requested function, a one-function harness TU

    <k filler functions>  #include <header>  #pragma inline_depth(0)  caller()  #pragma inline_depth()
(--after: the fillers follow the #include)

for k = 0..K and reports the first k at which the out-of-line copy is byte-identical (relocations masked)
somewhere in the module, plus its RVA. It proves only that the released/candidate source can produce those
bytes; the fillers are not reconstructions.

Usage:
  python scripts/seed_util_ctxsearch.py --module Server.dll --header basedefs_de.h \
      --call "Mat_Identity=Mat_Identity((DMatrix*)p0);" [--call ...] [--kmax 40] [--inc DIR] [--json OUT]
The caller has parameters void *p0..p5 and float f.
"""
import argparse, json, os, subprocess, sys

sys.path.insert(0, os.path.dirname(__file__))
import coff, pefile
from build import toolchain_env, tool
from objmatch import patterns, find_all

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--module', required=True); ap.add_argument('--header', required=True)
    ap.add_argument('--call', action='append', required=True); ap.add_argument('--kmax', type=int, default=40)
    ap.add_argument('--inc', action='append', default=[]); ap.add_argument('--json')
    ap.add_argument('--cflags')
    ap.add_argument('--after', action='store_true', help='put the filler definitions after the #include')
    a = ap.parse_args(argv)
    man = json.load(open(os.path.join(ROOT, 'recon', 'engine', 'manifest.json')))
    mcfg = man['modules'][a.module]
    env = toolchain_env(mcfg['toolchain'], None)
    out = os.path.join(ROOT, 'build', 'seedpass', 'util', 'ctx')
    os.makedirs(out, exist_ok=True)
    incs = []
    for d in a.inc + man['include_dirs']:
        incs += ['/I', os.path.join(ROOT, d) if not os.path.isabs(d) else d]
    pe = pefile.PE(os.path.join(ROOT, 'assets', 'b2.1', a.module), fast_load=True)
    ts = next(s for s in pe.sections if s.Characteristics & 0x20)
    text = ts.get_data()[:ts.Misc_VirtualSize]
    res = {}
    for c in a.call:
        fn, stmt = c.split('=', 1)
        found = None
        for k in range(a.kmax + 1):
            src = os.path.join(out, 'ctx_%s.cpp' % fn)
            obj = os.path.join(out, 'ctx_%s_%s.obj' % (fn, a.module.split('.')[0]))
            fill = ''.join('int ctx_filler%d(int a,int b,int c){ return a*b+c-%d; }\n' % (n, n) for n in range(k))
            with open(src, 'w') as f:
                if not a.after:
                    f.write(fill)
                f.write('#include "%s"\n' % a.header)
                if a.after:
                    f.write(fill)
                f.write('#pragma inline_depth(0)\n')
                f.write('void ctx_force(void *p0, void *p1, void *p2, void *p3, void *p4, void *p5, float f)\n{\n    %s\n}\n' % stmt)
                f.write('#pragma inline_depth()\n')
            cmd = [tool(env, 'cl')] + (a.cflags or mcfg['cflags']).split() + incs + ['/c', '/Fo' + obj, src]
            r = subprocess.run(cmd, env=env, capture_output=True, text=True, errors='replace')
            if r.returncode:
                print(fn, 'COMPILE FAILED', r.stdout[-800:]); break
            o = coff.CoffObj(open(obj, 'rb').read())
            hit = None
            for i, sname, funcs, data, mask in patterns(o):
                for name, s0, e0 in funcs:
                    if name.startswith('?%s@' % fn):
                        h = find_all(text, data[s0:e0], mask[s0:e0], limit=2)
                        if h:
                            hit = (name, [hex(ts.VirtualAddress + x) for x in h], e0 - s0)
            if hit:
                found = {'k': k, 'symbol': hit[0], 'rva': hit[1], 'size': hit[2]}
                break
        res[fn] = found
        print('%-34s %s' % (fn, found))
    if a.json:
        json.dump(res, open(a.json, 'w'), indent=1)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
