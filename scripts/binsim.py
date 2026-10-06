"""Boundary-free code similarity: how much of a target module's code also occurs, near-identically,
in candidate binaries.

Usage:
  python scripts/binsim.py TARGET.pe CANDIDATE.pe [CANDIDATE.pe ...] [--k 10] [--json OUT]

Method: linear-sweep both .text sections into normalized instruction tokens (mnemonic + operands,
with absolute addresses -> A, call/jmp targets -> F, short/near branch displacements -> J; register
use, stack offsets, immediates and structure offsets are kept). A target byte is "covered" when it
lies in a window of K consecutive tokens whose hash also occurs in some candidate. Windows made only
of very common tokens (prologues, padding) are ignored when the window occurs >= 64 times in the
target itself. Reported per candidate and for the union:
  covered_pct        - bytes of target .text in covered windows
  covered_bytes
This is *similarity evidence* (near-identical instruction sequences, e.g. shared code with layout
or address changes), not a match claim. Calibrate with a known-related build and an unrelated control.
"""
import argparse, collections, hashlib, json, os, re, sys

sys.path.insert(0, os.path.dirname(__file__))
import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

HEX = re.compile(r'0x[0-9a-f]+')


def tokens(path):
    pe = pefile.PE(path, fast_load=True)
    base, size = pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.skipdata = True
    out = []
    for s in pe.sections:
        if not s.Characteristics & 0x20:
            continue
        data = s.get_data()[:s.Misc_VirtualSize]
        for insn in md.disasm(data, base + s.VirtualAddress):
            m = insn.mnemonic
            if m.startswith('j') or m in ('call', 'loop'):
                op = 'F' if m in ('call', 'jmp') and insn.size >= 5 else 'J'
                if '[' in insn.op_str or not insn.op_str.startswith('0x'):
                    op = HEX.sub(lambda h: 'A' if base <= int(h.group(), 16) < base + size else h.group(), insn.op_str)
            else:
                op = HEX.sub(lambda h: 'A' if base <= int(h.group(), 16) < base + size else h.group(), insn.op_str)
            out.append((insn.address - base, insn.size, m + ' ' + op))
    return out


def windows(toks, k):
    for i in range(len(toks) - k + 1):
        h = hashlib.blake2b('\n'.join(t[2] for t in toks[i:i + k]).encode(), digest_size=8).digest()
        yield i, h


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('target'); ap.add_argument('candidates', nargs='+')
    ap.add_argument('--k', type=int, default=10)
    ap.add_argument('--json')
    ap.add_argument('--exclude', action='append', default=[],
                    help='objmatch/debt JSON with "ranges" (rva pairs) to exclude, e.g. CRT/MFC code')
    a = ap.parse_args(argv)
    tt = tokens(a.target)
    ex = []
    for e in a.exclude:
        ex += json.load(open(e))['ranges']
    if ex:
        import bisect
        ex.sort(); starts = [r[0] for r in ex]
        def excluded(rva):
            i = bisect.bisect_right(starts, rva) - 1
            return i >= 0 and rva < ex[i][1]
        tt = [t for t in tt if not excluded(t[0])]
    tw = list(windows(tt, a.k))
    freq = collections.Counter(h for _, h in tw)
    total = sum(t[1] for t in tt)
    res = {'target': a.target, 'k': a.k, 'target_code_bytes': total, 'candidates': {}}
    union = bytearray(len(tt))
    for c in a.candidates:
        cset = {h for _, h in windows(tokens(c), a.k)}
        cov = bytearray(len(tt))
        for i, h in tw:
            if h in cset and freq[h] < 64:
                for j in range(i, i + a.k):
                    cov[j] = 1
        b = sum(tt[j][1] for j in range(len(tt)) if cov[j])
        for j in range(len(tt)):
            union[j] |= cov[j]
        res['candidates'][c] = {'covered_bytes': b, 'covered_pct': round(100.0 * b / total, 2)}
        print('%-70s covered %6.2f%% (%d bytes)' % (os.path.relpath(c), 100.0 * b / total, b))
    ub = sum(tt[j][1] for j in range(len(tt)) if union[j])
    res['union'] = {'covered_bytes': ub, 'covered_pct': round(100.0 * ub / total, 2)}
    print('%-70s covered %6.2f%% (%d bytes)' % ('UNION', 100.0 * ub / total, ub))
    if a.json:
        json.dump(res, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main(sys.argv[1:])
