"""Audit a linked x86 PE against its shipping image. Prints JSON and writes no files.

  python scripts/linkcheck.py NEW MAP ORIGINAL --module Client.exe --objects OBJDIR
  python scripts/linkcheck.py NEW MAP ORIGINAL --pe-only

Pass archives as --library PATH if the map names members outside the object
directory. A dash in place of MAP is allowed for a PE-only audit.
Exit 1 means a difference or an open proof obligation. Exit 2 means bad input.
"""
import argparse
from bisect import bisect_right
from collections import Counter, defaultdict
import csv
from dataclasses import dataclass
import hashlib
import json
from pathlib import Path
import re
import struct
import sys

sys.dont_write_bytecode = True

import coff
import engverify
import ledgercheck
from objmatch import patterns
from pefile import PEFormatError
from pecompare import Image, _iat, normalized
import suites

ROOT = Path(__file__).resolve().parents[1]
PUBLIC = re.compile(r'^\s*([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})'
                    r'\s+((?:[fi]\s+)*)((?:\S+))\s*$', re.I)
GROUP = re.compile(r'^\s*([0-9a-f]{4}):([0-9a-f]{8})\s+([0-9a-f]+)H\s+(\S+)\s+\S+\s*$', re.I)
CONVAR_ARRAYS = {'?g_CV_GroupOffsets@@3PAHA': 10, '?g_ModelDists@@3PAMA': 3}


@dataclass(frozen=True)
class Entry:
    rva: int
    symbol: str
    owner: str
    function: bool


def linker_map(text, image):
    base = re.search(r'Preferred load address is ([0-9a-f]+)', text, re.I)
    if not base or int(base[1], 16) != image.base:
        raise ValueError('map load address differs from image')
    timestamp = re.search(r'^\s*Timestamp is ([0-9a-f]+)', text, re.I | re.M)
    if timestamp and int(timestamp[1], 16) != image.hdr('TimeDateStamp'):
        raise ValueError('map timestamp differs from image')
    sections = {i: s for i, s in enumerate(image.pe.sections, 1)}
    entries, groups = set(), []
    for line in text.splitlines():
        m = PUBLIC.fullmatch(line)
        if m and int(m[1], 16):
            section = sections.get(int(m[1], 16))
            rva = int(m[4], 16) - image.base
            if section is None or rva != section.VirtualAddress + int(m[2], 16):
                raise ValueError('map address disagrees with section: ' + line.strip())
            entries.add(Entry(rva, m[3], m[6].lower(), 'f' in m[5].split()))
        m = GROUP.fullmatch(line)
        if m and int(m[1], 16) in sections:
            groups.append((m[4], sections[int(m[1], 16)].VirtualAddress + int(m[2], 16), int(m[3], 16)))
    entry = re.search(r'entry point at\s+([0-9a-f]+):([0-9a-f]+)', text, re.I)
    if entry and int(entry[1], 16) == int(entry[2], 16) == image.hdr('AddressOfEntryPoint') == 0:
        return sorted(entries, key=lambda e: (e.rva, e.symbol, e.owner)), groups
    if not entry or int(entry[1], 16) not in sections:
        raise ValueError('map is missing an entry point')
    if sections[int(entry[1], 16)].VirtualAddress + int(entry[2], 16) != image.hdr('AddressOfEntryPoint'):
        raise ValueError('map entry point differs from image')
    return sorted(entries, key=lambda e: (e.rva, e.symbol, e.owner)), groups


def exports(image):
    table = getattr(image.pe, 'DIRECTORY_ENTRY_EXPORT', None)
    if table is None:
        return None, {}
    return table.name.decode('latin1'), {(x.ordinal, (x.name or b'').decode('latin1')):
                                        (x.forwarder or b'').decode('latin1') for x in table.symbols}


def pe_report(old, new, add):
    def changes(kind, a, b):
        for key in sorted(a.keys() | b.keys()):
            if a.get(key) != b.get(key):
                add(kind, key, a.get(key), b.get(key))

    def sections(image):
        return {name: [s.VirtualAddress, s.Misc_VirtualSize, s.SizeOfRawData, s.Characteristics,
                       hashlib.sha256(image.sec_bytes(s)).hexdigest()]
                for name, s in image.sections.items()}

    imports = lambda image: Counter((dll, symbol) for dll, names in image.imports() for symbol in names)
    a, b = imports(old), imports(new)
    changes('import', dict(a), dict(b))
    an, ae = exports(old)
    bn, be = exports(new)
    if (an or '').lower() != (bn or '').lower():
        add('export_dll', 'name', an, bn)
    changes('export', ae, be)
    changes('resource', old.resources(), new.resources())
    sx, sy = sections(old), sections(new)
    changes('section_flags', {k: v[3] for k, v in sx.items()}, {k: v[3] for k, v in sy.items()})
    for field in ('Machine', 'Subsystem', 'MajorSubsystemVersion', 'MinorSubsystemVersion',
                  'Characteristics', 'DllCharacteristics', 'SizeOfStackReserve', 'SizeOfStackCommit',
                  'SizeOfHeapReserve', 'SizeOfHeapCommit'):
        if old.hdr(field) != new.hdr(field):
            add('header', field, old.hdr(field), new.hdr(field))
    return {
        'sha256': [hashlib.sha256(i.data).hexdigest() for i in (old, new)],
        'identical_except_timestamps': normalized(old) == normalized(new),
        'entry_rva': [old.hdr('AddressOfEntryPoint'), new.hdr('AddressOfEntryPoint')],
        'sections': [sx, sy],
        'imports': {'original': sum(a.values()), 'linked': sum(b.values()), 'same_order': old.imports() == new.imports()},
        'exports': {'original': len(ae), 'linked': len(be), 'dll_names': [an, bn]},
        'resources': [old.resources(), new.resources()],
        'relocation_counts': [len(old.relocs), len(new.relocs)],
    }


def archive_members(path):
    for name, data in coff.read_archive(path.read_bytes()):
        yield path.stem.lower() + ':' + name.replace('\\', '/').rsplit('/', 1)[-1].lower(), data


def read_objects(folder, libraries, entries):
    owners = {e.owner for e in entries}
    out = {}
    for path in sorted(folder.glob('*.obj')):
        out[path.name.lower()] = coff.CoffObj(path.read_bytes())
    for path in sorted(set(folder.parent.glob('*.lib')) | set(libraries)):
        if path.name.lower().endswith('.imp.lib'):
            continue
        for owner, data in archive_members(path):
            if owner not in owners or owner.endswith('.dll'):
                continue
            unit = coff.CoffObj(data)
            if not unit.is_import:
                if owner in out:
                    raise ValueError('ambiguous archive member: ' + owner)
                out[owner] = unit
    return out


def merged_members(libraries, entries, objects):
    """{owner: object} of the library members that a link folded away completely. The map lists their functions only under
    the object whose equal copy survived, which does not define those names. A name that two members define is left out."""
    defined = lambda unit: {s['name'] for s in unit.symbols if s['class'] == 2 and s['section'] > 0}
    known = set().union(*map(defined, objects.values())) if objects else set()
    missing = {e.symbol: e.symbol.encode('latin1') for e in entries if e.symbol not in known and not e.owner.endswith('.dll')}
    found = {}
    for path in sorted(set(libraries)):
        if path.name.lower().endswith('.imp.lib'):
            continue
        for owner, data in archive_members(path):
            if owner in objects or not any(name in data for name in missing.values()):
                continue
            unit = coff.CoffObj(data)
            if not unit.is_import:
                for name in defined(unit) & set(missing):
                    found.setdefault(name, {}).setdefault(owner, unit)
    return {owner: unit for owners in found.values() if len(owners) == 1 for owner, unit in owners.items()}


def literals(body, fixups):
    result = bytearray(body)
    end = 0
    for offset, _, kind in sorted(fixups):
        if kind not in (6, 7, 20) or offset < end or offset + 4 > len(body):
            raise ValueError('unsupported or overlapping COFF fixup')
        end = offset + 4
        result[offset:end] = bytes(4)
    return bytes(result)


def target(image, body, start, offset, kind, addend=0):
    value, = struct.unpack_from('<I', body, offset)
    origin = {6: -image.base, 7: 0, 20: start + offset + 4}[kind]
    return (value + origin - addend) & 0xFFFFFFFF


def deleting_stub(old, new, native_rva, linked_rva, native_names, public):
    """Check the VC5 folded scalar deleting form through its two named calls."""
    original, linked = [img.get(rva, 32) for img, rva in ((old, native_rva), (new, linked_rva))]
    pattern = bytes.fromhex('568bf1e800000000f644240801740956e80000000083c4048bc65ec204009090')
    sites = [(4, None, 20), (17, None, 20)]
    if len(original) != 32 or len(linked) != 32 or any(literals(b, sites) != pattern for b in (original, linked)):
        return False
    for off in (4, 17):
        a = target(old, original, native_rva, off, 20)
        b = target(new, linked, linked_rva, off, 20)
        names = ('??3@YAXPAX@Z',) if off == 17 else (name for name in public if name.startswith('??1'))
        if not any(native_names.get(name) == {a} and public.get(name) == {b} for name in names):
            return False
    return True


def identical_span(old, new, nr, sr, size, fixups, same_target, observe=None, absolute=()):
    """Keep literal bytes and all fixup sites, and check each target separately. ABSOLUTE symbols (__except_list is fs:0) are plain
    numbers: the linker makes no base relocation for them, and the value itself must be equal."""
    a, b = old.get(nr, size), new.get(sr, size)
    if len(a) != size or len(b) != size:
        return 'extent'
    first = None
    x, y = literals(a, fixups), literals(b, fixups)
    if x != y:
        off = next(i for i, (p, q) in enumerate(zip(x, y)) if p != q)
        first = f'literal bytes +{off:#x}: {x[off:off + 8].hex()} -> {y[off:off + 8].hex()}'
    for offset, symbol, _ in fixups:
        if symbol in absolute and a[offset:offset + 4] != b[offset:offset + 4]:
            first = first or f'absolute value +{offset:#x}'
    fixups = [f for f in fixups if f[1] not in absolute]
    sites = {offset for offset, _, kind in fixups if kind == 6}
    for image, start in ((old, nr), (new, sr)):
        if image.relocs and {r - start for r in image.relocations(start - 3, start + size)} != sites:
            first = first or 'relocation sites'
    if first and observe is None:
        return first
    for offset, symbol, kind in fixups:
        a_target = target(old, a, nr, offset, kind)
        b_target = target(new, b, sr, offset, kind)
        reason = same_target(offset, symbol, kind, a_target, b_target)
        if observe is not None:
            observe(offset, symbol, a_target, b_target, reason)
        if reason:
            first = first or f'+{offset:#x}: {reason} (original {a_target:#x}, linked {b_target:#x})'
            if observe is None:
                break
    return first


def fresh_proof(module, original, folder, *, supplemental=()):
    accepted = ledgercheck.load()['images'][module]
    suite, man = next((s, m) for s in suites.SUITES if module in (m := suites.manifest(s))['modules'])
    cfg = man['modules'][module]
    if original.data != Path(suites.input_path(cfg['image'])).read_bytes():
        raise ValueError('original does not match the module in the manifest')
    tus = {suites.object_name(t).lower(): (t, folder / suites.object_name(t)) for t in man['translation_units']
           if module in t['modules']}
    done = [(t, p) for t, p in tus.values() if p.is_file()]
    if suite == 'renderer':
        from build_renderer import expectations
        ignore = set()
        expected, absent, _ = expectations(module, done, ignore)
    else:
        expected = {(p.name, name): int(rva, 16) for t, p in done
                    for name, rva in t.get('functions', {}).get(module, {}).items()}
        absent, ignore = ({(p.name, name) for t, p in done for name in t.get(field, {}).get(module, ())}
                          for field in ('not_linked', 'ignore'))
        for key, lib in man.get('libraries', {}).items():
            window = lib.get('funclet_window', {}).get(module)
            members = [str(p) for t, p in done if t.get('lib') == key]
            if window and members:
                locators, dropped = engverify.funclet_layout(original.path, members,
                                                            tuple(int(x, 16) for x in window),
                                                            lib.get('link_order', []))
                for identity, address in locators.items():
                    expected.setdefault(identity, address)
                absent |= dropped
    # Retain exact locators for automatically discovered, named representatives.
    for obj, name, rva, _, _, _ in accepted:
        if obj.lower() in tus and not name.startswith('re:'):
            expected.setdefault((obj, name), int(rva, 16))
    for path in supplemental:
        expected.update({(path.name, fn): int(rva, 16) for fn, rva in cfg.get('crt_functions', {}).items()})
    rows, bindings, _ = engverify.verify(original.path, module, [str(p) for _, p in done] + list(map(str, supplemental)),
                                         expected, absent, ignore, cfg.get('coff_aliases', ()))
    for row in rows:
        if (row['obj'], row['func']) in ignore:
            row['status'] = 'IGNORED'
    return accepted, rows, {k: int(v, 16) for k, v in bindings.items() if isinstance(v, str)}, tus, cfg


def inventory(module, cfg):
    all_rows = json.loads((ROOT / 'analysis/engine_functions.json').read_text(encoding='utf-8'))['functions']
    return {int(r['rva'], 16): r for r in all_rows if r['module'] == module
            and suites.inventory_state(r, cfg) != 'THIRD_PARTY_EXTERNAL'}


def coff_locations(unit, entries):
    """Locate a section from exact symbol/offset pairs in the map."""
    locs = defaultdict(set)
    for sym in unit.symbols:
        if sym['section'] > 0 and sym['class'] in (2, 3):
            locs[sym['section']].update(r - sym['value'] for r in entries.get(sym['name'], ()))
    return locs


def at_one(values):
    return next(iter(values)) if len(values) == 1 else None


def has_literal_match(text, body, fixups):
    """Negative search over the entire text, with only COFF fixups variable."""
    literals(body, fixups)  # Reject unknown widths before searching.
    spans, start = [], 0
    for offset, _, _ in sorted(fixups):
        spans.append((start, body[start:offset]))
        start = offset + 4
    spans.append((start, body[start:]))
    start, anchor = max(spans, key=lambda span: len(span[1]))
    if not anchor:
        return len(text) >= len(body)
    hit = text.find(anchor)
    while hit >= 0:
        base = hit - start
        if 0 <= base <= len(text) - len(body) and all(text.startswith(chunk, base + off) for off, chunk in spans):
            return True
        hit = text.find(anchor, hit + 1)
    return False


def findings_exit(items, reviewed):
    for item in items:
        encoded = json.dumps(item, sort_keys=True, separators=(',', ':')).encode()
        item['id'] = hashlib.sha256(encoded).hexdigest()
        if item['id'] in reviewed:
            item['review'] = reviewed[item['id']]
    return int(any('review' not in item for item in items))


def full_report(old, new, entries, groups, module, folder, libraries, add, *, observe=None,
                evidence=None, objects=None):
    accepted, proof, bindings, tus, cfg = evidence if evidence is not None else fresh_proof(module, old, folder)
    if objects is None:
        objects = read_objects(folder, libraries, entries)
    original_rows = {(r['obj'].lower(), r['func']): r for r in proof}
    strict = defaultdict(list)
    native_names = defaultdict(set)
    for row in proof:
        if row['status'] in ledgercheck.STRICT:
            strict[row['func']].append(row)
            native_names[row.get('qfunc', row['func'])].add(int(row['rva'], 16))
            for name, address, verdict in row.get('checks', ()):
                if address is not None and verdict == 'library ok':
                    native_names[name].add(int(address, 16))
    for rva, names in engverify.load_atlas_names(module).items():
        for name in names:
            native_names[name].add(rva)
    for name, rva in bindings.items():
        native_names[name].add(rva)
    for name, rva, slots in engverify.check_vtables(
            old.path, [str(p) for _, p in tus.values() if p.is_file()], bindings, module):
        if isinstance(rva, str) and slots and all(slot[3] is True for slot in slots):
            native_names[name].add(int(rva, 16))
            for _, symbol, address, _ in slots:
                if symbol == '__purecall':
                    native_names[symbol].add(int(address, 16))

    by_owner, public = defaultdict(lambda: defaultdict(set)), defaultdict(set)
    for e in entries:
        by_owner[e.owner][e.symbol].add(e.rva)
        public[e.symbol].add(e.rva)
    for name, addresses in public.items():
        if name.startswith('??_E'):
            scalar = '??_G' + name[4:]
            if len(addresses) == 1 and addresses == public.get(scalar):
                native_names[name].update(native_names.get(scalar, ()))
                # The ledger locates the native scalar deleting entry. The
                # current object must reproduce its extent and literal bytes
                # before its native address may identify a table target.
                for obj, symbol, rva, size, _, _ in accepted:
                    row = original_rows.get((obj.lower(), symbol), {})
                    if symbol == scalar and row.get('raw_equal') and (row.get('rva'), row.get('size')) == (rva, size):
                        native_names[name].add(int(rva, 16))
    code = {}
    data_offsets = defaultdict(set)
    data_array_extents = defaultdict(list)
    symbol_indices = {}
    for owner, unit in objects.items():
        code[owner] = {i + 1: funcs[0][0] if funcs else f'{name}#{i + 1}'
                       for i, name, funcs, _, _ in patterns(unit)}
        symbol_indices[owner] = {s['index']: s for s in unit.symbols}
        for sym in unit.symbols:
            sec = sym['section']
            if sec > 0 and sec not in code[owner] and sym['class'] in (2, 3):
                data_offsets[owner, sec].add(sym['value'])
                if sym['name'] in CONVAR_ARRAYS:
                    data_array_extents[owner, sec].append((sym['value'], CONVAR_ARRAYS[sym['name']] * 4))
    linked, native = defaultdict(set), defaultdict(set)
    linked_points, native_points = defaultdict(set), defaultdict(set)
    for owner, names in by_owner.items():
        unit = objects.get(owner)
        if unit is None:
            continue
        member = owner.rsplit(':', 1)[-1]
        for sec, locs in coff_locations(unit, names).items():
            linked[owner, sec].update(locs)
        for sym in unit.symbols:
            sec, name, offset = sym['section'], sym['name'], sym['value']
            if sec <= 0 or sym['class'] not in (2, 3):
                continue
            row = original_rows.get((member, name), {})
            if row.get('status') in ledgercheck.STRICT:
                # The verifier's RVA is for the full contribution.
                native[owner, sec].add(int(row['rva'], 16))
            if sec in code[owner]:
                loc = at_one(names.get(name, ()))
                if loc is not None and loc == new.hdr('AddressOfEntryPoint'):
                    native[owner, sec].add(old.hdr('AddressOfEntryPoint') - offset)
            if sym['class'] == 2:
                identity = name
            else:
                identity = member + '!' + name
            candidates = native_names.get(identity, ())
            if not candidates and (sym['class'] == 2 or name.startswith(('.', '$'))):
                candidates = native_names.get(name, ())
            # A conflicting identity cannot locate a contribution.
            if len(candidates) == 1:
                if sec not in code[owner]:
                    native_points[owner, sec, offset].update(candidates)
                elif name in names and not native[owner, sec]:
                    native[owner, sec].add(next(iter(candidates)) - offset)

    # Imports are identified by their DLL and exact name or ordinal.
    iats = [_iat(i) for i in (old, new)]
    externals = defaultdict(set)
    for owner in by_owner:
        if owner in objects:
            for sym in objects[owner].symbols:
                if sym['class'] == 2 and sym['section'] > 0 and sym['name'] in by_owner[owner]:
                    externals[sym['name']].add((owner, sym['section'], sym['value']))

    def definitions(owner, sym):
        if sym['section'] > 0 and sym['class'] != 2:
            return {(owner, sym['section'], sym['value'])}
        return externals.get(sym['name'], ())

    def location(points, sections, key):
        if points[key]:
            return at_one(points[key])
        base = at_one(sections[key[:2]])
        return base + key[2] if base is not None else None

    def paired_targets(owner, sym, addend=0):
        for o, sec, offset in definitions(owner, sym):
            key = o, sec, offset
            sr = location(linked_points, linked, key)
            nr = location(native_points, native, key)
            if sr is not None and nr is not None:
                yield ((nr + addend) & 0xFFFFFFFF, (sr + addend) & 0xFFFFFFFF)
            # Some Intel operands name a section plus the offset of a named
            # item. Its native offset within the section may have changed.
            inner = offset + addend
            if inner != offset and inner in data_offsets.get((o, sec), ()):
                key = o, sec, inner
                sr = location(linked_points, linked, key)
                nr = location(native_points, native, key)
                if sr is not None and nr is not None:
                    yield nr, sr
            for base, size in data_array_extents.get((o, sec), ()):
                if base <= inner < base + size:
                    sr = location(linked_points, linked, (o, sec, base))
                    nr = location(native_points, native, (o, sec, base))
                    if sr is not None and nr is not None:
                        yield nr + inner - base, sr + inner - base
        nr = at_one(native_names.get(sym['name'], ()))
        sr = at_one(public.get(sym['name'], ()))
        if nr is not None and sr is not None:
            yield ((nr + addend) & 0xFFFFFFFF, (sr + addend) & 0xFFFFFFFF)

    def bind_data(owner, sym, addend, original, selected):
        defs = definitions(owner, sym)
        if len(defs) != 1:
            return False
        o, nsec, value = next(iter(defs))
        if not objects[o].sections[nsec - 1]['flags'] & 0xC0:
            return False
        offset = value + addend
        if offset not in data_offsets[o, nsec]:
            offset = value
            original = (original - addend) & 0xFFFFFFFF
            selected = (selected - addend) & 0xFFFFFFFF
        for img, address in ((old, original), (new, selected)):
            section = img.pe.get_section_by_rva(address)
            if section is None or section.Characteristics & 0x20:
                return False
        key = o, nsec, offset
        # A map-backed coordinate must agree with the decoded COFF target.
        mapped = at_one(linked[o, nsec])
        if mapped is not None and mapped + offset != selected:
            return False
        had = original in native_points[key] and selected in linked_points[key]
        native_points[key].add(original)
        linked_points[key].add(selected)
        return not had

    constants = {}

    # A local data section without a map symbol can be reached by a relocation
    # in a located code contribution. Record competing locations as conflicts.
    for owner in by_owner:
        unit = objects.get(owner)
        if unit is None:
            continue
        syms = symbol_indices[owner]
        for sec, source in code[owner].items():
            row = original_rows.get((owner.rsplit(':', 1)[-1], source), {})
            if row.get('status') not in ledgercheck.STRICT:
                continue
            start = at_one(linked[owner, sec])
            before = at_one(native[owner, sec])
            if start is None or before is None:
                continue
            data = unit.section_data(sec - 1)
            stmt = new.get(start, len(data))
            origin = old.get(before, len(data))
            fixups = unit.relocs(sec - 1)
            try:
                if (len(stmt) != len(data) or len(origin) != len(data) or
                        literals(stmt, fixups) != literals(data, fixups) or
                        literals(origin, fixups) != literals(data, fixups)):
                    continue
            except ValueError:
                continue
            fp = engverify.fp_literal_widths(data) if any(k == 6 for _, _, k in fixups) else {}
            for off, index, kind in fixups:
                sym = syms[index]
                if kind != 6 or any(img.relocs and at + off not in img.relocs
                                    for img, at in ((old, before), (new, start))):
                    continue
                addend, = struct.unpack_from('<I', data, off)
                a = target(old, origin, before, off, kind)
                b = target(new, stmt, start, off, kind)
                bind_data(owner, sym, addend, a, b)
                left, right, category = b'', b'', ''
                if off in fp:
                    w = fp[off]
                    left, right = old.get(a, w), new.get(b, w)
                    category = {4: 'float', 8: 'double', 10: 'extended'}[w]
                    if len(left) != w or len(right) != w:
                        continue
                elif sym['name'].startswith(('??_C@_0', '$SG')):
                    left, right = (img.get(r, 4096).partition(b'\0')[:2] for img, r in ((old, a), (new, b)))
                    if not left[1] or not right[1]:
                        continue
                    left, right = left[0], right[0]
                    category = 'string'
                if category:
                    key = (category, a, b)
                    if key not in constants:
                        constants[key] = (left == right)
                        if left != right:
                            add('constant_' + category, [owner, source, sym['name'], hex(off)],
                                [hex(a), left.hex()], [hex(b), right.hex()])

    # Follow relocation edges from located initialized objects. Reconcile
    # competing witnesses before an inferred address can seed another edge.
    while True:
        edges = []
        for (owner, sec), offsets in sorted(data_offsets.items()):
            if owner not in by_owner:
                continue
            unit = objects[owner]
            body = unit.section_data(sec - 1)
            if not body or not unit.sections[sec - 1]['flags'] & 0x40:
                continue
            offsets = sorted(offsets | {len(body)})
            fixups = unit.relocs(sec - 1)
            for lo, hi in zip(offsets, offsets[1:]):
                key = owner, sec, lo
                a = location(native_points, native, key)
                b = location(linked_points, linked, key)
                if a is None or b is None:
                    continue
                for off, idx, kind in fixups:
                    if kind != 6 or not lo <= off <= hi - 4:
                        continue
                    if any(img.relocs and address + off - lo not in img.relocs
                           for img, address in ((old, a), (new, b))):
                        continue
                    x = old.get(a + off - lo, 4)
                    y = new.get(b + off - lo, 4)
                    if len(x) == len(y) == 4:
                        addend, = struct.unpack_from('<I', body, off)
                        sym = symbol_indices[owner][idx]
                        edges.append((owner, sym, addend, target(old, x, 0, 0, kind), target(new, y, 0, 0, kind)))
        changes = sum(bind_data(*edge) for edge in edges)
        if not changes:
            break

    # The named CRT startup contribution locates the four table boundaries by
    # its actual COFF references. Cross-check both copies of the literal bytes.
    for owner in by_owner:
        unit = objects.get(owner)
        if unit is None or '__cinit' not in by_owner[owner]:
            continue
        for sec, name in code[owner].items():
            if name != '__cinit':
                continue
            sr, nr = at_one(linked[owner, sec]), at_one(native[owner, sec])
            if sr is None or nr is None:
                continue
            body, fixups = unit.section_data(sec - 1), unit.relocs(sec - 1)
            a, b = old.get(nr, len(body)), new.get(sr, len(body))
            if len(a) != len(body) or len(b) != len(body) or literals(a, fixups) != literals(b, fixups):
                continue
            if literals(a, fixups) != literals(body, fixups):
                continue
            for off, idx, kind in fixups:
                symbol = reloc_name(unit, idx)
                if kind != 6 or not re.fullmatch(r'___x[ci]_[az]', symbol):
                    continue
                addend, = struct.unpack_from('<I', body, off)
                linked_target = target(new, b, sr, off, kind, addend)
                if linked_target in public[symbol] and (not old.relocs or nr + off in old.relocs):
                    native_names[symbol].add(target(old, a, nr, off, kind, addend))

    def check(owner, unit, sec, nr, sr, lo, hi, slots=None):
        body = unit.section_data(sec - 1)
        syms = {s['index']: s for s in unit.symbols}
        relocations = [(o - lo, sym, k) for o, sym, k in unit.relocs(sec - 1) if lo - 3 <= o < hi]

        def same(off, idx, kind, a, b):
            sym = syms[idx]
            addend, = struct.unpack_from('<I', body, lo + off)
            bound = (a - addend) & 0xFFFFFFFF, (b - addend) & 0xFFFFFFFF
            imp = [iat.get(r) for iat, r in zip(iats, bound)]
            if sym['name'].startswith('__imp_'):
                actual = imp[1]
                if actual and imp[0] == actual and bound[1] in public.get(sym['name'], ()):
                    return None
                return 'import binding ' + sym['name']
            if sym['name'] == '__purecall' and bound[1] in public.get('__purecall', ()):
                callees = []
                for image, rva in zip((old, new), bound):
                    stub = image.get(rva, 11)
                    if stub[:3] != b'\x6a\x19\xe8' or stub[7:] != b'\x83\xc4\x04\xc3':
                        break
                    callees.append(target(image, stub, rva, 3, 20))
                if (len(callees) == 2 and native_names.get('__amsg_exit') == {callees[0]}
                        and public.get('__amsg_exit') == {callees[1]}):
                    return None
            if sym['name'].startswith('??_E') and bound[1] in public.get(sym['name'], ()):
                scalar = '??_G' + sym['name'][4:]
                if public.get(scalar) == {bound[1]} and deleting_stub(old, new, *bound, native_names, public):
                    return None
            if sym['class'] == 3 and sym['section'] in code[owner] and bound[1] in public.get(sym['name'], ()):
                row = original_rows.get((owner.rsplit(':', 1)[-1], sym['name']), {})
                if row.get('status') in ledgercheck.STRICT and int(row['rva'], 16) == bound[0]:
                    extent = unit.section_data(sym['section'] - 1)
                    if (len(extent) == row['size'] and not unit.relocs(sym['section'] - 1)
                            and old.get(bound[0], len(extent)) == new.get(bound[1], len(extent)) == extent):
                        return None
            pairs = set(paired_targets(owner, sym, addend))
            if (a, b) in pairs:
                return None
            if not pairs:
                return 'unresolved symbol ' + sym['name']
            return 'target differs for ' + sym['name']

        def observe(off, idx, a, b, reason):
            slots.append({'offset': off, 'symbol': syms[idx]['name'], 'original': hex(a),
                          'linked': hex(b), 'status': reason or 'equal'})

        try:
            projected = literals(body[lo:hi], relocations)
            if projected != literals(new.get(sr + lo, hi - lo), relocations):
                return 'linked bytes differ from selected COFF contribution'
            return identical_span(old, new, nr + lo, sr + lo, hi - lo, relocations, same,
                                  observe if slots is not None else None,
                                  {i for i, s in syms.items() if s['name'] == '__except_list'})
        except (ValueError, KeyError) as err:
            return str(err)

    functions, data, covered, represented = Counter(), Counter(), [], set()
    data_categories = defaultdict(Counter)
    seen_map = set()
    exact_rvas, identity_rvas = defaultdict(set), defaultdict(set)
    selected = defaultdict(set)
    registrations = []
    vtables = []
    old_text = [old.get(s.VirtualAddress, s.Misc_VirtualSize) for s in old.pe.sections if s.Characteristics & 0x20]
    original_pools = [old.sec_bytes(s) for name, s in old.sections.items() if name in ('.rdata', '.data1', 'CONST')]
    original_data_rvas = sorted({v for values in native_points.values() if len(values) == 1 for v in values})
    declared_sizes = {
        '?g_SSFile@@3PADA': 100,             # engine_vars.cpp, char[100]
        '?g_ConVars@@3PAURConVar@@A': 1900,  # common_stuff.cpp, 95 five-word records
    }
    for owner, names in by_owner.items():
        unit = objects.get(owner)
        if unit is None:
            continue
        member = owner.rsplit(':', 1)[-1]
        tu = tus.get(member)
        source = tu[0]['source'] if tu else owner
        for sec, s in enumerate(unit.sections, 1):
            sr = at_one(linked[owner, sec])
            nr = at_one(native[owner, sec])
            is_code = bool(s['flags'] & 0x20)
            if (is_code and sr is None) or not s['ptr'] or not s['size'] or not s['flags'] & 0x60:
                continue
            if s['name'].startswith(('.debug', '.drectve', '.idata')):
                continue
            defs = defaultdict(set)
            for sym in unit.symbols:
                if sym['section'] != sec or sym['class'] not in (2, 3) or sym['value'] >= s['size']:
                    continue
                if sym['name'] == s['name'] or is_code and not (sym['type'] == 32 or sym['name'] in names):
                    continue
                if sr is not None and sym['value'] + sr in names.get(sym['name'], ()):
                    seen_map.add((owner, sym['name'], sym['value'] + sr))
                defs[sym['value']].add(sym['name'])
            if not defs or min(defs) > 0:
                defs[0].add(code[owner].get(sec, f'{s["name"]}#{sec}'))
            offsets = sorted(defs) + [s['size']]
            for lo, hi in zip(offsets, offsets[1:]):
                symbols = sorted(defs[lo])
                kind = 'function' if is_code else 'data'
                if is_code:
                    rva, linked_rva = (nr + lo if nr is not None else None), sr + lo
                else:
                    key = owner, sec, lo
                    rva = location(native_points, native, key)
                    linked_rva = location(linked_points, linked, key)
                    if linked_rva is None:
                        continue
                details = {'owner': owner, 'source': source, 'linked_rva': hex(linked_rva),
                           'original_rva': hex(rva) if rva is not None else None, 'bytes': hi - lo}
                is_vtable = not is_code and any(n.startswith('??_7') for n in symbols)
                slots = [] if is_vtable else None
                end = hi
                if not is_code and len(symbols) == 1 and symbols[0] in declared_sizes:
                    size = declared_sizes[symbols[0]]
                    tail = new.get(linked_rva + size, hi - lo - size) if lo + size < hi else b''
                    if tail and not any(tail) and len(tail) == hi - lo - size:
                        if all(off < lo + size for off, _, _ in unit.relocs(sec - 1) if lo <= off < hi):
                            end = lo + size
                            data['padding_tails'] += 1
                            details['link_padding'] = len(tail)
                            details['bytes'] = size
                reason = (check(owner, unit, sec, rva - lo, linked_rva - lo, lo, end, slots)
                          if rva is not None else 'original mapping open')
                if not is_code and rva is not None:
                    following = bisect_right(original_data_rvas, rva)
                    if following < len(original_data_rvas) and original_data_rvas[following] < rva + end - lo:
                        next_rva = original_data_rvas[following]
                        # The next named object limits what this symbol can
                        # establish, but the unclaimed tail is still reported.
                        details['next_original_data_rva'] = hex(next_rva)
                        if reason and reason.startswith('literal bytes'):
                            mismatch = int(reason.split(' +', 1)[1].split(':', 1)[0], 16)
                            if rva + mismatch >= next_rva:
                                reason = 'native extent ends before the linked contribution'
                status = 'equal'
                if reason:
                    status = ('unmapped' if rva is None else 'extent_open' if 'native extent' in reason else
                              'unresolved' if 'unresolved symbol' in reason else
                              'relocations_differ' if reason == 'relocation sites' else 'different')
                if is_code:
                    section_bytes = unit.section_data(sec - 1)[lo:hi]
                    unit_fixups = [(o - lo, sym, k) for o, sym, k in unit.relocs(sec - 1) if lo - 3 <= o < hi]
                    if rva is None and not any(strict[symbol] for symbol in symbols):
                        try:
                            if (literals(section_bytes, unit_fixups) == literals(new.get(sr + lo, hi - lo), unit_fixups)
                                    and not any(has_literal_match(t, section_bytes, unit_fixups) for t in old_text)):
                                status = 'no_literal_match'
                                reason = 'no original code span has these literal bytes'
                        except ValueError:
                            pass
                    for symbol in symbols:
                        selected[symbol].add(owner)
                        row = original_rows.get((member, symbol), {})
                        extern = any(sy['name'] == symbol and sy['class'] == 2 and sy['section'] == sec
                                     for sy in unit.symbols)
                        if reason and extern and s['flags'] & 0x1000 and row.get('status') not in ledgercheck.STRICT \
                                and any(r['obj'].lower() != member for r in strict[symbol]):
                            add('selected_other_copy', [owner, symbol], [
                                [r['obj'], r['rva'], r['size']] for r in strict[symbol]], dict(details, reason=reason))
                        if row.get('status') == 'NOT_LINKED':
                            add('selected_declared_absent', [owner, symbol], 'manifest not_linked', details)
                        if rva is not None:
                            represented.add((ledgercheck.stable_symbol(module, row.get('obj', member), symbol), rva))
                    if rva is not None:
                        covered.append((rva, rva + hi - lo))
                        identity_rvas[sr + lo].add(rva)
                        if not reason:
                            exact_rvas[sr + lo].add(rva)
                    for off, idx, reloc_kind in unit.relocs(sec - 1):
                        if reloc_kind != 20 or not lo <= off < hi:
                            continue
                        name = reloc_name(unit, idx)
                        if name in ('_atexit', '__onexit'):
                            # The direct push/call form provides a static handler.
                            # Other forms need instruction-level data flow.
                            callbacks = []
                            if off >= lo + 6:
                                for img, addr in ((old, rva), (new, sr + lo)):
                                    push = img.get(addr + off - lo - 6, 6) if addr is not None else b''
                                    callbacks.append(struct.unpack_from('<I', push, 1)[0] - img.base
                                                     if len(push) == 6 and push[0] == 0x68 and push[5] == 0xE8 else None)
                            registrations.append({'functions': symbols, 'site': hex(sr + off - 1),
                                                  'callee': name, 'callbacks': callbacks, 'body_equal': not reason})
                if reason:
                    details['linked_sha256'] = hashlib.sha256(new.get(linked_rva, hi - lo)).hexdigest()
                    if rva is not None:
                        details['original_sha256'] = hashlib.sha256(old.get(rva, hi - lo)).hexdigest()
                    add(kind + '_' + status, [owner, symbols], details['original_rva'], dict(details, reason=reason))
                if observe is not None:
                    observe(owner, source, sec, lo, end, rva, linked_rva, symbols, status, reason)
                (functions if is_code else data)[status] += 1
                if is_vtable:
                    vtables.append(dict(details, symbols=symbols, status=status, slots=slots))
                    data['vtable_' + status] += 1
                if not is_code and any(k == 6 and lo <= off < hi for off, _, k in unit.relocs(sec - 1)):
                    data['pointer_' + status] += 1
                if not is_code:
                    group = 'first_party'
                    if s['name'].startswith(('.xdata', '.pdata')) or any('unwind' in n.lower() for n in symbols):
                        group = 'exception'
                    elif owner.startswith(('libcmt:', 'libmmt:')):
                        group = 'crt'
                    elif tu is None:
                        group = 'library'
                    elif any(n.startswith(('??_C@', '$SG')) for n in symbols):
                        group = 'string_pool'
                    elif any(n.startswith(('$T', '_2_')) for n in symbols) or s['name'] == '.data1':
                        group = 'compiler_pool'
                    elif len(symbols) > 1:
                        group = 'aliases'
                    data_categories[group][status] += 1
                    if group in ('compiler_pool', 'string_pool') and status == 'unmapped':
                        packet = unit.section_data(sec - 1)[lo:hi]
                        if group == 'string_pool':
                            width = 2 if any(n.startswith('??_C@_1') for n in symbols) else 1
                            last = next((i + width for i in range(0, len(packet) - width + 1, width)
                                         if packet[i:i+width] == bytes(width)), 0)
                            packet = packet[:last]
                        if packet and not any(lo <= off < hi for off, _, _ in unit.relocs(sec - 1)):
                            if any(packet in pool for pool in original_pools):
                                data_categories[group]['unmapped_with_equal_values'] += 1

    thunk_index = defaultdict(list)
    if '.text' in old.sections:
        section = old.sections['.text']
        blob = old.get(section.VirtualAddress, section.Misc_VirtualSize)
        for m in re.finditer(rb'\xff\x25....', blob, re.S):
            address, = struct.unpack_from('<I', m[0], 2)
            identity = iats[0].get(address - old.base)
            if identity:
                thunk_index[identity].append(section.VirtualAddress + m.start())
    for e in entries:
        if e.function and (e.owner, e.symbol, e.rva) not in seen_map:
            stub = new.get(e.rva, 6)
            if e.owner.endswith('.dll') and len(stub) == 6 and stub[:2] == b'\xff\x25':
                pointer, = struct.unpack_from('<I', stub, 2)
                identity = iats[1].get(pointer - new.base)
                if identity and len(thunk_index[identity]) == 1:
                    functions['import_thunk_equal'] += 1
                    continue
            functions['map_only'] += 1
            add('function_map_only', [e.owner, e.symbol], None, hex(e.rva))
    absent = defaultdict(list)
    for obj, symbol, rva, size, _, source in accepted:
        if (symbol, int(rva, 16)) not in represented:
            absent[symbol, rva].append([obj, source, size])
    for (symbol, rva), copies in sorted(absent.items()):
        add('original_function_unrepresented', [symbol, rva], copies, sorted(selected[symbol]))
    candidates = inventory(module, cfg)
    unseen = [hex(rva) for rva, row in candidates.items()
              if not any(start <= rva and rva + row['size'] <= stop for start, stop in covered)]
    if unseen:
        add('original_inventory_unmapped', module, sorted(unseen), None)

    ctor = constructor_report(old, new, groups, public, native_names, identity_rvas, add)
    for reg in registrations:
        callbacks = reg['callbacks']
        reg['handler_equal'] = (len(callbacks) == 2 and callbacks[0] is not None
                                and callbacks[0] in identity_rvas.get(callbacks[1], ()))
    ctor['static_registration_sites'] = registrations
    abi = []
    native_exports = getattr(old.pe, 'DIRECTORY_ENTRY_EXPORT', None)
    linked_exports = getattr(new.pe, 'DIRECTORY_ENTRY_EXPORT', None)
    if native_exports and linked_exports:
        targets = {(e.ordinal, e.name): e.address for e in native_exports.symbols if not e.forwarder}
        for e in linked_exports.symbols:
            if e.forwarder or (e.ordinal, e.name) not in targets:
                continue
            want = targets[e.ordinal, e.name]
            verified = want in exact_rvas.get(e.address, ())
            name = (e.name or b'').decode('latin1')
            abi.append({'export': name, 'ordinal': e.ordinal, 'entry_body_equal': verified,
                        'linked_symbols': sorted(s.symbol for s in entries if s.rva == e.address and s.function)})
            if not verified:
                add('export_target_unproven', [e.ordinal, name], hex(want), hex(e.address))
    with (ROOT / 'recon/discarded_copies.tsv').open(encoding='utf-8') as stream:
        listed = [r for r in csv.DictReader((line for line in stream if not line.startswith('#')), delimiter='\t')
                  if r['image'] == module]
    for row in listed:
        picks = [e for e in entries if e.symbol == row['symbol']]
        row['selected'] = [e.owner for e in picks]
        row['linked_body_equal'] = len(picks) == 1 and int(row['rva'], 16) in exact_rvas.get(picks[0].rva, ())
    entry = new.hdr('AddressOfEntryPoint')
    if old.hdr('AddressOfEntryPoint') not in exact_rvas.get(entry, ()):
        add('entry_unproven', 'entry', hex(old.hdr('AddressOfEntryPoint')), hex(entry))
    tables = {}
    if module in ('d3d.ren', 'soft.ren'):
        name = '?g_ConVars@@3PAURConVar@@A'
        table_names = {k: set(v) for k, v in native_names.items()}
        for symbol, owners in externals.items():
            if len(owners) == 1:
                coordinates = next(iter(owners))
                rva = location(native_points, native, coordinates)
                if rva is not None:
                    table_names.setdefault(symbol, set()).add(rva)
        tables[name] = renderer_convars(old, new, at_one(native_names[name]), at_one(public[name]),
                                       entries, table_names, add)
        name = '?g_ObjectHandlers@@3PAUObjectHandler@@A'
        # The table RVAs are witnessed by the object handling functions in
        # drawobjects.cpp and by the native table rows in the renderer sources.
        original_table = {'d3d.ren': 0x4e9a0, 'soft.ren': 0x379e0}[module]
        tables[name] = renderer_handlers(old, new, original_table, at_one(public[name]),
                                        entries, native_names, add)
    return {'functions': dict(functions), 'data': dict(data), 'constructors': ctor,
            'export_bodies': abi, 'discarded_table_rows': listed,
            'object_proof_rows': dict(Counter(r['status'] for r in proof)),
            'tables': tables,
            'constant_references': dict(Counter(k[0] + ('_equal' if v else '_different') for k, v in constants.items())),
            'data_categories': {k: dict(v) for k, v in sorted(data_categories.items())},
            'vtables': vtables,
            'original_accepted_identities_unrepresented': len(absent),
            'original_inventory_unmapped': len(unseen),
            'map_function_rows': sum(e.function for e in entries)}


def renderer_convars(old, new, nr, sr, entries, native_names, add):
    """Audit the 95 five-word RConVar records, without the COFF tail padding."""
    if nr is None or sr is None:
        add('table_unproven', 'g_ConVars', nr, sr)
        return {}
    by_rva = defaultdict(set)
    for e in entries:
        by_rva[e.rva].add(e.symbol)
    # These are element pointers into arrays, not eleven separate globals.
    # Their declared bounds are in common_stuff.cpp.
    array_addresses = defaultdict(set)
    for rva, symbols in by_rva.items():
        for symbol in symbols & CONVAR_ARRAYS.keys():
            native = at_one(native_names.get(symbol, ()))
            if native is not None:
                for i in range(CONVAR_ARRAYS[symbol]):
                    array_addresses[rva + i * 4].add(native + i * 4)
    stats = Counter()
    for i in range(95):
        x, y = [struct.unpack('<5I', image.get(start + i * 20, 20))
                for image, start in ((old, nr), (new, sr))]
        a, b = [image.pe.get_string_at_rva(value - image.base).decode('latin1')
                for image, value in ((old, x[0]), (new, y[0]))]
        stats['names_equal'] += a == b
        stats['defaults_equal'] += x[3] == y[3]
        if a != b:
            add('table_string', ['g_ConVars', i], a, b)
        if x[3] != y[3]:
            add('table_default', ['g_ConVars', i], hex(x[3]), hex(y[3]))
        for field in (1, 2, 4):
            if not (x[field] or y[field]):
                stats['null_pointers_equal'] += 1
                continue
            actual = y[field] - new.base
            expected = x[field] - old.base
            candidates = {v for s in by_rva[actual] for v in native_names.get(s, ())} | array_addresses.get(actual, set())
            if x[field] and y[field] and candidates == {expected}:
                stats['named_pointers_equal'] += 1
            else:
                status = 'unproven' if x[field] and y[field] and not candidates else 'different'
                stats['pointers_' + status] += 1
                add('table_pointer_' + status, ['g_ConVars', i, field], x[field], y[field])
    return dict(stats)


def renderer_handlers(old, new, nr, sr, entries, native_names, add):
    """Compare the ten ObjectHandler records by field and function identity."""
    if sr is None:
        add('table_unproven', 'g_ObjectHandlers', hex(nr), None)
        return {}
    by_rva = defaultdict(set)
    for e in entries:
        by_rva[e.rva].add(e.symbol)
    a, b = [struct.unpack('<50I', image.get(start, 200)) for image, start in ((old, nr), (new, sr))]
    stats = Counter()
    for i, (x, y) in enumerate(zip(a, b)):
        if i % 5 == 2 or not (x or y):
            status = 'equal' if x == y else 'different'
        else:
            identities = {v for s in by_rva[y - new.base] for v in native_names.get(s, ())}
            status = 'equal' if identities == {x - old.base} else 'unproven' if x and y and not identities else 'different'
        stats[status] += 1
        if status != 'equal':
            add('table_handler_' + status, ['g_ObjectHandlers', i // 5, i % 5], hex(x), hex(y))
    return dict(stats)


def reloc_name(unit, index):
    return next(s['name'] for s in unit.symbols if s['index'] == index)


def constructor_report(old, new, groups, public, native_names, identity_rvas, add):
    result = {}

    def slots(image, lo, hi):
        body = image.get(lo, hi - lo)
        if hi < lo or (hi - lo) % 4 or len(body) != hi - lo:
            raise ValueError('invalid constructor bounds')
        return [v - image.base if v else 0 for (v,) in struct.iter_unpack('<I', body)]

    # Intel emits ___sti__ functions into the same XC table as VC5.
    for kind in ('c', 'i'):
        start, stop = ('___x' + kind + '_' + k for k in ('a', 'z'))
        sr, se = at_one(public.get(start, ())), at_one(public.get(stop, ()))
        nr, ne = at_one(native_names.get(start, ())), at_one(native_names.get(stop, ()))
        contributions = [(name, hex(rva), size) for name, rva, size in groups
                         if name.startswith('.CRT$X' + kind.upper())]
        current = slots(new, sr, se + 4) if sr is not None and se is not None else []
        prior = slots(old, nr, ne + 4) if nr is not None and ne is not None else None
        status = 'unproven'
        folded_empty = []
        if prior is not None and sr is not None and se is not None:
            a, b = [v for v in prior if v], [v for v in current if v]
            old_empty = [i for i, x in enumerate(a) if a.count(x) > 1 and old.get(x, 1) == b'\xc3']
            new_empty = [i for i, y in enumerate(b) if b.count(y) > 1 and new.get(y, 1) == b'\xc3']
            folded_empty = sorted(set(old_empty) & set(new_empty))
            located = [a[i] if i in folded_empty else at_one(identity_rvas.get(y, ())) for i, y in enumerate(b)]
            positions = [a.index(x) for x in located if a.count(x) == located.count(x) == 1]
            if len(a) != len(b) or (old_empty and new_empty and old_empty != new_empty):
                status = 'different'
            elif a == located:
                status = 'equal'
            elif positions != sorted(positions) or all(len(identity_rvas.get(y, ())) == 1 for y in b):
                status = 'different'
        if status != 'equal':
            add('constructor_' + status, kind, prior, current)
        result[kind] = {'status': status, 'original': prior, 'linked': current,
                        'linked_nonnull': sum(bool(v) for v in current), 'groups': contributions,
                        'folded_empty_positions': folded_empty}
    return result


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('linked', type=Path)
    ap.add_argument('map')
    ap.add_argument('original', type=Path)
    ap.add_argument('--module', help='manifest image name (default: original file name)')
    ap.add_argument('--objects', type=Path, help='COFF object directory (default: obj/ next to the map)')
    ap.add_argument('--library', type=Path, action='append', default=[])
    ap.add_argument('--reviewed', type=Path, help='JSON object mapping exact finding IDs to review reasons')
    ap.add_argument('--pe-only', action='store_true')
    args = ap.parse_args(argv)
    if not args.pe_only and args.map == '-':
        ap.error('a full audit needs the map')
    try:
        old, new = Image(args.original), Image(args.linked)
        if old.hdr('Machine') != 0x14C or new.hdr('Machine') != 0x14C:
            raise ValueError('expected two x86 PE images')
        items = []

        def add(kind, key, original, linked):
            items.append({'kind': kind, 'key': key, 'original': original, 'linked': linked})

        reviewed = json.loads(args.reviewed.read_text(encoding='utf-8')) if args.reviewed else {}
        if not isinstance(reviewed, dict) or any(not re.fullmatch('[a-f0-9]{64}', k) or
                                                 not isinstance(v, str) or not v.strip() for k, v in reviewed.items()):
            raise ValueError('review file needs finding IDs and nonempty reasons')
        report = pe_report(old, new, add)
        entries, groups = [], []
        if args.map != '-':
            entries, groups = linker_map(Path(args.map).read_text(encoding='latin1'), new)
        if args.pe_only:
            report['map_function_rows'] = sum(e.function for e in entries)
            if not report['identical_except_timestamps']:
                add('pe_content_unclassified', args.linked.name, *report['sha256'])
        else:
            names = {p.stem.lower(): p.stem for p in (ROOT / 'recon/state').glob('*.tsv')}
            requested = args.module or args.original.name
            module = names.get(requested.lower(), requested)
            folder = args.objects or Path(args.map).parent / 'obj'
            if not folder.is_dir():
                raise ValueError('object directory is missing: ' + str(folder))
            report.update(full_report(old, new, entries, groups, module, folder, args.library, add))
        report['findings'] = items
        report['finding_counts'] = dict(Counter(item['kind'] for item in items))
        rc = findings_exit(items, reviewed)
        print(json.dumps(report, indent=2))
        return rc
    except (OSError, ValueError, KeyError, RuntimeError, struct.error, PEFormatError) as err:
        print('linkcheck: ' + str(err), file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
