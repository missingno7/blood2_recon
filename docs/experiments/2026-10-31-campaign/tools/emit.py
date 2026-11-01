"""OURS (lane sonnet-order): emission order of a compiled TU object against the native address order (diagnostic).

usage: python -B emit.py TU_SUBSTR --module Client.exe|Server.dll [--src CANDIDATE.cpp] [--quiet]
Compiles the TU (canonical text, or CANDIDATE) with the manifest flags of MODULE in a temp dir and prints the functions
in object emission order (section index, offset) with their native RVA (strict rows of recon/state, manifest anchors).
Reports the number of native-order inversions between consecutive known-RVA functions.
"""
from pathlib import Path
import sys, os, re, json, argparse, tempfile, shutil, subprocess
ROOT = next(str(p) for p in Path(os.path.abspath(__file__)).parents if (p / 'AGENTS.md').is_file())  # repository root, wherever this tool is copied
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(ROOT, 'scripts'))
sys.path.insert(0, os.path.join(ROOT, 'scripts', 'agent'))
import suites, coff
from vc5phase import _cmdline
from build import run_compiler
import agentlib as A


def native_rvas(module, objname):
    out = {}
    import csv
    for r in csv.DictReader(open(os.path.join(ROOT, 'recon/state/%s.tsv' % module)), delimiter='\t'):
        if r['object'].lower() == objname.lower():
            out[r['symbol']] = int(r['rva'], 16)
    man = suites.manifest('engine', ROOT)
    for tu in man['translation_units']:
        if suites.object_name(tu).lower() == objname.lower() or os.path.splitext(os.path.basename(tu['source']))[0].lower() + '.obj' == objname.lower():
            for s, rv in tu.get('functions', {}).get(module, {}).items():
                out.setdefault(s, int(rv, 16))
    return out


def emission(tu_sub, module, src=None):
    man = suites.manifest('engine', ROOT)
    tus = [t for t in man['translation_units'] if tu_sub.lower() in t['source'].lower() and module in t['modules']]
    if len(tus) != 1:
        raise SystemExit('TU %r: %d matches' % (tu_sub, len(tus)))
    tu = tus[0]
    text = open(src or os.path.join(ROOT, tu['source']), 'rb').read()
    env, cmd = _cmdline(man, tu, module)
    d = tempfile.mkdtemp(prefix='emit_')
    try:
        sp = os.path.join(d, os.path.basename(tu['source']))
        open(sp, 'wb').write(text)
        obj = os.path.join(d, 'x.obj')
        r = run_compiler(cmd + ['/c', '/Fo' + obj, sp], env=env, capture_output=True, text=True, errors='replace',
                         cwd=os.path.dirname(os.path.join(ROOT, tu['source'])))
        if r.returncode:
            return tu, None, r.stdout[-1500:]
        o = coff.CoffObj(open(obj, 'rb').read())
        fn = []
        for sy in o.symbols:
            if sy['type'] == 0x20 and sy['section'] > 0 and sy['class'] in (2, 3):
                fn.append((sy['section'], sy['value'], sy['name']))
        fn.sort()
        nat = native_rvas(module, os.path.splitext(os.path.basename(tu['source']))[0] + '.obj')
        seq = [(n, nat.get(n)) for (_, _, n) in fn]
        return tu, seq, None
    finally:
        shutil.rmtree(d, ignore_errors=True)


def inversions(seq):
    known = [(n, r) for n, r in seq if r is not None]
    inv = [(known[i][0], known[i + 1][0]) for i in range(len(known) - 1) if known[i][1] > known[i + 1][1]]
    return known, inv


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('tu')
    ap.add_argument('--module', required=True)
    ap.add_argument('--src')
    ap.add_argument('--quiet', action='store_true')
    a = ap.parse_args()
    tu, seq, err = emission(a.tu, a.module, a.src)
    if seq is None:
        print('COMPILE ERROR', err)
        return 1
    known, inv = inversions(seq)
    if not a.quiet:
        for n, r in seq:
            print('  %-8s %s' % (hex(r) if r is not None else '-', A.undecorate(n, True)))
    print('%s %s: %d functions, %d with native RVA, %d adjacent native-order inversions' % (
        tu['source'], a.module, len(seq), len(known), len(inv)))
    for x, y in inv:
        print('   inversion: %s -> %s' % (A.undecorate(x, True), A.undecorate(y, True)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
