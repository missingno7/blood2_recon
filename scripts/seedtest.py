"""Seed test: compile a candidate (sibling/descendant) source file with the Blood II engine toolchain
and measure, per function, how close it gets to Blood II 2.1 code.

Usage:
  python scripts/seedtest.py SOURCE.cpp --module Server.dll|Client.exe [--inc DIR ...] [--define X]
                             [--cflags "..."] [--json OUT] [--top 3]

Compiles with the module's pinned flags from recon/engine/manifest.json (Server.dll /O1, Client.exe
/O2; VC5 SP3) plus the given include dirs (engine recon headers and released AppHeaders are always
added). For each function (COMDAT) of the object:
  EXACT_MASKED  relocation-wildcarded bytes found in the module (scripts/objmatch.py logic) -> then run
                scripts/build_engine.py-style strict verification once the TU is adopted
  NEAR <score>  best counterpart among the module's first-party functions by compiler-robust
                features (scripts/nearmap.py --abstract), with the runner-up score (margin)
  NONE          no counterpart above 0.3
This measures *distance to Blood II* for a seed; it proves nothing by itself. Similarity is
containment of the compiled seed function's features in the Blood II function's features.
"""
import argparse, collections, json, os, subprocess, sys

sys.path.insert(0, os.path.dirname(__file__))
import coff, nearmap
from build import toolchain_env, tool
from objmatch import patterns, find_all
import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
SENT = 0x7FAB0000          # placeholder written into relocated fields of the object code


def obj_tokens(o, i, start, end):
    data = bytearray(o.section_data(i))
    for va, sym, typ in o.relocs(i):
        if typ in (0x06, 0x07):
            data[va:va + 4] = SENT.to_bytes(4, 'little')
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    out = []
    for insn in md.disasm(bytes(data[start:end]), 0x1000 + start):
        m = insn.mnemonic
        ops = insn.op_str.replace(hex(SENT), 'A')
        if m.startswith('j') or m == 'call':
            ops = 'F' if m in ('call', 'jmp') else 'J' if '[' not in ops else ops
        out.append(m + ' ' + ops)
    return out


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('source'); ap.add_argument('--module', required=True)
    ap.add_argument('--inc', action='append', default=[]); ap.add_argument('--define', action='append', default=[])
    ap.add_argument('--cflags'); ap.add_argument('--json'); ap.add_argument('--top', type=int, default=2)
    ap.add_argument('--k', type=int, default=3)
    a = ap.parse_args(argv)
    man = json.load(open(os.path.join(ROOT, 'recon', 'engine', 'manifest.json')))
    mcfg = man['modules'][a.module]
    env = toolchain_env(mcfg['toolchain'], None)
    out = os.path.join(ROOT, 'build', 'seedpass', 'obj')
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
    # Blood II side
    F = [f for f in json.load(open(os.path.join(ROOT, 'analysis', 'engine_functions.json')))['functions']
         if f['module'] == a.module and f['state'] != 'THIRD_PARTY_EXTERNAL' and f['size'] >= 8]
    nearmap.ABSTRACT = True
    img_path = os.path.join(ROOT, 'assets', 'b2.1', a.module)
    tsets = nearmap.func_sets(img_path, [(int(f['rva'], 16), f['size']) for f in F], a.k)
    names = {}
    atlas = os.path.join(ROOT, 'analysis', 'atlas.json')
    if os.path.exists(atlas):
        for x in json.load(open(atlas))['functions']:
            if x['module'] == a.module and x['name']:
                names[int(x['rva'], 16)] = x['name']
    inv = collections.defaultdict(set)
    for rva, s in tsets.items():
        for h in s:
            inv[h].add(rva)
    pe = pefile.PE(img_path, fast_load=True)
    ts = next(s for s in pe.sections if s.Characteristics & 0x20)
    text = ts.get_data()[:ts.Misc_VirtualSize]
    o = coff.CoffObj(open(obj, 'rb').read())
    rows = []
    for i, sname, funcs, data, mask in patterns(o):
        for fname, s0, e0 in (funcs or [('%s#%d' % (sname, i + 1), 0, len(data))]):
            size = e0 - s0
            hits = find_all(text, data[s0:e0], mask[s0:e0], limit=4) if size >= 8 else []
            row = {'func': fname, 'size': size}
            if hits:
                row['class'] = 'EXACT_MASKED'
                row['rva'] = [hex(ts.VirtualAddress + h) for h in hits]
                row['b2_name'] = names.get(ts.VirtualAddress + hits[0])
            else:
                S = nearmap.abstract_features(obj_tokens(o, i, s0, e0), a.k)
                votes = collections.Counter()
                for h in S:
                    for rv in inv.get(h, ()):
                        votes[rv] += 1
                sc = sorted(((len(S & tsets[rv]) / max(len(S), 1), rv) for rv, _ in votes.most_common(15)), reverse=True)
                if sc and sc[0][0] >= 0.3:
                    row['class'] = 'NEAR'
                    row['score'] = round(sc[0][0], 3)
                    row['second'] = round(sc[1][0], 3) if len(sc) > 1 else 0
                    row['rva'] = hex(sc[0][1]); row['b2_name'] = names.get(sc[0][1])
                else:
                    row['class'] = 'NONE'
            rows.append(row)
    by = collections.Counter(r['class'] for r in rows)
    bb = collections.Counter()
    for r in rows:
        bb[r['class']] += r['size']
    print('%s -> %s: %s (bytes %s)' % (os.path.basename(a.source), a.module, dict(by), dict(bb)))
    for r in sorted(rows, key=lambda r: (r['class'] != 'EXACT_MASKED', -r.get('score', 0))):
        print('  %-12s %-6s %5d %-44s -> %s %s' % (r['class'], r.get('score', ''), r['size'], r['func'][:44],
                                                 r.get('rva', ''), r.get('b2_name') or ''))
    if a.json:
        json.dump({'source': a.source, 'module': a.module, 'functions': rows}, open(a.json, 'w'), indent=1)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
