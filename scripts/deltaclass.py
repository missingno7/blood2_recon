"""Delta characterization of two corresponding functions (exploratory layer, NOT a proof metric).

Answers: "is this genuinely different code, or the same ancestral implementation with a small
version/compiler/context delta?"  Strict verification stays in scripts/engverify.py / pecompare.py;
nothing here promotes a function.

Usage:
  python scripts/deltaclass.py A B [--show]
    A, B: pe:IMAGE:RVA[:SIZE]      function in a PE image (SIZE from analysis/engine_functions.json
                                   for Blood II images, else from x86disc discovery)
          obj:FILE.obj:SUBSTR      function (COMDAT/symbol) in a COFF object
  A is the target (normally the Blood II 2.1 function), B the candidate.

Library: insns_pe(), insns_obj(), obj_functions(), classify(a, b, asserted) -> dict.

Each instruction is normalized at several levels:
  L0      mnemonic + operands; absolute addresses -> A, call -> callee key (or F), branch -> J
  L1      L0 with registers abstracted (R) -- insensitive to register allocation
  L2      mnemonic + operand kinds only (R/M/I/A) -- insensitive to constants/offsets
  events  the compiler-insensitive semantic skeleton: callee keys (C:name), non-stack memory
          displacements (M<disp>, i.e. structure fields), globals (G), immediates > 2 (I<v>),
          conditional branches (B). Stack slots, argument re-pushing, cdecl cleanup form, register
          choice and most scheduling do not change it.

Classes (first that applies; 'flags' lists every detected delta kind):
  STRICT_EXACT_CANDIDATE  L0 identical (still needs strict verification)
  NEAR_CODEGEN_ONLY       identical event sequence, different instructions: register allocation,
                          scheduling, instruction selection -- typical of TU context (VC5 symbol-count
                          effect), flags (/O1 vs /O2) or a neighbouring compiler build
  NEAR_LAYOUT_DELTA       event sequence identical after a consistent remapping of displacements /
                          immediates (struct offset or constant changed between versions)
  NEAR_INLINE_OUTLINE     a call on one side aligns with an inline event run on the other
  NEAR_LOCAL_DELTA        >= 70 % of the shorter event sequence aligned in <= 4 edit blocks
                          (an added/removed guard, statement or helper call)
  STRUCTURALLY_RELATED    event or L2 ratio >= .5
  MAJOR_SOURCE_DELTA      correspondence asserted (e.g. by name) but none of the above
  NO_USEFUL_CORRESPONDENCE

Call expansion uses only same-image EXACT_MATCH / FUNCTION_MATCH_STRICT callees (atlas aliases
label their events), at most 256 bytes per callee, depth 2, and 2,048 events per sequence. Calls also
present on the other side and bodies contributing fewer than three events stay outlined; unilateral
and bilateral expansions are compared. Original
metrics and show() diffs remain unexpanded; expansion.alignment contains the expanded metrics.
The existing alignment, duplication, loop-rotation and callee-name checks are reused unchanged.
New inline claims additionally require improved event ratio, zero aligned named-callee mismatches,
70% coverage of BOTH event sequences, and >=8 events in the shorter sequence unless codegen-only.
These conservative guards reject helper containment and ambiguous tiny local edits.

Calibration (2026-10-07, original 1,054 strict /O1-/O2 pairs, 108,912 target bytes): positive
near/exact 81,456 B (74.8%) -> 85,674 B (78.7%); nearest-size negative control unchanged at
3,454 B (3.2%). An ungated expansion trial added 84 negative bytes; unilateral expansion with only
the small-event guard added 72, so neither was retained. Caps 256/512/1,024 gave the same results;
128 lost 876 positive bytes, so 256 was retained. The four subsequently added pairs give
1,058 pairs / 109,653 B: positive 82,197 B (75.0%) -> 86,415 B (78.8%), negative 3,454 B (3.1%)
unchanged. No original classification threshold was relaxed; this remains exploratory evidence.
"""
import argparse, collections, difflib, hashlib, json, os, re, struct, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
HEX = re.compile(r'0x[0-9a-f]+')
REG = re.compile(r'\b(e?[abcd]x|[abcd][lh]|e?[sd]i|e?[sb]p|st\(\d\)|st|mm\d)\b')
COND_BR = re.compile(r'^j(?!mp)')
INTRINSICS = {'strlen', 'strcpy', 'strcat', 'strcmp', 'memcpy', 'memset', 'memcmp', '_strset', 'strset'}
MEM = re.compile(r'\[([^\]]*)\]')
STACK = re.compile(r'\b(esp|ebp)\b')
DISP_TAIL = re.compile(r'([+-]) (0x[0-9a-f]+|\d+)$')


# ---------------------------------------------------------------------------------------------
# name keys (comparable across MSVC-mangled, gcc2-demangled and our own names)

def name_key(n):
    """'?Foo@CBar@@QAEHH@Z' / 'CBar::Foo(int)' / 'int CBar::Foo(int)' / '_foo' -> 'cbar::foo'."""
    if not n:
        return None
    n = n.strip()
    if '!' in n and not n.startswith('?'):
        n = n.split('!', 1)[1]                # 'unit.obj!?sym' (engverify qualified names)
    if n.startswith('?'):
        m = re.match(r'\?(\?[0-9_A-Z]|)([^@]*)@((?:[^@]+@)*)@', n)
        if m:
            op, ident, scope = m.groups()
            parts = [p for p in scope.split('@') if p]
            cls = parts[0] if parts else ''
            if op == '?0':
                ident = cls
            elif op == '?1':
                ident = '~' + cls
            elif op:
                ident = 'operator' + op
            return '::'.join([*reversed(parts), ident]).lower() if parts else ident.lower()
        return n.lower()
    n = n.split('(')[0].strip()
    n = n.split(' ')[-1]
    n = re.sub(r'@\d+$', '', n)
    return n.lstrip('_').lower() or None


def short_key(k):
    return k.split('::')[-1] if k else k


# ---------------------------------------------------------------------------------------------
# instruction extraction

class Insn:
    __slots__ = ('off', 'size', 'mn', 'l0', 'l1', 'l2', 'callee', 'branch', 'text', 'events',
                 'image', 'function_rva', 'call_rva')


def _mk(insn, off, addr_like, callee):
    m = insn.mnemonic
    ops = insn.op_str
    i = Insn()
    i.image, i.function_rva, i.call_rva = None, None, None
    i.off, i.size, i.mn, i.text = off, insn.size, m, '%s %s' % (m, ops)
    i.callee = callee if m == 'call' else None
    i.branch = None
    if m == 'call' and '[' not in ops:
        o = 'F'                               # callee identity is compared via aligned events
    elif m.startswith('j') and '[' not in ops:
        o = 'J'
        i.branch = 'cond' if COND_BR.match(m) else 'jmp'
    else:
        o = HEX.sub(lambda h: 'A' if addr_like(h, insn) else h.group(), ops)
    i.l0 = m + ' ' + o
    i.l1 = m + ' ' + REG.sub('R', o)
    kinds = []
    for x in [x.strip() for x in o.split(',') if x.strip()]:
        if '[' in x:
            kinds.append('M')
        elif x in ('A', 'F', 'J') or x == callee:
            kinds.append('A')
        elif HEX.fullmatch(x) or x.lstrip('-').isdigit():
            kinds.append('I')
        else:
            kinds.append('R')
    i.l2 = m + ' ' + ','.join(kinds)
    ev = []
    if 'movs' in m or 'stos' in m or 'scas' in m or 'cmps' in m:
        i.events = ['S']                      # /Oi string intrinsic expansion
        return i
    for mem in MEM.findall(o):
        if True:
            mem = mem.strip()
            if STACK.search(mem):
                continue                      # stack slots: allocation/scheduling, not source
            if mem == 'A' or mem.startswith('A ') or re.search(r'\bA\b', mem):
                ev.append('G')
                continue
            dm = DISP_TAIL.search(mem)
            d = 0
            if dm:
                d = int(dm.group(2), 0)
                d = d if dm.group(1) == '+' else -d
            ev.append('M%d' % d)
    if m not in ('ret', 'retn') and not (m in ('add', 'sub') and o.startswith('esp')):
        for x in [x.strip() for x in o.split(',')]:
            if HEX.fullmatch(x) or x.lstrip('-').isdigit():
                v = int(x, 16) if x.startswith('0x') else int(x)
                if abs(v) > 2:
                    ev.append('I%d' % v)
            elif x == 'A':
                ev.append('G')
    if m == 'call':
        ev.append('S' if callee in INTRINSICS else 'C:' + (callee or '?'))
    elif i.branch == 'cond':
        ev.append('B')
    i.events = ev
    return i


_PE = {}


def _pe(path):
    if path not in _PE:
        import x86disc
        _PE[path] = x86disc.PEImg(path)
    return _PE[path]


_INV = None


def pe_size(path, rva):
    """Function size: Blood II inventory if the image is ours, else x86disc discovery."""
    global _INV
    ap = os.path.abspath(path).lower()
    inv = os.path.join(ROOT, 'analysis', 'engine_functions.json')
    if _INV is None and os.path.exists(inv):
        _INV = {(os.path.abspath(os.path.join(ROOT, 'assets', 'b2.1', f['module'])).lower(), int(f['rva'], 16)): f['size']
                for f in json.load(open(inv))['functions']}
    if _INV and (ap, rva) in _INV:
        return _INV[(ap, rva)]
    import x86disc
    funcs = x86disc.discover(_pe(path))[0]
    if rva in funcs:
        return funcs[rva].end - rva
    raise SystemExit('no size for %s 0x%x' % (path, rva))


def _stack_addr_fix(out):
    """Intel C/C++ forms stack addresses as `mov r,N` + `add r,esp`: N is a stack slot, not a constant."""
    for x, y in zip(out, out[1:]):
        if x.mn == 'mov' and y.mn == 'add' and y.text.split(None, 1)[-1].replace(' ', '').endswith(',esp'):
            reg = x.text.split(None, 1)[-1].split(',')[0].strip()
            if y.text.split(None, 1)[-1].split(',')[0].strip() == reg:
                x.events = [e for e in x.events if not e.startswith('I')]
    return out


def insns_pe(path, rva, size, names=None):
    """names: {rva: name} for call-target keys (e.g. atlas names of a Blood II image)."""
    img = _pe(path)
    base, top = img.base, img.base + img.size
    code = bytes(img.mem[rva:rva + size])
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    out = []
    for insn in md.disasm(code, base + rva):
        off = insn.address - base - rva

        def addr_like(h, insn=insn):
            v = int(h.group(), 16)
            if not (base <= v < top):
                return False
            if img.has_relocs:
                a0 = insn.address - base
                return any(r in img.relocs for r in range(a0, a0 + insn.size))
            return True
        callee, target = None, None
        if insn.mnemonic == 'call':
            if '[' not in insn.op_str:
                try:
                    t = int(insn.op_str, 16) - base
                    target = t if 0 <= t < img.size else None
                    callee = (names.get(t) or None) if names else None
                except ValueError:
                    pass
            else:
                mm = re.search(r'\[(0x[0-9a-f]+)\]', insn.op_str)
                if mm and int(mm.group(1), 16) - base in img.iat:
                    callee = name_key(img.iat[int(mm.group(1), 16) - base].split('!')[-1])
        item = _mk(insn, off, addr_like, callee)
        item.image, item.function_rva, item.call_rva = os.path.abspath(path), rva, target
        out.append(item)
    return _stack_addr_fix(out)


def insns_obj(o, secidx, start, end):
    """Instructions of [start,end) in COFF section secidx; relocated operands -> A / callee key."""
    data = o.section_data(secidx)
    byidx = {s['index']: s for s in o.symbols}
    rel = {va: (byidx[si]['name'] if si in byidx else '#%d' % si, typ) for va, si, typ in o.relocs(secidx)}
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    out = []
    for insn in md.disasm(bytes(data[start:end]), start):
        r = [rel[k] for k in range(insn.address, insn.address + insn.size) if k in rel]
        relvals = set()
        for k in range(insn.address, insn.address + insn.size):
            if k in rel and k + 4 <= len(data):
                relvals.add(struct.unpack_from('<I', data, k)[0])
        callee = None
        if insn.mnemonic == 'call' and r:
            nm = r[0][0]
            callee = name_key(nm[6:]) if nm.startswith('__imp_') else name_key(nm)

        def addr_like(h, r=r, relvals=relvals):
            return bool(r) and int(h.group(), 16) in relvals
        out.append(_mk(insn, insn.address - start, addr_like, callee))
    return _stack_addr_fix(out)


def obj_functions(o):
    """[(name, secidx, start, end)] of all functions in a COFF object."""
    from objmatch import patterns
    res = []
    for i, sname, funcs, data, mask in patterns(o):
        for fname, s0, e0 in funcs:
            res.append((fname, i, s0, e0))
    return res


def obj_function(path, substr):
    import coff
    o = coff.CoffObj(open(path, 'rb').read())
    hits = [h for h in obj_functions(o) if substr in h[0]]
    if not hits:
        raise SystemExit('no function matching %r in %s' % (substr, path))
    hits.sort(key=lambda h: (h[0] != substr, len(h[0])))
    fname, i, s0, e0 = hits[0]
    return fname, insns_obj(o, i, s0, e0)


# ---------------------------------------------------------------------------------------------
# classification

def _strip_tail(ins):
    """Drop trailing int3/nop padding so a size estimate including padding does not count as a delta."""
    while ins and ins[-1].mn in ('int3', 'nop'):
        ins = ins[:-1]
    return ins


def _collapse(ev):
    out = []
    for e in ev:
        if e == 'S' and out and out[-1] == 'S':
            continue
        out.append(e)
    return out


def _soft(events):
    """Memory-only edit (no call/branch/constant): typical of CSE / re-load differences."""
    return all(e[0] in 'MG' for e in events)


def _ekind(e):
    return e[0] if e[0] in 'MI' else e


def _classify(a, b, asserted=False, events=None):
    """Characterize the delta between target a and candidate b (lists of Insn)."""
    a, b = _strip_tail(a), _strip_tail(b)
    A0, B0 = [i.l0 for i in a], [i.l0 for i in b]
    A1, B1 = [i.l1 for i in a], [i.l1 for i in b]
    A2, B2 = [i.l2 for i in a], [i.l2 for i in b]
    ea_full, eb_full = events if events is not None else (
        _collapse([e for i in a for e in i.events]),
        _collapse([e for i in b for e in i.events]))
    # callees align as kind 'C' (name knowledge is often one-sided); names are checked separately
    ea = ['C' if e.startswith('C:') else e for e in ea_full]
    eb = ['C' if e.startswith('C:') else e for e in eb_full]
    r = {'n_target': len(a), 'n_candidate': len(b),
         'bytes_target': sum(i.size for i in a), 'bytes_candidate': sum(i.size for i in b),
         'events_target': len(ea), 'events_candidate': len(eb)}
    sm1 = difflib.SequenceMatcher(None, A1, B1, autojunk=False)
    sm2 = difflib.SequenceMatcher(None, A2, B2, autojunk=False)
    sme = difflib.SequenceMatcher(None, ea, eb, autojunk=False)
    smk = difflib.SequenceMatcher(None, [_ekind(e) for e in ea], [_ekind(e) for e in eb], autojunk=False)
    r['ratio_l1'] = round(sm1.ratio(), 3)
    r['ratio_l2'] = round(sm2.ratio(), 3)
    r['ratio_events'] = round(sme.ratio(), 3) if (ea or eb) else 1.0
    me = sum(bl.size for bl in sme.get_matching_blocks())
    if ea and eb:
        r['aligned_events_of_shorter'] = round(me / min(len(ea), len(eb)), 3)
    else:
        r['aligned_events_of_shorter'] = 1.0 if not ea and not eb else 0.0
    eblocks = [op for op in sme.get_opcodes() if op[0] != 'equal']
    r['event_edit_blocks'] = len(eblocks)
    r['event_edit_size'] = sum(max(i2 - i1, j2 - j1) for _, i1, i2, j1, j2 in eblocks)
    # explained edits: pure duplication (loop rotation / tail duplication: inserted events all occur on
    # the other side) or local reordering (same multiset)
    sa_, sb_ = set(ea), set(eb)
    unexpl = []
    for tag, i1, i2, j1, j2 in eblocks:
        xa, xb = ea[i1:i2], eb[j1:j2]
        if tag == 'insert' and set(xb) <= sa_:
            continue
        if tag == 'delete' and set(xa) <= sb_:
            continue
        if tag == 'replace' and collections.Counter(xa) == collections.Counter(xb):
            continue
        unexpl.append((tag, i1, i2, j1, j2))
    soft = [u for u in unexpl if _soft(ea[u[1]:u[2]] + eb[u[3]:u[4]])]
    unexpl = [u for u in unexpl if u not in soft]
    r['unexplained_edit_blocks'] = len(unexpl)
    r['unexplained_edit_size'] = sum(max(i2 - i1, j2 - j1) for _, i1, i2, j1, j2 in unexpl)
    r['soft_edit_size'] = sum(max(i2 - i1, j2 - j1) for _, i1, i2, j1, j2 in soft)
    # callee names on aligned call positions (both sides named)
    pa = [k for k, e in enumerate(ea) if e == 'C']
    ia = {k: n for n, k in enumerate(pa)}
    pb = [k for k, e in enumerate(eb) if e == 'C']
    ib = {k: n for n, k in enumerate(pb)}
    na = [e[2:] for e in ea_full if e.startswith('C:')]
    nb = [e[2:] for e in eb_full if e.startswith('C:')]
    agree = mism = 0
    for bl in sme.get_matching_blocks():
        for k in range(bl.size):
            if ea[bl.a + k] == 'C':
                x, y = na[ia[bl.a + k]], nb[ib[bl.b + k]]
                if x != '?' and y != '?':
                    if same_callee(x, y):
                        agree += 1
                    else:
                        mism += 1
    r['aligned_callees'] = {'agree': agree, 'mismatch': mism}
    ca = [i.callee for i in a if i.mn == 'call']
    cb = [i.callee for i in b if i.mn == 'call']
    ka, kb = collections.Counter(k for k in ca if k), collections.Counter(k for k in cb if k)
    r['calls'] = {'target': len(ca), 'candidate': len(cb), 'target_named': sum(ka.values()),
                  'agree': sum((ka & kb).values()),
                  'agree_short': sum((collections.Counter(map(short_key, ka.elements())) &
                                      collections.Counter(map(short_key, kb.elements()))).values())}
    r['cfg'] = {'cond_target': sum(i.branch == 'cond' for i in a), 'cond_candidate': sum(i.branch == 'cond' for i in b)}
    flags = []
    # layout/constant delta: kind-aligned events whose values differ, mapped consistently
    dmap, conflict = {}, 0
    for tag, i1, i2, j1, j2 in smk.get_opcodes():
        if tag == 'equal' or (tag == 'replace' and i2 - i1 == j2 - j1):
            for k in range(i2 - i1):
                x, y = ea[i1 + k], eb[j1 + k]
                if x != y and x[0] == y[0] and x[0] in 'MI':
                    u, v = int(x[1:]), int(y[1:])
                    if dmap.get((x[0], u), v) != v:
                        conflict += 1
                    dmap[(x[0], u)] = v
    layout_only = False
    if dmap:
        flags.append('layout_or_constant_delta(%d)' % len(dmap))
        r['offset_map'] = {('%s%#x' % k if k[1] >= 0 else '%s%d' % k): ('%#x' % v if v >= 0 else str(v))
                           for k, v in sorted(dmap.items())[:16]}
        r['offset_map_conflicts'] = conflict
        mapped = [('%s%d' % (e[0], dmap[(e[0], int(e[1:]))]) if e[0] in 'MI' and (e[0], int(e[1:])) in dmap else e)
                  for e in ea]
        layout_only = (mapped == eb and conflict == 0)
    # inline/outline: an event edit block where one side has a call the other lacks and >= 3 other events
    io = []
    for tag, i1, i2, j1, j2 in sme.get_opcodes():
        if tag == 'equal':
            continue
        xa, xb = ea[i1:i2], eb[j1:j2]
        cxa = [e for e in xa if e.startswith('C:')]
        cxb = [e for e in xb if e.startswith('C:')]
        if len(cxa) != len(cxb) and ((cxb and len(xa) - len(cxa) >= 3) or (cxa and len(xb) - len(cxb) >= 3)):
            io.append({'target_events': xa[:12], 'candidate_events': xb[:12]})
    if A1 == B1 and A0 != B0:
        flags.append('regalloc')
    elif collections.Counter(A1) == collections.Counter(B1) and A1 != B1:
        flags.append('scheduling')
    if A0 != B0 and ea == eb:
        flags.append('codegen')
    if any(t[0] in ('insert', 'delete') for t in eblocks) and len(unexpl) < len(eblocks):
        flags.append('duplication')
    if io:
        flags.append('inline_outline(%d)' % len(io))
        r['inline_outline'] = io[:3]
    if r['calls']['target_named'] and r['calls']['agree'] < r['calls']['target_named']:
        flags.append('callee_mismatch(%d)' % (r['calls']['target_named'] - r['calls']['agree']))
    r['flags'] = flags
    small = len(ea) + len(eb) < 6
    shorter = max(min(len(ea), len(eb)), 1)
    ue = r['unexplained_edit_size']
    if A0 == B0 and mism == 0:
        c = 'STRICT_EXACT_CANDIDATE'
    elif ue == 0 and r['soft_edit_size'] <= max(2, 0.15 * shorter) and (not small or r['ratio_l2'] >= 0.6):
        c = 'NEAR_CODEGEN_ONLY'
    elif layout_only and r['ratio_l2'] >= 0.6:
        c = 'NEAR_LAYOUT_DELTA'
    elif io and r['aligned_events_of_shorter'] >= 0.6:
        c = 'NEAR_INLINE_OUTLINE'
    elif (r['aligned_events_of_shorter'] >= 0.7 and not small and
          ue <= max(4, 0.2 * shorter) and len(unexpl) <= max(4, shorter // 20)):
        c = 'NEAR_LOCAL_DELTA'
    elif (r['aligned_events_of_shorter'] >= 0.9 and shorter >= 8 and
          all(t[0] in ('insert', 'delete') or min(t[2] - t[1], t[4] - t[3]) <= 2 for t in unexpl) and
          len(unexpl) <= max(4, shorter // 10)):
        c = 'NEAR_LOCAL_DELTA'                # containment: one side = the other + added blocks
        flags.append('containment')
    elif r['ratio_events'] >= 0.5 or r['ratio_l2'] >= 0.5:
        c = 'STRUCTURALLY_RELATED'
    elif asserted:
        c = 'MAJOR_SOURCE_DELTA'
    else:
        c = 'NO_USEFUL_CORRESPONDENCE'
    # callee-name disagreement (both sides named) costs at most one level: names on one side may be
    # weak (sibling/atlas guesses), and the event alignment already constrains the call positions
    if mism > agree // 4:
        if c in ('STRICT_EXACT_CANDIDATE', 'NEAR_CODEGEN_ONLY', 'NEAR_LAYOUT_DELTA'):
            c = 'NEAR_LOCAL_DELTA'
        elif c in ('NEAR_LOCAL_DELTA', 'NEAR_INLINE_OUTLINE') and mism > max(1, agree // 2):
            c = 'STRUCTURALLY_RELATED'
    r['class'] = c
    r['_blocks'] = [op for op in sm1.get_opcodes() if op[0] != 'equal']
    r['_eblocks'] = eblocks
    r['_ev'] = (ea_full, eb_full)
    r['_unexpl'] = unexpl
    r['_event_matches'] = sme.get_matching_blocks()
    return r


NEAR_CLASSES = ('STRICT_EXACT_CANDIDATE', 'NEAR_CODEGEN_ONLY', 'NEAR_LAYOUT_DELTA', 'NEAR_INLINE_OUTLINE', 'NEAR_LOCAL_DELTA')


INLINE_MAX_BYTES = 256
INLINE_MAX_DEPTH = 2
INLINE_MAX_EVENTS = 2048
_INLINE_FUNCTIONS = None
_INLINE_BODIES = {}
_STATUS = None
_STATUS_SHA256 = None


def _strict_status():
    """One read per process: bindings, sizes, names and calibration share the same snapshot."""
    global _STATUS, _STATUS_SHA256
    if _STATUS is None:
        p = os.path.join(ROOT, 'analysis', 'engine_recon_status.json')
        if os.path.isfile(p):
            with open(p, 'rb') as f:
                data = f.read()
            _STATUS = json.loads(data.decode('utf-8'))
            _STATUS_SHA256 = hashlib.sha256(data).hexdigest()
        else:
            _STATUS = {}
    return _STATUS


def _inline_functions():
    """Only proven addresses and sizes may supply inline bodies; atlas aliases label events."""
    global _INLINE_FUNCTIONS
    if _INLINE_FUNCTIONS is None:
        _INLINE_FUNCTIONS = {}
        for module, data in _strict_status().items():
            rows = {}
            for row in data.get('results', []):
                if row.get('status') in ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT') and row.get('rva'):
                    rva, size = int(row['rva'], 16), row['size']
                    if 0 < size <= INLINE_MAX_BYTES:
                        # Duplicate strict occurrences must agree on the function extent.
                        rows[rva] = size if rows.get(rva, size) == size else None
            image = os.path.normcase(os.path.abspath(os.path.join(ROOT, 'assets', 'b2.1', module)))
            _INLINE_FUNCTIONS[image] = rows
    return _INLINE_FUNCTIONS


def _inline_body(i):
    image, rva = getattr(i, 'image', None), getattr(i, 'call_rva', None)
    if image is None or rva is None or not i.callee or i.callee in INTRINSICS:
        return None
    key = (os.path.normcase(image), rva)
    size = _inline_functions().get(key[0], {}).get(rva)
    if size is None:
        return None
    if key not in _INLINE_BODIES:
        body = insns_pe(image, rva, size, atlas_names(os.path.basename(image)))
        # A bad size/disassembly cannot become inline evidence. Padding is allowed, tail jumps aren't.
        complete = sum(x.size for x in body) == size
        body = _strip_tail(body)
        _INLINE_BODIES[key] = body if complete and body and body[-1].mn in ('ret', 'retn') else None
    return _INLINE_BODIES[key]


def _expanded_events(ins, other_calls, depth=INLINE_MAX_DEPTH, active=None):
    if active is None:
        active = ((getattr(ins[0], 'image', None), getattr(ins[0], 'function_rva', None)),) if ins else ()
    events, sites = [], []
    for i in _strip_tail(ins):
        body = None
        key = (getattr(i, 'image', None), getattr(i, 'call_rva', None))
        if (depth and i.mn == 'call' and key not in active and i.callee and
                not any(same_callee(i.callee, c) for c in other_calls)):
            body = _inline_body(i)
        if body is not None:
            ev, nested = _expanded_events(body, other_calls, depth - 1, active + (key,))
            if len(ev) >= 3 and len(events) + len(ev) <= INLINE_MAX_EVENTS:
                events.extend(ev)
                sites.append({'callee': i.callee, 'rva': hex(i.call_rva), 'events': len(ev),
                              'caller_rva': hex(i.function_rva) if getattr(i, 'function_rva', None) is not None else None,
                              'call_offset': hex(i.off),
                              'depth': INLINE_MAX_DEPTH - depth + 1})
                sites.extend(nested)
                continue
        events.extend(i.events)
    if sites and len(events) > INLINE_MAX_EVENTS:
        # Including the untouched suffix must not exceed the whole-sequence budget either.
        return _collapse([e for i in _strip_tail(ins) for e in i.events]), []
    return _collapse(events), sites


def classify(a, b, asserted=False):
    """Characterize a delta, preserving raw metrics when bounded call expansion explains it."""
    r = _classify(a, b, asserted)
    if r['class'] in NEAR_CLASSES:
        return r
    ca = [i.callee for i in a if i.mn == 'call' and i.callee]
    cb = [i.callee for i in b if i.mn == 'call' and i.callee]
    ea, sa = _expanded_events(a, cb)
    eb, sb = _expanded_events(b, ca)
    if not sa and not sb:
        return r
    raw_a, raw_b = r['_ev']
    variants = [(ea, eb, sa, sb)]
    if sa and sb:
        # Expanding an allocator wrapper may expose the helper still called on the other side.
        # Keeping that other call avoids expanding away the very correspondence we just found.
        variants.extend([(ea, raw_b, sa, []), (raw_a, eb, [], sb)])
    trials = [(_classify(a, b, asserted, (xa, xb)), sites_a, sites_b)
              for xa, xb, sites_a, sites_b in variants]

    def acceptable(expanded):
        longer = max(expanded['events_target'], expanded['events_candidate'], 1)
        shorter = min(expanded['events_target'], expanded['events_candidate'])
        return (expanded['class'] in NEAR_CLASSES and
                expanded['ratio_events'] > r['ratio_events'] and
                expanded['aligned_callees']['mismatch'] == 0 and
                # A caller merely containing the other function is not inline correspondence.
                # Apply the existing 70% near floor to BOTH sequences after adding helper events.
                sum(bl.size for bl in expanded['_event_matches']) / longer >= 0.7 and
                # The existing >=8-event containment floor also guards new local inline claims.
                # Tiny helpers require the stronger codegen-only result: local edits are ambiguous.
                (shorter >= 8 or
                 expanded['class'] == 'NEAR_CODEGEN_ONLY'))

    expanded, sa, sb = max(trials, key=lambda trial: (acceptable(trial[0]), trial[0]['ratio_events']))
    r['unexpanded_class'] = r['class']
    r['expansion'] = {'target': sa, 'candidate': sb, 'alignment': public(expanded)}
    if acceptable(expanded):
        r['class'] = 'NEAR_INLINE_OUTLINE'
        r['flags'].append('call_expansion')
    return r


def public(r):
    return {k: v for k, v in r.items() if not k.startswith('_')}


def show(a, b, r, out=sys.stdout):
    a, b = _strip_tail(a), _strip_tail(b)
    ea, eb = r['_ev']
    if 'expansion' in r:
        ex = r['expansion']
        out.write('~~ call expansion %s -> %s; expanded event ratio %.3f\n' %
                  (r['unexpanded_class'], r['class'], ex['alignment']['ratio_events']))
        for side in ('target', 'candidate'):
            for site in ex[side]:
                out.write('~~ %s caller %s + %s -> %s (%s): %d events, depth %d\n' %
                          (side, site['caller_rva'], site['call_offset'], site['callee'],
                           site['rva'], site['events'], site['depth']))
    for tag, i1, i2, j1, j2 in r['_eblocks']:
        out.write('~~ events %s target%s candidate%s\n' % (tag, ea[i1:i2], eb[j1:j2]))
    for tag, i1, i2, j1, j2 in r['_blocks']:
        out.write('--- %s target[%d:%d] candidate[%d:%d]\n' % (tag, i1, i2, j1, j2))
        for x in a[i1:i2]:
            out.write('  T %4x  %s\n' % (x.off, x.text))
        for x in b[j1:j2]:
            out.write('  C %4x  %s\n' % (x.off, x.text))


_ATLAS = {}


def atlas_names(module):
    """{rva: 'key1|key2'}: every name known for an address -- strict bindings and reconstruction
    symbols first, then the atlas name (folded COMDATs legitimately carry several names)."""
    if module not in _ATLAS:
        names = collections.defaultdict(set)
        st = _strict_status().get(module, {})
        if st:
            for sym, rva in st.get('bindings', {}).items():
                if sym == '_folded':
                    for frva, syms in rva.items():
                        names[int(frva, 16)].update(name_key(x) for x in syms)
                elif isinstance(rva, str):
                    names[int(rva, 16)].add(name_key(sym))
            for x in st.get('results', []):
                if x.get('status') == 'EXACT_MATCH' and x.get('rva'):
                    names[int(x['rva'], 16)].add(name_key(x.get('qfunc') or x['func']))
        p = os.path.join(ROOT, 'analysis', 'atlas.json')
        if os.path.exists(p):
            for f in json.load(open(p))['functions']:
                if f['module'] == module and f.get('name'):
                    n = re.sub(r'^\[[^\]]*\]\s*', '', f['name'])
                    names[int(f['rva'], 16)].add(name_key(n))
        _ATLAS[module] = {k: '|'.join(sorted(x for x in v if x)) for k, v in names.items()}
    return _ATLAS[module]


def same_callee(x, y):
    sx, sy = set(x.split('|')), set(y.split('|'))
    return bool(sx & sy) or bool({short_key(k) for k in sx} & {short_key(k) for k in sy})


def _split(rest):
    parts = rest.split(':')
    if len(parts[0]) == 1:                    # drive letter
        parts = [parts[0] + ':' + parts[1]] + parts[2:]
    return parts


def load_spec(spec):
    kind, _, rest = spec.partition(':')
    parts = _split(rest)
    if kind == 'pe':
        path, rva = parts[0], int(parts[1], 16)
        size = int(parts[2], 0) if len(parts) > 2 else pe_size(path, rva)
        mod = os.path.basename(path)
        ours = os.path.abspath(os.path.dirname(path)).lower() == os.path.join(ROOT, 'assets', 'b2.1').lower()
        return '%s:%#x' % (mod, rva), insns_pe(path, rva, size, atlas_names(mod) if ours else None)
    if kind == 'obj':
        return obj_function(parts[0], parts[1])
    raise SystemExit('bad spec ' + spec)


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('a'); ap.add_argument('b'); ap.add_argument('--show', action='store_true')
    a = ap.parse_args(argv)
    na, A = load_spec(a.a)
    nb, B = load_spec(a.b)
    r = classify(A, B, asserted=True)
    print('%s  vs  %s' % (na, nb))
    print(json.dumps(public(r), indent=1))
    if a.show:
        show(A, B, r)


if __name__ == '__main__':
    main(sys.argv[1:])
