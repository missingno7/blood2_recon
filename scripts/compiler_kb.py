"""Compiler knowledge retrieval: asm symptoms -> evidence-backed source/context rules (guidance only).

Rules live in recon/knowledge/compiler/<compiler>.json (reviewed, compact, evidence by reference).
Nothing here is proof: strict status comes only from engverify / the promotion gate.

  python scripts/compiler_kb.py hints FUNC [--module M] [--obj OBJ] [--top 3]
      symptoms of OUR object (current cached build, or --obj) against the oracle + the best rules
  python scripts/compiler_kb.py try FUNC [--body BODY.cpp | --src TU.cpp] [--overlay REL=PATH ...] [--pkg DIR ...]
                                    [--patch PATCH.json ...] [--module M] [--peers] [--frame] [--lines N] [--keep-tree]
      seconds-fast scratch compile of FUNC's TU (optionally with a braced candidate body): diff, bytes, rules;
      Suite is inferred from --module / Module:0xRVA when --suite is omitted. Renderer plain/re: locators are
      resolved to unique emitted symbols before comparison.
      --peers verifies the whole object and lists functions gained/lost against the canonical compile.
      The TU is compiled as the gate builds it: in a scratch tree (scripts/agent/scratch.py) with the TU and every
      candidate header at its CANONICAL path, the build script's command, cwd and base-name source. --overlay REL=PATH
      places PATH at REL (under recon/; the pairs mkpatch.py --file takes); --pkg DIR places each source/header file of
      DIR at the unique canonical file of the same name; --patch replays a mkpatch.py JSON patch (the artifact
      search.py / promote.py --patch consume). Never redirect a header with an absolute-path #include: VC5 counts one
      TU-counter id per distinct include path spelling, so a copy beside the redirected header shifts every later id by
      one and the object differs from the gate's (warnings are reported). The shared-header consumers other than FUNC's
      TU are not compiled: search.py (all-image) remains the regression check.
  python scripts/compiler_kb.py query [--symptom TAG ...] [--text WORDS] [--opt O1|O2] [--compiler vc5|icl]
  python scripts/compiler_kb.py rule ID          full rule with evidence references
  python scripts/compiler_kb.py symptoms ORACLE CANDIDATE   (deltaclass specs: pe:IMAGE:RVA / obj:FILE:SUBSTR)
  python scripts/compiler_kb.py portable         regenerate docs/vc5_compiler_reference.md (no project evidence)
  python scripts/compiler_kb.py lint             schema/consistency check of the rule files

Symptom tags are computed from two instruction lists, NATIVE (the oracle) and OURS (a candidate); they
describe the difference, never which side is right. Tags (all optional):
  regalloc_only        identical modulo register names
  reorder_only         same instructions (exact operands), different order;  +store_reorder / push_reorder
                       / load_reorder when the moved instructions are stores / pushes / memory loads
  reorder_regalloc     same instructions modulo registers, different order
  x87_operand_order    x87 sequence differs only in operand order / reversed forms (fsub<->fsubr ...)
  sib_order            [a+b] vs [b+a] address operand order
  native_more_loads / native_fewer_loads    non-stack memory reads differ (re-load vs cached value)
  native_more_stack / native_fewer_stack    stack-slot references differ (spills / address-taken locals)
  frame_differs        ebp frame or local-area size differs
  saved_regs_differ    callee-saved register set differs
  native_calls_more / ours_calls_more       call multiset differs (call vs inline expansion, helper)
  branch_flip          complementary conditional jumps at aligned positions (condition/layout form)
  block_reorder        same blocks in another order (equal once jcc polarity is ignored): branch layout
  condition_mirrored   jl<->jg style mirrored conditions / fcom status masks: comparison operand order
  stack_slot_differs   the same instruction addresses another stack/parameter slot (slot assignment, scope)
  x87_sign_form        fadd on one side, fsub/fsubr on the other at the same place (sign folded into a constant)
  ours_calls_tu_function / native_calls_tu_function   one side calls a function our TU defines and the other
                       does not (inline member expanded there: inline keyword, /O1 vs /O2, per-caller budget)
  branch_count_differs number of conditional jumps differs
  ret_count_differs    number of returns differs (epilogue merging / early-return form)
  immediate_differs    aligned instruction differs only in an immediate (constant / semantic)
  displacement_differs aligned memory operand differs only in a displacement (layout / field)
  condition_differs    aligned conditional jump / setcc with a non-complementary condition (semantic)
  bool_idiom           neg/sbb/neg on one side, setcc on the other
  size_differs, structural (low instruction similarity)
"""
import argparse, collections, contextlib, difflib, json, math, os, re, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
RULES_DIR = os.path.join(ROOT, 'recon', 'knowledge', 'compiler')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

STACK = re.compile(r'\b(esp|ebp)\b')
MEMOP = re.compile(r'\[([^\]]*)\]')
REGS = re.compile(r'\b(e?[abcd]x|[abcd][lh]|e?[sd]i|e?[sb]p)\b')
JCC = {'je': 'jne', 'jne': 'je', 'jz': 'jnz', 'jnz': 'jz', 'jl': 'jge', 'jge': 'jl', 'jle': 'jg', 'jg': 'jle',
       'jb': 'jae', 'jae': 'jb', 'jbe': 'ja', 'ja': 'jbe', 'js': 'jns', 'jns': 'js', 'jp': 'jnp', 'jnp': 'jp',
       'jo': 'jno', 'jno': 'jo'}
MIRROR = {'jl': 'jg', 'jg': 'jl', 'jle': 'jge', 'jge': 'jle', 'jb': 'ja', 'ja': 'jb', 'jbe': 'jae', 'jae': 'jbe'}
MIRROR.update({'set' + k[1:]: 'set' + v[1:] for k, v in list(MIRROR.items())})
X87_REV = {'fsub': 'fsubr', 'fsubr': 'fsub', 'fdiv': 'fdivr', 'fdivr': 'fdiv', 'fsubp': 'fsubrp',
           'fsubrp': 'fsubp', 'fdivp': 'fdivrp', 'fdivrp': 'fdivp'}
CALLEE_SAVED = ('ebx', 'esi', 'edi', 'ebp')


# ------------------------------------------------------------------------------------------------
# symptoms

def _strip(ins):
    while ins and ins[-1].mn in ('int3', 'nop'):
        ins = ins[:-1]
    return ins


def _is_store(i):
    ops = i.text.split(None, 1)[-1]
    return i.mn.startswith('mov') and ops.lstrip().startswith(('dword ptr [', 'word ptr [', 'byte ptr [', '[')) \
        and not STACK.search(ops.split(',')[0])


def _nonstack_reads(i):
    if i.mn in ('lea', 'push') and '[' not in i.text:
        return 0
    if i.mn == 'lea':
        return 0
    parts = [p.strip() for p in i.text.split(None, 1)[-1].split(',')] if ' ' in i.text else []
    n = 0
    for k, p in enumerate(parts):
        m = MEMOP.search(p)
        if not m or STACK.search(m.group(1)):
            continue
        if k == 0 and i.mn.startswith('mov') and len(parts) > 1:
            continue                          # pure store
        if k == 0 and len(parts) > 1 and ((i.mn == 'and' and parts[1] == '0') or (i.mn == 'or' and parts[1] in ('-1', '0xffffffff'))):
            continue                          # /O1 store-constant idiom (and [m],0 / or [m],-1): a store, not a read
        n += 1
    return n


def _stack_refs(i):
    if i.mn in ('push', 'pop') and '[' not in i.text:
        return 0
    return sum(1 for m in MEMOP.findall(i.text) if STACK.search(m) and not re.fullmatch(r'\s*esp\s*', m))


def _frame(ins):
    head = [i.text for i in ins[:8]]
    ebp = any(t == 'push ebp' for t in head[:3]) and any(t.replace(' ', '') == 'movebp,esp' for t in head[:4])
    size = 0
    for t in head:
        m = re.match(r'sub esp, (0x[0-9a-f]+|\d+)$', t)
        if m:
            size = int(m.group(1), 0)
            break
    saved = []
    for i in ins[:8]:
        if i.mn == 'push' and i.text.split()[-1] in CALLEE_SAVED:
            saved.append(i.text.split()[-1])
        elif i.mn not in ('push', 'mov', 'sub'):
            break
    return ebp, size, frozenset(saved)


def _sib_swap(x, y):
    mx, my = MEMOP.search(x), MEMOP.search(y)
    if not mx or not my or x.replace(mx.group(1), '') != y.replace(my.group(1), ''):
        return False
    a = [s.strip() for s in mx.group(1).split('+')]
    b = [s.strip() for s in my.group(1).split('+')]
    return a != b and sorted(a) == sorted(b)


def symptoms(native, ours, local=None):
    """Tags + measures describing how OURS differs from NATIVE (lists of deltaclass.Insn).
    LOCAL: name keys of the functions our object defines (enables the *_calls_tu_function tags)."""
    a, b = _strip(list(native)), _strip(list(ours))
    A0, B0 = [i.l0 for i in a], [i.l0 for i in b]
    out = {'tags': [], 'native_insns': len(a), 'ours_insns': len(b),
           'size_delta': sum(i.size for i in b) - sum(i.size for i in a)}
    tags = out['tags']
    if A0 == B0:
        out['identical'] = True
        return out
    A1, B1 = [i.l1 for i in a], [i.l1 for i in b]
    if out['size_delta']:
        tags.append('size_differs')
    if A1 == B1:
        tags.append('regalloc_only')
    elif sorted(A0) == sorted(B0):
        tags.append('reorder_only')
    elif sorted(A1) == sorted(B1):
        tags.append('reorder_regalloc')
    if not tags or tags == ['size_differs']:
        # whole blocks moved: equal once conditional jumps are reduced to their condition pair
        cj = lambda i: ('jcc ' + min(i.mn, JCC.get(i.mn, i.mn))) if i.branch == 'cond' else i.l1
        if sorted(map(cj, a)) == sorted(map(cj, b)):
            tags.append('block_reorder')
    if 'reorder_only' in tags or 'reorder_regalloc' in tags:
        sm = difflib.SequenceMatcher(None, A1, B1, autojunk=False)
        moved = [a[k] for op, i1, i2, _, _ in sm.get_opcodes() if op != 'equal' for k in range(i1, i2)]
        if any(_is_store(i) for i in moved): tags.append('store_reorder')
        if any(i.mn == 'push' for i in moved): tags.append('push_reorder')
        if any(_nonstack_reads(i) for i in moved): tags.append('load_reorder')
    # x87: same non-x87 skeleton, x87 part permuted / reversed forms
    fa = [i for i in a if i.mn.startswith('f')]
    fb = [i for i in b if i.mn.startswith('f')]
    if fa and fb and [i.l0 for i in fa] != [i.l0 for i in fb]:
        norm = lambda s: sorted(X87_REV.get(i.mn, i.mn) if i.mn in X87_REV and i.mn > X87_REV[i.mn] else i.mn for i in s)
        if len(fa) == len(fb) and norm(fa) == norm(fb) and \
                [i.l1 for i in a if not i.mn.startswith('f')] == [i.l1 for i in b if not i.mn.startswith('f')]:
            tags.append('x87_operand_order')
    # aligned pairwise features
    sm = difflib.SequenceMatcher(None, [i.l2 for i in a], [i.l2 for i in b], autojunk=False)
    flips = conds = imms = disps = sibs = mirrors = slots = signs = 0
    for op, i1, i2, j1, j2 in sm.get_opcodes():
        if op not in ('equal', 'replace') or i2 - i1 != j2 - j1:
            continue
        for x, y in zip(a[i1:i2], b[j1:j2]):
            if x.l0 == y.l0:
                continue
            if (x.branch == 'cond' and y.branch == 'cond') or (x.mn.startswith('set') and y.mn.startswith('set')):
                if JCC.get(x.mn) == y.mn or JCC.get('j' + x.mn[3:]) == 'j' + y.mn[3:]: flips += 1
                elif MIRROR.get(x.mn) == y.mn: mirrors += 1
                elif x.mn != y.mn: conds += 1
                continue
            if x.mn == y.mn and x.mn in ('cmp', 'test') and \
                    [o.strip() for o in x.text.split(None, 1)[-1].split(',')][::-1] == \
                    [o.strip() for o in y.text.split(None, 1)[-1].split(',')]:
                mirrors += 1                          # cmp a,b vs cmp b,a
                continue
            if x.mn == 'test' and y.mn == 'test' and ' ah,' in x.text and ' ah,' in y.text:
                mirrors += 1                          # x87 compare status mask: operand order of fcom
                continue
            if _sib_swap(x.text, y.text):
                sibs += 1
                continue
            if x.mn == y.mn and STACK.search(x.text) and STACK.search(y.text) and \
                    re.sub(r'0x[0-9a-f]+|\b\d+\b', 'N', x.text) == re.sub(r'0x[0-9a-f]+|\b\d+\b', 'N', y.text):
                slots += 1                            # same instruction on another stack slot / parameter slot
                continue
            if x.mn.startswith('f') and y.mn.startswith('f') and x.mn != y.mn and \
                    {x.mn.rstrip('p').rstrip('r'), y.mn.rstrip('p').rstrip('r')} == {'fadd', 'fsub'}:
                signs += 1                            # a + b*c versus a - b*c' (sign folded into the constant)
                continue
            if x.l1 != y.l1 and x.mn == y.mn:
                ox = REGS.sub('R', x.l0.split(None, 1)[-1]) if ' ' in x.l0 else ''
                oy = REGS.sub('R', y.l0.split(None, 1)[-1]) if ' ' in y.l0 else ''
                mx, my = MEMOP.search(ox), MEMOP.search(oy)
                if mx and my and not STACK.search(x.text) and not STACK.search(y.text) and \
                        ox.replace(mx.group(1), '') == oy.replace(my.group(1), '') and mx.group(1) != my.group(1):
                    disps += 1
                elif re.sub(r'0x[0-9a-f]+|\b\d+\b', 'I', ox) == re.sub(r'0x[0-9a-f]+|\b\d+\b', 'I', oy) and \
                        not STACK.search(x.text + y.text):
                    imms += 1
    # operand values: only a changed multiset counts (aligned pairs of a mere reorder are not value changes)
    # (a value present on one side only; a mere reorder, re-load or spill keeps the value sets equal)
    ev = lambda seq, k: {e for i in seq for e in i.events if e[0] == k}
    if not ev(a, 'I') ^ ev(b, 'I'): imms = 0
    if not ev(a, 'M') ^ ev(b, 'M'): disps = 0
    if flips and 'branch_flip' not in tags: tags.append('branch_flip')
    if mirrors: tags.append('condition_mirrored')
    if conds: tags.append('condition_differs')
    if imms: tags.append('immediate_differs')
    if disps: tags.append('displacement_differs')
    if sibs: tags.append('sib_order')
    if slots: tags.append('stack_slot_differs')
    if signs: tags.append('x87_sign_form')
    out.update(branch_flips=flips, condition_changes=conds, immediate_changes=imms,
               displacement_changes=disps, sib_swaps=sibs, mirrored_conditions=mirrors)
    la, lb = sum(map(_nonstack_reads, a)), sum(map(_nonstack_reads, b))
    out['load_delta'] = lb - la
    if la > lb: tags.append('native_more_loads')
    elif la < lb: tags.append('native_fewer_loads')
    sa, sb = sum(map(_stack_refs, a)), sum(map(_stack_refs, b))
    out['stack_ref_delta'] = sb - sa
    if sa > sb: tags.append('native_more_stack')
    elif sa < sb: tags.append('native_fewer_stack')
    fa_, fb_ = _frame(a), _frame(b)
    if fa_[0] != fb_[0] or fa_[1] != fb_[1]: tags.append('frame_differs')
    if fa_[2] != fb_[2]: tags.append('saved_regs_differ')
    key = lambda i: (i.callee or '?').split('|')[0]       # atlas aliases: first name is the identity
    ca = collections.Counter(key(i) for i in a if i.mn == 'call')
    cb = collections.Counter(key(i) for i in b if i.mn == 'call')
    na, nb = sum(ca.values()), sum(cb.values())
    if na > nb: tags.append('native_calls_more')
    elif nb > na: tags.append('ours_calls_more')
    out['native_only_calls'] = sorted(k for k in ca if ca[k] > cb.get(k, 0) and k != '?')[:6]
    out['ours_only_calls'] = sorted(k for k in cb if cb[k] > ca.get(k, 0) and k != '?')[:6]
    if local:
        # A call to a function this TU defines, made on one side only: an inline member expanded on the other
        # side (inline keyword, /O1 vs /O2, per-caller budget). Compared by native address, never by name:
        # LOCAL = {our symbol: native RVA} for TU-defined functions whose native location is known;
        # OURS_CALLS = our direct call target symbols.
        native_targets = {i.call_rva for i in a if i.mn == 'call' and i.call_rva is not None}
        ours_calls = set(getattr(local, 'ours_calls', ()))
        mine = sorted(f for f in ours_calls if f in local and local[f] not in native_targets)
        theirs = sorted(f for f, rv in local.items() if rv in native_targets and f not in ours_calls)
        if mine:
            tags.append('ours_calls_tu_function'); out['ours_tu_calls'] = mine[:4]
        if theirs:
            tags.append('native_calls_tu_function'); out['native_tu_calls'] = theirs[:4]
    ja = sum(1 for i in a if i.branch == 'cond'); jb = sum(1 for i in b if i.branch == 'cond')
    if ja != jb: tags.append('branch_count_differs')
    if sum(1 for i in a if i.mn.startswith('ret')) != sum(1 for i in b if i.mn.startswith('ret')):
        tags.append('ret_count_differs')
    bool_a = any(x.mn == 'neg' and y.mn == 'sbb' for x, y in zip(a, a[1:]))
    bool_b = any(x.mn == 'neg' and y.mn == 'sbb' for x, y in zip(b, b[1:]))
    set_a = any(i.mn.startswith('set') for i in a); set_b = any(i.mn.startswith('set') for i in b)
    if (bool_a and set_b and not bool_b) or (bool_b and set_a and not bool_a):
        tags.append('bool_idiom')
    ratio = difflib.SequenceMatcher(None, A1, B1, autojunk=False).ratio()
    out['l1_ratio'] = round(ratio, 3)
    if ratio < 0.6 and not ({'regalloc_only', 'reorder_only', 'reorder_regalloc'} & set(tags)):
        tags.append('structural')
    return out


HEXV = re.compile(r'\b0x[0-9a-f]+\b')
DIR32 = 6                                     # IMAGE_REL_I386_DIR32


def _renorm(ins, base, top):
    """Absolute in-image values -> 'A' on both sides (relocated object fields carry an in-image sentinel)."""
    import deltaclass as D
    for i in ins:
        if i.mn in ('call',) or i.branch:
            if '[' not in i.text:
                continue
        parts = i.text.split(None, 1)
        ops = parts[1] if len(parts) > 1 else ''
        o = HEXV.sub(lambda h: 'A' if base <= int(h.group(), 16) < top else h.group(), ops)
        i.l0 = i.mn + ' ' + o
        i.l1 = i.mn + ' ' + D.REG.sub('R', o)
        kinds = []
        for x in [x.strip() for x in o.split(',') if x.strip()]:
            kinds.append('M' if '[' in x else 'A' if x == 'A' else
                         'I' if (HEXV.fullmatch(x) or x.lstrip('-').isdigit()) else 'R')
        i.l2 = i.mn + ' ' + ','.join(kinds)
    return ins


FRAME_OP = re.compile(r'(?:(byte|word|dword|qword|tbyte) ptr )?\[(esp|ebp)(?: ([+-]) (0x[0-9a-f]+|\d+))?\]')
_WRITE1 = {'mov', 'movzx', 'movsx', 'fst', 'fstp', 'fist', 'fistp', 'fnstsw', 'fnstcw', 'pop', 'lea'}
_RW1 = {'add', 'sub', 'and', 'or', 'xor', 'inc', 'dec', 'neg', 'not', 'shl', 'shr', 'sar', 'adc', 'sbb', 'xchg'}


def _frame_ops(ins):
    """Raw stack operands of one body: {'ebp-0x10': {'n', 'modes', 'first', 'width'}} (R read, W write, A address
    taken by lea). esp offsets are raw (they move with pushes), as in the image."""
    out = {}
    for i in ins:
        parts = i.text.split(None, 1)
        ops = [x.strip() for x in (parts[1] if len(parts) > 1 else '').split(',')]
        for k, op in enumerate(ops):
            m = FRAME_OP.search(op)
            if not m:
                continue
            off = int(m.group(4), 0) * (-1 if m.group(3) == '-' else 1) if m.group(4) else 0
            key = '%s%s0x%x' % (m.group(2), '-' if off < 0 else '+', abs(off))
            mode = 'A' if i.mn == 'lea' else ('W' if k == 0 and (i.mn in _WRITE1 or i.mn.startswith('set')) else
                                              'RW' if k == 0 and i.mn in _RW1 else 'R')
            e = out.setdefault(key, {'n': 0, 'modes': set(), 'first': i.off, 'width': m.group(1) or ''})
            e['n'] += 1
            e['modes'].update(mode)
    return out


def frame_map(na, nb, all_rows=False):
    """Native vs ours stack-slot access table (VC5-LOC-03/07): frame allocation, then per raw operand the use
    count, access modes and first instruction offset on each side. By default only rows that differ."""
    def alloc(ins):
        for i in ins[:12]:
            m = re.fullmatch(r'sub esp, (0x[0-9a-f]+|\d+)', i.text)
            if m:
                return int(m.group(1), 0)
        return 0
    a, b = _frame_ops(na), _frame_ops(nb)

    def cell(e):
        return '%d %s @%x' % (e['n'], ''.join(sorted(e['modes'])), e['first']) if e else '-'

    def key(k):
        reg, off = k[:3], int(k[3:].replace('0x', ''), 16) * (-1 if k[3] == '-' else 1)
        return (reg, off)
    rows = []
    for k in sorted(set(a) | set(b), key=key):
        ea, eb = a.get(k), b.get(k)
        same = bool(ea and eb and ea['n'] == eb['n'] and ea['modes'] == eb['modes'])
        if all_rows or not same:
            rows.append('%-10s native %-16s ours %s' % (k, cell(ea), cell(eb)))
    return {'native_alloc': alloc(na), 'ours_alloc': alloc(nb), 'slots_native': len(a), 'slots_ours': len(b),
            'rows': rows}


def _insns_obj_patched(o, secidx, base, size, rva=None):
    """deltaclass.insns_obj with every DIR32 field rewritten to base+0x1000+addend, so relocated operands print as
    in-image addresses (capstone otherwise prints [0] / omits a zero displacement, unlike the linked image).
    Fields pointing into the function's own section (switch tables, local labels) get their linked value
    base+RVA+addend, so in-function tables decode exactly like the image."""
    import struct
    import deltaclass as D
    from capstone import Cs, CS_ARCH_X86, CS_MODE_32
    data = bytearray(o.section_data(secidx))
    byidx = {s['index']: s for s in o.symbols}
    rel = {}
    for va, si, typ in o.relocs(secidx):
        rel[va] = byidx[si]['name'] if si in byidx else '#%d' % si
        if typ == DIR32 and va + 4 <= len(data):
            add = struct.unpack_from('<I', data, va)[0]
            own = rva is not None and si in byidx and byidx[si].get('section') == secidx + 1
            struct.pack_into('<I', data, va, ((base + rva + add) if own else (base + 0x1000 + add)) & 0xffffffff)
    # In-function switch tables (VC5 puts them after the code): a run of >= 2 own-section DIR32 fields, stride 4.
    own = sorted(va for va, si, typ in o.relocs(secidx)
                 if typ == DIR32 and si in byidx and byidx[si].get('section') == secidx + 1)
    table = next((va for va, nxt in zip(own, own[1:]) if nxt == va + 4), len(data))
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    out = []
    for insn in md.disasm(bytes(data[:table]), 0):
        names = [rel[k] for k in range(insn.address, insn.address + insn.size) if k in rel]
        callee = None
        if insn.mnemonic == 'call' and names:
            nm = names[0]
            callee = D.name_key(nm[6:]) if nm.startswith('__imp_') else D.name_key(nm)
        out.append(D._mk(insn, insn.address, lambda h, _i=None: base <= int(h.group(), 16) < base + size, callee))
    return D._stack_addr_fix(out)


class _Local(dict):
    pass


_RVAS = {}


def _native_rvas(module):
    """{symbol: native RVA} from accepted strict rows and manifest anchors of every suite (cached)."""
    if module not in _RVAS:
        sys.path.insert(0, os.path.join(ROOT, 'scripts', 'agent'))
        import suites
        out = {}
        for suite in suites.SUITES:
            for tu in suites.manifest(suite, ROOT).get('translation_units', []):
                for f, v in tu.get('functions', {}).get(module, {}).items():
                    out.setdefault(f, int(v, 16))
        st = os.path.join(ROOT, 'recon', 'state', module + '.tsv')
        if os.path.exists(st):
            for line in open(st, encoding='utf-8').read().splitlines()[1:]:
                c = line.split('	')
                if len(c) > 3 and c[2].startswith('0x'):
                    out[c[1]] = int(c[2], 16)
        _RVAS[module] = out
    return _RVAS[module]


def tu_calls(module, o, secidx):
    """LOCAL for symptoms(): TU-defined functions with a known native RVA, plus our direct call targets."""
    import deltaclass as D
    rvas = _native_rvas(module)
    local = _Local((f[0], rvas[f[0]]) for f in D.obj_functions(o) if f[0] in rvas)
    byidx = {s['index']: s for s in o.symbols}
    local.ours_calls = {byidx[si]['name'] for va, si, typ in o.relocs(secidx) if typ == 20 and si in byidx}
    return local


def symptoms_for(module, image, objpath, sym, rva, size=None):
    """Symptoms of SYM in OBJPATH against IMAGE@RVA, or None when the object lacks the function."""
    import deltaclass as D
    sys.path.insert(0, os.path.join(ROOT, 'scripts', 'agent'))
    import scratch as S
    got = S.obj_function(objpath, sym)
    if got is None or rva is None:
        return None
    o, i, data, _, _ = got
    size = size or S.original_size(module, rva) or len(data)
    pe = D._pe(image)
    top = pe.base + pe.size
    ours = _renorm(_insns_obj_patched(o, i, pe.base, pe.size, rva), pe.base, top)
    end = (ours[-1].off + ours[-1].size) if ours else 0
    if end < len(data):                                  # a switch table follows the code: compare code only
        size = min(size, end)
    native = _renorm(D.insns_pe(image, rva, size, D.atlas_names(module)), pe.base, top)
    return symptoms(native, ours, tu_calls(module, o, i))


# ------------------------------------------------------------------------------------------------
# rules

TIERS = ('PROVEN', 'CORPUS', 'MICRO', 'INDICATED', 'HYPOTHESIS', 'FALSIFIED')
SCOPES = ('general', 'optimization-specific', 'tu-context', 'project-specific', 'hypothesis', 'negative')


def _json(path):
    with open(path, encoding='utf-8') as f:
        return json.load(f)


_RULES = {}


def load(compiler=None):
    """Rules of every <compiler>.json rule file (cached per file identity; derived *_corpus / *_cases files skipped)."""
    rules = []
    if not os.path.isdir(RULES_DIR):
        return rules
    for name in sorted(os.listdir(RULES_DIR)):
        if not name.endswith('.json') or name.endswith(('_corpus.json', '_cases.json')):
            continue
        path = os.path.join(RULES_DIR, name)
        key = (path, os.stat(path).st_mtime_ns)
        if key not in _RULES:
            _RULES[key] = _json(path)
        doc = _RULES[key]
        if doc.get('kind') != 'compiler-rules':
            continue
        if compiler and doc['compiler'] != compiler:
            continue
        for r in doc['rules']:
            rules.append(dict(r, compiler=doc['compiler']))
    return rules


def _opt_ok(rule, opt):
    want = rule.get('applies', {}).get('opt', 'any')
    return not opt or want == 'any' or opt in want


def _symptom_score(rule, tags, weight=None):
    """Predicate match: None = excluded; else the summed specificity of the matched tags."""
    s = rule.get('symptoms') or {}
    if not (s.get('any') or s.get('all')):
        return None                      # rules without a symptom predicate are text-query only
    tags = set(tags)
    if s.get('none') and tags & set(s['none']):
        return None
    if s.get('all') and not set(s['all']) <= tags:
        return None
    anyof = set(s.get('any', []))
    if anyof and not (anyof & tags) and not s.get('all'):
        return None
    w = weight or {}
    return sum(w.get(t, 1.0) for t in (set(s.get('all', [])) | anyof) & tags)


TIER_WEIGHT = {'PROVEN': 3.0, 'CORPUS': 2.5, 'MICRO': 2.0, 'INDICATED': 1.0, 'HYPOTHESIS': 0.5, 'FALSIFIED': 0.0}
INERT_RATE = 0.10          # transformations changing fewer test sites than this are negative knowledge, not causes
_CORPUS = {}


def corpus(compiler='vc5'):
    """Derived corpus facts (recon/knowledge/compiler/<compiler>_corpus.json), or {}."""
    if compiler not in _CORPUS:
        p = os.path.join(RULES_DIR, compiler + '_corpus.json')
        _CORPUS[compiler] = _json(p) if os.path.exists(p) else {}
    return _CORPUS[compiler]


def _change_rate(stats):
    co = sum(v.get('compiled', 0) for v in stats.values())
    return (sum(v.get('changed', 0) for v in stats.values()) / co) if co else 0.0


def posterior(tags, opt=None, compiler='vc5'):
    """P(transformation | symptom tags): Bernoulli naive Bayes over the train-split corpus model, uniform prior
    over transformations that visibly change code (inert ones are negative knowledge, not candidate causes)."""
    doc = corpus(compiler)
    if not doc or not tags:
        return {}
    tags = set(tags)
    scores = {}
    for t, per in doc.get('model', {}).items():
        if t != 'count_shift' and _change_rate(doc['stats'].get(t, {})) < INERT_RATE:
            continue
        m = per.get(opt) if opt in per and per[opt]['n'] >= 8 else None
        if m is None:
            m = {'n': sum(v['n'] for v in per.values()), 'tags': collections.Counter()}
            for v in per.values(): m['tags'].update(v['tags'])
        if m['n'] < 3:
            continue
        ll = 0.0
        for tag in KNOWN_TAGS:
            q = (m['tags'].get(tag, 0) + 0.5) / (m['n'] + 1.0)
            ll += math.log(q if tag in tags else 1.0 - q)
        scores[t] = ll
    if not scores:
        return {}
    top = max(scores.values())
    z = sum(math.exp(v - top) for v in scores.values())
    return {t: math.exp(v - top) / z for t, v in scores.items()}


def tag_rates(compiler='vc5'):
    """Base rate of each tag over all corpus mismatches (train split)."""
    doc = corpus(compiler)
    n, c = 0, collections.Counter()
    for per in doc.get('model', {}).values():
        for m in per.values():
            n += m['n']; c.update(m['tags'])
    return {t: (c.get(t, 0) / n if n else 0.0) for t in KNOWN_TAGS}


def specific_tags(compiler='vc5', rate=0.03):
    """Tags that the perturbation corpus almost never produces: evidence for causes outside its families."""
    return {t for t, r in tag_rates(compiler).items() if r < rate}


def tag_weights(compiler='vc5'):
    """Specificity of a matched tag (-log base rate): size_differs says little, bool_idiom a lot."""
    return {t: -math.log(max(r, 0.005)) for t, r in tag_rates(compiler).items()}


def rank(tags, opt=None, compiler='vc5', text=None, top=3, include_negative=True):
    """Rules for symptom TAGS: (likely, also, avoid).

    likely  corpus-calibrated rules (evidence.corpus_transforms) ordered by posterior probability 'p'
    also    rules without corpus calibration whose symptom predicate matches, by tier (uncalibrated)
    avoid   negative/falsified rules whose predicate matches (spellings already shown not to matter)
    TEXT adds keyword matching (query use)."""
    if not tags and not text:
        return [], [], []
    words = [w for w in re.findall(r'\w+', (text or '').lower()) if len(w) > 2]
    post = posterior(tags, opt, compiler) if tags else {}
    weight = tag_weights(compiler)
    likely, also, avoid = [], [], []
    for r in load(compiler):
        if not _opt_ok(r, opt):
            continue
        negative = r['scope'] == 'negative' or r['tier'] == 'FALSIFIED'
        ts = r.get('evidence', {}).get('corpus_transforms') or []
        kw = 0
        if words:
            blob = ' '.join(str(r.get(k, '')) for k in ('title', 'symptom', 'construct', 'explanation', 'keywords')).lower()
            kw = sum(1 for x in words if x in blob)
            if not kw and not tags:
                continue
        p = sum(post.get(t, 0.0) for t in ts)
        live = [t for t in ts if t in post]          # calibrated families (inert ones fall back to predicates)
        if live and post and not negative:
            if p >= 0.02:
                likely.append((p + kw, dict(r, p=round(p, 3))))
            continue
        score = _symptom_score(r, tags, weight) if tags else 0
        if tags and score is None:
            if not kw: continue
            score = 0
        row = ((score or 0) * (1 + 0.1 * TIER_WEIGHT.get(r['tier'], 0.5)) + kw, r)
        (avoid if negative else also).append(row)
    likely.sort(key=lambda x: (-x[0], x[1]['id']))
    # Open world: the calibrated families do not cover every cause. An uncalibrated rule whose predicate
    # matches a tag the corpus (almost) never produces outranks calibrated guesses below p = 0.5.
    spec = specific_tags(compiler) & set(tags or ())
    unseen = unseen_tags(compiler) & set(tags or ())
    for i, (score, r) in enumerate(also):
        sym = set((r.get('symptoms') or {}).get('any', []) + (r.get('symptoms') or {}).get('all', []))
        extra = {}
        if spec & sym:
            extra['specific'] = sorted(spec & sym)
        if unseen & sym:
            # The corpus model never produces this tag: its scores say nothing about the cause, so a reviewed
            # rule keyed on the tag is evidence-led and is shown before the corpus-scored rules.
            extra['evidence_led'] = sorted(unseen & sym)
            score += 1000
        if extra:
            also[i] = (score, dict(r, **extra))
    also.sort(key=lambda x: (-x[0], x[1]['id']))
    avoid.sort(key=lambda x: (-x[0], x[1]['id']))
    return ([r for _, r in likely[:top]], [r for _, r in also[:top]],
            [r for _, r in avoid[:2]] if include_negative else [])


# Exact, address-based tags (not heuristics): when present they outrank corpus scores
EVIDENCE_TAGS = {'ours_calls_tu_function', 'native_calls_tu_function'}


def unseen_tags(compiler='vc5'):
    """Exact tags the corpus model has never produced (no calibration exists for them)."""
    return {t for t, r in tag_rates(compiler).items() if r == 0.0 and t in EVIDENCE_TAGS} if corpus(compiler) else set()


def ranked_ids(tags, opt=None, compiler='vc5', top=3):
    """The order an agent sees: evidence-led rules (keyed on tags the corpus model has never seen), then the
    corpus-scored rules, then the remaining uncalibrated predicate matches by tag specificity."""
    likely, also, _ = rank(tags, opt, compiler, top=3)
    lead = [r for r in also if r.get('evidence_led')]
    rest = [r for r in also if not r.get('evidence_led')]
    out = []
    for r in lead[:1] + likely[:3] + lead[1:2] + rest[:2]:
        if r['id'] not in out:
            out.append(r['id'])
    return out[:top]


def brief(r):
    """Compact retrieval form: what to try, why, when not to, where the evidence is."""
    out = {'id': r['id'], 'tier': r['tier'], 'scope': r['scope'], 'title': r['title'],
           'try': r.get('experiment'), 'not_when': r.get('not_when') or None}
    if 'p' in r: out['corpus_score'] = r['p']
    if r.get('evidence_led'): out['evidence_led'] = r['evidence_led']
    ev = r.get('evidence', {})
    ex = ev.get('examples', [])[:2]
    if ex: out['examples'] = ex
    line = corpus_line(r)
    if line: out['corpus'] = line
    return out


def corpus_line(r, compiler='vc5'):
    """Measured change rates of the rule's corpus transformations, e.g. 'swap_adjacent_assign: O1 77% of 470 ...'."""
    st = corpus(compiler).get('stats', {})
    parts = []
    for t in r.get('evidence', {}).get('corpus_transforms', []):
        if t == 'count_shift':
            v = st.get(t, {})
            parts.append('%s: %s' % (t, ', '.join('%s %.1f%% of %d strict functions moved per probe' % (
                o, 100.0 * x['lost'] / max(1, x['strict_functions']), x['strict_functions']) for o, x in sorted(v.items()))))
            continue
        v = st.get(t)
        if v:
            parts.append('%s: %s' % (t, ', '.join('%s %d%% of %d' % (o, round(100.0 * x.get('changed', 0) / max(1, x.get('compiled', 0))),
                                                                       x.get('compiled', 0)) for o, x in sorted(v.items()))))
    return '; '.join(parts) or None


def hints_for(response_symptoms, opt=None, compiler='vc5', top=3):
    tags = (response_symptoms or {}).get('tags') or []
    if not tags:
        return None
    likely, also, avoid = rank(tags, opt, compiler, top=top)
    return {'symptoms': tags, 'order': ranked_ids(tags, opt, compiler, 5),
            'likely': [brief(r) for r in likely[:3]], 'also_consider': [brief(r) for r in also[:2]],
            'already_falsified': [{'id': r['id'], 'title': r['title']} for r in avoid],
            'scope': 'guidance from recon/knowledge/compiler; experiments, never proof (scripts/compiler_kb.py rule ID); '
                     'corpus_score = share of the synthetic-perturbation model, NOT a probability that the rule '
                     'fixes this function; evidence_led rules are keyed on symptoms that model has never seen'}


def module_cflags(module):
    try:
        sys.path.insert(0, os.path.join(ROOT, 'scripts', 'agent'))
        import agentlib as A
        return A.module_config(module).get('cflags', '')
    except Exception:
        return ''


def hint_ids(module, image, objpath, sym, rva, cflags=None, top=3):
    """Compact per-candidate hints for search output and receipts: tags + rule ids (never proof)."""
    try:
        s = symptoms_for(module, image, objpath, sym, rva)
    except Exception:
        return None
    if not s or s.get('identical'):
        return None
    cflags = cflags or module_cflags(module)
    likely, also, avoid = rank(s['tags'], opt_of(cflags), compiler_of(module, cflags), top=top)
    return {'tags': s['tags'], 'rules': ranked_ids(s['tags'], opt_of(cflags), compiler_of(module, cflags), top),
            'avoid': [r['id'] for r in avoid]}


# stored residual classes (knowledge.residual) -> the symptom tags they imply; coarse, used without a build
RESIDUAL_TAGS = {'register allocation': ['regalloc_only'], 'x87 operand order': ['x87_operand_order'],
                 'scheduling': ['reorder_regalloc'], 'inlining decision': ['native_calls_more', 'ours_calls_more'],
                 'branch layout': ['block_reorder', 'branch_flip'], 'prototype/type': ['displacement_differs', 'immediate_differs'],
                 'commutative addressing': ['sib_order'], 'structural source': ['structural'],
                 'declaration/TU context': ['regalloc_only', 'x87_operand_order']}


def hints_from_residuals(residuals, cflags_by_module, top=2):
    out = {}
    for module, r in (residuals or {}).items():
        tags = RESIDUAL_TAGS.get((r or {}).get('class'))
        if not tags:
            continue
        cf = cflags_by_module.get(module) or module_cflags(module)
        likely, also, _ = rank(tags, opt_of(cf), compiler_of(module, cf), top=top)
        rules = (likely + also)[:top]
        if rules:
            out[module] = {'basis': 'stored residual class %r (coarse; `context.py hints FUNC` gives symptom-based hints)' % r['class'],
                           'rules': [{'id': x['id'], 'title': x['title']} for x in rules]}
    return out


def opt_of(cflags):
    m = re.findall(r'/O([12dsx])', cflags or '')
    return ('O' + m[-1]) if m else None


def compiler_of(module, cflags=None):
    """vc5 for msvc5 builds; icl for Intel builds (renderer per-TU VC5 overrides stay vc5)."""
    try:
        sys.path.insert(0, os.path.join(ROOT, 'scripts', 'agent'))
        import agentlib as A
        tc = A.module_config(module).get('toolchain', '')
    except Exception:
        tc = ''
    if cflags and ('/Qip' in cflags or '-Qip' in cflags):
        return 'icl'
    return 'icl' if 'intel' in tc else 'vc5'


# ------------------------------------------------------------------------------------------------
# portable reference

PORTABLE = os.path.join(ROOT, 'docs', 'vc5_compiler_reference.md')


def portable_text():
    doc = _json(os.path.join(RULES_DIR, 'vc5.json'))
    out = ['# MSVC 5.0 (VC5 SP3) code generation: a portable matching reference', '',
           '<!-- generated by `python scripts/compiler_kb.py portable` from recon/knowledge/compiler/vc5.json; edit the JSON -->', '',
           doc['portable_intro'].strip(), '']
    for section in doc['sections']:
        rules = [r for r in doc['rules'] if r.get('section') == section['id'] and r['scope'] != 'project-specific']
        if not rules:
            continue
        out += ['## ' + section['title'], '', section.get('intro', '').strip(), ''] if section.get('intro') else ['## ' + section['title'], '']
        for r in rules:
            out.append('### %s — %s' % (r['id'], r['title']))
            out.append('')
            out.append('*Evidence: %s; scope: %s; flags: %s.*' % (r['tier'], r['scope'], r.get('applies', {}).get('opt', 'any')))
            out.append('')
            port = r.get('portable', {})
            for k, label in (('symptom', 'Symptom'), ('construct', 'Source construct'), ('explanation', 'Why'),
                             ('experiment', 'Experiment'), ('not_when', 'Do not apply when'), ('portable_example', 'Example')):
                if port.get(k, r.get(k)):
                    v = port.get(k, r.get(k))
                    if k == 'portable_example':
                        out += ['**%s:**' % label, '', '```cpp', v.rstrip(), '```', '']
                    else:
                        out += ['**%s:** %s' % (label, v), '']
            c = corpus_line(r)
            if c:
                out += ['**Corpus measurement** (share of perturbed matching functions whose code changed, per mode and site count): %s' % c, '']
    out += sensitivity_table()
    out += [doc.get('portable_outro', '').strip(), '']
    return '\n'.join(out)


def sensitivity_table(compiler='vc5'):
    """Markdown table: how often one mechanical rewrite of an already-matching function changes VC5's code."""
    doc = corpus(compiler)
    if not doc.get('stats'):
        return []
    out = ['## Measured sensitivity of VC5 to source spellings', '',
           'Each row applied one mechanical rewrite to functions that already matched the original binary exactly, '
           'recompiled the whole file and re-verified. *changed* = the function\'s code changed; *collateral* = some '
           '**other** function of the same file changed (translation-unit coupling). /O1 and /O2 are the same source '
           'compiled in two modes.', '',
           '| rewrite | /O1 changed | /O2 changed | /O1 collateral | /O2 collateral | sites (O1/O2) |',
           '|---|---:|---:|---:|---:|---:|']
    desc = doc.get('transforms', {})

    def rate(x, k):
        return (100.0 * x.get(k, 0) / x['compiled']) if x.get('compiled') else None

    def fmt(v):
        return '-' if v is None else ('%.0f%%' % v if v >= 1 or v == 0 else '%.1f%%' % v)
    rows = []
    for t, per in doc['stats'].items():
        if t == 'count_shift':
            continue
        o1, o2 = per.get('O1', {}), per.get('O2', {})
        rows.append((-(rate(o2, 'changed') or 0), '| %s | %s | %s | %s | %s | %s/%s |' % (
            desc.get(t, t), fmt(rate(o1, 'changed')), fmt(rate(o2, 'changed')), fmt(rate(o1, 'collateral')),
            fmt(rate(o2, 'collateral')), o1.get('compiled', 0), o2.get('compiled', 0))))
    out += [r for _, r in sorted(rows)]
    cs = doc['stats'].get('count_shift', {})
    if cs:
        out += ['', 'Translation-unit context control: adding K = 1..64 unused `extern int` declarations before the file '
                '(nothing else changed) made %s of strictly matching functions change per probe.' % ', '.join(
                    '%.1f%% (%s, %d function-probes)' % (100.0 * v['lost'] / max(1, v['strict_functions']), o, v['strict_functions'])
                    for o, v in sorted(cs.items()))]
    return out + ['']


def lint():
    problems, ids = [], set()
    for r in load():
        for k in ('id', 'title', 'tier', 'scope', 'section', 'symptom', 'construct', 'experiment'):
            if not r.get(k): problems.append('%s: missing %s' % (r.get('id'), k))
        if r['id'] in ids: problems.append('duplicate id ' + r['id'])
        ids.add(r['id'])
        if r.get('tier') not in TIERS: problems.append('%s: tier %r' % (r['id'], r.get('tier')))
        if r.get('scope') not in SCOPES: problems.append('%s: scope %r' % (r['id'], r.get('scope')))
        if r.get('tier') == 'PROVEN' and not r.get('evidence', {}).get('examples'):
            problems.append('%s: PROVEN without strict examples' % r['id'])
        for t in [t for v in (r.get('symptoms') or {}).values() for t in v]:
            if t not in KNOWN_TAGS: problems.append('%s: unknown symptom tag %s' % (r['id'], t))
    return problems


KNOWN_TAGS = {'regalloc_only', 'reorder_only', 'reorder_regalloc', 'store_reorder', 'push_reorder', 'load_reorder',
              'x87_operand_order', 'sib_order', 'native_more_loads', 'native_fewer_loads', 'native_more_stack',
              'native_fewer_stack', 'frame_differs', 'saved_regs_differ', 'native_calls_more', 'ours_calls_more',
              'branch_flip', 'branch_count_differs', 'ret_count_differs', 'immediate_differs', 'displacement_differs',
              'condition_differs', 'bool_idiom', 'size_differs', 'structural', 'block_reorder', 'condition_mirrored',
              'ours_calls_tu_function', 'native_calls_tu_function', 'stack_slot_differs', 'x87_sign_form'}


# ------------------------------------------------------------------------------------------------
# CLI

def _body_text(path):
    """--body file: a braced body, or a whole definition (everything outside the outer braces is dropped)."""
    t = open(path, 'rb').read().decode('latin-1')
    lo, hi = t.find('{'), t.rfind('}')
    if lo < 0 or hi < lo:
        raise SystemExit('--body %s: no braced body' % path)
    return t[lo:hi + 1]


def _overlay_text(A, data, sym, body):
    t = data.decode('latin-1')
    spans = A.function_spans(t, sym)
    if len(spans) != 1:
        raise SystemExit('%d definitions of %s in --src' % (len(spans), sym))
    lo, hi = spans[0]
    return (t[:lo] + _body_text(body) + t[hi:]).encode('latin-1')


def _try_cli(a):
    """Single-TU scratch compile of FUNC's TU (optionally with a braced BODY, a whole-TU SRC and candidate files at their
    canonical paths) for one image: instruction diff, differing bytes and ranked rules. Seconds per experiment; search.py
    remains the regression-checked step. The compile is made the way the gate makes it (vc5phase._compile_tu in a
    scripts/agent/scratch.py tree: canonical paths, the build script's command and cwd), so include resolution, path
    spellings and with them the TU counter agree with search.py / promote.py."""
    import tempfile, shutil
    sys.path.insert(0, os.path.join(ROOT, 'scripts', 'agent'))
    import agentlib as A, suites, scratch as S, deltaclass as D
    import vc5phase as V
    A.configure_query(a.suite, a.module, a.func)
    fn = A.resolve(a.func, module=a.module)
    tu, man = fn['tu'], A.manifest()
    tu_rel = A.tu_text_path(tu)
    overlays = V.overlay_map(a.overlay, a.pkg, patches=a.patch)
    own = overlays.pop(tu_rel, None)                     # an overlay of the TU's own text is the candidate text
    if a.src and own is not None:
        raise SystemExit('--src and an overlay of %s both name the TU text' % tu_rel)
    text = V._read(a.src) if a.src else own             # None: the canonical TU text
    if text is not None and a.body:
        text = _overlay_text(A, text, fn['symbol'], a.body)
    notes = {'layout': 'gate (scratch tree, canonical paths)'}
    if overlays:
        notes['overlays'] = V.overlay_report(overlays)
    warnings = V.layout_warnings(dict(overlays, **({'--src' if a.src else tu_rel: text} if text is not None else {})))
    if warnings:
        notes['warnings'] = warnings
    stem = os.path.splitext(A.tu_obj(tu))[0]
    modules = [a.module] if a.module else list(fn['modules'])
    out, stack, d = {}, contextlib.ExitStack(), tempfile.mkdtemp(prefix='kbtry_')
    try:
        root = str(stack.enter_context(S.tree(keep=a.keep_tree, label='kb-try')))
        if a.keep_tree:
            print('kept scratch tree: ' + root, file=sys.stderr)

        def obj_at(tag, module):                          # the gate's object path build/<suite>/<module>/<obj>
            return os.path.join(root, 'build', A.SUITE + ('-base' if tag == 'base' else ''), module, stem + '.obj')

        def put(rel, data):
            os.makedirs(os.path.dirname(os.path.join(root, rel)), exist_ok=True)
            with open(os.path.join(root, rel), 'wb') as f:
                f.write(data)
        base = {}
        for module in modules if a.peers else ():         # the canonical TU, compiled before any candidate file is placed
            base[module], err = V._compile_tu(man, tu, module, root, obj_at('base', module))
            if err:
                raise SystemExit('canonical %s does not compile for %s: %s' % (tu_rel, module, err))
        for rel, data in overlays.items():                # candidate files at their canonical paths
            put(rel, data)
        if text is not None:
            put(tu_rel, text)
        elif a.body:
            try:
                for rel, data in A.overlay_body(root, man, tu, fn['symbol'], _body_text(a.body)).items():
                    put(rel, data)
            except ValueError as e:
                raise SystemExit(str(e))
        for module in modules:
            obj, err = V._compile_tu(man, tu, module, root, obj_at('cand', module))
            if err:
                out[module] = dict(notes, compile_error=err)
                continue
            peers = None
            if a.peers:
                import engverify
                engverify.ROOT = str(suites.oracle_root())
                ignore = set(tu.get('ignore', {}).get(module, []))
                image0 = suites.input_path(A.module_config(module)['image'])

                def strict(o_path):
                    named = os.path.join(d, A.tu_obj(tu))
                    shutil.copyfile(o_path, named)
                    ob = os.path.basename(named)
                    if A.SUITE == 'renderer':
                        import build_renderer as BR
                        expected, absent, _ = BR.expectations(module, [(tu, named)])
                    else:
                        expected = {(ob, f): int(v, 16) for f, v in tu.get('functions', {}).get(module, {}).items()}
                        absent = {(ob, f) for f in tu.get('not_linked', {}).get(module, [])}
                    strict.expected = {f for _, f in expected}
                    res, _, _ = engverify.verify(image0, module, [named], expected, absent, {(ob, f) for f in ignore})
                    rows = [x for x in res if x['func'] not in ignore]
                    strict.rows = rows
                    return {x['func'] for x in rows if x['status'] in ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')}
                before, after = strict(base[module]), strict(obj)
                peers = {'strict_before': len(before), 'strict_after': len(after),
                         'gained': sorted(after - before), 'lost': sorted(before - after),
                         'still_not_strict': sorted(x['func'] for x in strict.rows if x['func'] in strict.expected
                                                    and x['status'] not in ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')),
                         'scope': 'this object alone against the image (search.py remains the all-image regression check)'}
            # manifest anchor, else the accepted (verified) strict row's RVA: a strict function needs no anchor
            import coff
            from objmatch import patterns
            symbols = [fs[0][0] for _, _, fs, _, _ in patterns(coff.CoffObj(V._read(obj))) if fs]
            sym = A.resolve_symbol(fn['symbol'], symbols)
            rva = fn['modules'][module]['expected'] or _native_rvas(module).get(sym or fn['symbol'])
            image = suites.input_path(A.module_config(module)['image'])
            pe = D._pe(image)
            got = S.obj_function(obj, sym) if sym else None
            if got is None or rva is None:
                out[module] = dict(notes, note='function not in the object' if got is None else
                                   'no native RVA (no manifest anchor and no strict row): add the anchor or use search.py')
                continue
            o, i, data, _, _ = got
            na = _renorm(D.insns_pe(image, rva, S.original_size(module, rva) or len(data), D.atlas_names(module)), pe.base, pe.base + pe.size)
            nb = _renorm(_insns_obj_patched(o, i, pe.base, pe.size, rva), pe.base, pe.base + pe.size)
            diff = []
            for op, i1, i2, j1, j2 in difflib.SequenceMatcher(None, [x.l0 for x in na], [x.l0 for x in nb], autojunk=False).get_opcodes():
                if op != 'equal':
                    diff += ['N %4x %s' % (x.off, x.text) for x in na[i1:i2]] + ['O %4x %s' % (x.off, x.text) for x in nb[j1:j2]] + ['--']
            sm = symptoms(na, nb, tu_calls(module, o, i))
            cf = A.module_config(module)['cflags']
            out[module] = dict({'differing_bytes': S.compare(module, image, obj, sym, rva, with_delta=False).get('differing_bytes'),
                                'tags': sm.get('tags'), 'rules': ranked_ids(sm.get('tags') or [], opt_of(cf), compiler_of(module, cf), top=5),
                                'diff': diff[:a.lines]}, **notes)
            if a.frame:
                out[module]['frame'] = frame_map(na, nb, all_rows=a.frame == 'all')
            calls = {k: sm[k] for k in ('ours_tu_calls', 'native_tu_calls', 'ours_only_calls', 'native_only_calls') if sm.get(k)}
            if calls:
                out[module]['calls'] = calls
            if peers is not None:
                out[module]['peers'] = peers
    finally:
        stack.close()
        shutil.rmtree(d, ignore_errors=True)
    print(json.dumps(out, indent=1))


def _hints_cli(a):
    sys.path.insert(0, os.path.join(ROOT, 'scripts', 'agent'))
    import agentlib as A
    A.configure_query(a.suite, a.module, a.func)
    fn = A.resolve(a.func, module=a.module)
    out = {}
    for m in fn['modules']:
        if a.module and m != a.module:
            continue
        rva = fn['modules'][m]['expected']
        obj = a.obj or os.path.join(ROOT, 'build', A.SUITE, m, A.tu_obj(fn['tu']))
        if not os.path.exists(obj) or rva is None:
            out[m] = {'note': 'no object/RVA (build the TU or pass --obj)'}
            continue
        import context as C
        flags = C.flags(fn['tu'], m)['cflags']
        image = A.suites.input_path(A.module_config(m)['image'])
        s = symptoms_for(m, image, obj, fn['symbol'], rva)
        if s is None:
            out[m] = {'note': 'function not in object'}
            continue
        h = hints_for(s, opt_of(flags), compiler_of(m, flags), a.top)
        out[m] = {'symptoms': s, 'hints': h} if h else {'symptoms': s, 'hints': 'identical instructions'}
    print(json.dumps(out, indent=1))


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest='cmd', required=True)
    s = sp.add_parser('hints'); s.add_argument('func'); s.add_argument('--module'); s.add_argument('--obj')
    s.add_argument('--suite', choices=('engine', 'renderer', 'drivers')); s.add_argument('--top', type=int, default=3)
    s = sp.add_parser('try'); s.add_argument('func'); s.add_argument('--body'); s.add_argument('--module')
    s.add_argument('--src', help='whole candidate TU text (multi-function candidates)')
    s.add_argument('--overlay', action='append', default=[], metavar='REL=PATH',
                   help='candidate file PATH placed at its canonical path REL (under recon/) in the scratch tree (repeatable); '
                        'headers must be tried this way, never by an absolute-path #include')
    s.add_argument('--pkg', action='append', default=[], metavar='DIR',
                   help='every source/header file of DIR placed at the unique canonical file of the same name (repeatable)')
    s.add_argument('--patch', action='append', default=[], metavar='PATCH.json',
                   help='hash-checked edit patch (scripts/agent/mkpatch.py output, as search.py --patch) replayed in the tree')
    s.add_argument('--keep-tree', action='store_true', help='keep the scratch tree and print its path (stderr)')
    s.add_argument('--peers', action='store_true', help='also verify the whole object: functions gained/lost vs canonical')
    s.add_argument('--suite', choices=('engine', 'renderer', 'drivers')); s.add_argument('--lines', type=int, default=60)
    s.add_argument('--frame', nargs='?', const='diff', choices=['diff', 'all'],
                   help='native vs ours stack-slot access table (differing rows; "all" for every slot)')
    s = sp.add_parser('query'); s.add_argument('--symptom', nargs='*', default=[]); s.add_argument('--text')
    s.add_argument('--opt'); s.add_argument('--compiler', default='vc5'); s.add_argument('--top', type=int, default=5)
    s = sp.add_parser('rule'); s.add_argument('id')
    s = sp.add_parser('symptoms'); s.add_argument('native'); s.add_argument('ours')
    sp.add_parser('portable'); sp.add_parser('lint')
    a = ap.parse_args(argv)
    if a.cmd == 'hints':
        _hints_cli(a)
    elif a.cmd == 'try':
        _try_cli(a)
    elif a.cmd == 'query':
        likely, also, avoid = rank(a.symptom, a.opt, a.compiler, a.text, a.top)
        print(json.dumps({'likely': [brief(r) for r in likely], 'also_consider': [brief(r) for r in also],
                          'already_falsified': [brief(r) for r in avoid]}, indent=1))
    elif a.cmd == 'rule':
        r = [r for r in load() if r['id'].lower() == a.id.lower()]
        print(json.dumps(r[0] if r else {'error': 'no rule ' + a.id}, indent=1))
    elif a.cmd == 'symptoms':
        import deltaclass as D
        x, y = D.load_spec(a.native), D.load_spec(a.ours)
        print(json.dumps(symptoms(x[1] if isinstance(x, tuple) else x, y[1] if isinstance(y, tuple) else y), indent=1))
    elif a.cmd == 'portable':
        open(PORTABLE, 'w', encoding='utf-8', newline='\n').write(portable_text())
        print(PORTABLE)
    elif a.cmd == 'lint':
        p = lint()
        print('\n'.join(p) or 'ok (%d rules)' % len(load()))
        sys.exit(1 if p else 0)


if __name__ == '__main__':
    main(sys.argv[1:])
