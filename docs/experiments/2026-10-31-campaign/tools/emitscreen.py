"""OURS (lane sonnet-order): emission-order screen. The original source must reproduce the native address order of its
own functions when compiled; any TU whose current object emits its functions in another order than the image has
a source definition order / storage-class layout that is not the original (objective, ancestor-independent signal).
usage: python -B emitscreen.py [--tu SUBSTR] [--module M] [--json OUT]
Per TU and image: functions with a native RVA in object emission order, `moves` = n - LIS(native RVA) (functions that
must change position), and the displaced names. Shared COMDAT items (templates, header inlines placed by the linker
elsewhere) are removed when their RVA lies outside the TU's own span (median +- 0x20000)."""
from pathlib import Path
import sys, os, re, json, bisect, argparse, statistics
ROOT = next(str(p) for p in Path(os.path.abspath(__file__)).parents if (p / 'AGENTS.md').is_file())  # repository root, wherever this tool is copied
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'scripts'))
sys.path.insert(0, os.path.join(ROOT, 'scripts', 'agent'))
import suites
import agentlib as A
import emit as EM


def lis(seq):
    tails, idx, prev = [], [], [-1] * len(seq)
    for i, v in enumerate(seq):
        k = bisect.bisect_left(tails, v)
        if k == len(tails):
            tails.append(v); idx.append(i)
        else:
            tails[k] = v; idx[k] = i
        prev[i] = idx[k - 1] if k > 0 else -1
    keep, i = set(), idx[-1] if idx else -1
    while i >= 0:
        keep.add(i); i = prev[i]
    return keep


def screen(tu_sub, module, src=None):
    tu, seq, err = EM.emission(tu_sub, module, src)
    if seq is None:
        return None, err
    known = [(n, r) for n, r in seq if r is not None]
    if len(known) < 3:
        return dict(tu=tu['source'], module=module, n=len(known), moves=0, displaced=[]), None
    med = statistics.median(r for _, r in known)
    known = [(n, r) for n, r in known if abs(r - med) < 0x30000 and n not in ()]
    keep = lis([r for _, r in known])
    disp = [A.undecorate(known[i][0], True) for i in range(len(known)) if i not in keep]
    return dict(tu=tu['source'], module=module, n=len(known), moves=len(known) - len(keep), displaced=disp), None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tu')
    ap.add_argument('--module')
    ap.add_argument('--json')
    a = ap.parse_args()
    man = suites.manifest('engine', ROOT)
    out = []
    for tu in man['translation_units']:
        if a.tu and a.tu.lower() not in tu['source'].lower():
            continue
        for module in tu['modules']:
            if a.module and module != a.module:
                continue
            try:
                r, err = screen(os.path.basename(tu['source']), module)
            except SystemExit as e:
                continue
            if r is None:
                print('%-52s %-10s COMPILE ERROR' % (tu['source'].replace('recon/', ''), module))
                continue
            out.append(r)
            print('%-52s %-10s n=%3d moves=%2d %s' % (r['tu'].replace('recon/', ''), module, r['n'], r['moves'],
                                                       ', '.join(x[:30] for x in r['displaced'][:8])))
    if a.json:
        json.dump(out, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main()
