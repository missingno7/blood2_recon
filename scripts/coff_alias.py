"""Verify an initialized COFF contribution before admitting two local names.

The manifest selects a question. Derive placement, owners, inbound and outbound
references from the image and the complete verifier input, without trusting the
requested address or an alias record from an earlier build.
"""
import collections
import hashlib
import os
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32, CS_OP_MEM
from capstone.x86_const import X86_REG_FS

import objmatch


def require(ok, message):
    if not ok:
        raise ValueError('COFF alias: ' + message)


def highlow(pe):
    """Read the raw PE directory. Some readers suppress duplicate entries."""
    directory = pe.OPTIONAL_HEADER.DATA_DIRECTORY[5]
    data = pe.get_data(directory.VirtualAddress, directory.Size) if directory.Size else b''
    require(len(data) == directory.Size and bool(directory.Size) == bool(directory.VirtualAddress),
            'truncated relocation directory')
    sites = collections.Counter()
    pos = 0
    while pos < len(data):
        require(pos + 8 <= len(data), 'truncated relocation header')
        page, length = struct.unpack_from('<II', data, pos)
        require(not page % 4096 and 8 <= length <= len(data)-pos and not length % 2, 'invalid block')
        for (entry,) in struct.iter_unpack('<H', data[pos+8:pos+length]):
            kind = entry >> 12
            require(kind in (0, 3), 'unsupported PE fixup')
            if kind:
                sites[page + (entry & 4095)] += 1
        pos += length
    require(all(n == 1 for n in sites.values()), 'repeated HIGHLOW')
    return sites


def exception_offsets(obj, i, body, native):
    """The absolute __except_list equate resolves to FS:[0], never ImageBase + 0."""
    symbols = {s['index'] for s in obj.symbols if s['name'] == '__except_list' and
               s['class'] == 2 and s['section'] == s['value'] == 0}
    sites = {off for off, idx, typ in obj.relocs(i) if idx in symbols and typ == 6 and
             body[off:off+4] == native[off:off+4] == bytes(4)}
    if not sites:
        return set()
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = True
    return {ins.address + ins.disp_offset for ins in md.disasm(body, 0)
            if ins.mnemonic == 'mov' and ins.disp_size == 4 and ins.address + ins.disp_offset in sites
            and any(op.type == CS_OP_MEM and op.size == 4 and op.mem.segment == X86_REG_FS and
                    not op.mem.base and not op.mem.index for op in ins.operands)}


def fixups(obj, i):
    symbols = {s['index']: s for s in obj.symbols}
    data = obj.section_data(i)
    occupied = set()
    for off, idx, kind in obj.relocs(i):
        require(idx in symbols and kind in (6, 20) and 0 <= off <= len(data)-4 and
                not occupied.intersection(range(off, off+4)), 'invalid or repeated COFF fixup')
        occupied.update(range(off, off+4))
        sym = symbols[idx]
        yield off, sym, kind, sym['value'] + struct.unpack_from('<I', data, off)[0]


def unique_place(pe, raw, alignment, patches, sites):
    """Search all initialized sections, including fill and all four bytes of every pointer."""
    places = []
    prefix = min(4, min(patches, default=len(raw)))
    required = {off: 1 for off in patches}
    for s in pe.sections:
        if not s.Characteristics & 0x40:
            continue
        data = s.get_data()[:s.Misc_VirtualSize]
        first = s.VirtualAddress
        for p in range(-first % alignment, len(data)-len(raw)+1, alignment):
            # First unpatched bytes are a filter only. Do not truncate the search.
            if data[p:p+prefix] != raw[:prefix]:
                continue
            start = first + p
            if {r-start: sites[r] for r in range(start-3, start+len(raw)) if r in sites} != required:
                continue
            buf = bytearray(raw)
            for off, (internal, target) in patches.items():
                address = pe.OPTIONAL_HEADER.ImageBase + target + (start if internal else 0)
                struct.pack_into('<I', buf, off, address)
            if data[p:p+len(raw)] == buf:
                places.append(start)
    require(len(places) == 1, 'expected one full initialized placement, got %d' % len(places))
    return places[0]


def check_owners(loaded, bindings, ob, pool, start, size):
    """Include other bound data sections whose bases precede the proposed extent."""
    for path, obj in loaded:
        owner = os.path.basename(path)
        for sym in obj.symbols:
            i = sym['section'] - 1
            if i < 0 or not obj.sections[i]['flags'] & 0xc0 or (ob, pool) == (owner, i):
                continue
            name = sym['name']
            if sym['class'] == 3:
                qualified = owner + '!' + name
                if not name.startswith('.') or qualified in bindings:
                    name = qualified
            for target in bindings.get(name, ()):
                base = target - sym['value']
                require(base + obj.sections[i]['size'] <= start or base >= start+size,
                        'overlapping data owner ' + owner)


def prove(pe, loaded, expected, rows, bindings, owner, spec, widths):
    """Prove the alias against ordinary pre-admission results in this image only."""
    ob, pool = spec['object'], spec['section'] - 1
    objs = [o for path, o in loaded if os.path.basename(path) == ob]
    require(len(objs) == 1 and 0 <= pool < len(objs[0].sections), 'ambiguous object or section')
    obj = objs[0]
    s = obj.sections[pool]
    raw = obj.section_data(pool)
    align_code = (s['flags'] >> 20) & 15
    require(s['flags'] & 0xe0 == 0x40 and 1 <= align_code <= 14 and
            len(raw) == s['size'] == spec['size'] > 0, 'not a complete initialized contribution')
    alignment = 1 << (align_code-1)
    require(spec['offset'] == 0 and len(raw) % alignment == 0, 'unsupported offset or alignment')
    locals_ = [sym for sym in obj.symbols if sym['section'] == pool+1]
    names = sorted(sym['name'] for sym in locals_ if sym['value'] == 0)
    require(names == spec['names'] and len(set(names)) == len(names) == 2 and s['name'] in names and
            any(sym['name'] == s['name'] and sym['naux'] == 1 for sym in locals_) and
            all(sym['class'] == 3 and sym['type'] == 0 for sym in locals_) and
            sum(sym['name'] in names for sym in obj.symbols) == 2, 'not two unique local names at one offset')
    qualified = {ob + '!' + n for n in names}
    fixes = list(fixups(obj, pool))
    require(fixes and all(t == 6 and sym['class'] == 3 and 0 < sym['section'] <= len(obj.sections)
                          for _, sym, t, _ in fixes), 'nonlocal or unsupported data reference')
    targets = {sym['section']-1 for _, sym, _, _ in fixes} - {pool}
    local_indices = {sym['index'] for sym in locals_}
    consumers = {i for i in range(len(obj.sections)) if i != pool and
                 any(idx in local_indices for _, idx, _ in obj.relocs(i))}
    sites = highlow(pe)
    by_name = {r['func']: r for r in rows if r['obj'] == ob}
    require(len(by_name) == sum(r['obj'] == ob for r in rows), 'ambiguous code identity')
    entries = [(rv, k) for k, rv in expected.items() if isinstance(k, tuple)]
    allowed = {n + ': binding not bijective' for n in qualified}
    code = {}
    unproved = {}
    refs = []
    for i, _, funcs, body, mask in objmatch.patterns(obj):
        if i not in consumers | targets:
            continue
        require(funcs, 'anonymous contribution reader')
        rels = list(fixups(obj, i))
        uses = [r for r in rels if r[1]['section'] == pool+1]
        consumers.discard(i)
        name = funcs[0][0]
        rv = expected.get((ob, name))
        row = by_name.get(name)
        require(rv and row and funcs[0][1] == 0 and len(body) == obj.sections[i]['size'],
                'missing reader or unwind owner')
        original = pe.get_data(rv, len(body))
        matched = row.get('raw_equal') and row.get('rva') == hex(rv)
        if matched:
            require(set(row['problems']) <= allowed and len(original) == len(body) and
                    all(x == y for x, y, keep in zip(body, original, mask) if keep),
                    'unverified reader or unwind target')
            require(not any(r is not row and r.get('rva') and int(r['rva'], 16) < rv+len(body)
                            and rv < int(r['rva'], 16)+r['size'] for r in rows),
                    'second code owner')
            absolute = {p for p, _, t, _ in rels if t == 6} - exception_offsets(obj, i, body, original)
            require({p-rv for p in sites if rv-3 <= p < rv+len(body)} == absolute, 'code fixup mismatch')
            code[i] = name, rv, body
        else:
            # A divergent body cannot certify an operand or gain credit. Its independent
            # native reads still have to belong to this TU and account for every addend.
            stops = [v for v, _ in entries if v > rv]
            stops.extend(int(r['rva'], 16) for r in rows if r.get('rva') and int(r['rva'], 16) > rv)
            end = min(stops, default=0)
            require(row['status'] == 'UNPROVEN' and row.get('expected') == hex(rv) and
                    i not in targets and end > rv and len([k for v, k in entries if v == rv]) == 1 and
                    not any(r.get('rva') and int(r['rva'], 16) < end and rv < int(r['rva'], 16)+r['size']
                            for r in rows), 'ambiguous native reader')
            unproved[name] = (rv, end, widths(pe.get_data(rv, end-rv)))
        fp = widths(body)
        for p, sym, kind, add in uses:
            width = fp.get(p)
            require(kind == 6 and 0 <= add < len(raw) and add + (width or 0) <= len(raw) and
                    (width or (matched and sym['name'] != s['name'] and add == sym['value'] and
                               any(ins.address == p-1 and ins.size == 5 and ins.bytes[0] == 0xb8
                                   for ins in Cs(CS_ARCH_X86, CS_MODE_32).disasm(body, 0)))),
                    'invalid inbound operand, width or addend')
            refs.append((name, rv+p, sym['name'], sym['value'], add, width, bool(matched)))
    require(not consumers and targets and targets <= code.keys() and any(r[5] for r in refs if r[6]),
            'unaccounted references or missing code anchors')
    patches = {}
    outgoing = []
    for p, sym, _, add in fixes:
        idx = sym['section']-1
        if idx == pool:
            require(add < len(raw), 'self reference out of bounds')
            patches[p] = True, add
            outgoing.append([p, sym['name'], add])
        else:
            name, rv, body = code[idx]
            require(any(ins.address == add for ins in Cs(CS_ARCH_X86, CS_MODE_32).disasm(body, 0)),
                    'unwind target is not an instruction')
            patches[p] = False, rv+add
            outgoing.append([p, name, add, hex(rv+add)])
    start = unique_place(pe, raw, alignment, patches, sites)
    end = start + len(raw)
    require(spec['rva'] == hex(start) and spec['sha256'] == hashlib.sha256(pe.get_data(start, len(raw))).hexdigest(),
            'shifted or stale initialized contribution')
    check_owners(loaded, bindings, ob, pool, start, len(raw))
    require(owner.get(start) == qualified and all(bindings.get(n) == {start} for n in qualified),
            'second owner or inconsistent alias')
    known = collections.defaultdict(set)
    exact = {}
    divergent = collections.Counter()
    for name, site, label, value, add, width, matched in refs:
        if not matched:
            divergent[name, add, width] += 1
            continue
        q = ob + '!' + label
        require(bindings.get(q) == {start+value} and site not in exact and sites[site] == 1 and
                (q, start+value, 'bind') in by_name[name]['checks'], 'unbound or repeated reader')
        known[start+value].add(q)
        exact[site] = add
    require(known[start] == qualified and all(known[v] == ns for v, ns in owner.items() if start <= v < end),
            'competing owner inside contribution')
    inbound = []
    for site in sorted(sites):
        target = pe.get_dword_at_rva(site)
        if target is None or not start <= target - pe.OPTIONAL_HEADER.ImageBase < end:
            continue
        add = target - pe.OPTIONAL_HEADER.ImageBase - start
        if start <= site < end:
            require(patches.get(site-start) == (True, add), 'bad self pointer')
        elif site in exact:
            require(exact.pop(site) == add, 'incorrect reader addend')
        else:
            readers = [(n, fp.get(site-rv)) for n, (rv, stop, fp) in unproved.items() if rv <= site < stop]
            require(len(readers) == 1 and readers[0][1], 'unowned native reference')
            name, width = readers[0]
            divergent[name, add, width] -= 1
            inbound.append([name, hex(site), add, width])
    require(not exact and not any(divergent.values()), 'missing reference or unmatched native addend')
    return dict(contribution=spec, alignment=alignment, fixups=outgoing,
                readers=[list(r) for r in refs], unmatched_native_reads=inbound)
