"""Evidence for a promote-only correction delta. No verifier result is edited here.

The proposal pins the old interpretation independently of the current emitted row.
A baseline and two fresh builds decide the result. See docs/CORRECTIONS.md.
"""
import collections
import json
import os
import re
import struct
from pathlib import Path

import agentlib as A
import coff
import coff_alias
import discarded
import ledgercheck as L
import objmatch
import pefile


def require(ok, message):
    if not ok:
        raise ValueError('Correction: ' + message)


def addr(value):
    require(isinstance(value, str) and re.fullmatch('0x[0-9a-f]+', value) and
            hex(int(value, 16)) == value and 0 < int(value, 16) < 2**32, 'invalid RVA %r' % value)
    return int(value, 16)


def fact(row):
    return [row['status'], row.get('rva'), row['size']] if row else None


def key(edit, side):
    return edit['module'], edit[side]['object'], edit[side]['symbol']


def check_submission(unit, submission, scope, patch):
    """Revalidate the frozen candidate before compiling. apply_edits checks patch preimages."""
    value = unit['value']
    require(value.get('candidate_sha256') == A.sha(submission), 'wrong candidate bytes')
    edited = {e['file'] for e in json.loads(submission)['edits']} if patch else {A.tu_text_path(scope['tus'][0])}
    for op in unit['corrections']:
        if 'discarded' in op:
            require({w['file'] for w in op['discarded']['source']} == edited,
                    'every edited file needs its own source witness: ' + ', '.join(sorted(edited)))
    if patch:
        require('source_sha256' not in value, 'patch preimages belong in base_sha256')
        return
    rel = A.tu_text_path(scope['tus'][0])
    prior = A.sha((A.ROOT / rel).read_bytes())
    if 'source_sha256' in value or 'revalidation' in unit:
        # A v1 metadata-only winner pins the source itself. Never let an older
        # whole-file winner silently undo an intervening edit on a new parent.
        require(value.get('source_sha256', value['candidate_sha256']) == prior,
                'changed or unpinned source preimage for ' + rel)


def _identity(man, module, side):
    require(isinstance(side, dict) and set(side) == {'tu', 'object', 'symbol', 'fact', 'row'},
            'need exact TU, object, symbol, fact and row')
    t = A._delta_tu(man, side['tu'], 'correct')
    require(A.tu_key(t) == A.migrate_tu_key(side['tu']) and A.tu_obj(t) == side['object'] and module in t['modules'],
            'wrong TU, object or image')
    s, f = side['symbol'], side['fact']
    require(isinstance(s, str) and s.strip() and '!' not in s and not s.startswith('re:') and
            L.stable_symbol(module, side['object'], s) == s, 'use one exact emitted symbol')
    if f is not None:
        require(isinstance(f, list) and len(f) == 3 and f[0] in A.TU_FACTS and
                isinstance(f[1], str) and '!' not in f[1] and not f[1].startswith('re:') and
                (f[1] == s or (A.SUITE == 'renderer' and A.symbol_matches(f[1], s))),
                'invalid or unrelated manifest fact')
        if f[0] == 'functions':
            addr(f[2])
        else:
            require(f[2] is None, 'classification has no RVA')
    return t


def _facts(t, m, symbol):
    result = []
    for field in A.TU_FACTS:
        values = t.get(field, {}).get(m, {})
        for name in values:
            if name == symbol or (A.SUITE == 'renderer' and A.symbol_matches(name, symbol)):
                result.append([field, name, values[name] if field == 'functions' else None])
    require(len(result) <= 1, 'overlapping manifest aliases for ' + symbol)
    return result[0] if result else None


def add_alias(cfg, obj, spec, replaces=None):
    """Add one proposed coff_aliases entry of OBJ to a module's settings. The verifier proves it in every build.
    `replaces` names the pair of the current entry of the same contribution, which then only changes its names."""
    require(isinstance(spec, dict) and set(spec) == {'object', 'section', 'offset', 'names', 'rva', 'size', 'sha256'}
            and spec['object'] == obj and type(spec['section']) is int and spec['section'] > 0
            and type(spec['offset']) is int and spec['offset'] == 0 and type(spec['size']) is int
            and 0 < spec['size'] < 2**32-addr(spec['rva']) and isinstance(spec['names'], list)
            and len(spec['names']) == 2 and all(isinstance(n, str) and n and '!' not in n for n in spec['names'])
            and spec['names'] == sorted(set(spec['names'])) and re.fullmatch('[a-f0-9]{64}', spec['sha256']),
            'invalid alias identity')
    entries = cfg.setdefault('coff_aliases', [])
    if replaces is not None:
        old = dict(spec, names=replaces)
        require(old != spec and entries.count(old) == 1, 'no such alias entry to replace')
        entries.remove(old)
    require(not any(x['object'] == obj and x['section'] == spec['section'] or
                    addr(spec['rva']) < addr(x['rva'])+x['size'] and addr(x['rva']) < addr(spec['rva'])+spec['size']
                    for x in entries), 'duplicate or overlapping alias')
    entries.append(spec)


def apply_op(man, op, report, number):
    """Compare-and-swap a single fact on the manifest copy inside apply_delta."""
    fields = {'op', 'module', 'old', 'new', 'accepted', 'reason', 'evidence'}
    require(isinstance(op, dict) and fields <= set(op) <= fields | {'classification', 'alias', 'discarded'} and
            op['op'] == 'correct' and isinstance(op['reason'], str) and op['reason'].strip() and
            isinstance(op['evidence'], dict), 'incomplete or mixed correction op')
    m, old, new = op['module'], op['old'], op['new']
    src, dst = _identity(man, m, old), _identity(man, m, new)
    changes = report.setdefault('corrections', [])
    a, b = key(op, 'old'), key(op, 'new')
    require(not any({a, b} & {key(x, 'old'), key(x, 'new')} for x in changes), 'duplicate or chained identity')
    require(_facts(src, m, a[2]) == old['fact'], 'stale old manifest fact')
    require(old != new or 'classification' in op or
            op['accepted'] is not None and op['accepted'] != old['row'], 'no change')
    if a != b:
        require(_facts(dst, m, b[2]) is None, 'destination already declared')
        if a[2] != b[2]:
            # Use the same source-definition check as rename_functions.
            report['renamed'].append(dict(op=number, tu=A.tu_key(dst), obj=b[1],
                                          renames={a[2]: b[2]}, modules=[m]))
    if (old['fact'] and old['fact'][0] == 'ignore' and new['fact'] and new['fact'][0] == 'functions'
            and any(new['fact'][2] in t.get('functions', {}).get(m, {}).values()
                    for t in man['translation_units'])):
        # Reuse the ordinary delta's duplicate-RVA accounting and inert-key check.
        # The shared location is provisional until Review.fold proves every owner.
        rv = new['fact'][2]
        require(a == b and not op['accepted'] and set(op) == fields and
                old['row'] and old['row'][0] == 'IGNORED' and old['row'][1] in (None, rv) and
                new['row'] == ['EXACT_MATCH', rv, old['row'][2]] and
                op['evidence'].get('idiom') == 'coff-section' and op['evidence'].get('caller') and
                not any(e['module'] == m and rv in e['functions'].values() for e in report['folded']),
                'fold requires one ignored copy, unchanged size and an independent caller')
        report['folded'].append(dict(op=number, module=m, obj=b[1], tu=new['tu'],
                                     functions={new['fact'][1]: rv}))
    if old['fact'] != new['fact'] or src is not dst:
        if old['fact']:
            field, name, _ = old['fact']
            vals = src[field][m]
            if field == 'functions':
                del vals[name]
            else:
                vals.remove(name)
        if new['fact']:
            field, name, rv = new['fact']
            vals = dst.setdefault(field, {}).setdefault(m, {} if rv else [])
            require(name not in vals, 'duplicate destination fact')
            if rv:
                vals[name] = rv
            else:
                vals.append(name)
    if 'classification' in op:
        require(not any(x['module'] == m and x.get('classification', {}).get('rva') ==
                        op['classification'].get('rva') for x in changes), 'duplicate classification')
        classify(man['modules'][m], m, op['classification'])
    if 'discarded' in op:
        spec = op['discarded']
        require(set(op) == fields | {'discarded'} and a == b and old['tu'] == new['tu'] and old['fact'] is new['fact'] is None and
                op['accepted'] and op['accepted'] == old['row'] and old['row'][0] in A.STRICT and
                new['row'] and new['row'][:2] == ['UNPROVEN', None] and
                op['evidence'].get('idiom') == 'coff-section' and op['evidence'].get('caller') is None,
                'a discarded copy keeps its identity and changes from strict to UNPROVEN, nothing else')
        require(isinstance(spec, dict) and set(spec) == {'source'} and isinstance(spec['source'], list) and spec['source'] and
                all(isinstance(w, dict) and set(w) == {'file', 'change', 'witness'} and
                    all(isinstance(v, str) and v.strip() for v in w.values()) for w in spec['source']),
                'a discarded copy needs file, change and witness of every source edit')
    if 'alias' in op:
        spec = op['alias']
        require(A.SUITE == 'renderer' and 'classification' not in op and not op['accepted'] and
                old['row'] and old['row'][0] == 'CODEGEN_EQUIVALENT' and
                new == dict(old, row=['EXACT_MATCH', *old['row'][1:]]) and
                op['evidence'].get('idiom') == 'coff-section' and op['evidence'].get('caller') is None,
                'alias must resolve a binding alone')
        add_alias(man['modules'][m], a[1], spec)
    changes.append(op)
    return src, dst


LIBRARY_STATES = ('FIRST_PARTY_LIBRARY', 'THIRD_PARTY_EXTERNAL')
# VC5 SP3, also pinned by pecompare._fixed_coff_literals.
VC5_LIBCMT_SHA = '200eb3e8aa6744fdd6dc1726911e16c58ee4d25b338f4677e8621f334aa280b3'
# Intel C++ 3.0 math library of the renderers (/MT).
ICL3_LIBMMT_SHA = '0202864c943246370cae0a79d43133e4a8eaa17168cc481424a9840b9e840723'
DX5_DINPUT_SHA = '4164d8a8f4f866d0826f24a2a1a80819836c08e5a5b1fa07614c286f2285d211'
STDLITH_SHA = '573722d210017b88da616765e9caf3012858619fbc851ed894b47185913b0fee'
INVENTORY_FILL = b'\xcc'
# DirectX 5 dinput.h DEFINE_GUID values share the last 12 bytes.
DINPUT_GUIDS = dict(zip(
    ('XAxis', 'YAxis', 'ZAxis', 'RxAxis', 'RyAxis', 'RzAxis', 'Slider', 'POV'),
    (0xa36d02e0, 0xa36d02e1, 0xa36d02e2, 0xa36d02f4, 0xa36d02f5, 0xa36d02e3, 0xa36d02e4, 0xa36d02f2)))


def classify(cfg, module, change, inventory=None):
    """Change the attribution used for inventory/coverage, never the verifier's library bindings."""
    require(isinstance(change, dict) and set(change) == {'rva', 'size', 'old', 'new'}, 'bad classification')
    rva = change['rva']
    addr(rva)
    if inventory is None:
        inventory = json.loads(Path(A.suites.input_path('analysis/engine_functions.json')).read_bytes())['functions']
    rows = [r for r in inventory if r['module'] == module and r['rva'] == rva]
    require(len(rows) == 1 and rows[0]['size'] == change['size'] and
            A.suites.inventory_state(rows[0], cfg) == change['old'], 'stale inventory attribution')
    require(change['new'] in LIBRARY_STATES + ('SYMBOLS_ONLY', 'UNKNOWN') and
            (change['new'] in LIBRARY_STATES or change['old'] in LIBRARY_STATES) and
            change['new'] != change['old'], 'bad new classification')
    cfg.setdefault('classifications', {})[rva] = dict(size=change['size'], state=change['new'])


class Native:
    """Read-only PE observations. Near-transfer scans are leads until tied to a strict COFF site."""
    def __init__(self, path):
        data = Path(path).read_bytes()
        self.sha = A.sha(data)
        self.pe = pefile.PE(data=data)
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        # A missing or unreadable table alone is not evidence of a fixed image.
        dirs = getattr(self.pe.OPTIONAL_HEADER, 'DATA_DIRECTORY', ())
        self.fixed = bool(len(dirs) > 5 and not dirs[5].VirtualAddress and not dirs[5].Size
                          and self.pe.FILE_HEADER.Characteristics & 1)
        self.code = [s for s in self.pe.sections if s.Characteristics & 0x20]
        self.highlow = set()
        self.refs = collections.defaultdict(list)
        if len(dirs) > 5:
            self.highlow = set(coff_alias.highlow(self.pe))
        for site in sorted(self.highlow):
            target = self.pe.get_dword_at_rva(site) - self.base
            self.refs[target].append(['HIGHLOW', hex(site)])
        for section in self.code:
            text = section.get_data()[:section.Misc_VirtualSize]
            for match in re.finditer(b'[\xe8\xe9]', text):
                i = match.start()
                if i + 5 <= len(text):
                    site = section.VirtualAddress + i
                    target = (site + 5 + struct.unpack_from('<i', text, i+1)[0]) & 0xffffffff
                    self.refs[target].append(['E8' if text[i] == 232 else 'E9', hex(site)])
        for sym in getattr(getattr(self.pe, 'DIRECTORY_ENTRY_EXPORT', None), 'symbols', []):
            self.refs[sym.address].append(['export', sym.name.decode('latin1') if sym.name else str(sym.ordinal)])

    def span(self, start, size, entries):
        require(type(size) is int and size > 0 and any(s.VirtualAddress <= start and
                start + size <= s.VirtualAddress + min(s.Misc_VirtualSize, s.SizeOfRawData) for s in self.code),
                'evidence span outside code')
        data = self.pe.get_data(start, size)
        return dict(image_sha256=self.sha, rva=hex(start), size=size, sha256=A.sha(data),
                    prefix=data[:16].hex(), suffix=data[-16:].hex(),
                    highlow=[hex(x) for x in sorted(self.highlow) if start <= x < start + size],
                    references={hex(x): self.refs[x] for x in sorted(set(entries) | {start, start + size})})


def section(build, k):
    module, obj, symbol = k
    o = coff.CoffObj(Path(build['objects'][module][obj]).read_bytes())
    hits = [(o, i, fs, data, mask) for i, name, fs, data, mask in objmatch.patterns(o)
            if (fs[0][0] if fs else '%s#%d' % (name, i+1)) == symbol]
    require(len(hits) == 1, 'expected one complete COFF section for %r' % (k,))
    return hits[0]


def check_section(native, start, size, sec, *, require_pe_sites=False):
    o, i, fs, data, mask = sec
    require(len(data) == size and (not fs or fs[0][1] == 0), 'trimmed or shifted COFF section')
    image = native.pe.get_data(start, size)
    require(len(image) == size and all(a == b for a, b, keep in zip(image, data, mask) if keep),
            'COFF bytes differ from oracle')
    sites = set()
    absolute = set()
    for off, _, typ in o.relocs(i):
        require(typ in (6, 20) and 0 <= off <= size - 4 and not sites.intersection(range(off, off+4)),
                'unsupported or overlapping COFF fixup')
        sites.update(range(off, off+4))
        if typ == 6:
            absolute.add(start + off)
    require(sites == {j for j, keep in enumerate(mask) if not keep}, 'unexplained masked bytes')
    if native.highlow or require_pe_sites:
        absolute -= {start+p for p in coff_alias.exception_offsets(o, i, data, image)}
        require(absolute == {x for x in native.highlow if start-3 <= x < start + size}, 'PE/COFF fixups disagree')


def section_identity(sec):
    o, i, _, data, _ = sec
    names = {s['index']: s['name'] for s in o.symbols}
    return dict(code_sha256=A.sha(data), relocations_sha256=A.digest(
        [(off, names[idx], typ) for off, idx, typ in o.relocs(i)]))


STUB = bytes.fromhex('8b4424048b5424088b4c240c')


def dual_entry(o, i, fs, data):
    if len(fs) != 2 or '.@@' not in fs[1][0]:
        return None
    (public, zero, end), (local, offset, stop) = fs
    syms = {(s['name'], s['value'], s['class']) for s in o.symbols
            if s['section'] == i+1 and s['type'] == 32}
    first = next((cls for name, pos, cls in syms if (name, pos) == (public, 0)), None)
    require(zero == 0 and end == offset and stop == len(data) and offset in (4, 8, 12) and
            local == public.replace('@@', '.@@', 1) and data[:offset] == STUB[:offset] and
            first in (2, 3) and syms == {(public, 0, first), (local, offset, 3)}, 'unexpected ICL dual-entry shape')
    return offset, first


def icl_cases(build, accepted, man):
    """Every comparable accepted section, including uniquely discovered rows without locators."""
    tus = {(m, A.tu_obj(t)): t for t in man['translation_units'] for m in t['modules']}
    cases = []
    rows = L.rows(build['status'])
    for m in sorted(man['modules']):
        for ob, path in sorted(build['objects'][m].items()):
            o = coff.CoffObj(Path(path).read_bytes())
            for i, _, fs, data, _ in objmatch.patterns(o):
                if not fs:
                    continue
                k = m, ob, fs[0][0]
                if k not in accepted:
                    continue
                shape = dual_entry(o, i, fs, data)
                if shape is None:
                    continue
                offset, first = shape
                row = rows[k]
                rv = row['rva']
                loc = _facts(tus[m, ob], m, k[2])
                binding = build['status'][m]['bindings'].get(ob + '!' + fs[1][0])
                require(fact(row) == fact(accepted[k]) and row['size'] == len(data) and
                        (loc and loc[2] == rv or not loc and row['unique_hit']) and
                        binding in (None, hex(addr(rv)+offset)), 'inconsistent ICL comparison row')
                cases.append([m, ob, k[2], rv, len(data), offset, first, loc[1] if loc else None, binding])
    return sorted(cases)


def witness(build, rows, module, spec, symbol, target, native=None):
    """Require a strict caller AND the actual REL32/DIR32 relocation (no guessed E8 in data)."""
    require(isinstance(spec, list) and len(spec) == 3, 'need caller object, symbol and operand RVA')
    ob, name, site = spec
    k = module, ob, name
    row = rows.get(k, {})
    require(row.get('status') in A.STRICT and row.get('raw_equal') and not row.get('problems'),
            'caller is not strict')
    sec = section(build, k)
    o, i, _, data, _ = sec
    off = addr(site) - addr(row['rva'])
    require(0 <= off <= len(data)-4, 'caller operand outside section')
    fixes = [(idx, typ) for pos, idx, typ in o.relocs(i) if pos == off]
    require(len(fixes) == 1 and data[off:off+4] == bytes(4), 'missing caller fixup or nonzero addend')
    idx, typ = fixes[0]
    sym = next(s for s in o.symbols if s['index'] == idx)
    qname = (ob + '!' if sym['class'] == 3 else '') + sym['name']
    require(qname == symbol and [qname, hex(target), 'bind'] in row['checks'] and
            build['status'][module]['bindings'].get(qname) == hex(target), 'caller identity or binding mismatch')
    if typ == 20 and off > 0 and data[off-1] in (232, 233):
        return ['E8' if data[off-1] == 232 else 'E9', hex(addr(site)-1)]
    require(typ == 6, 'not a direct transfer or absolute reference')
    if native is not None and native.fixed:
        check_section(native, addr(row['rva']), row['size'], sec)
        operand = native.pe.get_data(addr(site), 4)
        require(not native.highlow and len(operand) == 4 and
                int.from_bytes(operand, 'little') == native.base + target and
                sym['class'] in (2, 3) and (sym['class'] != 3 or
                (sym['section'] > 0 and sym['type'] == 32 and sym['value'] == 0 and
                 [s for s in o.symbols if s['name'] == sym['name']] == [sym])),
                'fixed DIR32 operand or linkage mismatch')
        return ['FIXED_DIR32', site, operand.hex(), qname]
    return ['HIGHLOW', site]


def comdat_definition(native, start, size, sec, name):
    """Whole external IMAGE_COMDAT_SELECT_ANY including padding and COFF addends."""
    check_section(native, start, size, sec)
    return comdat_shape(size, sec, name)


def comdat_shape(size, sec, name):
    """The section is one external select-any COMDAT. Says nothing about the original bytes."""
    o, i, fs, data, _ = sec
    header = o.sections[i]
    symbols = [s for s in o.symbols if s['section'] == i+1]
    defs = [s for s in symbols if s['name'] == header['name'] and s['class'] == 3 and
            s['value'] == s['type'] == 0 and s['naux'] == 1]
    require(header['flags'] & 0x1000 and len(defs) == 1 and len(symbols) == 2 and
            fs == [(name, 0, size)] and header['size'] == size and
            any(s['name'] == name and s['class'] == 2 and s['type'] == 32 and s['value'] == 0
                for s in symbols), 'not a single external COMDAT')
    # The COFF section-definition auxiliary record follows its symbol table entry.
    aux = struct.unpack_from('<I', o.data, 8)[0] + (defs[0]['index'] + 1) * 18
    length, count, selection = struct.unpack_from('<IH8xB', o.data, aux)
    require(selection == 2 and length == size and count == len(o.relocs(i)), 'wrong COMDAT selection or extent')
    by_index = {s['index']: s for s in o.symbols}
    for _, idx, _ in o.relocs(i):
        require(by_index[idx]['class'] == 2, 'local COMDAT target')
    require(not any(idx == defs[0]['index'] for j in range(len(o.sections))
                    for _, idx, _ in o.relocs(j)), 'local reference to COMDAT section')
    return dict(selection=selection, flags=header['flags'], **section_identity(sec))


def comdat_copy(native, start, size, sec, row):
    """A strict definition also proves the resolved outgoing edges."""
    require(row['qfunc'] == row['func'] and row['raw_equal'] and not row['problems'] and
            _extent(row) == (start, size), 'not a strict external COMDAT')
    return dict(checks=row['checks'], **comdat_definition(native, start, size, sec, row['func']))


def incoming(status, name, rva):
    """Keep strict references, vtable slots and both directions of binding ownership intact."""
    def related(n, t):
        return n == name or t == rva
    return dict(bindings=sorted((n, t) for n, t in status['bindings'].items() if related(n, t)),
                conflicts=sorted((n, ts) for n, ts in status['conflicts'].items() if n == name or rva in ts),
                calls=sorted((r['obj'], r['func'], r['rva'], i, n, t, how)
                             for r in status['results'] if _strict(r)
                             for i, (n, t, how) in enumerate(r['checks']) if related(n, t)),
                slots=sorted((v['vtable'], *slot) for v in status.get('vtables', [])
                             for slot in v['slots'] if related(slot[1], slot[2])))


def keeps_graph(before, after, dropped):
    """Bindings, conflicts, vtable slots and every strict call stay. Newly strict callers may join, at the same address."""
    calls = [c for c in before['calls'] if tuple(c[:2]) not in dropped]
    return (all(before[f] == after[f] for f in ('bindings', 'conflicts', 'slots')) and
            all(c in after['calls'] for c in calls) and
            {c[5] for c in after['calls']} <= {c[5] for c in before['calls']} | {t for _, t in before['bindings']})


def coverage(rows, module):
    """Merged strict intervals of one image."""
    out = []
    for lo, n in sorted(_extent(r) for k, r in rows.items() if k[0] == module and _strict(r)):
        if out and lo <= out[-1][1]:
            out[-1][1] = max(out[-1][1], lo + n)
        else:
            out.append([lo, lo + n])
    return out


def check_absent(native, sec):
    # objmatch.find_all returns [] when there is no four-byte anchor. That is not evidence of absence.
    _, _, _, data, mask = sec
    require(len(data) and any(mask), 'no non-fixup bytes to search')
    pos = mask.index(1)
    for s in native.code:
        text = s.get_data()[:s.Misc_VirtualSize]
        if b'\1\1\1\1' in mask:
            present = objmatch.find_all(text, data, mask, limit=1)
        else:
            present = any(all(not keep or text[start+j] == data[j] for j, keep in enumerate(mask))
                          for start in range(len(text)-len(data)+1) if text[start+pos] == data[pos])
        require(not present, 'masked pattern present, cannot confirm NOT_LINKED')


def explains_absence_error(native, start, size, sec):
    """A positive counterexample to a negative pattern claim is not a location proof."""
    _, _, _, data, mask = sec
    image = native.pe.get_data(start, size)
    return len(data) == len(image) == size and any(mask) and all(
        not keep or x == y for keep, x, y in zip(mask, data, image))


def controls(rows, module, symbol, start, end):
    """Generic comparison set: accepted copies and rows with coincident or adjoining boundaries."""
    return [list(k) + fact(r) for k, r in sorted(rows.items()) if k[0] == module and
            (k[2] == symbol or addr(r['rva']) in (start, end) or addr(r['rva']) + r['size'] in (start, end))]


def boundaries(start, size, prior, retained, located, witnessed):
    """Physical interval checks independent of the requested row status."""
    end = start + size
    same = prior == (start, size)
    if same:
        return
    require(witnessed, 'changed boundary requires an independent entry witness')
    require(end in {rv for rv, n in retained}, 'no retained strict section at proposed end')
    require(not any(start < loc < end for loc in located), 'swallows another locator')
    require(not any(rv < end and start < rv+n for rv, n in retained), 'overlaps another strict row')
    if prior:
        old, length = prior
        # A split cannot discard even one byte. Each piece left behind must already have
        # its own surviving strict row matching the entire piece.
        if old < end and start < old + length:
            require((start <= old or (old, start-old) in retained) and
                    (end >= old+length or (end, old+length-end) in retained),
                    'shrinks or slices a strict extent')


def check_inventory(change, man, m, dst, start, size, accepted, current):
    if not change:
        return
    require(addr(change['rva']) == start and change['size'] <= size, 'unrelated classification')
    if change['new'] == 'THIRD_PARTY_EXTERNAL':
        require(any(k[0] == m and r['tu'] == 'ORIGINAL_BINARY_LIBRARY' and addr(r['rva']) == start and
                    r['size'] >= change['size'] and fact(current.get(k)) == fact(r)
                    for k, r in accepted.items()), 'no independently verified original library member')
    else:
        row = current.get(dst, {})
        require(row.get('status') in A.STRICT and addr(row['rva']) == start and row['size'] >= change['size'],
                'no reverified source extent for first-party attribution')
        t = next(t for t in man['translation_units'] if A.tu_obj(t) == dst[1])
        require(bool(t.get('lib') or t.get('library')) == (change['new'] == 'FIRST_PARTY_LIBRARY'),
                'classification disagrees with source library ownership')


def inventory_archive(name, state):
    """Use repository pins for both archive identity and ownership."""
    if name == 'LIBCMT.LIB' and state == 'THIRD_PARTY_EXTERNAL':
        path = Path(os.environ.get('B2_TOOLS') or r'C:\tools') / 'msvc5_sp3/VC/LIB/LIBCMT.LIB'
        expected = VC5_LIBCMT_SHA
    elif name == 'libmmt.lib' and state == 'THIRD_PARTY_EXTERNAL':
        path = Path(os.environ.get('B2_TOOLS') or r'C:\tools') / 'intel_cc_3.0_p98309/lib/libmmt.lib'
        expected = ICL3_LIBMMT_SHA
    elif name == 'DINPUT.LIB' and state == 'THIRD_PARTY_EXTERNAL':
        path = Path(os.environ.get('B2_TOOLS') or r'C:\tools') / 'dx5sdk/LIB/dinput.lib'
        expected = DX5_DINPUT_SHA
    elif name == 'StdLith.lib' and state == 'FIRST_PARTY_LIBRARY':
        path = Path(A.suites.input_path('assets/blood2src/Misc/StdLith.lib'))
        expected = STDLITH_SHA
    elif name == 'BareList.lib' and state == 'FIRST_PARTY_LIBRARY':
        from library_gate import LIBRARY_ORACLE, LIBRARY_SHA
        path, expected = Path(A.suites.input_path(LIBRARY_ORACLE)), LIBRARY_SHA
    else:
        raise ValueError('Correction: no pinned archive for %r as %s' % (name, state))
    data = path.read_bytes()
    require(A.sha(data) == expected, 'archive hash differs from repository pin: ' + name)
    return expected, coff.read_archive(data)


def dinput_fixed_sites(native, obj, index, base, data):
    """Resolve the fixed-base DirectInput data operands against the SDK GUIDs and local array."""
    symbols = {s['index']: s for s in obj.symbols}
    sites = {}
    for off, sym, typ in obj.relocs(index):
        require(typ == 6 and 0 <= off <= len(data) - 4 and data[off:off+4] == bytes(4),
                'unsupported fixed-base DINPUT fixup')
        target = struct.unpack('<I', native.pe.get_data(base + off, 4))[0] - native.base
        symbol = symbols[sym]
        name = symbol['name']
        guid = DINPUT_GUIDS.get(name.removeprefix('_GUID_'))
        if symbol['section'] == 0 and name.startswith('_GUID_') and guid is not None:
            literal = struct.pack('<I', guid) + bytes.fromhex('f3c9cf11bfc7444553540000')
            require(target >= 0 and native.pe.get_data(target, len(literal)) == literal,
                    'fixed-base DINPUT GUID differs: ' + name)
        else:
            require(symbol['section'] == index + 1 and 0 <= symbol['value'] < len(data)
                    and target == base + symbol['value'], 'fixed-base DINPUT local pointer differs: ' + name)
        sites[hex(base + off)] = dict(symbol=name, target=hex(target))
    return sites


def libcmt_fixed_sites(native, obj, index, base, data, members):
    """Resolve every absolute operand of a LIBCMT section in an image without relocations.

    An import must have the same name in the image's import table. Any other symbol must have one definition
    (in this member, or in the archive) whose complete section agrees with the image at the resolved address;
    uninitialised storage must lie in a data section and read as zero."""
    imports = {i.address - native.base: (i.name or b'').decode('latin1')
               for d in getattr(native.pe, 'DIRECTORY_ENTRY_IMPORT', []) for i in d.imports}
    storage = [s for s in native.pe.sections if not s.Characteristics & 0x20]
    symbols = {s['index']: s for s in obj.symbols}
    sites = {}
    for off, sym, typ in obj.relocs(index):
        if typ != 6:
            continue
        name = symbols[sym]['name']
        addend = struct.unpack_from('<I', data, off)[0]
        target = (struct.unpack('<I', native.pe.get_data(base + off, 4))[0] - native.base - addend) & 0xffffffff
        if name.startswith('__imp__'):
            wanted = re.sub(r'@\d+$', '', name[len('__imp__'):])
            require(not addend and imports.get(target) == wanted, 'fixed-base import differs: ' + name)
            sites[hex(base + off)] = dict(symbol=name, target=hex(target), kind='import')
            continue
        if symbols[sym]['section'] > 0:
            found = [(obj, symbols[sym])]
        else:
            found = []
            for _, body in members:
                if name.encode() not in body:
                    continue
                other = coff.CoffObj(body)
                if not other.is_import:
                    found += [(other, s) for s in other.symbols if s['name'] == name and s['class'] == 2 and
                              (s['section'] > 0 or not s['section'] and s['value'])]
        require(len(found) == 1, 'fixed-base symbol needs one archive definition: ' + name)
        owner, symbol = found[0]
        number = symbol['section'] - 1
        bss = number < 0 or bool(owner.sections[number]['flags'] & 0x80)
        if bss:
            size = symbol['value'] if number < 0 else 4
            image = native.pe.get_data(target, size)
            require(any(s.VirtualAddress <= target and target + size <= s.VirtualAddress + s.Misc_VirtualSize
                        for s in storage) and not any(image), 'fixed-base storage differs: ' + name)
        else:
            body = owner.section_data(number)
            fixups = {j for at, _, _ in owner.relocs(number) for j in range(at, at + 4)}
            start = target - symbol['value']
            require(start >= 0, 'fixed-base data differs: ' + name)
            image = native.pe.get_data(start, len(body))
            require(len(body) > len(fixups) and len(image) == len(body) and
                    all(a == b or j in fixups for j, (a, b) in enumerate(zip(image, body))),
                    'fixed-base data differs: ' + name)
        sites[hex(base + off)] = dict(symbol=name, target=hex(target), kind='storage' if bss else 'data')
    return sites


def inventory_member(native, witness, archive):
    """Re-read the complete containing .text contribution, including bytes outside a fragment."""
    sha, members = archive
    name = witness['member']
    bodies = [body for member, body in members if member == name]
    require(len(bodies) == 1, 'no matching archive member: ' + name)
    obj = coff.CoffObj(bodies[0])
    require(obj.machine == 0x14c, 'archive member is not x86 COFF: ' + name)
    index = witness['section'] - 1
    sec = next(((data, mask) for i, _, _, data, mask in objmatch.patterns(obj) if i == index), None)
    require(sec is not None, 'no matching code section in archive member: ' + name)
    data, mask = sec
    base = addr(witness['section_rva'])
    complete = native.span(base, len(data), [])
    # Archive fragments can precede the first function symbol, as in strchr.obj.
    fixed_dinput = native.fixed and witness['archive'] == 'DINPUT.LIB'
    fixed_libcmt = native.fixed and witness['archive'] == 'LIBCMT.LIB' and any(t == 6 for _, _, t in obj.relocs(index))
    check_section(native, base, len(data), (obj, index, (), data, mask),
                  require_pe_sites=not (fixed_dinput or fixed_libcmt))
    proof = dict(archive=witness['archive'], archive_sha256=sha, member=name, member_sha256=A.sha(bodies[0]),
                 section=index + 1, section_rva=hex(base), section_size=len(data), section_sha256=complete['sha256'],
                 fixups=len(list(obj.relocs(index))))
    alignment_code = (obj.sections[index]['flags'] >> 20) & 0xf
    if 1 <= alignment_code <= 14:
        proof['section_alignment'] = 1 << (alignment_code - 1)
    if fixed_dinput:
        proof['fixed_dir32'] = dinput_fixed_sites(native, obj, index, base, data)
    if fixed_libcmt:
        proof['fixed_dir32'] = libcmt_fixed_sites(native, obj, index, base, data, members)
    return proof, mask


def inventory_padding(native, left_end, right, start, end):
    span = native.span(left_end, right - left_end, [])
    fill = native.pe.get_data(left_end, right - left_end)
    require(len(fill) == right - left_end and fill == INVENTORY_FILL * len(fill)
            and not any(left_end - 3 <= site < right for site in native.highlow),
            'library padding is not documented CC fill')
    return dict(gap=span, fill=INVENTORY_FILL.hex(), native=native.span(start, end - start, []))


def stage_inventory(path, ledger, current):
    """Stage only module classification overrides in their owning manifest files."""
    raw = Path(path).read_bytes()
    value = json.loads(raw.decode('utf-8-sig'), object_pairs_hook=A._once)
    require(isinstance(value, dict) and value.get('version') == 1 and value.get('suite') == A.SUITE and
            set(value) <= {'version', 'suite', 'base', 'description', 'ops'}, 'bad inventory-only header')
    ops = value.get('ops')
    require(isinstance(ops, list) and ops and all(isinstance(op, dict) and op.get('op') == 'classify' for op in ops),
            'inventory-only correction requires only classify ops')
    base = A.manifest_identity()
    require(base and value.get('base') == base, 'stale inventory-only manifest base')
    files = {rel: (A.ROOT / rel).read_bytes() for rel in base}
    require(all(A.sha(data) == base[rel] for rel, data in files.items()), 'manifest changed while reading')
    manifests = {rel: json.loads(data, object_pairs_hook=A._once) for rel, data in files.items()}
    inventory = json.loads(Path(A.suites.input_path('analysis/engine_functions.json')).read_bytes())['functions']
    strict = L.rows(L.expand(ledger))
    extents = collections.defaultdict(list)
    for rows in (strict, L.rows(current)):
        for (module, _, _), row in rows.items():
            if _strict(row):
                extents[module].append(_extent(row))
    touched, proofs, images, archives = set(), [], {}, {}

    def member(native, ev, state):
        require(isinstance(ev, dict) and set(ev) == {'archive', 'member', 'section', 'section_rva'} and
                all(isinstance(ev[k], str) and ev[k] for k in ('archive', 'member')) and
                type(ev['section']) is int and ev['section'] > 0, 'bad archive witness')
        key = ev['archive'], state
        if key not in archives:
            archives[key] = inventory_archive(*key)
        return inventory_member(native, ev, archives[key])

    for op in ops:
        require(set(op) == {'op', 'module', 'classification', 'reason', 'evidence'} and
                isinstance(op['reason'], str) and op['reason'].strip(), 'bad inventory-only op')
        module, change, ev = op['module'], op['classification'], op['evidence']
        owners = [rel for rel, man in manifests.items() if module in man.get('modules', {})]
        require(len(owners) == 1, 'expected one manifest for image %r' % module)
        rel = owners[0]
        cfg = manifests[rel]['modules'][module]
        classify(cfg, module, change, inventory)
        state = change['new']
        require(state in LIBRARY_STATES, 'inventory-only correction must attribute bytes to a library')
        start, size = addr(change['rva']), change['size']
        require(type(size) is int and size > 0, 'bad inventory extent')
        require(not any(start <= rv < start + size or rv <= start < rv + length
                        for rv, length in extents[module]), 'inventory span overlaps a strict row: %s %s' % (module, hex(start)))
        require(isinstance(ev, dict) and 'image_sha256' in ev, 'bad archive witness')
        if module not in images:
            images[module] = Native(A.suites.input_path(cfg['image']))
        native = images[module]
        require(native.sha == ev['image_sha256'], 'original image hash differs from witness')
        proof, mask = member(native, {k: v for k, v in ev.items() if k not in ('image_sha256', 'next')}, state)
        base = addr(proof['section_rva'])
        end, left_end = start + size, base + len(mask)
        require(base <= start < left_end and any(mask[start-base:min(end, left_end)-base]),
                'classification lacks literal bytes within archive section')
        if end > left_end:
            right_ev = ev.get('next')
            require(isinstance(right_ev, dict) and right_ev.get('state') in LIBRARY_STATES,
                    'library padding needs a verified following member')
            right_proof, _ = member(native, {k: v for k, v in right_ev.items() if k != 'state'}, right_ev['state'])
            right = addr(right_proof['section_rva'])
            alignment = right_proof.get('section_alignment')
            require(alignment and right == ((left_end + alignment - 1) & -alignment),
                    'padding does not reach the following member at its COFF alignment')
            require(left_end < end <= right and any(
                row['module'] == module and addr(row['rva']) == right and
                A.suites.inventory_state(row, cfg) == right_ev['state'] for row in inventory),
                'padding must end before a verified adjacent library owner')
            require(not any(rv < right and left_end < rv + length for rv, length in extents[module]),
                    'library padding overlaps a strict row')
            proof['padding'] = inventory_padding(native, left_end, right, left_end, end)
            proof['next'] = right_proof
        else:
            require('next' not in ev, 'unused padding witness')
        proof['native'] = native.span(start, min(end, left_end) - start, [])
        proofs.append(dict(module=module, classification=change, **proof))
        touched.add(rel)
    changes = [(rel, files[rel], (json.dumps(manifests[rel], indent=1) + '\n').encode()) for rel in sorted(touched)]
    return raw, value, changes, proofs


def _strict(r):
    return r and r['status'] in A.STRICT


def _extent(r):
    return (addr(r['rva']), r['size']) if _strict(r) else None


def _check_row(build, k, side, row, *, baseline=False):
    require(fact(row) == side['row'], 'unexpected emitted row %r: %s vs %s' % (k, fact(row), side['row']))
    if row is None:
        require(baseline or side['fact'] is None, 'inert manifest fact')
        return
    f = side['fact']
    if f:
        field, name, rv = f
        if A.SUITE == 'renderer':
            names = [r['func'] for r in build['status'][k[0]]['results'] if r['obj'] == k[1]]
            require(A.resolve_symbol(name, names) == k[2], 'ambiguous renderer fact')
        if field == 'functions':
            require(rv == (row.get('rva') or row.get('expected')), 'locator not used at requested RVA')
        else:
            require(row['status'] == {'ignore': 'IGNORED', 'not_linked': 'NOT_LINKED'}[field] or
                    baseline and field == 'not_linked' and row['status'] == 'NOT_LINKED_UNCONFIRMED',
                    'classification did not verify')


class Review:
    """Check proposed changes against the old ledger, baseline and each fresh output."""
    def __init__(self, unit, candidate, ledger, baseline, man, link=None):
        self.ops = unit['corrections']
        self.link = link or discarded.linked
        self.diverging = {key(op, 'old') for op in self.ops if 'discarded' in op}
        self.man = unit['manifest']
        self.base = baseline
        self.before = L.rows(baseline['status'])
        self.accepted = L.rows(L.expand(ledger))
        self.images = set(ledger['images'])
        self.native = {}
        self.keys = {key(op, 'old') for op in self.ops}
        self.folds = {key(self.ops[step['op']-1], 'new') for step in unit.get('folded', [])}
        require(unit['value'].get('candidate_sha256') == A.sha(candidate), 'wrong candidate bytes')
        self.complete(baseline)
        icl = None
        for op in self.ops:
            k = key(op, 'old')
            m, ob, sym = k
            claim, old = self.accepted.get(k), self.before.get(k)
            require(fact(claim) == op['accepted'], 'wrong accepted claim for %r' % (k,))
            if claim:
                require(claim['tu'] == A._delta_tu(man, op['old']['tu'], 'correct')['source'],
                        'accepted owner mismatch')
            _check_row(baseline, k, op['old'], old, baseline=True)
            require(claim or old, 'no baseline row or accepted claim')
            dst = key(op, 'new')
            require(k == dst or dst not in self.accepted and dst not in self.before, 'destination already emitted')
            ev = op['evidence']
            require(set(ev) == {'idiom', 'native', 'cases', 'caller'} and
                    ev['idiom'] in ('icl-stack-register', 'coff-section'), 'unknown evidence shape or idiom')
            if m not in self.native:
                self.native[m] = Native(A.suites.input_path(man['modules'][m]['image']))
            snap = ev['native']
            start, size = addr(snap['rva']), snap['size']
            entries = set()
            if claim:
                entries.add(addr(claim['rva']))
            if old and (old.get('rva') or old.get('expected')):
                entries.add(addr(old.get('rva') or old['expected']))
            actual = self.native[m].span(start, size, entries)
            require(snap == actual, 'stale oracle bytes, fixups or reference census')
            if ev['idiom'] == 'icl-stack-register':
                require(A.SUITE == 'renderer', 'ICL comparison suite')
                if icl is None:
                    icl = icl_cases(baseline, self.accepted, man)
                cases = icl
            else:
                cases = controls(self.accepted, m, sym, start, start + size)
            require(ev['cases'] == cases, 'incomplete or stale accepted comparison set')

    def complete(self, build):
        require(not build['rc'] and set(build['status']) == self.images == set(build['objects'])
                and all(build['objects'].values()) and not build['cache']['hits'] and build['compiled']
                and build['cache']['misses'] == len(build['compiled']), 'incomplete or cached build')

    def check(self, build):
        self.complete(build)
        rows = L.rows(build['status'])
        proofs = []
        for op in self.ops:
            proofs.append(self.check_one(op, build, rows))
        if self.diverging:
            self.covers_more(rows)
        # A patch can emit additional copies or resolve other objects' bindings. A peer
        # gain cannot be used to smuggle in a second boundary change.
        destinations = {key(op, 'new') for op in self.ops}
        for k, r in sorted(rows.items()):
            old = self.before.get(k)
            if not _strict(r) or _strict(old) or k in destinations:
                continue
            start, size = _extent(r)
            if old and (old.get('rva') or old.get('expected')):
                require((old.get('rva') or old['expected'], old['size']) == (r['rva'], size),
                        'unlisted peer boundary change %r' % (k,))
            if k[0] not in self.native:
                self.native[k[0]] = Native(A.suites.input_path(A.module_config(k[0])['image']))
            sec = section(build, k)
            check_section(self.native[k[0]], start, size, sec)
            proofs.append(dict(key=list(k), peer=True, **section_identity(sec)))
        # Protection is stricter here than legacy status-only checks for non-moved peers.
        for k, r in self.before.items():
            if k not in self.keys and (_strict(r) or r['status'] in A.PROTECTED):
                require(fact(rows.get(k)) == fact(r), 'unlisted protected change %r' % (k,))
        for k, r in self.accepted.items():
            if k not in self.keys:
                require(fact(rows.get(k)) == fact(r), 'unlisted accepted change %r' % (k,))
        for m, before in self.base['status'].items():
            after = build['status'][m]
            for name, targets in after.get('conflicts', {}).items():
                require(before.get('conflicts', {}).get(name) == targets, 'new or changed conflict ' + name)
            for v in before.get('vtables', []):
                if isinstance(v['rva'], str) and v['slots'] and all(x[3] for x in v['slots']):
                    require(v in after.get('vtables', []), 'verified vtable changed ' + v['vtable'])
        return proofs

    def retire(self, op, build, rows, native, start, size):
        k = key(op, 'old')
        m, _, name = k
        claim = self.accepted.get(k)
        require(k == key(op, 'new') and op['evidence']['idiom'] == 'coff-section' and
                op['evidence']['caller'] is None and not op.get('classification') and
                op['old']['fact'] is op['new']['fact'] is None and
                _extent(claim) == (start, size) and fact(claim) == fact(self.before[k]),
                'retirement requires an accepted duplicate at the original extent')
        def copies(table):
            return {p for p, r in table.items() if p[0] == m and p[2] == name and _strict(r)}
        others = copies(self.accepted) - {k}
        require(others and not others & self.keys and copies(self.before) == others | {k} and
                copies(rows) == others, 'missing or changed retained external COMDAT set')
        original = comdat_copy(native, start, size, section(self.base, k), self.before[k])
        for other in sorted(others):
            for result, table in ((self.base, self.before), (build, rows)):
                require(fact(table[other]) == fact(self.accepted[other]) == fact(claim) and
                        comdat_copy(native, start, size, section(result, other), table[other]) == original,
                        'different COMDAT copy or target graph')
        graph = incoming(self.base['status'][m], name, hex(start))
        require(not graph['conflicts'] and self.base['status'][m]['bindings'].get(name, hex(start)) == hex(start)
                and graph == incoming(build['status'][m], name, hex(start)),
                'changed incoming COMDAT ownership')
        return dict(key=list(k), status='RETIRED_COMDAT', retained=[list(p) for p in sorted(others)],
                    covered=[hex(start), size], physical_loss=0, incoming_sha256=A.digest(graph), **original)

    def covers_more(self, rows):
        """A copy may differ only for a real gain: no original byte loses its strict cover, and more bytes are covered."""
        total = 0
        for m in self.images:
            old, new = coverage(self.accepted, m), coverage(rows, m)
            for lo, hi in old:
                require(any(a <= lo and hi <= b for a, b in new), '%s loses strict bytes in %#x..%#x' % (m, lo, hi))
            total += sum(b - a for a, b in new) - sum(b - a for a, b in old)
        require(total > 0, 'a discarded copy may differ only when more original bytes match')

    def diverge(self, op, build, rows, native, start, size):
        """A copy that the linker discards no longer matches. The original of that copy is lost, so only the kept copy can prove the
        function. Everything that can be compared with the original must stay as it is."""
        k = key(op, 'old')
        m, ob, name = k
        claim, old, new = self.accepted.get(k), self.before[k], rows[k]
        require(_extent(claim) == _extent(old) == (start, size) and fact(claim) == fact(old), 'not an accepted copy at this extent')
        require(new['status'] == 'UNPROVEN' and not new.get('rva') and not new.get('expected'), 'not a merely differing copy')

        def copies(table):
            return {p for p, r in table.items() if p[0] == m and p[2] == name and _strict(r)}
        kept = copies(self.accepted) - self.diverging
        require(kept and not kept & self.keys and copies(self.before) == copies(self.accepted) and kept <= copies(rows),
                'needs unchanged exact copies in other objects')
        before = section(self.base, k)
        original = comdat_copy(native, start, size, before, old)
        for other in sorted(kept):
            for result, table in ((self.base, self.before), (build, rows)):
                require(fact(table[other]) == fact(self.accepted[other]) == fact(claim) and
                        comdat_copy(native, start, size, section(result, other), table[other]) == original,
                        'different exact copy or target graph')
        sec = section(build, k)
        shape = comdat_shape(new['size'], sec, name)

        def targets(s):
            names = {x['index']: x['name'] for x in s[0].symbols}
            return sorted((names[i], typ) for _, i, typ in s[0].relocs(s[1]))
        require((shape['selection'], shape['flags']) == (original['selection'], original['flags']) and targets(sec) == targets(before),
                'the copy is no longer the same definition')
        graphs = [incoming(b['status'][m], name, hex(start)) for b in (self.base, build)]
        require(not graphs[0]['conflicts'] and self.base['status'][m]['bindings'].get(name, hex(start)) == hex(start) and
                keeps_graph(*graphs, {p[1:] for p in self.diverging if p[0] == m}), 'changed ownership or callers of the kept copy')
        pick = self.link(build, m, {name}, section)[name]
        require((m, pick['object'], name) in kept and rows[m, pick['object'], name]['status'] == 'EXACT_MATCH',
                'the linker selects %s, which is not an exact copy' % pick['object'])
        return dict(key=list(k), status='DIVERGENT_DISCARDED_COPY', linked_object=pick['object'], linked_rva=pick['rva'],
                    retained=[list(p) for p in sorted(kept)], covered=[hex(start), size], physical_loss=0,
                    differing_code_sha256=shape['code_sha256'], source=op['discarded']['source'], **original)

    def fold(self, op, build, rows, native, start, size, sec):
        """A new name for a retained whole section cannot authorize a new boundary."""
        k = key(op, 'new')
        m, _, name = k
        rv = hex(start)

        def overlapping(table):
            return {p for p, r in table.items() if p[0] == m and _strict(r) and
                    addr(r['rva']) < start+size and start < addr(r['rva'])+r['size']}

        peers = overlapping(self.accepted)
        require(peers and not peers & self.keys and overlapping(self.before) == peers and
                overlapping(rows) == peers | {k} and
                all(p[2] != name and _extent(self.accepted[p]) == (start, size) for p in peers),
                'fold needs unchanged, exact-span strict peers')
        for t in self.man['translation_units']:
            for label, loc in t.get('functions', {}).get(m, {}).items():
                if int(loc, 16) == start:
                    require(any(p[1] == A.tu_obj(t) and (p[2] == label or
                            A.SUITE == 'renderer' and A.symbol_matches(label, p[2])) for p in peers | {k}),
                            'unproved locator at folded address')
        definition = comdat_definition(native, start, size, section(self.base, k), name)
        signature = comdat_copy(native, start, size, sec, rows[k])
        require(signature == dict(definition, checks=rows[k]['checks']), 'changed ignored COMDAT')
        names = {p[2] for p in peers} | {name}
        caller = m, *op['evidence']['caller'][:2]
        require(caller not in peers and self.before[caller]['checks'] == rows[caller]['checks'],
                'fold needs unchanged, independent caller checks')
        for result, table in ((self.base, self.before), (build, rows)):
            for p in peers:
                require(fact(table[p]) == fact(self.accepted[p]) and
                        comdat_copy(native, start, size, section(result, p), table[p]) == signature,
                        'different folded COMDAT or resolved targets')
            status = result['status'][m]
            bindings = status['bindings']
            bound = {n for n, target in bindings.items() if target == rv}
            require(name in bound and bound <= names and all(bindings.get(n, rv) == rv for n in names)
                    and not any(n in names or rv in targets for n, targets in status['conflicts'].items())
                    and not bindings.get('_folded_empty_unreconstructed', {}).get(rv)
                    and (len(bound) == 1 or set(bindings.get('_folded', {}).get(rv, [])) == bound),
                    'unverified or conflicting folded owner')
        return dict(retained=[list(p) for p in sorted(peers)], extent=[rv, size],
                    bound=sorted(bound), physical_gain=0, **signature)

    def alias(self, op, build, rows, native):
        """Only resolve the named collision. No edit to the underlying contribution or reader code."""
        key_ = key(op, 'old')
        m, ob, _ = key_
        spec = op['alias']
        rva = spec['rva']
        names = {ob + '!' + n for n in spec['names']}
        before, after = self.base['status'][m], build['status'][m]
        proof = after['bindings'].get('_coff_aliases', {}).get(rva)
        require(proof and proof['contribution'] == spec and all(
                before['conflicts'].get(n) == [rva] and after['bindings'].get(n) == rva and
                n not in after['conflicts'] for n in names), 'missing verified alias or original conflict')
        for result in (self.base, build):
            obj = coff.CoffObj(Path(result['objects'][m][ob]).read_bytes())
            i = spec['section'] - 1
            data = obj.section_data(i)
            identity = (data, obj.sections[i]['flags'], [s for s in obj.symbols if s['section'] == i+1],
                        list(coff_alias.fixups(obj, i)))
            if result is self.base:
                original = identity
            else:
                require(identity == original, 'changed alias contribution')
        affected = set()
        for name, _, _, _, _, _, matched in proof['readers']:
            k = m, ob, name
            if not matched:
                require(self.before[k]['status'] == rows[k]['status'] == 'UNPROVEN',
                        'divergent native reader gained credit')
                continue
            if k in affected:
                continue
            old, new = self.before[k], rows[k]
            require(_strict(new) and old.get('raw_equal') and old['checks'] == new['checks'] and
                    (old['rva'], old['size']) == (new['rva'], new['size']) and
                    set(old['problems']) <= {n + ': binding not bijective' for n in names},
                    'alias changes more than binding ownership')
            old_sec = section(self.base, k)
            check_section(native, addr(old['rva']), old['size'], old_sec)
            require(section_identity(old_sec) == section_identity(section(build, k)), 'changed alias reader')
            affected.add(k)
        require(key_ in affected, 'unrelated alias correction')
        return proof

    def kept_renamed_copy(self, old_key, new_key, rows, extent):
        m, ob, sym = new_key
        for op in self.ops:
            a, b = key(op, 'old'), key(op, 'new')
            if a != (m, b[1], old_key[2]) or b != (m, a[1], sym) or b[1] == ob:
                continue
            old, new = op['old'], op['new']
            if old['tu'] != new['tu'] or (old['fact'] and old['fact'][::2]) != (new['fact'] and new['fact'][::2]):
                continue
            row = rows.get(b)
            if (_extent(row) == extent and row.get('qfunc') == sym and
                    fact(self.accepted.get(a)) == fact(self.before.get(a)) == fact(row)):
                return True
        return False

    def check_one(self, op, build, rows):
        a, b = key(op, 'old'), key(op, 'new')
        old, new, claim = self.before.get(a), rows.get(b), self.accepted.get(a)
        _check_row(build, b, op['new'], new)
        require(a == b or a not in rows and new, 'old identity still emitted or destination missing')
        m, ob, sym = b
        ev, native = op['evidence'], self.native[m]
        start, size = addr(ev['native']['rva']), ev['native']['size']
        end = start + size
        status = new['status'] if new else 'MISSING'
        require(status != 'NOT_LINKED_UNCONFIRMED', 'unconfirmed absence')
        if not new and _strict(old):
            return self.retire(op, build, rows, native, start, size)
        if 'discarded' in op:
            require(new, 'the copy is gone: use a retirement')
            return self.diverge(op, build, rows, native, start, size)
        check_inventory(op.get('classification'), self.man, m, b, start, size, self.accepted, rows)
        prior = _extent(old) or _extent(claim)
        if 'alias' in op:
            alias = self.alias(op, build, rows, native)
            # The entire code section already matched in the uncorrected verifier.
            prior = addr(old['rva']), old['size']
        retained = {_extent(r) for k, r in self.accepted.items() if k[0] == m and k not in self.keys
                    and fact(self.before.get(k)) == fact(r) == fact(rows.get(k))}
        sec = section(build, b) if new else None
        external = sec and any(s['name'] == sym and s['section'] == sec[1]+1 and s['class'] == 2
                               for s in sec[0].symbols)
        kept_copy = external and any(k[0] == m and k[1] != ob and k[2] == sym and _extent(r) == (start, size)
                                     and r.get('qfunc') == sym and k not in self.keys and
                                     fact(self.accepted.get(k)) == fact(r) for k, r in rows.items())
        if (not kept_copy and external and status == 'IGNORED' and old and old['status'] == 'IGNORED'
                and a != b and a[:2] == b[:2] and op['old']['tu'] == op['new']['tu']):
            kept_copy = self.kept_renamed_copy(a, b, rows, (start, size))
        target, caller_name = start, sym if external else ob + '!' + sym
        dual = ev['idiom'] == 'icl-stack-register'
        if dual:
            require(a == b and _strict(new) and old and op['old']['fact'] and op['new']['fact'],
                    'ICL requires a proven replacement for the same symbol')
            shape = dual_entry(*sec[:4])
            require(shape and shape == dual_entry(*section(self.base, a)[:4]), 'ICL baseline shape changed')
            offset, storage = shape
            target += offset
            require(op['old']['fact'][2] == hex(target) and op['new']['fact'][2] == hex(start)
                    and native.pe.get_data(start, offset) == STUB[:offset] and
                    any(c[0] == m and c[5:7] == [offset, storage] and tuple(c[:3]) not in self.keys
                        for c in ev['cases']),
                    'old locator is not a comparable secondary entry')
            require(any(rv+n == start for rv, n in retained), 'missing strict predecessor at stub')
            caller_name = ob + '!' + sec[2][1][0]
        if ev['caller'] is not None:
            caller = (m, *ev['caller'][:2])
            require(caller not in self.keys and caller in self.accepted and
                    fact(self.accepted[caller]) == fact(self.before.get(caller)) == fact(rows.get(caller)),
                    'caller is not an independent retained row')
            ref = witness(self.base, self.before, m, ev['caller'], caller_name, target, native)
            require(ref == witness(build, rows, m, ev['caller'], caller_name, target, native) and
                    (ref[0] == 'FIXED_DIR32' or ref in native.refs[target]),
                    'caller has no corresponding native operand')
            if ref[0] == 'FIXED_DIR32':
                require(self.before[caller]['checks'] == rows[caller]['checks'],
                        'changed fixed caller bindings')
        if _strict(new):
            require(_extent(new) == (start, size) and new.get('raw_equal') and not new.get('problems'),
                    'strict result outside evidence')
            check_section(native, start, size, sec)
            locators = [int(rv, 16) for t in self.man['translation_units']
                        for rv in t.get('functions', {}).get(m, {}).values()]
            # Reinstating an interchangeable external copy changes no physical boundary.
            if b in self.folds:
                fold = self.fold(op, build, rows, native, start, size, sec)
                # Only this exact overlap has been independently accounted for.
                retained.discard((start, size))
            elif kept_copy and old and old['status'] == 'IGNORED' and not claim:
                prior = (start, size)
            boundaries(start, size, prior, retained, locators, ev['caller'] is not None)
            require(not dual or ev['caller'] is not None, 'missing ICL caller')
            if prior != (start, size):
                for k, r in rows.items():
                    if k != b and k[0] == m and _strict(r):
                        rv, n = _extent(r)
                        require(rv+n <= start or rv >= end or b in self.folds and (rv, n) == (start, size),
                                'new overlapping strict extent')
            o, i, _, data, mask = sec
            fixes = list(o.relocs(i))
            proof = dict(key=list(b), unmasked=sum(mask), dir32=sum(t == 6 for _, _, t in fixes),
                         rel32=sum(t == 20 for _, _, t in fixes), checks_sha256=A.digest(new['checks']),
                         **section_identity(sec))
            if ev['caller'] is not None:
                proof['caller_reference'] = ref
            if 'alias' in op:
                proof['alias'] = alias
            if b in self.folds:
                proof['fold'] = fold
            if old and old.get('expected'):
                other = native.pe.get_data(addr(old['expected']), size)
                diff = [j for j, keep in enumerate(mask) if keep and (j >= len(other) or data[j] != other[j])]
                proof.update(at_old_differences=len(diff), first_difference=diff[0] if diff else None)
            return proof
        else:
            require(new or claim and not _strict(old), 'cannot drop a protected or emitted row')
            if status == 'NOT_LINKED':
                check_absent(native, sec)
            if status == 'IGNORED':
                require(kept_copy, 'ignored copy lacks a retained strict external definition')
            disputed = old and old['status'] in ('NOT_LINKED', 'NOT_LINKED_UNCONFIRMED') and not op['new']['fact']
            if disputed:
                require(a == b and explains_absence_error(native, start, size, section(self.base, a)),
                        'no native counterexample to the old absence')
            located = new and (new.get('expected') or new.get('rva'))
            if located:
                require(located == hex(start) and (ev['caller'] or prior == (start, size) or
                        status == 'IGNORED' or disputed),
                        'unwitnessed non-strict locator')
            else:
                require(prior == (start, size) or disputed or status == 'IGNORED' or
                        (old and old.get('expected') == hex(start) and old['size'] == size),
                        'unrelated non-strict evidence')
            if _strict(old):
                require((status == 'IGNORED' and prior == (start, size)) or
                        (located and start != prior[0] and ev['caller']), 'no counterevidence for strict loss')
            elif claim:
                require(prior == (start, size) or ev['caller'], 'stale claim not tied to evidence')
            if not claim and not _strict(old):
                require(op['old']['fact'] != op['new']['fact'] or a != b, 'no interpretation change')
            proof = dict(key=list(b), status=status, row_sha256=A.digest(new))
            if sec:
                proof.update(section_identity(sec))
            return proof

    def unchanged(self, status):
        """Project old obligations only. Never edit candidate, reproduction, ledger or the full change report."""
        return {m: dict(s, results=[r for r in s['results'] if
                (m, r['obj'], L.stable_symbol(m, r['obj'], r['func'])) not in self.keys])
                for m, s in status.items()}

    def transitions(self, build):
        current = L.rows(build['status'])
        return [dict(key=list(k), accepted=fact(self.accepted.get(k)), baseline=fact(self.before.get(k)),
                     candidate=fact(current.get(k))) for k in sorted(self.before.keys() | current.keys() | self.accepted.keys())
                if self.before.get(k, {}).get('status') != current.get(k, {}).get('status') or
                k in self.keys and fact(self.before.get(k)) != fact(current.get(k)) or
                k in self.accepted and fact(self.accepted[k]) != fact(current.get(k))]
