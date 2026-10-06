"""Seed pass (managers): structure-field evidence in Blood II engine code.

Usage:
  python scripts/seed_mgr_fields.py MODULE --disp 0x3fc,0x404
      functions whose instructions use [reg + DISP] for any of the displacements (plain text match;
      large displacements are near-unique, small ones are noise -- discovery only)
  python scripts/seed_mgr_fields.py MODULE --propagate GLOBAL_RVA [--seed-param RVA:K ...]
                                    [--seed-this RVA ...] [--json OUT] [--min-fns 1]
      type propagation for ONE pointer type T whose canonical instance is the pointer global
      GLOBAL_RVA (e.g. g_pServerMgr). Sources of T-typed values: loads of the global, and (to a fixed
      point over the whole module) parameters / `this` of functions that receive a T value at some call
      site (stack argument pushed from a T-typed register/slot, or ecx at a call of a function that reads
      ecx before writing it). Every [Treg + disp] access is recorded with operand size and read/write/lea
      kind, per function. Approximations: linear (not CFG) scan with branch targets resetting
      caller-saved registers; stack effects of callees from their `ret N`; Win32 import calls make esp
      unknown in frameless functions. It is a discovery aid for layout recovery: offsets used by
      *strictly matched* reconstructed functions are the proof; tracker hits are corroboration.
Read-only helper.
"""
import argparse, collections, json, os, re, sys

sys.path.insert(0, os.path.dirname(__file__))
from seed_mgr_dis import Img
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_MEM, X86_OP_REG, X86_OP_IMM

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
SUB = {'al': 'eax', 'ah': 'eax', 'ax': 'eax', 'bl': 'ebx', 'bh': 'ebx', 'bx': 'ebx', 'cl': 'ecx', 'ch': 'ecx',
       'cx': 'ecx', 'dl': 'edx', 'dh': 'edx', 'dx': 'edx', 'si': 'esi', 'di': 'edi', 'bp': 'ebp', 'sp': 'esp'}
WRITES = {'mov', 'and', 'or', 'xor', 'inc', 'dec', 'add', 'sub', 'fstp', 'fst', 'fistp', 'fist', 'neg', 'not',
          'shl', 'shr', 'sar', 'movsb', 'stosd', 'adc', 'sbb', 'setne', 'sete', 'xchg'}
CALLER_SAVED = {'eax', 'ecx', 'edx'}


def functions(img):
    F = json.load(open(os.path.join(ROOT, 'analysis', 'engine_functions.json')))['functions']
    return [(int(f['rva'], 16), f['size']) for f in F if f['module'] == img.module and f['state'] != 'THIRD_PARTY_EXTERNAL']


def r32(i, reg):
    n = i.reg_name(reg)
    return SUB.get(n, n)


class Analyzer:
    def __init__(self, img, gaddr):
        self.img = img
        self.gva = gaddr + img.base
        self.md = Cs(CS_ARCH_X86, CS_MODE_32); self.md.detail = True
        self.funcs = dict(functions(img))
        self.cache = {}
        self.retn = {}
        self.reads_ecx = {}
        for rva, size in self.funcs.items():
            ins = self.insns(rva)
            n = 0
            for i in ins:
                if i.mnemonic == 'ret' and i.operands:
                    n = i.operands[0].imm
            self.retn[rva] = n
            self.reads_ecx[rva] = self._reads_ecx_first(ins)

    def insns(self, rva):
        if rva not in self.cache:
            self.cache[rva] = list(self.md.disasm(self.img.get(rva, self.funcs[rva]), rva))
        return self.cache[rva]

    def _reads_ecx_first(self, ins):
        for i in ins[:40]:
            regs_r, regs_w = i.regs_access()
            rr = {SUB.get(i.reg_name(r), i.reg_name(r)) for r in regs_r}
            rw = {SUB.get(i.reg_name(r), i.reg_name(r)) for r in regs_w}
            if 'ecx' in rr and not (i.mnemonic == 'xor' and len(i.operands) == 2 and i.operands[0].type == X86_OP_REG
                                     and i.operands[1].type == X86_OP_REG and i.operands[0].reg == i.operands[1].reg):
                return True
            if 'ecx' in rw:
                return False
            if i.mnemonic in ('call', 'ret', 'jmp'):
                return False
        return False

    def run(self, rva, tparams, tthis, record=None, calls=None):
        """Forward dataflow over the function's instructions; merge = intersection (must-analysis)."""
        ins = self.insns(rva)
        if not ins:
            return
        idx = {i.address: n for n, i in enumerate(ins)}
        succ = {}
        for n, i in enumerate(ins):
            m = i.mnemonic
            nxt = [ins[n + 1].address] if n + 1 < len(ins) else []
            if m == 'ret' or (m == 'jmp' and not (i.operands and i.operands[0].type == X86_OP_IMM)):
                succ[i.address] = []
            elif m.startswith('j') and i.operands and i.operands[0].type == X86_OP_IMM:
                t = i.operands[0].imm
                tl = [t] if t in idx else []
                succ[i.address] = tl if m == 'jmp' else tl + nxt
            else:
                succ[i.address] = nxt
        # state: (frozenset held, frozenset slots, esp, ebp, npush)
        init = (frozenset({'ecx'} if tthis else ()), frozenset(4 + 4 * k for k in tparams), 0, None, 0)
        IN = {ins[0].address: init}
        work = [ins[0].address]
        guard = 0
        while work and guard < 50000:
            guard += 1
            a = work.pop()
            nst = self.step(ins[idx[a]], IN[a], [], [])
            for b in succ[a]:
                old = IN.get(b)
                if old is None:
                    IN[b] = nst; work.append(b)
                else:
                    mer = (old[0] & nst[0], old[1] & nst[1], old[2] if old[2] == nst[2] else None,
                           old[3] if old[3] == nst[3] else None, min(old[4], nst[4]))
                    if mer != old:
                        IN[b] = mer; work.append(b)
        for a, st in IN.items():
            rec_i, calls_i = [], []
            self.step(ins[idx[a]], st, rec_i, calls_i)
            if record is not None:
                record.extend((d, sz, k, rva, at, txt) for d, sz, k, at, txt in rec_i)
            if calls is not None:
                calls.extend(calls_i)

    def step(self, i, st, rec, calls):
        held, slots, esp, ebp, npush = set(st[0]), set(st[1]), st[2], st[3], st[4]
        m = i.mnemonic; ops = i.operands

        def slot(op):
            if op.type != X86_OP_MEM or op.mem.index:
                return None
            b = i.reg_name(op.mem.base) if op.mem.base else None
            if b == 'esp' and esp is not None:
                return esp + op.mem.disp
            if b == 'ebp' and ebp is not None:
                return ebp + op.mem.disp
            return None

        def is_t(op):
            if op.type == X86_OP_REG:
                return r32(i, op.reg) in held
            if op.type == X86_OP_MEM:
                if not op.mem.base and not op.mem.index and op.mem.disp == self.gva:
                    return True
                s = slot(op)
                return s is not None and s in slots
            return False

        def done():
            return (frozenset(held), frozenset(slots), esp, ebp, npush)
        for k, op in enumerate(ops):
            if op.type == X86_OP_MEM and op.mem.base and r32(i, op.mem.base) in held and not op.mem.index:
                kind = 'lea' if m == 'lea' else ('w' if k == 0 and m in WRITES else 'r')
                rec.append((op.mem.disp, op.size, kind, i.address, '%s %s' % (m, i.op_str)))
        if m == 'call':
            tgt = ops[0].imm if ops and ops[0].type == X86_OP_IMM else None
            if tgt in self.funcs:
                if esp is not None:
                    ks = [k for k in range(npush) if esp + 4 * k in slots]
                    if ks:
                        calls.append((tgt, 'param', ks))
                if 'ecx' in held and self.reads_ecx.get(tgt):
                    calls.append((tgt, 'this', None))
            held -= CALLER_SAVED
            npush = 0
            if tgt in self.funcs:
                if esp is not None:
                    esp += self.retn.get(tgt, 0)
            elif ebp is None:
                esp = None
            return done()
        if m == 'push':
            npush += 1
            if esp is not None:
                t = is_t(ops[0])                       # operand is evaluated before esp is decremented
                esp -= 4
                if t:
                    slots.add(esp)
                else:
                    slots.discard(esp)
            return done()
        if m == 'pop':
            if esp is not None:
                npush = max(0, npush - 1)
                if ops[0].type == X86_OP_REG:
                    d = r32(i, ops[0].reg)
                    if esp in slots:
                        held.add(d)
                    else:
                        held.discard(d)
                esp += 4
            elif ops[0].type == X86_OP_REG:
                held.discard(r32(i, ops[0].reg))
            return done()
        if m == 'leave':
            esp = (ebp + 4) if ebp is not None else None
            held.discard('ebp')
            return done()
        if m == 'ret' or m.startswith('j'):
            return done()
        if len(ops) == 2 and ops[0].type == X86_OP_REG and r32(i, ops[0].reg) == 'esp':
            if m == 'sub' and ops[1].type == X86_OP_IMM and esp is not None:
                esp -= ops[1].imm
            elif m == 'add' and ops[1].type == X86_OP_IMM and esp is not None:
                esp += ops[1].imm; npush = max(0, npush - ops[1].imm // 4)
            elif m == 'mov' and ops[1].type == X86_OP_REG and r32(i, ops[1].reg) == 'ebp':
                esp = ebp
            else:
                esp = None
            return done()
        if m == 'mov' and len(ops) == 2 and ops[0].type == X86_OP_REG and r32(i, ops[0].reg) == 'ebp' \
                and ops[1].type == X86_OP_REG and r32(i, ops[1].reg) == 'esp':
            ebp = esp; held.discard('ebp')
            return done()
        if m == 'lea' and len(ops) == 2:
            s_ = slot(ops[1])
            if s_ is not None:
                slots.discard(s_)                      # address taken: the slot may be rewritten
        if len(ops) == 2 and ops[0].type == X86_OP_REG:
            d = r32(i, ops[0].reg)
            if m == 'mov' and is_t(ops[1]):
                held.add(d)
            elif m not in ('cmp', 'test'):
                held.discard(d)
                if m == 'xchg' and ops[1].type == X86_OP_REG:
                    held.discard(r32(i, ops[1].reg))
        elif len(ops) == 2 and ops[0].type == X86_OP_MEM and m == 'mov':
            s = slot(ops[0])
            if s is not None:
                if is_t(ops[1]):
                    slots.add(s)
                else:
                    slots.discard(s)
        elif len(ops) == 1 and ops[0].type == X86_OP_REG and m in ('inc', 'dec', 'neg', 'not', 'sete', 'setne'):
            held.discard(r32(i, ops[0].reg))
        elif len(ops) >= 1 and ops[0].type == X86_OP_MEM and m in WRITES:
            s = slot(ops[0])
            if s is not None:
                slots.discard(s)
        return done()

    def propagate(self, seed_params, seed_this, max_iter=8):
        tparams = collections.defaultdict(set); tthis = set()
        for f, k in seed_params:
            tparams[f].add(k)
        tthis |= set(seed_this)
        users = set()
        for rva in self.funcs:
            if any(i.operands and any(o.type == X86_OP_MEM and not o.mem.base and not o.mem.index and o.mem.disp == self.gva
                                      for o in i.operands) for i in self.insns(rva)):
                users.add(rva)
        for it in range(max_iter):
            changed = False
            for rva in sorted(users | set(tparams) | tthis):
                calls = []
                self.run(rva, tparams.get(rva, ()), rva in tthis, None, calls)
                for tgt, what, ks in calls:
                    if what == 'param':
                        if not set(ks) <= tparams[tgt]:
                            tparams[tgt] |= set(ks); changed = True
                    elif tgt not in tthis:
                        tthis.add(tgt); changed = True
            if not changed:
                break
        rec = []
        for rva in sorted(users | set(tparams) | tthis):
            self.run(rva, tparams.get(rva, ()), rva in tthis, rec, None)
        return rec, tparams, tthis, users


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('module')
    ap.add_argument('--disp'); ap.add_argument('--propagate')
    ap.add_argument('--seed-param', action='append', default=[]); ap.add_argument('--seed-this', action='append', default=[])
    ap.add_argument('--json'); ap.add_argument('--min-fns', type=int, default=1)
    a = ap.parse_args(argv)
    img = Img(a.module)
    if a.disp:
        md = Cs(CS_ARCH_X86, CS_MODE_32)
        want = {int(x, 16) for x in a.disp.split(',')}
        for rva, size in functions(img):
            hits = set()
            for i in md.disasm(img.get(rva, size), rva):
                for m in re.finditer(r'\[e[a-z]{2}(?: \+ e[a-z]{2}(?:\*\d)?)? \+ (0x[0-9a-f]+)\]', i.op_str):
                    d = int(m.group(1), 16)
                    if d in want:
                        hits.add(d)
            if hits:
                nm = img.names.get(rva)
                print('%#7x %5d %-40s %s' % (rva, size, (nm[0] if nm else '?')[:40], ' '.join('%#x' % h for h in sorted(hits))))
    if a.propagate:
        an = Analyzer(img, int(a.propagate, 16))
        sp = [(int(x.split(':')[0], 16), int(x.split(':')[1])) for x in a.seed_param]
        st = [int(x, 16) for x in a.seed_this]
        rec, tparams, tthis, users = an.propagate(sp, st)
        nm = lambda f: img.names.get(f, ('fn_%x' % f,))[0]
        acc = collections.defaultdict(list)
        for d, sz, kind, rva, at, txt in rec:
            acc[d].append((rva, sz, kind, at, txt))
        res = {'_doc': 'seed_mgr_fields --propagate %s on %s: field accesses through T-typed registers' % (a.propagate, a.module),
               'typed_params': {'%#x %s' % (f, nm(f)): sorted(k) for f, k in sorted(tparams.items()) if k},
               'typed_this': ['%#x %s' % (f, nm(f)) for f in sorted(tthis)],
               'global_users': len(users), 'fields': {}}
        for d in sorted(acc):
            fns = sorted({x[0] for x in acc[d]})
            if len(fns) < a.min_fns:
                continue
            sizes = sorted({x[1] for x in acc[d]})
            kinds = ''.join(sorted({x[2][0] for x in acc[d]}))
            res['fields']['%#x' % d] = {'sizes': sizes, 'kinds': kinds, 'n_functions': len(fns),
                                        'functions': ['%#x %s' % (f, nm(f)) for f in fns], 'example': acc[d][0][4]}
            print('+%-6s sz %-6s %-4s %3d fns  e.g. %-40s [%s]' % ('%#x' % d, ','.join(map(str, sizes)), kinds, len(fns),
                                                               acc[d][0][4][:40], ', '.join(nm(f) for f in fns[:3])))
        print('typed params: %d functions, typed this: %d, global users: %d' % (sum(1 for k in tparams.values() if k), len(tthis), len(users)))
        if a.json:
            json.dump(res, open(a.json, 'w'), indent=1)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
