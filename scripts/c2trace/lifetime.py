"""OURS: Blood II port of blupi_recon/tools/c2trace/lifetime.py (Codex worker codex-steer, 2026-10-20).

  python -B scripts/c2trace/lifetime.py NAME [--function SUBSTR] [--base CAP | --base-function SUBSTR] --json OUT

Tuples / blocks / referenced range-id maximum per function at C1 read (0x42491e), the first allocation cost pass
(0x40ee1d) and the preference pass (0x42ac33); temp assignments; byte identity with a base. Equal counts do NOT prove
an identity-only change: compare cost membership with costs.py (vc5.json VC5-RA-15, NEG-05 counterexample).

Compiler structure names are reconstructed. Counts describe function CFG tuples,
not source statements. id_high_water_observed is the largest LR id referenced by
the tuples at that stage, not the allocator's historical allocation counter.
web_allocator_id_high_water separately records IDs returned by 0x40ebb6 since
the function's read snapshot. At C1 read there are no lowered C2 LR operands.
All replays are unperturbed and must preserve complete COFF except timestamp.
The optional base is another capture; byte identity is local evidence, not STRICT.
"""
import argparse
from collections import defaultdict
import hashlib
import json
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import alloc_common as F
import c2dbg as dbg
import c2trace as blood
STAGES = {0x42491e:'read', 0x40ee1d:'cost', 0x42ac33:'pref'}

def fname(p):
    symbol = p.u32(p.u32(0x48fb48))
    return p.rd(p.u32(symbol+24), 512).split(b'\0')[0].decode('ascii', 'replace')

def operand(p, u):
    kind = p.rd(u+8, 1)[0]
    out = dict(kind=kind, ptr=hex(u))
    if kind == 1:
        r = p.u32(u+0x18)
        d = p.u32(r)
        out.update(lr=p.u32(r+0x1c), descriptor=hex(d), range=hex(r),
                   descriptor_kind=p.rd(d+4, 1)[0] if d else None)
        symbol = F.colour.symbol(p, d) if d else None
        if symbol: out['symbol'] = symbol
    elif kind == 7:
        out['literal'] = p.u32(u+0x18)
    return out

def walk(p):
    tuples = []
    blocks = list(F.chain(p, p.u32(p.u32(p.u32(0x48fb48)+8))))
    maximum = 0
    for bi, bb in enumerate(blocks):
        end = p.u32(bb+0x20)
        for t in F.chain(p, p.u32(bb+0x1c), limit=20000):
            op = p.u32(t+4)
            # C1-only opcodes and metadata use a different union layout. Their
            # fields are not C2 operand lists (0x179 has a scalar at +0x1c).
            reads = [operand(p, u) for u in F.chain(p, p.u32(t+0x18), limit=128)] if op < 0x11b else []
            writes = [operand(p, u) for u in F.chain(p, p.u32(t+0x1c), limit=128)] if op < 0x11b else []
            maximum = max([maximum] + [u['lr'] for u in reads+writes if 'lr' in u])
            tuples.append(dict(block=bi, ptr=hex(t), op=op, line=p.u32(t+0x10)&0xffff, reads=reads, writes=writes, operand_layout='C2' if op < 0x11b else 'C1/metadata: not decoded'))
            if t == end: break
    return dict(tuples=len(tuples), blocks=len(blocks), id_high_water_observed=maximum, ir=tuples)

def run(name, selector=None, base=None, base_function=None):
    cap, meta, module = F.load(name)
    dest = F.clone(cap, 'lifetime')
    state = dict(current=None, stages=defaultdict(dict), assignments=defaultdict(list), allocated_max=0)
    pending = defaultdict(list)
    allocate = 0x40ebb6
    def hit(p, c, a):
        if pending.get(a):
            pending[a].pop()
            state['allocated_max'] = max(state['allocated_max'], p.u32(c.Eax+0x1c))
            return
        if a == 0x42491e:
            state['current'] = fname(p)
            state['allocated_max'] = 0
            if not selector or selector in state['current']:
                p.arm(allocate)
            elif allocate in p.orig:
                p.wr(allocate,p.orig.pop(allocate))
        n = state['current']
        if not n or (selector and selector not in n): return
        if a == allocate:
            ret = p.u32(c.Esp);pending[ret].append(True);p.arm(ret)
            return
        if a in STAGES and STAGES[a] not in state['stages'][n]:
            state['stages'][n][STAGES[a]] = walk(p)
            state['stages'][n][STAGES[a]]['web_allocator_id_high_water'] = state['allocated_max']
        if a == dbg.ASSIGN:
            r = p.u32(c.Ecx+0x18); pref = p.u32(r+0x2c)
            state['assignments'][n].append(dict(lr=p.u32(r+0x1c), rotor=dbg.REG.get((p.u32(dbg.ROTOR)-dbg.ROTOR_LIST)//4+1), preference=dbg.REG.get(p.u32(pref+0x1c)) if pref else None, chosen=None))
        if a == dbg.SET and state['assignments'][n] and state['assignments'][n][-1]['chosen'] is None:
            state['assignments'][n][-1]['chosen'] = dbg.REG.get(c.Ecx, c.Ecx)
    obj = F.owned_run(dest, (*STAGES, dbg.ASSIGN, dbg.SET), hit)
    functions = blood._object_functions(obj)
    selected = [n for n in state['stages'] if n in functions]
    if not selected: raise ValueError('no emitted functions selected')
    receipt = F.finish(name, selector or selected[0], obj, True)
    base_functions = blood._object_functions(F.load(base)[1]['object']) if base else (functions if base_function else None)
    base_symbol = blood.resolve_symbol(base_function,list(base_functions)) if base_function else None
    out = dict(port='Blood II; OURS field names', compiler_sha256=F.PIN, replay=receipt, base=base, functions={})
    for n, stages in state['stages'].items():
        data = functions.get(n)
        other = base_functions.get(base_symbol or n) if base_functions else None
        out['functions'][n] = dict(stages=stages, assignments=state['assignments'][n], size=len(data) if data is not None else None,
            sha256=hashlib.sha256(data).hexdigest() if data is not None else None,
            same_as_base=(data == other) if other is not None else None)
    return out

def main():
    ap=argparse.ArgumentParser(description=__doc__); ap.add_argument('name'); ap.add_argument('--function'); ap.add_argument('--base'); ap.add_argument('--base-function'); ap.add_argument('--json',required=True)
    a=ap.parse_args(); result=run(a.name,a.function,a.base,a.base_function); F.save(a.json,result)
    print(json.dumps(result['replay'],indent=2))
    for n,f in result['functions'].items():
        print(n, {s:{k:v for k,v in d.items() if k!='ir'} for s,d in f['stages'].items()}, 'size',f['size'],'same_as_base',f['same_as_base'],flush=True)

if __name__ == '__main__': main()
