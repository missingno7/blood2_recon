"""Strict verification of reconstructed engine objects against a shipping image (no rebuilt image).

Usage:
  python scripts/engverify.py IMAGE MANIFEST_MODULE_KEY OBJ [OBJ ...] [--json OUT]
  (normally called by scripts/build_engine.py)

For each function (COMDAT) in the objects:
  1. locate it in the image: relocation-wildcarded byte pattern; must hit the expected RVA from
     the engine manifest when one is given, otherwise must be unique;
  2. verify every relocation:
       __imp_* symbols      -> the image IAT slot names the same DLL function
       ??_C@ / $SG literals -> referenced image contents equal the object's literal bytes
       .data1 / $T FP scalars -> identified absolute x87 reads match the object's initialized bytes,
                               in addition to the existing symbol/address bijection
       other symbols        -> bound to the image address the operand resolves to; across ALL
                               verified objects a symbol must bind to one address and an address to
                               one symbol (bijection); atlas library names (e.g. _malloc) must agree,
                               unless the referenced symbol is itself a function of the verified
                               objects located (raw-equal) at that address: then the atlas label is
                               a library-matcher false positive, the reference is bound like any
                               other and the override is reported ('atlas_label_overridden')
  3. classify: EXACT_MATCH (raw bytes identical apart from relocation fields, all relocations
     verified), FUNCTION_MATCH_STRICT (same, function located by wildcard pattern), CODEGEN_EQUIVALENT
     (bytes match under masking, some relocation unverified / inconsistent), CONTENT_EQUIVALENT_AMBIGUOUS
     (pattern hits several places and no expected RVA), UNPROVEN (not found), NOT_LINKED (declared in
     the manifest as absent from the image and indeed not found; size not counted as reconstructed),
     NOT_LINKED_UNCONFIRMED (declared absent, but the masked pattern occurs somewhere -- e.g. a one-
     instruction tail jump; absence cannot be confirmed by pattern search).
Bindings of reconstructed symbols to image addresses are reported (they name image functions and
globals -- the *names* keep the provenance of the reconstruction that introduced them).

Symbol identity (the name a relocation binds under):
  external symbols                     -> the name (one definition after linking)
  file-local named symbols (statics)   -> 'object!name'
  file-local section symbols ('.data1', '.bss', ...: the section-definition symbols Intel C/C++ uses for its
                                          per-object FP constant pool and file-local data) -> 'object!name' when
                                          the bare name is defined by more than one verified object, otherwise
                                          the bare name (an unambiguous name keeps its identity)
  code labels ('$L<n>', numbered per object) -> the same rule, and a label of the function's own section must
                                          stand at its own offset
Duplicate COMDAT copies: when copies of one external function emitted by several objects are located at the
same image address and at least one copy references symbols local to its own object, only one of them can be
the copy the linker kept, and the others' local references are no evidence. The copy the manifest declares at
that address (expected RVA for that object) is the linked copy; every other copy is reported
CONTENT_EQUIVALENT_AMBIGUOUS and none of its references are bound. Without exactly one declared copy all of
them are rejected that way (never guessed). Copies whose references are all external are interchangeable and
are verified individually, as before.
"""
import argparse, collections, json, os, re, struct, sys

sys.path.insert(0, os.path.dirname(__file__))
import coff, pefile
from objmatch import patterns, find_all
from capstone import Cs, CS_ARCH_X86, CS_MODE_32, CS_OP_MEM

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))


def load_atlas_names(module):
    p = os.path.join(ROOT, 'analysis', 'engine_functions.json')
    out = {}
    if os.path.exists(p):
        for f in json.load(open(p))['functions']:
            # A coverage correction must neither bless a reference nor remove a library check.
            if f['module'] == module and f.get('discovered_state', f['state']) in ('THIRD_PARTY_EXTERNAL', 'FIRST_PARTY_LIBRARY'):
                lib = [n['name'] for n in f['names'] if n.get('source') in ('library_symbol', 'first_party_library')]
                # library objects whose code symbol the inventory recorded under a section/label name
                for n in list(lib):
                    for objname, aliases in LIB_OBJECT_ALIASES.items():
                        if objname in n.replace('\\', '/'):
                            lib += aliases
                if lib:
                    out[int(f['rva'], 16)] = lib
    return out


# CRT objects whose public entry symbols are labels the library matcher does not report by name.
LIB_OBJECT_ALIASES = {'/chkstk.obj': ['__chkstk', '__alloca_probe']}


def fp_literal_widths(data):
    """Widths of absolute scalar x87 reads, keyed by their DIR32 operand offset.

    An indexed/base-relative operand does not identify a single initialized word.
    Keep its existing address/ownership checks; never guess a table index here.
    """
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = True
    reads = {'fld', 'fadd', 'fmul', 'fsub', 'fsubr', 'fdiv', 'fdivr', 'fcom', 'fcomp'}
    widths = {}
    for insn in md.disasm(data, 0):
        if insn.mnemonic not in reads:
            continue
        mem = [op for op in insn.operands if op.type == CS_OP_MEM]
        if (len(mem) == 1 and not mem[0].mem.base and not mem[0].mem.index and
                mem[0].size in (4, 8, 10) and insn.disp_size == 4):
            widths[insn.address + insn.disp_offset] = mem[0].size
    return widths


def fp_pool_symbol(sym, sections):
    """Whether a COFF symbol is a compiler-generated FP constant: Intel's file-local .data1 pool, or an
    initialized VC5 $T<n> literal. $T symbols without initialized data (EH state, temporaries) are not."""
    if sym['name'] == '.data1':
        return True
    sec = sym['section'] - 1
    return bool(re.fullmatch(r'\$T\d+', sym['name'])) and sec >= 0 and bool(sections[sec]['flags'] & 0x40)


def lib_name_ok(names, sym):
    """A reference to library code is verified when the symbol is one of the names recorded for the
    image function. Several names occur only for byte-identical library entry points (e.g. the VC5
    CRT's memcpy/memmove, strcpy/_mbscpy): only one copy is linked, so the call target is proven;
    which of the identical names the image used is not decidable from that image alone."""
    want = sym.lstrip('_').split('@')[0]
    return any(n.lstrip('_').split('@')[0] == want for n in names)


def verify(image_path, module, objs, expected, absent=(), ignore=(), aliases=()):
    pe = pefile.PE(image_path)
    base = pe.OPTIONAL_HEADER.ImageBase
    ts = next(s for s in pe.sections if s.Characteristics & 0x20)
    text = ts.get_data()[:ts.Misc_VirtualSize]
    trva = ts.VirtualAddress
    iat = {}
    for imp in getattr(pe, 'DIRECTORY_ENTRY_IMPORT', []):
        for i in imp.imports:
            iat[i.address - base] = i.name.decode() if i.name else '#%d' % i.ordinal
    libnames = load_atlas_names(module)

    def img(rva, n):
        try:
            return pe.get_data(rva, n)
        except pefile.PEFormatError:
            return b''
    results, bindings = [], collections.defaultdict(set)
    pending = []
    lib_mismatch = []           # (pending index, check index, symbol, target) of 'library mismatch' checks
    loaded = [(objpath, coff.CoffObj(open(objpath, 'rb').read())) for objpath in objs]
    # file-local section symbols and code labels (COFF class 6, e.g. VC5's jump table targets $L<n>, numbered per
    # object): how many verified objects define each bare name (more than one: ambiguous)
    def scoped(s):
        return s['section'] > 0 and (s['class'] == 3 and s['name'].startswith('.') or s['class'] == 6)
    section_names = collections.Counter()
    for _, o in loaded:
        section_names.update({s['name'] for s in o.symbols if scoped(s)})
    for objpath, o in loaded:
        sym_by_index = {s['index']: s for s in o.symbols}
        ob = os.path.basename(objpath)
        # file-local symbols (static functions/data, compiler-generated $E initializers) are only
        # unique within their object: qualify them for expected-RVA lookup and bindings
        statics = {s['name'] for s in o.symbols if s['class'] == 3 and s['section'] > 0
                   and not s['name'].startswith('.') and not s['name'].startswith('$SG')}
        # this object's section symbols and labels whose bare name another verified object also defines
        local_sections = {s['name'] for s in o.symbols if scoped(s) and section_names[s['name']] > 1}
        qual = lambda n: '%s!%s' % (ob, n) if n in statics or n in local_sections else n
        for i, sname, funcs, data, mask in patterns(o):
            fname = funcs[0][0] if funcs else '%s#%d' % (sname, i + 1)
            hits = find_all(text, data, mask, limit=16)
            hit_rvas = [trva + h for h in hits]
            exp = expected.get((ob, fname), expected.get(fname))
            if (ob, fname) in absent or fname in absent:
                # declared not linked (unreferenced original function): confirm no copy exists
                results.append({'obj': os.path.basename(objpath), 'func': fname, 'size': len(data),
                                'status': 'NOT_LINKED' if not hit_rvas else 'NOT_LINKED_UNCONFIRMED',
                                'hits': [hex(h) for h in hit_rvas][:8], 'expected': None,
                                'problems': [] if not hit_rvas else
                                ['declared not_linked, but its relocation-masked pattern occurs in the image '
                                 '(%d hit(s); generic for tiny functions)' % len(hit_rvas)]})
                continue
            if exp is not None:
                # check the expected location directly (tiny functions, e.g. an empty 'ret', match in
                # far more places than find_all reports)
                o0 = exp - trva
                at_exp = 0 <= o0 and o0 + len(data) <= len(text) and all(
                    text[o0 + k] == data[k] for k in range(len(data)) if mask[k])
                where = exp if at_exp else None
                ambiguous = False
            else:
                where = hit_rvas[0] if len(hit_rvas) == 1 else None
                ambiguous = len(hit_rvas) > 1
            if where is None:
                problems = []
                if exp is not None and trva <= exp < trva + len(text):
                    # how far is the object from the expected location (masked byte differences)
                    nd = sum(1 for k in range(len(data))
                             if mask[k] and (exp - trva + k >= len(text) or text[exp - trva + k] != data[k]))
                    problems.append('%d of %d unmasked bytes differ at expected rva' % (nd, sum(1 for m in mask if m)))
                results.append({'obj': os.path.basename(objpath), 'func': fname, 'size': len(data),
                                'status': 'CONTENT_EQUIVALENT_AMBIGUOUS' if ambiguous else 'UNPROVEN',
                                'hits': [hex(h) for h in hit_rvas][:8], 'expected': hex(exp) if exp else None,
                                'problems': problems})
                continue
            raw_equal = all(text[where - trva + k] == data[k] for k in range(len(data)) if mask[k])
            checks = []
            local_refs = set()          # references to symbols local to this object (literals excluded)
            fp_widths = fp_literal_widths(data)
            for va, symidx, typ in o.relocs(i):
                sym = sym_by_index.get(symidx, {'name': '?', 'section': 0, 'value': 0})
                name = qual(sym['name']) if not sym['name'].startswith('??_C@') else sym['name']
                if sym.get('class') == 3 and sym['section'] > 0 and not sym['name'].startswith('$SG'):
                    local_refs.add(name)
                if typ == 0x06:        # DIR32
                    inplace = struct.unpack_from('<I', data, va)[0]
                    val = struct.unpack_from('<I', img(where + va, 4) or b'\0\0\0\0')[0]
                    tgt = (val - base - inplace) & 0xFFFFFFFF
                elif typ == 0x14:      # REL32
                    inplace = struct.unpack_from('<i', data, va)[0]
                    disp = struct.unpack_from('<i', img(where + va, 4) or b'\0\0\0\0')[0]
                    tgt = (where + va + 4 + disp - inplace) & 0xFFFFFFFF
                else:
                    checks.append((name, None, 'unsupported reloc type %#x' % typ)); continue
                if sym.get('class') == 6 and sym['section'] == i + 1 and tgt != where + sym['value']:
                    # a label of this very section has one possible address
                    checks.append((name, tgt, 'label mismatch: %#x' % (where + sym['value']))); continue
                if name.startswith('__imp_'):
                    want = name[len('__imp_'):].lstrip('_').split('@')[0]
                    # imports by decorated name (e.g. Client.exe's mss32 imports '_AIL_lock@0'): the IAT
                    # holds the full decorated name, which must then equal ours exactly
                    ok = iat.get(tgt) in (want, name[len('__imp_'):])
                    checks.append((name, tgt, 'import ok' if ok else 'import mismatch: %s' % iat.get(tgt)))
                elif name.startswith('??_C@') or name.startswith('$SG'):
                    sec = sym['section'] - 1
                    if sec >= 0 and o.sections[sec]['flags'] & 0x80:
                        # VC5 emits the empty string literal as an uninitialised (.bss) COMDAT: the
                        # literal is proven when the image bytes there are zero
                        n = o.sections[sec]['size']
                        ok = n > 0 and img(tgt, n) == bytes(n)
                        checks.append((name, tgt, 'literal ok (uninitialised)' if ok else 'literal differs'))
                        continue
                    lit = o.section_data(sec)[sym['value']:] if sec >= 0 else b''
                    lit = lit[:lit.find(b'\0') + 1] if b'\0' in lit else lit
                    ok = bool(lit) and img(tgt, len(lit)) == lit
                    checks.append((name, tgt, 'literal ok' if ok else 'literal differs'))
                else:
                    if tgt in libnames:
                        ok = lib_name_ok(libnames[tgt], name)
                        checks.append((name, tgt, 'library ok' if ok else 'library mismatch: %s' % '|'.join(libnames[tgt][:3])))
                        if not ok and not ((ob, fname) in ignore or fname in ignore):
                            # resolved below: an atlas library label is overridden only when this very
                            # symbol is a function of the verified objects located at the target
                            lib_mismatch.append((len(pending), len(checks) - 1, name, tgt))
                    elif (ob, fname) in ignore or fname in ignore:
                        # a declared 'ignore' copy (manifest): the linker kept another TU's compilation of
                        # this COMDAT, so the image code at this location was linked against that TU's
                        # symbols (e.g. its own compiler-generated $T constants); its targets are no
                        # evidence about this object's symbols and do not enter the bijection
                        checks.append((name, tgt, 'ignored copy: not bound'))
                    else:
                        checks.append((name, tgt, 'bind'))
                    # Intel's file-local .data1 and VC5's $T<n> literals are initialized FP pools.
                    # A bijective pool address alone cannot prove the scalar value used by the code
                    # (2026-12-17: three accepted VC5 bodies held a wrong constant).
                    # Preserve the address binding above and additionally compare the
                    # exact initialized bytes at every identified scalar read operand.
                    if (typ == 0x06 and va in fp_widths and fp_pool_symbol(sym, o.sections) and
                            not ((ob, fname) in ignore or fname in ignore)):
                        width = fp_widths[va]
                        sec = sym['section'] - 1
                        off = sym['value'] + inplace
                        lit = o.section_data(sec)[off:off + width] if sec >= 0 else b''
                        ok = len(lit) == width and img(tgt + inplace, width) == lit
                        checks.append((name, tgt + inplace, 'FP literal ok' if ok else
                                       'FP literal differs (%d bytes at operand +0x%x)' % (width, va)))
            pending.append({'obj': os.path.basename(objpath), 'func': fname, 'qfunc': qual(fname), 'size': len(data),
                            'rva': hex(where), 'raw_equal': raw_equal, 'checks': checks,
                            'unique_hit': len(hit_rvas) == 1, 'local_refs': local_refs,
                            'declared': expected.get((ob, fname)) == where,
                            'ignored': (ob, fname) in ignore or fname in ignore})
    # Duplicate COMDAT copies (module docstring): copies of one external function from several objects located
    # at one address, at least one of them referencing symbols local to its object. Only the copy declared at
    # that address can be the linked one; the others (all of them when not exactly one is declared) are
    # rejected as ambiguous and bind nothing.
    groups = collections.defaultdict(list)
    for k, p in enumerate(pending):
        if p['qfunc'] == p['func'] and not p['ignored']:
            groups[(p['func'], p['rva'])].append(k)
    rejected = {}
    for (fn, rva), ks in groups.items():
        if len({pending[k]['obj'] for k in ks}) < 2 or not any(pending[k]['local_refs'] for k in ks):
            continue
        declared = [k for k in ks if pending[k]['declared']]
        linked = declared[0] if len(declared) == 1 else None
        for k in ks:
            if k == linked:
                continue
            others = sorted(pending[j]['obj'] for j in ks if j != k)
            rejected[k] = ('duplicate COMDAT copy at %s, also emitted by %s; %s' % (
                rva, ', '.join(others),
                'the declared linked copy is %s' % pending[linked]['obj'] if linked is not None else
                'no single copy is declared at this address, so the linked copy is ambiguous'))
            pending[k]['checks'] = [(n, t, 'ambiguous copy: not bound' if w == 'bind' or w.startswith('library')
                                     else w) for n, t, w in pending[k]['checks']]
    for k, p in enumerate(pending):
        if k not in rejected:
            for name, tgt, what in p['checks']:
                if what == 'bind':
                    bindings[name].add(tgt)
    # Identical-COMDAT folding (link /OPT:ICF): several reconstructed functions may legitimately resolve
    # to one image function (e.g. empty functions). Accepted only when every symbol bound to the address
    # is a function of the verified objects that is itself located there with raw-equal bytes; the
    # binding is then reported as folded (identity of the shared body, not of one name).
    located = collections.defaultdict(set)
    for k, p in enumerate(pending):
        if p['raw_equal'] and k not in rejected and not p['ignored']:
            located[int(p['rva'], 16)].add(p['qfunc'])
    # A reference whose target the atlas labels as library code, while the referenced symbol is a function
    # of the verified objects located at that very address (raw-equal at its expected/unique location):
    # the atlas label is a library-matcher false positive (e.g. Client.exe 0xaa50, ci_GetLightColor,
    # labelled _strftime). The reference then enters the bijection like any other binding; the label is
    # reported, never silently accepted.
    for pi, ci, name, tgt in lib_mismatch:
        if pi not in rejected and name in located[tgt]:
            n, t, what = pending[pi]['checks'][ci]
            pending[pi]['checks'][ci] = (n, t, 'bind')
            pending[pi].setdefault('atlas_label_overridden', []).append(
                '%s at %s: atlas library label %s; own verified body located there' % (name, hex(tgt), what.split(': ', 1)[1]))
            bindings[name].add(tgt)
    owner = collections.defaultdict(set)
    for s, addrs in bindings.items():
        for a in addrs:
            owner[a].add(s)
    folded = {}
    # Folded empty functions: an image function that is a bare 'ret' / 'ret n' and is the proven location
    # of at least one reconstructed function may host further symbols that are not reconstructed (yet):
    # the linker folds only identical COMDATs, so their bodies are that empty body too. Accepted, and
    # reported per binding ('folded_empty'), when every other symbol bound there is located there.
    folded_empty = {}
    for a, syms in owner.items():
        if len(syms) > 1 and syms <= located[a]:
            folded[a] = sorted(syms)
        elif len(syms) > 1 and located[a] and (syms & located[a]):
            body = img(a, 3)
            if body[:1] == b'\xc3' or (body[:1] == b'\xc2' and len(body) == 3):
                folded[a] = sorted(syms)
                folded_empty[a] = sorted(syms - located[a])
    def assess(p, admitted):
        bad = []
        notes = []
        for name, tgt, what in p['checks']:
            if what == 'bind':
                if tgt in folded_empty and name in folded_empty[tgt] and len(bindings[name]) == 1:
                    notes.append('%s: folded empty body at %s with %s (not reconstructed; identical code by '
                                 'ICF)' % (name, hex(tgt), ', '.join(s for s in folded[tgt] if s != name)))
                    continue
                if len(bindings[name]) != 1 or (len(owner[tgt]) != 1 and tgt not in folded and tgt not in admitted
                                                 and name not in located[tgt]):
                    # a symbol whose own body is verified at the target stays proven even when other,
                    # unverified symbols resolve to the same (folded) code; those others are flagged
                    bad.append('%s: binding not bijective' % name)
            elif not (what.endswith('ok') or what == 'literal ok (uninitialised)' or what.startswith('ignored copy')):
                bad.append('%s: %s' % (name, what))
        return bad, notes

    admitted = {}
    if aliases:
        import coff_alias
        # Test each proposal against the original conflicts, never another alias.
        ordinary = results + [dict(p, problems=assess(p, {})[0]) for k, p in enumerate(pending)
                              if k not in rejected and not p['ignored']]
        for spec in aliases:
            if not any(os.path.basename(path) == spec['object'] for path, _ in loaded):
                continue  # partial build without this object
            proof = coff_alias.prove(pe, loaded, expected, ordinary, bindings, owner, spec, fp_literal_widths)
            start = int(spec['rva'], 16)
            coff_alias.require(all(start + spec['size'] <= a or a + x['contribution']['size'] <= start
                                   for a, x in admitted.items()), 'overlapping proposals')
            admitted[start] = proof
    for k, p in enumerate(pending):
        for key in ('local_refs', 'declared', 'ignored'):
            del p[key]
        if k in rejected:
            p['status'] = 'CONTENT_EQUIVALENT_AMBIGUOUS'
            p['problems'] = [rejected[k]]
            p['checks'] = [(n, hex(t) if t is not None else None, w) for n, t, w in p['checks']]
            results.append(p)
            continue
        bad, notes = assess(p, admitted)
        if notes:
            p['folded_empty'] = notes
        if bad:
            st = 'CODEGEN_EQUIVALENT'
        else:
            st = 'EXACT_MATCH' if p['raw_equal'] else 'FUNCTION_MATCH_STRICT'
        p['status'] = st
        p['problems'] = bad
        p['checks'] = [(n, hex(t) if t is not None else None, w) for n, t, w in p['checks']]
        results.append(p)
    ok1 = lambda s, a: len(owner[a]) == 1 or a in folded or a in admitted or s in located[a]
    bind_table = {s: hex(next(iter(a))) for s, a in bindings.items() if len(a) == 1 and ok1(s, next(iter(a)))}
    conflicts = {s: [hex(x) for x in a] for s, a in bindings.items() if len(a) != 1 or any(not ok1(s, x) for x in a)}
    if folded:
        bind_table['_folded'] = {hex(a): s for a, s in folded.items()}
    if folded_empty:
        bind_table['_folded_empty_unreconstructed'] = {hex(a): s for a, s in folded_empty.items()}
    if admitted:
        bind_table['_coff_aliases'] = {hex(a): proof for a, proof in admitted.items()}
    return results, bind_table, conflicts



def funclet_layout(image_path, objs, window, link_order=()):
    """Expected RVAs of the EH funclet sections (.text$x; named '<sec>#<n>' by verify) of a separately
    built library: funclets of one object are linked contiguously and 16-byte aligned, objects in library
    order (link_order: object base names) inside window (lo, hi). A funclet whose bytes are absent from
    the window belongs to a function that is not linked. Returns ({(obj, name): rva}, {(obj, name)})."""
    pe = pefile.PE(image_path, fast_load=True)
    ts = next(sec for sec in pe.sections if sec.Characteristics & 0x20)
    text = ts.get_data()[:ts.Misc_VirtualSize]
    tv = ts.VirtualAddress
    exp, absent = {}, set()
    lo = [n.lower() for n in link_order]

    def key(p):
        n = os.path.splitext(os.path.basename(p))[0].lower()
        return lo.index(n) if n in lo else 99

    def match_at(rva, data, mask):
        o0 = rva - tv
        return 0 <= o0 and o0 + len(data) <= len(text) and all(
            text[o0 + k] == data[k] for k in range(len(data)) if mask[k])
    cursor = window[0]
    for objpath in sorted(objs, key=key):
        o = coff.CoffObj(open(objpath, 'rb').read())
        ob = os.path.basename(objpath)
        first = True
        for i, sname, funcs, data, mask in patterns(o):
            if funcs:
                continue
            name = '%s#%d' % (sname, i + 1)
            here = (cursor + 15) & ~15
            if match_at(here, data, mask):
                exp[(ob, name)] = here
                cursor = here + len(data)
                first = False
                continue
            hits = [tv + h for h in find_all(text, data, mask, limit=64)]
            hits = [h for h in hits if window[0] <= h < window[1] and h % 16 == 0 and h >= cursor]
            if hits and first:
                exp[(ob, name)] = hits[0]
                cursor = hits[0] + len(data)
                first = False
            else:
                absent.add((ob, name))
    return exp, absent


def check_vtables(image_path, objs, located, module):
    """Verify the vtables (??_7...@6B@) the objects define: each is located in the image by its slots
    that point at already verified functions (unique placement required); then every slot must point at
    the verified address of its function. Returns [(vtable, rva | candidates | None, [(slot, sym, addr,
    ok | None)])]. This proves the identity of virtual functions, including folded ones. The vector
    deleting destructor ??_E of a class never allocated as an array is the scalar one (??_G) in VC5;
    CRT entries (__purecall) are taken from the inventory's library names or recognised by their bytes."""
    located = dict(located)
    for k, v in list(located.items()):
        if k.startswith('??_G'):
            located.setdefault('??_E' + k[4:], v)
    for rva, names in load_atlas_names(module).items():
        for nm in names:
            located.setdefault(nm if nm.startswith('_') else '_' + nm, rva)
    pe = pefile.PE(image_path, fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    rd = [sec for sec in pe.sections if not sec.Characteristics & 0x20 and sec.Characteristics & 0x40]
    out, seen = [], set()
    for objpath in objs:
        o = coff.CoffObj(open(objpath, 'rb').read())
        sym_by_index = {sy['index']: sy for sy in o.symbols}
        for sy in o.symbols:
            if not (sy['name'].startswith('??_7') and sy['section'] > 0) or sy['name'] in seen:
                continue
            seen.add(sy['name'])
            si = sy['section'] - 1
            slots = {}
            for va, symidx, typ in o.relocs(si):
                if typ == 0x06:
                    slots[(va - sy['value']) // 4] = sym_by_index[symidx]['name']
            n = max(slots) + 1 if slots else 0
            known = {k: located[v] for k, v in slots.items() if v in located}
            if not known:
                out.append((sy['name'], None, []))
                continue
            k0, a0 = next(iter(known.items()))
            pat = struct.pack('<I', base + a0)
            cands = []
            for sec in rd:
                blob = sec.get_data()
                pos = blob.find(pat)
                while pos != -1:
                    start = sec.VirtualAddress + pos - 4 * k0
                    try:
                        vals = struct.unpack('<%dI' % n, pe.get_data(start, 4 * n))
                    except Exception:
                        vals = None
                    if vals and all(vals[k] - base == a for k, a in known.items()):
                        cands.append((start, vals))
                    pos = blob.find(pat, pos + 1)
            if len(cands) != 1:
                out.append((sy['name'], [hex(c[0]) for c in cands], []))
                continue
            start, vals = cands[0]
            rows = []
            for k in range(n):
                sym = slots.get(k)
                addr = vals[k] - base
                if sym == '__purecall' and sym not in located:
                    # VC5 CRT _purecall: push 19h; call _amsg_exit; add esp,4; ret (R6025)
                    b = pe.get_data(addr, 11)
                    rows.append((k, sym, hex(addr), b[:3] == b'\x6a\x19\xe8' and b[7:] == b'\x83\xc4\x04\xc3'))
                    continue
                rows.append((k, sym, hex(addr), (located.get(sym) == addr) if sym in located else None))
            out.append((sy['name'], hex(start), rows))
    return out

def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('image'); ap.add_argument('module'); ap.add_argument('objs', nargs='+')
    ap.add_argument('--json')
    a = ap.parse_args(argv)
    import suites
    man = suites.manifest('engine', suites.ROOT)
    expected = {}
    for tu in man['translation_units']:
        ob = os.path.splitext(os.path.basename(tu['source']))[0] + '.obj'
        for fn, rv in tu.get('functions', {}).get(a.module, {}).items():
            expected[(ob, fn)] = int(rv, 16)
    res, binds, conf = verify(a.image, a.module, a.objs, expected)
    c = collections.Counter(); b = collections.Counter()
    for r in res:
        c[r['status']] += 1; b[r['status']] += r['size']
    print('%s: %s' % (a.module, dict(b)))
    for r in res:
        print('  %-30s %-28s %s %s' % (r['status'], r['func'][:28], r.get('rva', r.get('hits')), '; '.join(r.get('problems', []))[:120]))
    if conf:
        print('binding conflicts:', conf)
    if a.json:
        json.dump({'module': a.module, 'results': res, 'bindings': binds, 'conflicts': conf}, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main(sys.argv[1:])
