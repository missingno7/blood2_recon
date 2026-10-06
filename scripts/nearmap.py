"""Function-level near-identity across compilers/builds: map each first-party function of a Blood II
2.1 engine module to its most similar function in a sibling binary.

Usage:
  python scripts/nearmap.py MODULE SIBLING_PE --build NAME [--k 4] [--min 0.6] [--margin 0.15]
  (MODULE = module name in analysis/engine_functions.json, e.g. soft.ren; image from assets/b2.1)
Output: analysis/nearmap/<MODULE>__<NAME>.json (generated, git-ignored); scripts/atlas.py reads it.

Each function is tokenized (normalized instructions as in scripts/binsim.py: absolute addresses -> A,
branch/call targets -> F/J, registers, immediates, stack/struct offsets kept) into a set of k-token
shingles. For each target function the sibling function maximizing containment
|S_t & S_s| / |S_t| is chosen (candidates via an inverted index). Classes:
  NEAR_UNIQUE     score >= --min and best - second >= --margin
  NEAR_AMBIGUOUS  score >= --min but another candidate is within the margin
  (below --min: no entry)
Near-identity is ancestry/correspondence evidence (e.g. the same source compiled by VC6 in
softdib.ren), never a match claim. It also yields a second compile oracle for reconstructed TUs.
"""
import argparse, collections, json, os, re, sys

sys.path.insert(0, os.path.dirname(__file__))
import x86disc
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
HEX = re.compile(r'0x[0-9a-f]+')


def tok(code, va, base, size_img):
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    out = []
    for insn in md.disasm(code, va):
        m = insn.mnemonic
        if m.startswith('j') or m == 'call':
            op = 'F' if m in ('call', 'jmp') else 'J'
            if '[' in insn.op_str:
                op = HEX.sub(lambda h: 'A' if base <= int(h.group(), 16) < base + size_img else h.group(), insn.op_str)
        else:
            op = HEX.sub(lambda h: 'A' if base <= int(h.group(), 16) < base + size_img else h.group(), insn.op_str)
        out.append(m + ' ' + op)
    return out


REG = re.compile(r'\b(e?[abcd]x|[abcd][lh]|e?[sd]i|e?[sb]p)\b')
ABSTRACT = False


def abstract_features(toks, k):
    """Compiler-robust features: mnemonic k-grams with operands reduced to kinds (register R, memory M,
    immediate I, address/branch A), plus the bag of non-address constants and memory displacements
    (structure offsets and constants survive a change of compiler/optimizer)."""
    feats, kinds = set(), []
    for t in toks:
        m, _, ops = t.partition(' ')
        kd = []
        for o in [x.strip() for x in ops.split(',') if x.strip()]:
            if '[' in o:
                kd.append('M')
                for c in re.findall(r'[+-] (0x[0-9a-f]+|\d+)\]', o):
                    feats.add(hash('D' + c))
            elif o in ('A', 'F', 'J'):
                kd.append('A')
            elif HEX.fullmatch(o) or o.lstrip('-').isdigit():
                kd.append('I')
                v = int(o, 16) if o.startswith('0x') else int(o)
                if abs(v) > 2:
                    feats.add(hash('C%d' % v))
            else:
                kd.append('R')
        kinds.append(m + ' ' + ','.join(kd))
    feats |= {hash('\n'.join(kinds[i:i + k])) for i in range(max(len(kinds) - k + 1, 1))}
    return feats


def shingles(toks, k):
    if ABSTRACT:
        return abstract_features(toks, k)
    return {hash('\n'.join(toks[i:i + k])) for i in range(max(len(toks) - k + 1, 1))} if toks else set()


def func_sets(path, funcs, k):
    pe = x86disc.PEImg(path)
    import pefile
    p = pefile.PE(path, fast_load=True)
    base, size_img = p.OPTIONAL_HEADER.ImageBase, p.OPTIONAL_HEADER.SizeOfImage
    out = {}
    for rva, size in funcs:
        try:
            code = p.get_data(rva, size)
        except Exception:
            continue
        out[rva] = shingles(tok(code, base + rva, base, size_img), k)
    return out


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('module'); ap.add_argument('sibling'); ap.add_argument('--build', required=True)
    ap.add_argument('--k', type=int, default=4); ap.add_argument('--min', type=float, default=0.6)
    ap.add_argument('--margin', type=float, default=0.15); ap.add_argument('--minsize', type=int, default=24)
    ap.add_argument('--abstract', action='store_true', help='compiler-robust features (cross-compiler siblings)')
    a = ap.parse_args(argv)
    global ABSTRACT
    ABSTRACT = a.abstract
    F = [f for f in json.load(open(os.path.join(ROOT, 'analysis', 'engine_functions.json')))['functions']
         if f['module'] == a.module and f['state'] not in ('THIRD_PARTY_EXTERNAL',) and f['size'] >= a.minsize]
    target = func_sets(os.path.join(ROOT, 'assets', 'b2.1', a.module), [(int(f['rva'], 16), f['size']) for f in F], a.k)
    img = x86disc.PEImg(a.sibling)
    sib_funcs = x86disc.discover(img)[0]
    sib = func_sets(a.sibling, [(rva, f.end - rva) for rva, f in sib_funcs.items() if f.end - rva >= 8], a.k)
    inv = collections.defaultdict(set)
    df = collections.Counter()
    for r, s in sib.items():
        for h in s:
            inv[h].add(r); df[h] += 1
    res = {}
    for f in F:
        rva = int(f['rva'], 16)
        S = target.get(rva)
        if not S:
            continue
        votes = collections.Counter()
        for h in S:
            if df[h] <= 50:
                for r in inv[h]:
                    votes[r] += 1
        if not votes:
            continue
        scored = sorted(((len(S & sib[r]) / len(S), r) for r, _ in votes.most_common(10)), reverse=True)
        best, br = scored[0]
        second = scored[1][0] if len(scored) > 1 else 0.0
        if best < a.min:
            continue
        res[hex(rva)] = {'sibling_rva': hex(br), 'score': round(best, 3), 'second': round(second, 3),
                         'class': 'NEAR_UNIQUE' if best - second >= a.margin else 'NEAR_AMBIGUOUS',
                         'size': f['size'], 'sibling_size': sib_funcs[br].end - br}
    os.makedirs(os.path.join(ROOT, 'analysis', 'nearmap'), exist_ok=True)
    out = os.path.join(ROOT, 'analysis', 'nearmap', '%s__%s.json' % (a.module, a.build))
    json.dump({'module': a.module, 'sibling': a.sibling, 'build': a.build, 'k': a.k, 'min': a.min, 'abstract': a.abstract,
               'margin': a.margin, 'functions': res}, open(out, 'w'), indent=0)
    fpb = sum(f['size'] for f in F)
    u = sum(v['size'] for v in res.values() if v['class'] == 'NEAR_UNIQUE')
    am = sum(v['size'] for v in res.values() if v['class'] == 'NEAR_AMBIGUOUS')
    print('%s vs %s: functions>=%dB %d (%d bytes); NEAR_UNIQUE %d bytes (%.1f%%), NEAR_AMBIGUOUS %d bytes (%.1f%%)' % (
        a.module, a.build, a.minsize, len(F), fpb, u, 100.0 * u / max(fpb, 1), am, 100.0 * am / max(fpb, 1)))


if __name__ == '__main__':
    main(sys.argv[1:])
