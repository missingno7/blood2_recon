"""Align the symbolised Shogo Linux engine modules (GCC 2.95.2 ELF, scripts/elfsyms.py) to the Blood II 2.1
engine modules and carry their original LithTech symbols over where the correspondence is demonstrable.

Usage:
  python scripts/sibling_symbols.py [--report]      (writes analysis/sibling_symbols.json; --report prints
                                                      the calibration disagreements)
Inputs: build/candidates/shogo_linux/bin/* (via scripts/elfsyms.py), assets/b2.1/*,
        analysis/engine_functions.json (boundaries, library/import names, held names, xmodule_structural),
        analysis/engine_errnames.json (RETURN_ERROR original names).
Output: analysis/sibling_symbols.json (generated, git-ignored); method and results: docs/sibling_symbols.md.
        Caches: build/sibling_symbols/pe_<module>.json.

Evidence class of every name produced here: SIBLING_SYMBOL -- the original LithTech symbol of the
corresponding function in a sibling build of the same engine lineage (Shogo 2.2.x engine line as ported to
Linux by Hyperion, built with GCC 2.95.2); the correspondence is ours. Not a Blood II proof (GOALS.md 4).

Only compiler-independent signals are used (GCC vs MSVC: the code is not byte-comparable):
 content   S string referenced by code, or adjacent (p-4) to the function's pointer in a data table
           (console-command tables); normalised (\\r dropped, '\\\\' -> '/', case folded)
           K integer immediate without relocation (|v| >= 16; x87 control-word masks dropped)
           F floating constant (x87 memory operand, or 'round' 32-bit immediate)
           E call of a C runtime / socket / math function (MSVC library symbols and imports vs ELF undefined
             symbols, normalised: _strncmp -> strncmp, __stricmp -> strcasecmp, __CIsqrt -> sqrt ...)
 structure C matched callee, R matched caller, P matched function whose address is taken, G global variable
           whose correspondence was learnt from matched pairs (all recomputed every round)
 position  link order (unmatched functions between consecutive matched pairs, aligned by a margin-checked
           monotone DP), position in the ordered callee lists of a matched pair, slot in a function-pointer
           table / vtable whose shift is fixed by matched entries
 params    MSVC `ret N` (thiscall/stdcall callee cleanup), `ecx` read as `this`, caller cleanup (`add esp,N` /
           `pop ecx`) vs the parameter count of the gcc2 mangled signature (inconsistent -> rejected)
 anchor    (final pass only) Blood II names already held: RETURN_ERROR original names, released first-party
           .lib symbols, exports, AppHeaders interface slots (ServerDE::X fn-pointer member <-> si_X),
           string-referenced Class::Method names
Scoring: score(L, B) = sum over shared tokens of weight / max(df_linux, df_blood) (S 4, K/F 1.5, E 1, C/R 1.5,
P/G 2). A pair is accepted only if it is the mutual best with margin (runner-up <= 1/2 of the best on both
sides), the size ratio is plausible and the parameters are consistent; position-based pairs only when the
alternative alignment without them is clearly worse. Every accepted assignment is unique.
Confidence (signal categories: content-strong = a token unique on both sides; content; structure; position;
params): high = content-strong + one more category, or >= 3 categories; medium = content-strong alone or
2 categories; low = one non-content category (call graph / order / table only).
Calibration: a blind pass without anchors and without name-like strings (strings equal to a function name on
either side, i.e. RETURN_ERROR names and Class::Method strings) is compared with the Blood II names held:
exact (after the class renames LTServerDE->ServerDE, MyServerInterface->ServerInterface,
Eng_SPhysicsLT->SPhysicsLT, SharedCommonLT->CommonLT), base (same name after dropping a module prefix such
as si_), inline (the held name is a direct caller/callee of the Linux function: the inlining boundary differs
between the compilers), differ.
"""
import argparse, collections, json, math, os, re, struct, sys

sys.path.insert(0, os.path.dirname(__file__))
import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_IMM, X86_OP_MEM, X86_OP_REG, X86_REG_ESP, X86_REG_EBP, X86_REG_INVALID, X86_REG_ECX
import elfsyms

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
CACHE = os.path.join(ROOT, 'build', 'sibling_symbols')
PAIRS = [('server.dll', 'Server.dll'), ('server.dll', 'Client.exe'), ('soft.ren', 'soft.ren'), ('soft.ren', 'd3d.ren'),
         ('de_msg.dll', 'DE_Msg.dll')]
RENAMES = [('LTServerDE', 'ServerDE'), ('MyServerInterface', 'ServerInterface'), ('Eng_SPhysicsLT', 'SPhysicsLT'),
           ('SharedCommonLT', 'CommonLT'), ('LTClientDE', 'ClientDE'), ('Eng_CPhysicsLT', 'CPhysicsLT'),
           ('ClientCommonLT', 'CommonLT')]
WT = {'S': 4.0, 'K': 1.5, 'F': 1.5, 'E': 1.0, 'C': 1.5, 'R': 1.5, 'P': 2.0, 'G': 2.0}
CONTENT = 'SKFE'
FPU_MEM = elfsyms.FPU_MEM
DROP_CONST = {0xc00, 0x400, 0x800, 0x300, 0xc3f, 0x37f, 0x27f}   # x87 control/status-word masks (compiler helpers)
COMPILER_HELPERS = {'ftol', 'chkstk', 'alloca_probe', 'allmul', 'alldiv', 'aulldiv', 'allrem', 'aullrem', 'allshl', 'allshr',
                    'aullshr', 'divdi3', 'moddi3', 'udivdi3', 'umoddi3', 'fixdfdi', 'eh_rtime_match', 'throw', 'rethrow',
                    'cxxframehandler', 'cxxthrowexception', 'register_frame_info', 'deregister_frame_info', 'pure_virtual',
                    'rtti_si', 'rtti_user', 'get_eh_context', 'sjthrow', 'start_cp_handler', 'eh_alloc', 'eh_free'}
EXT_ALIAS = {'stricmp': 'strcasecmp', 'strcmpi': 'strcasecmp', 'strnicmp': 'strncasecmp', 'builtin_new': 'new',
             'builtin_vec_new': 'new', 'builtin_delete': 'delete', 'builtin_vec_delete': 'delete', '??2@yapaxi@z': 'new',
             '??3@yaxpax@z': 'delete', 'nh_malloc': 'malloc', 'closesocket': 'close', 'ioctlsocket': 'ioctl', 'xstat': 'stat'}
LINUX_RUNTIME = {'frame_dummy', 'fini_dummy', 'init_dummy', '__do_global_dtors_aux', '__do_global_ctors_aux', '_init', '_fini',
                 'DllEntryPoint', 'call_gmon_start', '__static_initialization_and_destruction_0'}
LIBSTDCXX_CLASSES = {'type_info', 'exception', 'bad_exception', 'bad_alloc', 'bad_cast', 'bad_typeid', '__class_type_info',
                     '__si_type_info', '__user_type_info', '__pointer_type_info', '__attr_type_info', '__builtin_type_info',
                     '__func_type_info', '__ptmf_type_info', '__ptmd_type_info', '__array_type_info'}


# ----------------------------------------------------------------------------- normalisation / tokens
def norm_str(s):
    return s.replace('\r', '').replace('\\', '/').lower().strip()


def norm_ext(name):
    if not name:
        return None
    n = name.split('@@')[0]
    if '!' in n:
        n = n.split('!', 1)[1]
    if n.startswith('#'):
        return None
    if n.startswith('?'):
        return EXT_ALIAS.get(n.lower())
    n = n.split('@')[0].lstrip('_').lower()
    if n.startswith('ci') and n[2:] in ('sqrt', 'sin', 'cos', 'tan', 'atan', 'atan2', 'acos', 'asin', 'pow', 'exp', 'log', 'fmod', 'log10'):
        n = n[2:]
    n = EXT_ALIAS.get(n, n)
    if n in COMPILER_HELPERS or not n:
        return None
    return n


def content_tokens(f, drop_strings=frozenset()):
    T = collections.Counter()
    for s in list(f['strings']) + list(f.get('tabstrings', [])):
        ns = norm_str(s)
        if len(ns) >= 2 and ns not in drop_strings:
            T['S:' + ns] += 1
    for e in f['ext_calls']:
        n = norm_ext(e)
        if n:
            T['E:' + n] += 1
    for v in f['floats']:
        if v not in ('0', '1', '-1'):
            T['F:' + v] += 1
    for c in f['consts']:
        c &= 0xffffffff
        if c not in DROP_CONST:
            T['K:%x' % c] += 1
    return T


def tok_desc(t):
    return '%s %s' % ({'S': 'string', 'K': 'const', 'F': 'float', 'E': 'extcall', 'C': 'callee', 'R': 'caller',
                       'P': 'fnptr', 'G': 'global'}[t[0]], repr(t[2:])[:70] if t[0] in CONTENT else t[2:])


# ----------------------------------------------------------------------------- PE side (Blood II)
def pe_features(module, efuncs):
    """Same feature vocabulary as scripts/elfsyms.py for one Blood II module (boundaries from the inventory).
    Returns ({rva: features}, data_words [[rva, target, kind, string]])."""
    return pe_features_path(os.path.join(ROOT, 'assets', 'b2.1', module), efuncs, 'pe_%s.json' % module)


def pe_features_path(path, efuncs, cache_name):
    cp = os.path.join(CACHE, cache_name)
    if os.path.exists(cp) and os.path.getmtime(cp) > max(os.path.getmtime(__file__), os.path.getmtime(path),
                                                         os.path.getmtime(os.path.join(ROOT, 'analysis', 'engine_functions.json'))):
        d = json.load(open(cp))
        return {int(k): v for k, v in d['functions'].items()}, d['data_words']
    pe = pefile.PE(path)
    base = pe.OPTIONAL_HEADER.ImageBase
    mem = pe.get_memory_mapped_image()
    relocs = set()
    for b in getattr(pe, 'DIRECTORY_ENTRY_BASERELOC', []):
        for e in b.entries:
            if e.type == 3:
                relocs.add(e.rva)
    iat = {}
    for d in getattr(pe, 'DIRECTORY_ENTRY_IMPORT', []):
        for i in d.imports:
            iat[i.address - base] = '%s!%s' % (d.dll.decode('latin-1').lower(), i.name.decode('latin-1') if i.name else '#%d' % i.ordinal)
    secs = [(s.Name.rstrip(b'\0').decode('latin-1'), s.VirtualAddress, s.VirtualAddress + max(s.Misc_VirtualSize, s.SizeOfRawData),
             s.Characteristics) for s in pe.sections]

    def sec(rva):
        for s in secs:
            if s[1] <= rva < s[2]:
                return s
        return None

    def cstring(rva):
        s = sec(rva)
        if not s or s[3] & 0x20:
            return None
        e = mem.find(b'\0', rva, rva + 512)
        if e <= rva:
            return None
        b = mem[rva:e]
        if len(b) >= 2 and all(32 <= c < 127 or c in (9, 10, 13) for c in b):
            return b.decode('latin-1')
        return None

    def ref(rec, i, a, memsize=None):
        if a in starts:
            rec['fnptrs'].append(a)
            return
        s = cstring(a)
        if s is not None and i.mnemonic in ('push', 'mov', 'lea'):
            rec['strings'].append(s)
            return
        rec['data_refs'].append(a)
        st = sec(a)
        if st and st[3] & 0x80000000:
            rec['globals'].append(a)
        if any(i.mnemonic.startswith(p) for p in FPU_MEM):
            size = memsize
            if size is None:
                for op in i.operands:
                    if op.type == X86_OP_MEM:
                        size = op.size
            if size in (4, 8) and st and not st[3] & 0x20 and a + size <= len(mem):
                v = struct.unpack('<f' if size == 4 else '<d', mem[a:a + size])[0]
                fv = elfsyms.fround(v)
                if fv:
                    rec['floats'].append(fv)

    starts = {int(f['rva'], 16): f for f in efuncs}
    size_img = pe.OPTIONAL_HEADER.SizeOfImage

    def in_img(va):
        return base + 0x1000 <= va < base + size_img
    has_relocs = bool(relocs)
    if not relocs:                         # data words of a non-relocatable image: aligned in-image dwords
        for sname, s0, s1, ch in secs:
            if ch & 0x20:
                continue
            for p in range(s0, min(s1, len(mem)) - 3, 4):
                v = struct.unpack_from('<I', mem, p)[0]
                if in_img(v) and (v - base in starts or cstring(v - base) is not None):
                    relocs.add(p)
    extname = {}
    for r, f in starts.items():
        for n in f['names']:
            if n['source'] == 'import_thunk' or (f['state'] == 'THIRD_PARTY_EXTERNAL' and n['source'] == 'library_symbol'):
                extname[r] = n['name']
                break
        else:
            if f['state'] == 'THIRD_PARTY_EXTERNAL':
                extname[r] = None
    md = Cs(CS_ARCH_X86, CS_MODE_32); md.detail = True
    out = {}
    caller_argc = collections.defaultdict(list)
    for r, f in sorted(starts.items()):
        size = f['size']
        code = mem[r:r + size]
        rec = collections.defaultdict(list)
        rets = set()
        ecx_state = None
        insns = list(md.disasm(code, r))
        for k, i in enumerate(insns):
            m = i.mnemonic
            if ecx_state is None:
                try:
                    rd, wr = i.regs_access()
                except Exception:
                    rd, wr = (), ()
                if m == 'call':
                    ecx_state = 'clobber'
                elif X86_REG_ECX in rd and not (m == 'xor' and i.op_str == 'ecx, ecx'):
                    ecx_state = 'read'
                elif X86_REG_ECX in wr:
                    ecx_state = 'write'
            if m == 'ret' and i.operands:
                rets.add(i.operands[0].imm)
            if m in ('call', 'jmp'):
                op = i.operands[0] if i.operands else None
                if op is not None and op.type == X86_OP_IMM:
                    tgt = op.imm & 0xffffffff
                    if m == 'jmp' and r <= tgt < r + size:
                        continue
                elif op is not None and op.type == X86_OP_MEM and op.mem.base == X86_REG_INVALID and op.mem.index == X86_REG_INVALID:
                    a = (op.mem.disp & 0xffffffff) - base
                    if a in iat:
                        rec['ext_calls'].append(iat[a])
                    continue
                else:
                    continue
                if tgt in extname:
                    if extname[tgt]:
                        rec['ext_calls'].append(extname[tgt])
                elif tgt in starts:
                    rec['calls'].append(tgt)
                    if m == 'call':
                        n = None
                        if k + 1 < len(insns):
                            nx = insns[k + 1]
                            if nx.mnemonic == 'add' and nx.operands and nx.operands[0].type == X86_OP_REG and nx.operands[0].reg == X86_REG_ESP \
                                    and nx.operands[1].type == X86_OP_IMM:
                                n = nx.operands[1].imm // 4
                            elif nx.mnemonic == 'pop' and nx.op_str == 'ecx':
                                n = 1
                                if k + 2 < len(insns) and insns[k + 2].mnemonic == 'pop' and insns[k + 2].op_str == 'ecx':
                                    n = 2
                        caller_argc[tgt].append(n)
                continue
            if m.startswith('j'):
                continue
            if has_relocs:
                imm_rel = bool(i.imm_offset) and i.imm_size == 4 and (i.address + i.imm_offset) in relocs
                disp_rel = bool(i.disp_offset) and i.disp_size == 4 and (i.address + i.disp_offset) in relocs
            else:                          # image without relocations (Client.exe): in-image values are addresses
                imm_rel = bool(i.imm_offset) and i.imm_size == 4 and any(
                    o.type == X86_OP_IMM and in_img(o.imm & 0xffffffff) for o in i.operands)
                disp_rel = bool(i.disp_offset) and i.disp_size == 4 and any(
                    o.type == X86_OP_MEM and in_img(o.mem.disp & 0xffffffff) for o in i.operands)
            for op in i.operands:
                if op.type == X86_OP_IMM:
                    v = op.imm & 0xffffffff
                    if imm_rel:
                        ref(rec, i, v - base)
                        continue
                    if m in ('add', 'sub') and i.operands[0].type == X86_OP_REG and i.operands[0].reg == X86_REG_ESP:
                        continue
                    sv = v - (1 << 32) if v & 0x80000000 else v
                    if abs(sv) >= 16:
                        rec['consts'].append(v)
                    if op.size == 4 or abs(sv) > 0xffff:
                        fv = elfsyms.round_float_imm(v)
                        if fv:
                            rec['floats'].append(fv)
                elif op.type == X86_OP_MEM:
                    mm = op.mem
                    if disp_rel:
                        a = (mm.disp & 0xffffffff) - base
                        if a in iat:
                            rec['data_syms'].append(iat[a])
                            continue
                        ref(rec, i, a, memsize=op.size if m != 'lea' else 0)
                    elif mm.base not in (X86_REG_ESP, X86_REG_EBP, X86_REG_INVALID) and mm.disp:
                        rec['disps'].append(mm.disp)
        d = {k2: rec.get(k2, []) for k2 in ('strings', 'floats', 'consts', 'disps', 'ext_calls', 'calls', 'fnptrs', 'data_refs',
                                            'globals', 'data_syms')}
        d['ret_imm'] = sorted(rets)
        d['ecx_this'] = ecx_state == 'read'
        d['size'] = size
        out[r] = d
    for r, d in out.items():
        d['caller_argc'] = [x for x in caller_argc.get(r, []) if x is not None]
    words = []
    for p in sorted(relocs):
        s = sec(p)
        if not s or s[3] & 0x20:
            continue
        v = struct.unpack_from('<I', mem, p)[0] - base
        kind = 'F' if v in starts else ('S' if cstring(v) is not None else 'D')
        words.append([p, v, kind, cstring(v) if kind == 'S' else None])
    os.makedirs(CACHE, exist_ok=True)
    json.dump({'functions': {str(k): v for k, v in out.items()}, 'data_words': words}, open(cp, 'w'))
    return out, words


# ----------------------------------------------------------------------------- held Blood II names
def msvc_name(n):
    """Minimal MSVC decorated-name reader: ?name@Class@@... -> Class::name; ??0X@@ -> X::X; ??1X@@ -> X::~X."""
    if not n.startswith('?'):
        return n.lstrip('_')
    m = re.match(r'\?\?([01])(\w+)@@', n)
    if m:
        return '%s::%s%s' % (m.group(2), '~' if m.group(1) == '1' else '', m.group(2))
    m = re.match(r'\?(\w+)@(\w+)@@', n)
    if m:
        return '%s::%s' % (m.group(2), m.group(1))
    m = re.match(r'\?(\w+)@@', n)
    return m.group(1) if m else n


def known_names(module, efuncs):
    """Blood II names held already: {rva: [(name, source, confidence)]}."""
    out = collections.defaultdict(list)
    err = json.load(open(os.path.join(ROOT, 'analysis', 'engine_errnames.json'))).get(module) or {}
    single = [(rva, next(iter(c))) for rva, c in (err.get('functions') or {}).items() if len(c) == 1]
    reps = collections.Counter(n for _, n in single)
    for rva, n in single:
        if reps[n] == 1:          # a name printed by several functions is an inlined helper / copy-paste, not an identity
            out[int(rva, 16)].append((n, 'return_error_fnname', 'high'))
    for f in efuncs:
        r = int(f['rva'], 16)
        if f['state'] == 'THIRD_PARTY_EXTERNAL':
            continue
        for n in f['names']:
            src = n['source']
            if src == 'first_party_library':
                out[r].append((msvc_name(n['name']), src, 'high'))
            elif src in ('export', 'string_ref', 'appheaders_vtable_slot', 'appheaders_fnptr_member') and n.get('confidence') in ('high', 'medium'):
                out[r].append((n['name'], src, n['confidence']))
    # error-text names (RETURN_ERROR / Class::Method strings) carried by several functions are inlined helpers
    # (CPacket::WriteType inside every packet writer) or copy-paste: not identities
    cnt = collections.Counter(n for lst in out.values() for n in {x for x, s, _ in lst if s in ('return_error_fnname', 'string_ref')})
    for r in list(out):
        out[r] = [x for x in out[r] if not (x[1] in ('return_error_fnname', 'string_ref') and cnt[x[0]] > 1)]
        if not out[r]:
            del out[r]
    return out


def rename(q):
    for a, b in RENAMES:
        q = re.sub(r'\b%s\b' % a, b, q)
    return q


def strip_targs(q):
    while '<' in q:
        q2 = re.sub(r'<[^<>]*>', '', q)
        if q2 == q:
            break
        q = q2
    return q


def base_of(q):
    return re.sub(r'^[a-z]{1,5}_', '', strip_targs(q).split('::')[-1])


def agreement(lin_name, held):
    ln = strip_targs(rename(lin_name))
    hn = strip_targs(held)
    if ln == hn:
        return 'exact'
    if base_of(ln) == base_of(hn) or ln.split('::')[-1] == hn.split('::')[-1]:
        return 'base'
    return 'differ'


def lin_qual(lf):
    s = lf.get('sig')
    return s['name'] if s else lf['name']


def is_runtime(f):
    n = f['name']
    s = f.get('sig')
    if n in LINUX_RUNTIME or n.startswith('_GLOBAL_') or n.startswith('__tf') or n.startswith('__ti'):
        return True
    if not s and n.startswith('__'):
        return True
    if s and (s['kind'] in ('static_init', 'typeinfo') or (s.get('class') or '').split('<')[0] in LIBSTDCXX_CLASSES):
        return True
    if n.startswith('eh_') or n in ('__throw', '__rethrow', '__uncatch_exception', 'add_fdes', 'frame_init', 'find_fde'):
        return True
    if f.get('crt') or n.startswith('GUSI') or (s and (s.get('class') or '').startswith('GUSI')):
        return True                      # Mac: MSL C library, GUSI socket library
    return False


# ----------------------------------------------------------------------------- consistency checks
def argc_check(lf, wf):
    """(ok, definite, note) -- parameter-count consistency of a Linux signature with Blood II calling evidence."""
    sig = lf.get('sig')
    if not sig or sig['kind'] in ('dtor', 'thunk', 'static_init', 'typeinfo'):
        return True, False, ''
    n, mem, var = sig['nparams'], sig['is_member'], sig['variadic']
    pops = max(wf['ret_imm']) if wf['ret_imm'] else 0
    if var:
        return pops == 0, False, 'variadic'
    if pops:
        if pops // 4 == n:
            return True, True, 'ret %d = %d params' % (pops, n)
        return False, True, 'ret %d vs %d params' % (pops, n)
    if mem and n > 0 and wf['ecx_this']:
        return False, True, 'ecx this + ret 0 vs %d params' % n
    obs = wf.get('caller_argc') or []
    if obs:
        lo = min(obs)
        tot = n + (1 if mem else 0)
        if lo == tot or (mem and lo == n):
            return True, obs.count(lo) >= 2, 'callers clean %d' % lo
        if lo < (n if mem else tot):
            return False, True, 'callers clean %d < %d args' % (lo, tot)
        if lo > tot and len(obs) >= 2 and all(x == lo for x in obs):
            return False, True, 'callers clean %d > %d args' % (lo, tot)
    return True, False, ''


def size_ok(lsize, wsize, lo=0.2, hi=8.0):
    return wsize > 0 and lo <= lsize / float(wsize) <= hi


def gap_align(n, m, ps, margin):
    """Monotone alignment of n x m items maximising the sum of positive pair scores ps(i, j) (None = forbidden).
    Returns [(i, j, gain)] for pairs of the optimum whose exclusion costs at least `margin`."""
    S = [[ps(i, j) for j in range(m)] for i in range(n)]

    def best(excl=None):
        dp = [[0.0] * (m + 1) for _ in range(n + 1)]
        ch = [[0] * (m + 1) for _ in range(n + 1)]
        for i in range(n - 1, -1, -1):
            for j in range(m - 1, -1, -1):
                v, c = dp[i + 1][j], 1
                if dp[i][j + 1] > v:
                    v, c = dp[i][j + 1], 2
                s = S[i][j]
                if s is not None and s > 0 and (i, j) != excl and s + dp[i + 1][j + 1] > v:
                    v, c = s + dp[i + 1][j + 1], 3
                dp[i][j], ch[i][j] = v, c
        prs, i, j = [], 0, 0
        while i < n and j < m:
            c = ch[i][j]
            if c == 3:
                prs.append((i, j)); i += 1; j += 1
            elif c == 1:
                i += 1
            else:
                j += 1
        return dp[0][0], prs

    tot, prs = best()
    out = []
    for i, j in prs:
        t2, _ = best((i, j))
        if tot - t2 >= margin:
            out.append((i, j, tot - t2))
    return out


# ----------------------------------------------------------------------------- aligner
class Aligner:
    def __init__(self, L, Lwords, Lvt, Wf, Wwords, wfirst, seeds=None, drop_strings=frozenset()):
        self.L = {a: f for a, f in L.items() if not is_runtime(f)}
        self.Lall = L
        self.Wf, self.first = Wf, wfirst
        self.seeds = seeds or {}
        self.pairs, self.rev = {}, {}
        self.ev = collections.defaultdict(list)
        self.cat = collections.defaultdict(set)     # signal categories per Linux function
        self.how = {}                                # first acceptance kind
        # data-table strings (command tables: {"name", handler})
        for words, funcs in ((Lwords, self.L), (Wwords, {r: Wf[r] for r in wfirst})):
            for k, w in enumerate(words):
                if w[2] == 'F' and w[1] in funcs and k > 0 and words[k - 1][2] == 'S' and w[0] - words[k - 1][0] == 4:
                    funcs[w[1]].setdefault('tabstrings', []).append(words[k - 1][3])
        self.CL = {a: content_tokens(f, drop_strings) for a, f in self.L.items()}
        self.CW = {r: content_tokens(Wf[r], drop_strings) for r in wfirst}
        self.Lcalls = {a: [c for c in f['calls'] if c in self.L and c != a] for a, f in self.L.items()}
        self.Wcalls = {r: [c for c in Wf[r]['calls'] if c in wfirst and c != r] for r in wfirst}
        self.Lcallers, self.Wcallers = collections.defaultdict(set), collections.defaultdict(set)
        for a, cs in self.Lcalls.items():
            for c in cs:
                self.Lcallers[c].add(a)
        for r, cs in self.Wcalls.items():
            for c in cs:
                self.Wcallers[c].add(r)
        self.Lptr = {a: [p for p in f.get('fnptrs', []) if p in self.L] for a, f in self.L.items()}
        self.Wptr = {r: [p for p in Wf[r].get('fnptrs', []) if p in wfirst] for r in wfirst}
        self.gmap = {}                               # linux global -> blood global
        self.Ltables = self.tables_from_words(Lwords, set(self.L), Lvt)
        self.Wtables = self.tables_from_words(Wwords, wfirst, None)

    @staticmethod
    def tables_from_words(words, funcs, vtables):
        """Function-pointer tables: runs of consecutive (stride 4) function-pointer words; gcc2 vtables by symbol."""
        tabs = []
        wmap = {w[0]: w for w in words}
        if vtables:
            for name, a, size in vtables:
                t = {}
                for k in range(size // 4):
                    w = wmap.get(a + 4 * k)
                    if w and w[2] == 'F' and w[1] in funcs:
                        t[k] = w[1]
                if len(t) >= 2:
                    tabs.append((name, t))
        run = []
        for w in words + [[None, None, None, None]]:
            if w[2] == 'F' and w[1] in funcs and run and w[0] == run[-1][0] + 4:
                run.append(w)
                continue
            if len(run) >= 3:
                tabs.append(('table@%x' % run[0][0], {k: x[1] for k, x in enumerate(run)}))
            run = [w] if w[2] == 'F' and w[1] in funcs else []
        return tabs

    # --- structural tokens from the current pairs
    def tokens(self):
        TL, TW = {}, {}
        for a in self.L:
            T = collections.Counter(self.CL[a])
            for c in set(self.Lcalls[a]):
                if c in self.pairs:
                    T['C:%x' % c] += 1
            for c in self.Lcallers.get(a, ()):
                if c in self.pairs:
                    T['R:%x' % c] += 1
            for p in set(self.Lptr[a]):
                if p in self.pairs:
                    T['P:%x' % p] += 1
            for g in set(self.L[a].get('globals', [])):
                if g in self.gmap:
                    T['G:%x' % g] += 1
            TL[a] = T
        ginv = {v: k for k, v in self.gmap.items()}
        for r in self.first:
            T = collections.Counter(self.CW[r])
            for c in set(self.Wcalls[r]):
                if c in self.rev:
                    T['C:%x' % self.rev[c]] += 1
            for c in self.Wcallers.get(r, ()):
                if c in self.rev:
                    T['R:%x' % self.rev[c]] += 1
            for p in set(self.Wptr[r]):
                if p in self.rev:
                    T['P:%x' % self.rev[p]] += 1
            for g in set(self.Wf[r].get('globals', [])):
                if g in ginv:
                    T['G:%x' % ginv[g]] += 1
            TW[r] = T
        self.TL, self.TW = TL, TW
        self.dfL = collections.Counter(t for T in TL.values() for t in T)
        self.dfW = collections.Counter(t for T in TW.values() for t in T)

    def score(self, a, r):
        T1, T2 = self.TL[a], self.TW[r]
        return sum(WT[t[0]] / max(self.dfL[t], self.dfW[t]) for t in T1 if t in T2)

    def shared(self, a, r):
        T2 = self.TW[r]
        return [t for t in self.TL[a] if t in T2]

    def categorise(self, a, r, extra=()):
        """Signal categories of a pair given the current token state."""
        cats = set(extra)
        sh = self.shared(a, r)
        content = [t for t in sh if t[0] in CONTENT]
        uniq = [t for t in content if self.dfL[t] == 1 and self.dfW[t] == 1]
        if uniq:
            cats.add('content_strong')
        csc = sum(WT[t[0]] / max(self.dfL[t], self.dfW[t]) for t in content)
        if csc >= 2.0:
            cats.add('content')
        ssc = sum(WT[t[0]] / max(self.dfL[t], self.dfW[t]) for t in sh if t[0] not in CONTENT)
        if ssc >= 1.5:
            cats.add('structure')
        ok, definite, note = argc_check(self.L[a], self.Wf[r])
        if definite and ok:
            cats.add('params')
        return cats, sh, uniq, note

    def accept(self, a, r, how, ev, extra=()):
        self.pairs[a] = r
        self.rev[r] = a
        self.how[a] = how
        cats, sh, uniq, note = self.categorise(a, r, extra)
        self.cat[a] |= cats
        for t in sorted(sh, key=lambda t: (t[0] not in CONTENT, self.dfL[t] * self.dfW[t], t))[:6]:
            ev.append('%s%s' % (tok_desc(t), ' (unique)' if t in uniq else ' (df %d/%d)' % (self.dfL[t], self.dfW[t])))
        if note:
            ev.append('params: ' + note)
        self.ev[a].extend(ev)

    # --- passes
    def seed_pass(self):
        self.tokens()
        for a, (r, ev) in self.seeds.items():
            if a in self.L and r in self.first and a not in self.pairs and r not in self.rev:
                self.accept(a, r, 'anchor', list(ev), extra=('anchor',))

    def score_pass(self, min_score=2.0):
        self.tokens()
        inv = collections.defaultdict(list)
        for r, T in self.TW.items():
            if r in self.rev:
                continue
            for t in T:
                if self.dfW[t] <= 25:
                    inv[t].append(r)
        cand = {}
        for a, T in self.TL.items():
            if a in self.pairs:
                continue
            sc = collections.Counter()
            for t in T:
                if self.dfL[t] > 25 or t not in inv:
                    continue
                w = WT[t[0]] / max(self.dfL[t], self.dfW[t])
                for r in inv[t]:
                    sc[r] += w
            if sc:
                cand[a] = sc
        bycand = collections.defaultdict(dict)
        for a, sc in cand.items():
            for r, s in sc.items():
                bycand[r][a] = s
        added = 0
        order = sorted(((s, a, r) for a, sc in cand.items() for r, s in sc.items()), reverse=True)
        for s, a, r in order:
            if s < min_score:
                break
            if a in self.pairs or r in self.rev:
                continue
            ow = [x for rr, x in cand[a].items() if rr != r and rr not in self.rev]
            ol = [x for aa, x in bycand[r].items() if aa != a and aa not in self.pairs]
            nxt = max(ow + ol + [0])
            if nxt > 0.5 * s:
                continue
            lf, wf = self.L[a], self.Wf[r]
            if not size_ok(lf['size'], wf['size']):
                continue
            if not argc_check(lf, wf)[0]:
                continue
            self.accept(a, r, 'score', ['score %.1f (runner-up %.1f)' % (s, nxt)])
            added += 1
        return added

    def local_sim(self, a, r):
        """Similarity for position-based alignment: size closeness, shared tokens, consistent neighbours."""
        lf, wf = self.L[a], self.Wf[r]
        if not size_ok(lf['size'], wf['size'], 0.3, 6.0):
            return None
        ok, definite, _ = argc_check(lf, wf)
        if not ok:
            return None
        s = 1.0 - abs(math.log(lf['size'] / float(wf['size']) / self.med_ratio))
        s += min(self.score(a, r), 4.0)
        s += 0.5 if definite else 0
        return s

    def callee_position_pass(self):
        added = 0
        props = collections.defaultdict(set)
        for a, r in list(self.pairs.items()):
            for la, wa in ((self.Lcalls.get(a, []), self.Wcalls.get(r, [])), (self.Lptr.get(a, []), self.Wptr.get(r, []))):
                lc = list(dict.fromkeys(la))
                wc = list(dict.fromkeys(wa))
                anchors = [(-1, -1)]
                for i, c in enumerate(lc):
                    if c in self.pairs and self.pairs[c] in wc:
                        j = wc.index(self.pairs[c])
                        if j > anchors[-1][1]:
                            anchors.append((i, j))
                anchors.append((len(lc), len(wc)))
                for (i0, j0), (i1, j1) in zip(anchors, anchors[1:]):
                    xs = [c for c in lc[i0 + 1:i1] if c not in self.pairs]
                    ys = [c for c in wc[j0 + 1:j1] if c not in self.rev]
                    if not xs or not ys or len(xs) > 8 or len(ys) > 8:
                        continue
                    for i, j, gain in gap_align(len(xs), len(ys), lambda i, j: self.local_sim(xs[i], ys[j]), 1.0):
                        props[xs[i]].add((ys[j], a))
        cnt = collections.Counter(y for x, s in props.items() for y in {y for y, _ in s})
        for x, s in props.items():
            ys = {y for y, _ in s}
            if len(ys) != 1:
                continue
            y = next(iter(ys))
            if cnt[y] != 1 or x in self.pairs or y in self.rev:
                continue
            via = sorted({p for _, p in s})
            weak = ()
            if len(via) < 2:
                # one supporting caller only: without further shared evidence the pair stays 'low'
                extra = sum(WT[t[0]] / max(self.dfL[t], self.dfW[t]) for t in self.shared(x, y)
                            if not (t[0] == 'R' and int(t[2:], 16) in via))
                if extra < 1.0:
                    if STRICT_POSITION:
                        continue
                    weak = ('weak_position',)
            self.accept(x, y, 'callee_position', ['position in the ordered callee/fnptr list of %d matched function(s) (%s)%s' % (
                len(via), ', '.join(self.L[p]['name'] for p in via[:3]), ' [single caller, no other shared evidence]' if weak else '')],
                extra=('position',) + weak)
            added += 1
        return added

    def table_pass(self):
        votes = collections.defaultdict(collections.Counter)
        Lpos = collections.defaultdict(list)
        for ti, (nm, t) in enumerate(self.Ltables):
            for k, a in t.items():
                Lpos[a].append((ti, k))
        Wpos = collections.defaultdict(list)
        for ti, (nm, t) in enumerate(self.Wtables):
            for k, r in t.items():
                Wpos[r].append((ti, k))
        for a, r in self.pairs.items():
            for lt, lk in Lpos.get(a, ()):
                for wt, wk in Wpos.get(r, ()):
                    votes[(lt, wt)][wk - lk] += 1
        props = collections.defaultdict(set)
        for (lt, wt), c in votes.items():
            (d, n), = c.most_common(1)
            if n < 2 or (len(c) > 1 and c.most_common(2)[1][1] * 3 >= n):
                continue
            ltab, wtab = self.Ltables[lt][1], self.Wtables[wt][1]
            for k, x in ltab.items():
                y = wtab.get(k + d)
                if y is None or x in self.pairs or y in self.rev:
                    continue
                if not size_ok(self.L[x]['size'], self.Wf[y]['size'], 0.2, 8.0) or not argc_check(self.L[x], self.Wf[y])[0]:
                    continue
                props[x].add((y, lt, wt, n))
        cnt = collections.Counter(y for s in props.values() for y in {p[0] for p in s})
        added = 0
        for x, s in props.items():
            ys = {p[0] for p in s}
            if len(ys) != 1:
                continue
            y = next(iter(ys))
            if cnt[y] != 1:
                continue
            best = max(s, key=lambda p: p[3])
            ev = ['table slot: %s ~ Blood II table %s, shift fixed by %d matched entr%s' % (
                self.Ltables[best[1]][0], self.Wtables[best[2]][0], best[3], 'y' if best[3] == 1 else 'ies')]
            self.accept(x, y, 'table', ev, extra=('position',) + (('table2',) if best[3] >= 2 else ()))
            added += 1
        return added

    def order_pass(self):
        lorder = [a for a in sorted(self.L) if self.L[a]['bind'] != 'weak']
        worder = sorted(self.first)
        lpos = {a: i for i, a in enumerate(lorder)}
        wpos = {r: i for i, r in enumerate(worder)}
        mp = sorted((lpos[a], wpos[r], a, r) for a, r in self.pairs.items() if a in lpos and r in wpos)
        added = 0
        props = []
        for (li0, wi0, a0, r0), (li1, wi1, a1, r1) in zip(mp, mp[1:]):
            if not (wi1 > wi0):
                continue
            xs = [a for a in lorder[li0 + 1:li1] if a not in self.pairs]
            ys = [r for r in worder[wi0 + 1:wi1] if r not in self.rev]
            if any(r in self.rev for r in worder[wi0 + 1:wi1]):
                continue
            if not xs or not ys or len(xs) > 10 or len(ys) > 10:
                continue
            margin = 0.75 if len(xs) == len(ys) else 1.25
            for i, j, gain in gap_align(len(xs), len(ys), lambda i, j: self.local_sim(xs[i], ys[j]), margin):
                props.append((xs[i], ys[j], len(xs), len(ys), a0, a1, r0, r1, gain))
        for x, y, nx, ny, a0, a1, r0, r1, gain in props:
            if x in self.pairs or y in self.rev:
                continue
            ev = ['link order: between matched pairs %s/%s and %s/%s (%d sibling vs %d Blood II unmatched; alignment gain %.1f)' % (
                self.L[a0]['name'], hex(r0), self.L[a1]['name'], hex(r1), nx, ny, gain)]
            self.accept(x, y, 'order', ev, extra=('position',))
            added += 1
        return added

    def learn_globals(self):
        votes = collections.Counter()
        for a, r in self.pairs.items():
            GL = list(dict.fromkeys(self.L[a].get('globals', [])))
            GW = list(dict.fromkeys(self.Wf[r].get('globals', [])))
            if not GL or not GW or len(GL) * len(GW) > 64:
                continue
            w = 1.0 / (len(GL) * len(GW))
            for x in GL:
                for y in GW:
                    votes[(x, y)] += w
        byx = collections.defaultdict(list)
        byy = collections.defaultdict(list)
        for (x, y), v in votes.items():
            byx[x].append((v, y)); byy[y].append((v, x))
        new = {}
        for x, lst in byx.items():
            lst.sort(reverse=True)
            v, y = lst[0]
            if v < 1.0 or (len(lst) > 1 and lst[1][0] > 0.5 * v):
                continue
            ly = sorted(byy[y], reverse=True)
            if ly[0][1] != x or (len(ly) > 1 and ly[1][0] > 0.5 * v):
                continue
            new[x] = y
        changed = new != self.gmap
        self.gmap = new
        return changed

    def run(self, rounds=12):
        self.med_ratio = 1.8
        self.seed_pass()
        for it in range(rounds):
            n = 0
            while True:
                k = self.score_pass()
                n += k
                if not k:
                    break
            self.update_ratio()
            self.tokens()
            n += self.callee_position_pass()
            self.tokens()
            n += self.table_pass()
            self.tokens()
            n += self.order_pass()
            g = self.learn_globals()
            if not n and not g:
                break
        self.tokens()
        self.consistency()

    def update_ratio(self):
        rs = sorted(self.L[a]['size'] / float(self.Wf[r]['size']) for a, r in self.pairs.items() if self.how.get(a) == 'score')
        if len(rs) >= 20:
            self.med_ratio = rs[len(rs) // 2]

    def consistency(self):
        self.nbr = {}
        for a, r in self.pairs.items():
            good = bad = 0
            wc = set(self.Wcalls.get(r, []))
            for c in set(self.Lcalls.get(a, [])):
                if c in self.pairs:
                    if self.pairs[c] in wc:
                        good += 1
                    else:
                        bad += 1
            for c in self.Lcallers.get(a, ()):
                if c in self.pairs:
                    if self.pairs[c] in self.Wcallers.get(r, ()):
                        good += 1
                    else:
                        bad += 1
            self.nbr[a] = (good, bad)

    def confidence(self, a):
        r = self.pairs[a]
        cats, _, _, _ = self.categorise(a, r)
        cats |= self.cat[a]
        good, bad = self.nbr.get(a, (0, 0))
        if good >= 1 and good > bad:
            cats.add('structure')
        n = len({'content_strong' if c in ('content_strong', 'content') else c for c in cats if c in (
            'content_strong', 'content', 'structure', 'position', 'params')})
        if 'content_strong' in cats and n >= 2 or n >= 3:
            c = 'high'
        elif 'content_strong' in cats or n >= 2 or 'table2' in cats:
            c = 'medium'
        else:
            c = 'low'
        if bad >= 2 and bad > good:
            c = {'high': 'medium', 'medium': 'low', 'low': 'low'}[c]
        if 'weak_position' in cats and 'content_strong' not in cats:
            c = 'low'
        return c


# ----------------------------------------------------------------------------- driver
import pefsyms

SOURCES = collections.OrderedDict([
    ('shogo_linux', (elfsyms.load, [('server.dll', 'Server.dll'), ('server.dll', 'Client.exe'), ('soft.ren', 'soft.ren'),
                                    ('soft.ren', 'd3d.ren'), ('de_msg.dll', 'DE_Msg.dll')])),
    ('shogo_mac', (pefsyms.load, [('retail10_2000-11_Shogo', 'Client.exe'), ('retail10_2000-11_Shogo', 'Server.dll'),
                                  ('retail10_2000-10_SW-Renderer.out', 'soft.ren'), ('retail10_2000-10_SW-Renderer.out', 'd3d.ren')])),
])
ORDER = ['low', 'medium', 'high']
STRICT_POSITION = os.environ.get('SIBSYM_STRICT_POSITION', '0') == '1'


def load_inventory():
    return json.load(open(os.path.join(ROOT, 'analysis', 'engine_functions.json')))['functions']


def name_like_strings(L, held):
    out = set()
    for f in L.values():
        q = lin_qual(f)
        for x in (q, strip_targs(q), q.split('::')[-1], rename(q), f['name'], strip_targs(rename(q))):
            out.add(norm_str(x))
    for lst in held.values():
        for n, _, _ in lst:
            out.add(norm_str(n)); out.add(norm_str(n.split('::')[-1]))
    return frozenset(x for x in out if re.match(r'^[a-z_~][a-z0-9_:~<>, *]*$', x))


def make_seeds(L, held, wfirst):
    """Anchor pairs from held Blood II names (the unique sibling function carrying the corresponding name);
    an AppHeaders function-pointer member X::Name also matches a unique free implementation pfx_Name."""
    byq = collections.defaultdict(list)
    for a, f in L.items():
        if is_runtime(f):
            continue
        q = strip_targs(rename(lin_qual(f)))
        byq[q].append(a)
        if f.get('sig') and not f['sig']['is_member'] and re.match(r'^[a-z]{1,5}_', q):
            byq['#impl#' + base_of(q)].append(a)
    seeds = {}
    for r, lst in held.items():
        if r not in wfirst:
            continue
        for n, src, conf in lst:
            q = strip_targs(n)
            cands = set(byq.get(q, []))
            how = 'exact name'
            if not cands and src == 'appheaders_fnptr_member':
                cands = set(byq.get('#impl#' + base_of(q), []))
                how = 'interface member -> prefixed implementation'
            if len(cands) == 1:
                a = next(iter(cands))
                if a not in seeds:
                    seeds[a] = (r, ['anchor: Blood II %s name %s (%s)' % (src, n, how)])
                break
    cnt = collections.Counter(r for r, _ in seeds.values())
    return {a: v for a, v in seeds.items() if cnt[v[0]] == 1}


def run_pair(source, smod, wmod, inv, blind):
    E = SOURCES[source][0](smod)
    L = {f['addr']: dict(f) for f in E['functions'] if f['size'] >= 1}
    efuncs = [f for f in inv if f['module'] == wmod]
    Wf, Wwords = pe_features(wmod, efuncs)
    Wf = {r: dict(v) for r, v in Wf.items()}
    wfirst = {int(f['rva'], 16) for f in efuncs if f['state'] != 'THIRD_PARTY_EXTERNAL'}
    held = known_names(wmod, efuncs)
    drop = name_like_strings(L, held) if blind else frozenset()
    seeds = {} if blind else make_seeds(L, held, wfirst)
    al = Aligner(L, E.get('data_words', []), E.get('vtables', []), Wf, Wwords, wfirst, seeds=seeds, drop_strings=drop)
    al.run()
    return al, held, efuncs


def classify(al, a, r, held):
    """Agreement of the sibling name of `a` with the held names of `r`: exact / base / inline / differ."""
    ln = lin_qual(al.L[a])
    best = 'differ'
    for n, src, conf in held[r]:
        g = agreement(ln, n)
        if g == 'exact' or (g == 'base' and best != 'exact'):
            best = g
    if best == 'differ':
        rel = set(al.Lcalls.get(a, [])) | al.Lcallers.get(a, set())
        for x in list(rel):
            rel |= set(al.Lcalls.get(x, []))          # two levels (template helpers such as CPacket::WriteType)
        for n, src, conf in held[r]:
            for x in rel:
                if x in al.L and agreement(lin_qual(al.L[x]), n) != 'differ':
                    return 'inline'
    return best


def calibrate(al, held):
    res = collections.Counter()
    by_src = collections.defaultdict(collections.Counter)
    by_conf = collections.defaultdict(collections.Counter)
    bad = []
    for a, r in al.pairs.items():
        if r not in held:
            continue
        g = classify(al, a, r, held)
        c = al.confidence(a)
        res[g] += 1
        by_src[held[r][0][1]][g] += 1
        by_conf[c][g] += 1
        by_src['method:' + al.how[a]][g] += 1
        if g in ('differ', 'inline'):
            bad.append({'rva': hex(r), 'sibling': lin_qual(al.L[a]), 'held': [n for n, _, _ in held[r]], 'class': g,
                        'confidence': c, 'how': al.how[a], 'evidence': al.ev[a][:3]})
    return res, by_src, by_conf, bad


def fmt_conf(by_conf):
    return ', '.join('%s %d/%d' % (k, v['exact'] + v['base'], sum(v.values())) for k, v in sorted(by_conf.items()))


def entry_qual(e):
    s = e.get('signature') or {}
    if s.get('method'):
        return strip_targs(rename(((s['class'] + '::') if s.get('class') else '') + s['method']))
    return e['name']


def entry(al, a, r, held, blind_pairs, source, smod):
    lf = al.L[a]
    conf = al.confidence(a)
    agree = classify(al, a, r, held) if r in held else None
    if al.how[a] == 'anchor':
        conf = 'high' if agree in ('exact', 'base') and al.categorise(a, r)[0] & {'content_strong', 'content', 'structure', 'params'} \
            else ('medium' if agree in ('exact', 'base') else conf)
    good, bad = al.nbr.get(a, (0, 0))
    ev = list(al.ev[a]) + ['neighbourhood: %d consistent / %d inconsistent matched call edges' % (good, bad)]
    if a in blind_pairs:
        ev.append('blind pass: %s' % ('same pair' if blind_pairs[a] == r else 'different pair ' + hex(blind_pairs[a])))
        if blind_pairs[a] != r:
            conf = 'low'
    elif r in blind_pairs.values():
        conf = 'low'
        ev.append('blind pass paired this Blood II function with another sibling function')
    sig = lf.get('sig') or {}
    rec = {'source': source, 'sibling_module': smod, 'name': lf['name'], 'demangled': lf['demangled'],
           'signature': {'class': sig.get('class'), 'method': sig.get('method'), 'params': sig.get('params'),
                         'variadic': sig.get('variadic'), 'const': sig.get('const'), 'kind': sig.get('kind')} if sig else None,
           'sibling_addr': hex(a), 'sibling_size': lf['size'], 'size': al.Wf[r]['size'],
           'confidence': conf, 'method': al.how[a], 'agrees_with_held_name': agree, 'evidence': ev}
    if source == 'shogo_linux':
        rec['linux_addr'] = hex(a)
    if lf.get('tu'):
        rec['tu'] = lf['tu']
        rec['tu_evidence'] = lf.get('tu_evidence')
        rec['tu_confidence'] = lf.get('tu_confidence')
    if agree == 'inline':
        rec['note'] = 'held Blood II name belongs to a caller/callee of the sibling function (inlining boundary differs)'
    return rec, agree


# ----------------------------------------------------------------------------- softsnd.dll <- debug SoftSnd.dll
DEBUG_SOFTSND = os.path.join(ROOT, 'build', 'candidates', 'shogo_patches', 'shogo_ap', 'SoftSnd.dll')


def softsnd_pass(inv):
    """Source-file attribution of Blood II softsnd.dll functions from the debug SoftSnd.dll of the Shogo SMPR alpha
    patch (1998-10-16, /Od, __FILE__ strings of 12 source files). Debug functions get a file from their own __FILE__
    references (high) or by link-order interpolation between two functions of the same file (medium); Blood II
    functions inherit it through the same compiler-independent alignment (both builds are MSVC, but /Od vs
    release, so only content/structure/order signals are used)."""
    import x86disc
    if not os.path.exists(DEBUG_SOFTSND):
        return None
    img = x86disc.PEImg(DEBUG_SOFTSND)
    bodies = x86disc.discover(img)[0]
    dfuncs = [{'rva': hex(r), 'size': f.end - r, 'state': 'UNKNOWN', 'names': []} for r, f in sorted(bodies.items()) if f.end > r]
    for r, nm in img.exports.items():
        for f in dfuncs:
            if int(f['rva'], 16) == r:
                f['names'] = [{'name': n, 'source': 'export', 'confidence': 'high'} for n in nm]
    Df, Dwords = pe_features_path(DEBUG_SOFTSND, dfuncs, 'pe_debug_SoftSnd_1998-10.json')
    pre = re.compile(r'^[a-z]:\\proj\\', re.I)
    order = sorted(Df)
    own = {}
    for r in order:
        fl = sorted({x for x in Df[r]['strings'] if pre.match(x) and x.lower().endswith(('.cpp', '.c'))})
        if len(fl) == 1:
            own[r] = fl[0]
    tu = {}
    marks = [(i, own[r]) for i, r in enumerate(order) if r in own]
    for i, r in enumerate(order):
        if r in own:
            tu[r] = (own[r], 'high', 'own __FILE__ reference')
            continue
        prev = [m for m in marks if m[0] < i]
        nxt = [m for m in marks if m[0] > i]
        if prev and nxt and prev[-1][1] == nxt[0][1]:
            tu[r] = (prev[-1][1], 'medium', 'between functions of the same file (link order)')
    L = {}
    for r in order:
        d = dict(Df[r])
        exp = next((n['name'] for f in dfuncs if int(f['rva'], 16) == r for n in f['names']), None)
        d.update({'addr': r, 'name': exp or 'dbg_%x' % r, 'names': [], 'bind': 'global', 'sig': None,
                  'demangled': exp or 'dbg_%x' % r})
        L[r] = d
    efuncs = [f for f in inv if f['module'] == 'softsnd.dll']
    Wf, Wwords = pe_features('softsnd.dll', efuncs)
    wfirst = {int(f['rva'], 16) for f in efuncs if f['state'] != 'THIRD_PARTY_EXTERNAL'}
    al = Aligner(L, Dwords, [], Wf, Wwords, wfirst)
    al.run()
    invmap = {int(f['rva'], 16): f for f in efuncs}
    res, chk = {}, collections.Counter()
    nb = collections.Counter()
    for a, r in sorted(al.pairs.items(), key=lambda x: x[1]):
        if a not in tu:
            continue
        f = invmap[r]
        conf = al.confidence(a)
        fconf = ORDER[min(ORDER.index(conf), ORDER.index(tu[a][1]))]
        held = (f.get('source_file') or {}).get('file')
        rec = {'file': tu[a][0], 'confidence': fconf, 'evidence': 'debug_softsnd_1998_10',
               'debug_rva': hex(a), 'debug_size': L[a]['size'], 'size': f['size'], 'match_confidence': conf,
               'match_method': al.how[a], 'file_evidence': tu[a][2], 'match_evidence': al.ev[a][:4],
               'previous_attribution': f.get('source_file')}
        if held:
            same = re.split(r'[\\/]', held)[-1].lower() == re.split(r'[\\/]', tu[a][0])[-1].lower()
            rec['agrees_with_previous'] = same
            chk['agree' if same else 'differ'] += 1
        else:
            nb[fconf] += f['size']
            chk['new_' + fconf] += 1
        res[hex(r)] = rec
    fp = sum(f['size'] for f in efuncs if f['state'] != 'THIRD_PARTY_EXTERNAL')
    prev = sum(f['size'] for f in efuncs if f['state'] != 'THIRD_PARTY_EXTERNAL' and f.get('source_file'))
    summary = {'debug_functions': len(L), 'debug_functions_with_file': len(tu), 'files': sorted({v[0] for v in tu.values()}),
               'pairs': len(al.pairs), 'attributions': len(res), 'check_vs_previous': dict(chk),
               'first_party_bytes': fp, 'previously_attributed_bytes': prev,
               'newly_attributed_bytes': dict(nb)}
    print('softsnd.dll <- debug SoftSnd 1998-10: %d debug functions (%d with file), %d pairs, %d attributions; vs previous %s; '
          'new bytes %s of %d first-party (previously %d)' % (len(L), len(tu), len(al.pairs), len(res), dict(chk), dict(nb), fp, prev))
    return {'_doc': softsnd_pass.__doc__, 'source': 'debug_softsnd_1998_10', 'debug_binary': os.path.relpath(DEBUG_SOFTSND, ROOT).replace('\\', '/'),
            'summary': summary, 'tu_attributions': res}


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--report', action='store_true')
    ap.add_argument('--only', help='source name (shogo_linux / shogo_mac)')
    args = ap.parse_args(argv)
    inv = load_inventory()
    invmap = {(f['module'], int(f['rva'], 16)): f for f in inv}
    out = {'_doc': __doc__, 'summary': {}, 'calibration': {}, 'conflicts': {}}
    mods = collections.defaultdict(lambda: collections.defaultdict(list))     # wmod -> rva -> [entries]
    for source, (loader, targets) in SOURCES.items():
        if args.only and source != args.only:
            continue
        for smod, wmod in targets:
            key = '%s:%s->%s' % (source, smod, wmod)
            alb, held, efuncs = run_pair(source, smod, wmod, inv, blind=True)
            res, by_src, by_conf, bad = calibrate(alb, held)
            n = sum(res.values())
            confs = collections.Counter(alb.confidence(a) for a in alb.pairs)
            out['calibration'][key] = {
                'pairs': len(alb.pairs), 'pairs_by_method': dict(collections.Counter(alb.how.values())),
                'pairs_by_confidence': dict(confs), 'checked_against_held_names': n, 'exact': res['exact'], 'base': res['base'],
                'inline_boundary': res['inline'], 'differ': res['differ'],
                'precision_name_agrees': round((res['exact'] + res['base']) / n, 4) if n else None,
                'precision_incl_inline_boundary': round((res['exact'] + res['base'] + res['inline']) / n, 4) if n else None,
                'by_source': {k: dict(v) for k, v in by_src.items()},
                'by_confidence': {k: dict(v) for k, v in by_conf.items()}, 'disagreements': bad}
            print('%-58s blind %4d pairs %s; vs held %d: exact %d base %d inline %d differ %d | agree by conf: %s' % (
                key, len(alb.pairs), dict(confs), n, res['exact'], res['base'], res['inline'], res['differ'], fmt_conf(by_conf)))
            if args.report:
                print('    by method:', {k[7:]: '%d/%d' % (v['exact'] + v['base'], sum(v.values())) for k, v in by_src.items() if k.startswith('method:')})
                for b in bad:
                    print('    %-6s %s %-40s held %s [%s, %s] %s' % (b['class'], b['rva'], b['sibling'], b['held'], b['confidence'],
                                                                   b['how'], b['evidence'][:2]))
            al, held, efuncs = run_pair(source, smod, wmod, inv, blind=False)
            blind_pairs = dict(alb.pairs)
            conflicts = []
            for a, r in al.pairs.items():
                rec, agree = entry(al, a, r, held, blind_pairs, source, smod)
                if agree in ('differ', 'inline'):
                    conflicts.append({'rva': hex(r), 'sibling': lin_qual(al.L[a]), 'symbol': al.L[a]['name'],
                                      'held': [x for x, _, _ in held[r]], 'class': agree, 'confidence': rec['confidence'],
                                      'evidence': rec['evidence']})
                    if agree == 'differ':
                        continue
                mods[wmod][r].append(rec)
            out['conflicts'][key] = conflicts
    # second check for Client.exe through the inventory's Client->Server structural map
    xm = {int(f['rva'], 16): (int(f['xmodule_structural']['rva'], 16), f['xmodule_structural']['confidence'])
          for f in inv if f['module'] == 'Client.exe' and f.get('xmodule_structural')}
    xcheck = collections.defaultdict(collections.Counter)
    for crva, (srva, xconf) in sorted(xm.items()):
        for source in SOURCES:
            c = [e for e in mods['Client.exe'].get(crva, []) if e['source'] == source]
            s = [e for e in mods['Server.dll'].get(srva, []) if e['source'] == source]
            if c and s:
                same = c[0]['name'] == s[0]['name']
                xcheck[source]['both_agree' if same else 'both_differ'] += 1
                if same:
                    c[0]['evidence'].append('second check: Server.dll %s (xmodule_structural %s) carries the same sibling function' % (hex(srva), xconf))
                    c[0]['xmodule_check'] = 'agree'
                    if s[0]['confidence'] in ('high', 'medium') and xconf in ('high', 'medium'):
                        c[0]['confidence'] = ORDER[min(2, ORDER.index(c[0]['confidence']) + 1)]
                else:
                    c[0]['evidence'].append('second check: Server.dll %s (xmodule_structural %s) maps to %s instead' % (hex(srva), xconf, s[0]['name']))
                    c[0]['xmodule_check'] = 'differ'
                    c[0]['confidence'] = 'low'
            elif s and not c:
                xcheck[source]['server_only'] += 1
                rec = dict(s[0])
                rec['evidence'] = list(s[0]['evidence']) + ['via Server.dll %s and xmodule_structural (%s) Client.exe %s' % (hex(srva), xconf, hex(crva))]
                rec['confidence'] = ORDER[min(ORDER.index(s[0]['confidence']), ORDER.index(xconf) if xconf in ORDER else 0)]
                rec['method'] = 'via_server_dll'
                rec['xmodule_check'] = 'via'
                rec['size'] = invmap[('Client.exe', crva)]['size']
                mods['Client.exe'][crva].append(rec)
            elif c and not s:
                xcheck[source]['client_only'] += 1
    out['summary']['client_xmodule_check'] = {k: dict(v) for k, v in xcheck.items()}
    # cross-sibling agreement (Linux GCC vs Mac CodeWarrior: independent compilers and binaries)
    cross = collections.defaultdict(collections.Counter)
    for wmod, rv in mods.items():
        for r, es in rv.items():
            srcs = {}
            for e in es:
                srcs.setdefault(e['source'], e)
            if len(srcs) < 2:
                continue
            el, em = srcs['shogo_linux'], srcs['shogo_mac']
            g = agreement(entry_qual(el), entry_qual(em))
            ok = g in ('exact', 'base')
            cross[wmod]['agree' if ok else 'differ'] += 1
            for e in (el, em):
                cross['%s by %s/%s/%s' % (wmod, e['source'], e['method'], e['confidence'])]['agree' if ok else 'differ'] += 1
            cl, cm = el['confidence'], em['confidence']
            for e, o in ((el, em), (em, el)):
                if ok:
                    e['cross_sibling'] = 'agree'
                    e['evidence'].append('cross-sibling: %s (%s) maps the same Blood II function to %s' % (o['source'], o['sibling_module'], o['name']))
                    e['confidence'] = 'high' if (cl != 'low' or cm != 'low') else 'medium'
                else:
                    e['cross_sibling'] = 'differ'
                    e['evidence'].append('cross-sibling CONFLICT: %s (%s) maps this Blood II function to %s' % (o['source'], o['sibling_module'], o['name']))
                    e['confidence'] = 'low'
    out['summary']['cross_sibling'] = {k: dict(v) for k, v in cross.items() if ' by ' not in k}
    out['summary']['cross_sibling_by_source_method_confidence'] = {k: dict(v) for k, v in cross.items() if ' by ' in k}
    # TU attribution check against the inventory's source_file (Shogo 2.2 debug server.dll paths, >= medium)
    tuchk = collections.defaultdict(collections.Counter)
    for wmod, rv in mods.items():
        for r, es in rv.items():
            sf = (invmap.get((wmod, r)) or {}).get('source_file') or {}
            if not sf.get('file') or sf.get('confidence') not in ('high', 'medium'):
                continue
            hb = re.split(r'[\\/]', sf['file'])[-1].lower()
            for e in es:
                if e.get('tu') and e['source'] == 'shogo_mac':
                    tus = [x.strip().lower() for x in e['tu'].split('|')]
                    tuchk[e['tu_evidence']]['agree' if tus == [hb] else ('in_segment' if hb in tus else 'differ')] += 1
    out['summary']['tu_check_vs_debug_server_paths'] = {k: dict(v) for k, v in tuchk.items()}
    # final records + summaries
    for wmod in ('Server.dll', 'Client.exe', 'soft.ren', 'd3d.ren', 'DE_Msg.dll'):
        rv = mods.get(wmod, {})
        ef = [f for f in inv if f['module'] == wmod and f['state'] != 'THIRD_PARTY_EXTERNAL']
        fpb = sum(f['size'] for f in ef)
        s = collections.defaultdict(lambda: [0, 0])
        snew = collections.defaultdict(lambda: [0, 0])
        bysrc = collections.defaultdict(lambda: collections.defaultdict(lambda: [0, 0]))
        tu = collections.defaultdict(lambda: [0, 0])
        outm = out.setdefault(wmod, {})
        for f in ef:
            es = rv.get(int(f['rva'], 16))
            if not es:
                continue
            es.sort(key=lambda e: (-ORDER.index(e['confidence']), e['source']))
            outm[f['rva']] = es
            c = es[0]['confidence']
            s[c][0] += 1; s[c][1] += f['size']
            for e in es:
                bysrc[e['source']][e['confidence']][0] += 1; bysrc[e['source']][e['confidence']][1] += f['size']
            has_name = any(n.get('confidence') in ('high', 'medium') and n['source'] not in ('sibling_source_jupiter', 'xmodule_identity')
                           for n in f['names'])
            errname = any(e['agrees_with_held_name'] is not None for e in es)
            if not has_name and not errname:
                snew[c][0] += 1; snew[c][1] += f['size']
            t = next((e for e in es if e.get('tu') and e.get('tu_confidence') in ('high', 'medium')), None)
            if t:
                tu[t['tu_confidence']][0] += 1; tu[t['tu_confidence']][1] += f['size']
        out['summary'][wmod] = {
            'first_party_functions': len(ef), 'first_party_bytes': fpb,
            'named': {k: {'functions': v[0], 'bytes': v[1]} for k, v in s.items()},
            'newly_named': {k: {'functions': v[0], 'bytes': v[1]} for k, v in snew.items()},
            'by_source': {src: {k: {'functions': v[0], 'bytes': v[1]} for k, v in d.items()} for src, d in bysrc.items()},
            'tu_from_mac': {k: {'functions': v[0], 'bytes': v[1]} for k, v in tu.items()},
            'conflicts': sum(len(v) for k, v in out['conflicts'].items() if k.endswith('->' + wmod))}
        print('%-10s: first-party %d fn / %d B; named %s; NEW %s; TU(mac) %s' % (
            wmod, len(ef), fpb, {k: '%d fn/%d B' % tuple(v) for k, v in sorted(s.items())},
            {k: '%d fn/%d B' % tuple(v) for k, v in sorted(snew.items())}, {k: '%d fn/%d B' % tuple(v) for k, v in tu.items()}))
    print('Client.exe second check:', {k: dict(v) for k, v in xcheck.items()})
    print('cross-sibling:', out['summary']['cross_sibling'])
    print('TU check:', out['summary']['tu_check_vs_debug_server_paths'])
    if not args.only:
        out['softsnd.dll'] = softsnd_pass(inv)
    json.dump(out, open(os.path.join(ROOT, 'analysis', 'sibling_symbols.json'), 'w'), indent=1)


if __name__ == '__main__':
    main(sys.argv[1:])
