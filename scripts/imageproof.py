"""Audit Blood II PE32 images, preserving two-sided byte and reference evidence."""

import argparse
from bisect import bisect_left, bisect_right
from collections import Counter, defaultdict
import ctypes
from ctypes import wintypes
from dataclasses import asdict, dataclass
from functools import lru_cache
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time

sys.dont_write_bytecode = True

import build
import build_all
import coff
import engverify
import imagegraph
import ledgercheck
import linkcheck
import measure
import suites
from pecompare import HDR_FIELDS, Image, STRICT_CLASSES, _iat, compare_functions, verify_targets
from pefile import PEFormatError
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_INS_LEA, X86_OP_IMM, X86_OP_MEM, X86_OP_REG

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'build/game'
REPORTS = ROOT / 'build/imageproof'
LEVELS = ('UNPROVEN', 'FUNCTION_STRICT', 'LINKED_CODE_STRICT', 'LINKED_DATA_STRICT',
          'IMAGE_STRUCTURALLY_VERIFIED', 'IMAGE_EXACT_EXCEPT_BUILD_METADATA', 'IMAGE_BIT_EXACT')
CODE = {'first-party code', 'compiler-generated', 'COMDAT copy', 'thunk', 'CRT', 'library'}
DATA = {'constant pool', 'string', 'vtable', 'table', 'initialised data', '.bss extent',
        'exception data', 'constructor table'}
GAME = {row[0]: row for row in measure.TARGETS}
SRES = {name: suites.input_path(path) for name, path in (
    ('sres_2.1', 'oracle/extracted/b2.1/BLOOD2P2.REZ/SRES.DLL'),
    ('sres_nm', 'oracle/extracted/b2.1_nightmares/BLOOD2NM.REZ/SRES.DLL'))}
MODULES = ['ima.dll', 'softsnd.dll', 'soft.ren', 'd3d.ren', 'Server.dll', 'Client.exe', *GAME, *SRES]


def digest(data):
    return hashlib.sha256(data).hexdigest()


def hashes(paths):
    return {str(p.resolve()): digest(p.read_bytes()) for p in sorted(set(paths))}


def write_json(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_suffix('.tmp')
    tmp.write_text(json.dumps(value, separators=(',', ':'), sort_keys=True) + '\n', encoding='utf-8')
    tmp.replace(path)


@dataclass(frozen=True)
class Range:
    domain: str
    start: int
    end: int
    section: str
    rva: int | None
    kind: str
    owner: str = ''
    symbols: tuple = ()
    proven: bool = False
    status: str = 'unexplained'


@dataclass(frozen=True)
class Pair:
    old: int
    new: int
    size: int
    kind: str
    owner: str
    symbols: tuple
    evidence: str
    proven: bool


@dataclass(frozen=True)
class ObjectBytes:
    """An extent from one side's own inventory. Targets are (offset, type, addend, RVA)."""
    start: int
    size: int
    kind: str
    payload: bytes
    targets: tuple = ()


def verify_object(old, new, relation, out, scope):
    """Compare independently bounded objects, including every bit and ordered fixup slot."""
    address = dict(original=old.start, linked=new.start)
    if old.kind != new.kind:
        out.add('VALUE', scope, **address, classes=[old.kind, new.kind])
        return False
    if old.size != new.size:
        out.add('EXTENT', scope, **address, sizes=[old.size, new.size])
        return False
    if old.kind == '.bss extent':
        if old.payload or new.payload or old.targets or new.targets:
            out.add('VALUE', scope, **address, problem='zero-fill contains initialized bytes or fixups')
            return False
        return True
    if len(old.payload) != old.size or len(new.payload) != new.size:
        out.add('EXTENT', scope, **address, problem='truncated payload')
        return False
    left = [(off, kind, addend) for off, kind, addend, _ in old.targets]
    right = [(off, kind, addend) for off, kind, addend, _ in new.targets]
    if left != right:
        out.add('TARGET', scope, **address, problem='fixup sites, types or addends differ')
        return False
    position = 0
    for off, kind, _ in left:
        if kind not in (6, 7, 20) or off < position or off + 4 > old.size:
            out.add('TARGET', scope, **address, problem='overlapping or unsupported fixup')
            return False
        position = off + 4
    fixups = [(off, None, kind) for off, kind, _ in left]
    a = linkcheck.literals(old.payload, fixups)
    b = linkcheck.literals(new.payload, fixups)
    good = a == b
    if not good:
        p = next(i for i, (x, y) in enumerate(zip(a, b)) if x != y)
        out.add('VALUE', scope, **address, offset=p, bits=[a[p:p+8].hex(), b[p:p+8].hex()])
    for (off, _, _, x), (_, _, _, y) in zip(old.targets, new.targets):
        if not relation.supports(x, y):
            out.add('ORDER' if old.kind == 'constructor table' else 'TARGET', scope,
                    **address, offset=off, original_target=x, linked_target=y)
            good = False
    return good


class Findings:
    def __init__(self):
        self.items = []

    def add(self, kind, scope, **fields):
        self.items.append(dict(kind=kind, scope=scope, **fields))

    def legacy(self, kind, key, original, linked):
        scope = ('code' if kind.startswith(('function', 'original_', 'selected_', 'export_target', 'entry_'))
                 else 'data' if kind.startswith(('constant_', 'data_', 'constructor_')) else 'image')
        reason = linked.get('reason', '') if isinstance(linked, dict) else ''
        category = ('EXTENT' if 'extent' in kind or 'extent' in reason else
                    'ORDER' if kind.startswith('constructor') else
                    'MISSING' if 'unmapped' in kind or 'unrepresented' in kind else
                    'TARGET' if ('target' in kind or 'symbol' in reason or 'relocation' in reason or
                                 kind in ('import', 'export', 'entry_unproven')) else
                    'UNEXPECTED' if kind.startswith(('selected_', 'function_map_only')) else 'VALUE')
        if kind.startswith('constructor_') and isinstance(original, list) and isinstance(linked, list):
            a, b = sum(bool(x) for x in original), sum(bool(x) for x in linked)
            if a != b:
                category = 'MISSING' if b < a else 'UNEXPECTED'
        self.add(category, scope, diagnostic=kind, key=key, original=original, linked=linked)

    def finish(self, reviewed):
        for item in self.items:
            fields = {k: v for k, v in item.items() if k not in ('id', 'review')}
            item['id'] = digest(json.dumps(fields, sort_keys=True).encode())
            if item['id'] in reviewed:
                item['review'] = reviewed[item['id']]


SETTLED = ('proven', 'one_reference')


def level(findings, source, full, file_exact, metadata_exact):
    blocked = {item['scope'] for item in findings}
    if not source or 'input' in blocked:
        return LEVELS[0]
    depth = 1
    for scope in ('code', 'data', 'image'):
        if scope in blocked:
            break
        if scope == 'image' and not full:
            break
        depth += 1
    if depth == 4 and metadata_exact:
        depth += 1 + file_exact
    return LEVELS[depth]


def physical(image, out):
    """Partition actual file bytes and virtual zero-fill bytes. Keep invalid domains visible."""
    n = len(image.data)
    regions = []
    headers = image.hdr('SizeOfHeaders')
    if not 0 < headers <= n:
        out.add('EXTENT', 'image', problem='invalid SizeOfHeaders', size=headers)
    regions.append(Range('file', 0, min(headers, n), 'headers', 0, 'headers', 'PE'))
    if len(image.sections) != len(image.pe.sections):
        out.add('MERGED', 'image', problem='duplicate PE section names')
    virtual = [(0, headers, 'headers')]
    for sec in image.pe.sections:
        name = sec.Name.rstrip(b'\0').decode('latin1')
        rva, off, raw, used = (sec.VirtualAddress, sec.PointerToRawData,
                               sec.SizeOfRawData, sec.Misc_VirtualSize)
        logical = used or raw
        virtual.append((rva, rva + max(raw, logical), name))
        actual = min(raw, max(n - off, 0))
        if raw != actual:
            out.add('EXTENT', 'image', section=name, problem='truncated section', size=raw, available=actual)
        count = min(logical, actual)
        if count:
            regions.append(Range('file', off, off + count, name, rva, 'unexplained'))
        if count < actual:
            padding = image.data[off + count:off + actual]
            align = image.hdr('FileAlignment')
            is_fill = align and raw == ((logical + align - 1) // align) * align and not any(padding)
            regions.append(Range('file', off + count, off + actual, name, rva + count,
                                 'alignment padding' if is_fill else 'unexplained',
                                 'linker' if is_fill else ''))
        if logical > raw:
            regions.append(Range('zero', rva + raw, rva + logical, name, rva + raw,
                                 '.bss extent', 'PE loader'))
    ends = {}
    for start, stop, name in sorted(virtual):
        previous = ends.get('virtual', 0)
        if start < previous or stop > image.hdr('SizeOfImage'):
            out.add('EXTENT', 'image', section=name, problem='overlapping or out-of-image RVA range',
                    rva=start, end=stop)
        ends['virtual'] = max(previous, stop)
    return regions


def range_map(image, base, claims, out, side):
    """Sweep claims over the physical denominator, producing disjoint ranges."""
    mapped, totals = [], Counter()
    rvas = sorted((r.rva, r.rva + r.end - r.start, i)
                  for i, r in enumerate(base) if r.rva is not None and r.end > r.start)
    rva_starts = [r[0] for r in rvas]
    overlays = defaultdict(list)
    for rva, size, kind, owner, symbols, proven in claims:
        end = rva + size
        i = max(0, bisect_right(rva_starts, rva) - 1)
        remaining = size
        while i < len(rvas) and rvas[i][0] < end:
            lo, hi, index = rvas[i]
            first, last = max(lo, rva), min(hi, end)
            if first < last:
                region = base[index]
                p = region.start + first - lo
                overlays[index].append((p, p + last - first, kind, owner, symbols, proven))
                remaining -= last - first
            i += 1
        if remaining:
            out.add('EXTENT', 'code' if kind in CODE else 'data' if kind in DATA else 'image',
                    side=side, rva=rva, size=size, owner=owner, symbols=symbols,
                    problem='claim crosses the backed image')

    for domain in ('file', 'zero'):
        events = defaultdict(lambda: [[], []])
        if domain == 'file':
            events[0]
            events[len(image.data)]
        records = []
        for i, r in enumerate(base):
            if r.domain != domain:
                continue
            records.append((r, True))
            for lo, hi, kind, owner, symbols, proven in overlays[i]:
                records.append((Range(domain, lo, hi, r.section, r.rva + lo - r.start,
                                      kind, owner, symbols, proven), False))
        for i, (r, _) in enumerate(records):
            if r.end > r.start:
                events[r.start][0].append(i)
                events[r.end][1].append(i)
        active = set()
        points = sorted(events)
        for start, end in zip(points, points[1:]):
            begins, ends = events[start]
            active.difference_update(ends)
            active.update(begins)
            substrate = [records[i][0] for i in active if records[i][1]]
            covering = {records[i][0] for i in active if not records[i][1]}
            if not substrate and domain == 'zero':
                continue
            physical_range = substrate[0] if substrate else Range(domain, start, end, 'overlay/gap', None, 'unexplained')
            options = {(r.kind, r.owner, r.symbols, r.start, r.end) for r in covering}
            wrong_fill = (physical_range.kind == 'alignment padding' and
                          any(r.kind != 'alignment padding' for r in covering))
            if len(substrate) > 1 or len(options) > 1 or wrong_fill:
                out.add('MERGED', 'image', side=side, domain=domain, start=start, end=end,
                        problem='overlapping ownership', claims=sorted(options))
                covering = set()
                physical_range = Range(domain, physical_range.start, physical_range.end,
                                       physical_range.section, physical_range.rva, 'unexplained')
            picked = max(covering, key=lambda r: bool(r.proven)) if covering else physical_range
            rva = None if picked.rva is None else picked.rva + start - picked.start
            status = picked.proven if isinstance(picked.proven, str) else (
                'proven' if picked.proven else 'unexplained')
            proven = status in ('proven', 'derived')
            row = Range(domain, start, end, picked.section, rva, picked.kind, picked.owner,
                        picked.symbols, proven, status)
            size = end - start
            mapped.append(row)
            totals['bytes'] += size
            totals['class:' + row.kind] += size
            totals[status] += size
            if not row.proven:
                section = image.sections.get(row.section)
                code = section is not None and bool(section.Characteristics & 0x20)
                scope = ('code' if code and row.kind != 'alignment padding' else
                         'data' if row.kind in DATA or (section is not None and
                         row.section in ('.data', '.rdata', '.bss', 'CONST', '.data1')) else 'image')
                totals['open_' + scope] += size
    for scope in ('code', 'data', 'image'):
        if totals['open_' + scope]:
            out.add('MISSING' if side == 'original' else 'UNEXPECTED', scope, side=side,
                    bytes=totals['open_' + scope], problem='bytes with an open proof obligation')
    return [asdict(r) for r in mapped], dict(totals)


def resource_rows(image):
    result = {}

    def walk(directory, keys):
        for entry in directory.entries:
            key = keys + (str(entry.name) if entry.name is not None else entry.id,)
            if hasattr(entry, 'directory'):
                walk(entry.directory, key)
            else:
                data = entry.data.struct
                body = image.get(data.OffsetToData, data.Size)
                if key in result or len(body) != data.Size:
                    raise ValueError(f'invalid resource entry {key}')
                result[key] = (data.OffsetToData, body, data.CodePage, data.Reserved)

    if hasattr(image.pe, 'DIRECTORY_ENTRY_RESOURCE'):
        walk(image.pe.DIRECTORY_ENTRY_RESOURCE, ())
    return result


def compare_imports(old, new, out):
    a, b = old.imports(), new.imports()
    if a == b:
        return
    counts = [Counter((dll, name) for dll, names in table for name in names) for table in (a, b)]
    if counts[0] == counts[1]:
        out.add('ORDER', 'image', table='imports', original=a, linked=b)
    else:
        out.add('TARGET', 'image', table='imports', original=list((counts[0] - counts[1]).items()),
                linked=list((counts[1] - counts[0]).items()))


def compare_resources(a_res, b_res, pairs, claims, out):
    for key in sorted(a_res.keys() | b_res.keys(), key=str):
        a, b = a_res.get(key), b_res.get(key)
        name = ('/'.join(map(str, key)),)
        if a is None or b is None:
            out.add('MISSING' if b is None else 'UNEXPECTED', 'image', resource=key)
        # The code page stands in the resource's data entry, not in its payload: a difference there is a finding of its own.
        if a and b and a[2:] != b[2:]:
            out.add('VALUE', 'image', resource=key, original=a[2:], linked=b[2:])
        if (a is not None and b is not None and a[1] and
                verify_object(ObjectBytes(a[0], len(a[1]), 'resource', a[1]),
                              ObjectBytes(b[0], len(b[1]), 'resource', b[1]), None, out, 'image')):
            pairs.append(Pair(a[0], b[0], len(a[1]), 'resource', 'PE', name, 'type/name/language and payload', True))
        else:
            for i, r in enumerate((a, b)):
                if r and r[1]:
                    claims[i].append((r[0], len(r[1]), 'resource', 'PE', name, False))


def compare_pe(old, new, out, pairs, claims):
    report = linkcheck.pe_report(old, new, out.legacy)
    report['header_changes'] = {field: [old.hdr(field), new.hdr(field)] for field in HDR_FIELDS
                                if old.hdr(field) != new.hdr(field)}
    compare_imports(old, new, out)
    records = []
    for side, img in enumerate((old, new)):
        rels = [(r.rva, r.type) for block in getattr(img.pe, 'DIRECTORY_ENTRY_BASERELOC', ())
                for r in block.entries]
        records.append(rels)
        bad = [(rva, kind) for rva, kind in rels if kind not in (0, 3) or (kind == 3 and len(img.get(rva, 4)) != 4)]
        repeated = [rva for rva, count in Counter(rva for rva, kind in rels if kind).items() if count > 1]
        if bad or repeated:
            out.add('TARGET', 'image', side=side, invalid_relocations=bad, duplicate_sites=repeated)
        for index, kind in ((0, 'export table'), (1, 'import table'), (2, 'resource'),
                            (3, 'exception data'), (5, 'relocation table'), (12, 'IAT')):
            if index >= len(img.pe.OPTIONAL_HEADER.DATA_DIRECTORY):
                continue
            entry = img.pe.OPTIONAL_HEADER.DATA_DIRECTORY[index]
            rva, size = entry.VirtualAddress, entry.Size
            if not rva or not size:
                continue
            # The resource directory can include its payloads. Reserve ownership for
            # the payloads and keep the enclosing directory a separate PE diagnostic.
            if index != 2:
                claims[side].append((rva, size, kind, 'PE', (), False))
        for rva, name in _iat(img).items():
            if not any(k == 'IAT' and x <= rva <= x + n - 4 for x, n, k, *_ in claims[side]):
                claims[side].append((rva, 4, 'IAT', 'PE', (name,), False))
    by_import = [defaultdict(list), defaultdict(list)]
    for i, img in enumerate((old, new)):
        for rva, name in _iat(img).items():
            by_import[i][name].append(rva)
    endpoints = {}
    for name in by_import[0].keys() & by_import[1].keys():
        if len(by_import[0][name]) == len(by_import[1][name]) == 1:
            a, b = by_import[0][name][0], by_import[1][name][0]
            endpoints[a] = b
    compare_resources(resource_rows(old), resource_rows(new), pairs, claims, out)
    return report, records, endpoints


def exact_resource_image(old, new, pairs, claims, out):
    """Close the structural regions of a resource-only PE with file equality evidence."""
    if only_link_timestamp(old) != only_link_timestamp(new):
        return False
    layouts = [physical(img, out) for img in (old, new)]
    if layouts[0] != layouts[1]:
        return False
    dirs = old.pe.OPTIONAL_HEADER.DATA_DIRECTORY
    kinds = {2: 'resource', 5: 'relocation table'}
    anchors = {dirs[i].VirtualAddress: (kinds[i], dirs[i].Size)
               for i in kinds if i < len(dirs) and dirs[i].VirtualAddress and dirs[i].Size}
    if any(d.VirtualAddress or d.Size for i, d in enumerate(dirs) if i not in kinds):
        return False
    if any(s.Characteristics & (0x20 | 0x80000000) for s in old.pe.sections):
        return False
    if old.hdr('AddressOfEntryPoint') or len(anchors) != len(old.pe.sections):
        return False
    if any(r.domain != 'file' or r.rva is None or
           (r.kind == 'unexplained' and (r.rva not in anchors or anchors[r.rva][1] > r.end - r.start))
           for r in layouts[0]):
        return False
    claimed = [p for p in pairs if p.kind == 'resource']
    if not claimed:
        return False
    for r in layouts[0]:
        if r.kind == 'unexplained':
            kind = anchors[r.rva][0]
            cursor = r.rva
            stop = r.rva + r.end - r.start
            for entry in sorted((p for p in claimed if cursor <= p.old < stop), key=lambda p: p.old):
                if cursor < entry.old:
                    pairs.append(Pair(cursor, cursor, entry.old - cursor, kind, 'PE', (),
                                      'PE directory, section extent and exact file bytes', True))
                cursor = max(cursor, entry.old + entry.size)
            if cursor < stop:
                pairs.append(Pair(cursor, cursor, stop - cursor, kind, 'PE', (),
                                  'PE directory, section extent and exact file bytes', True))
        else:
            pairs.append(Pair(r.rva, r.rva, r.end - r.start, r.kind, r.owner, (),
                              'identical physical extent and validated placement', True))
    for side in claims:
        side[:] = [r for r in side if r[2] != 'relocation table']
    return True


def classify(owner, section, symbols, first_party, fixups):
    flags, name = section['flags'], section['name']
    if flags & 0x20:
        if not first_party:
            return 'CRT' if owner.startswith(('libcmt:', 'libmmt:')) else 'library'
        if name.startswith('.text$x') or any(s.startswith(('??_E', '??_G', '___sti', '___std')) for s in symbols):
            return 'compiler-generated'
        return 'COMDAT copy' if flags & 0x1000 else 'first-party code'
    if flags & 0x80:
        return '.bss extent'
    if name.startswith('.CRT$'):
        return 'constructor table'
    if name.startswith(('.xdata', '.pdata')) or any('unwind' in s.lower() for s in symbols):
        return 'exception data'
    if any(s.startswith('??_7') for s in symbols):
        return 'vtable'
    if any(s.startswith(('??_C@', '$SG')) for s in symbols):
        return 'string'
    if name == '.data1' or any(s.startswith(('$T', '_2_')) for s in symbols):
        return 'constant pool'
    return 'table' if fixups else 'initialised data'


def interval_union(intervals):
    end = count = 0
    for start, size in sorted(intervals):
        count += max(0, start + size - max(start, end))
        end = max(end, start + size)
    return count


def merged_intervals(intervals):
    merged = []
    for start, size in sorted(intervals):
        stop = start + size
        if merged and start <= merged[-1][1]:
            merged[-1] = merged[-1][0], max(merged[-1][1], stop)
        else:
            merged.append((start, stop))
    return merged


@lru_cache(maxsize=1)
def oracle_ledger():
    return ledgercheck.load(suites.oracle_root())['images']


def stamp_sources():
    paths = [p for d in ('src', 'recon/manifests', 'recon/corrections', 'scripts/link')
             for p in (ROOT / d).rglob('*') if p.is_file()]
    paths += list((ROOT / 'scripts').glob('*.py'))
    paths = [p for p in paths if p.name not in ('imageproof.py', 'imagegraph.py', 'test_imageproof.py',
                                               'test_imagegraph.py', 'linkcheck.py')]
    return digest(json.dumps(hashes(paths), sort_keys=True).encode())


def paths_for(module):
    if module in build_all.SUITE:
        suite = suites.manifest(build_all.SUITE[module])
        folder = OUT / 'work' / module
        return (Path(suites.input_path(suite['modules'][module]['image'])),
                OUT / module, folder / (module + '.map'), folder / 'obj')
    if module in SRES:
        edition = 'nightmare' if module.endswith('_nm') else 'blood2'
        return Path(SRES[module]), OUT / edition / 'SRes.dll', None, None
    row = GAME[module]
    folder = OUT / 'work/modules' / module
    image = folder / row[3]
    return Path(measure.target_oracle(row[4], True)), image, image.with_suffix('.map'), folder / 'obj'


def libraries_for(module, folder, *, capture=False):
    if folder is None:
        return []
    paths = set(folder.parent.glob('*.lib'))
    if module in GAME:
        base = OUT / 'work/modules'
        project = GAME[module][1]
        dependencies = (['barelist', 'ltguimgr'] if project == 'cshell' else
                        ['barelist'] if project == 'object' else [])
        for key in dependencies:
            snapshot = REPORTS / 'inputs' / module / key
            if capture:
                snapshot.mkdir(parents=True, exist_ok=True)
                for path in (base / key).glob('*.lib'):
                    shutil.copyfile(path, snapshot / path.name)
            paths.update(snapshot.glob('*.lib'))
    want = {'libcmt.lib', 'libmmt.lib', 'dxguid.lib', 'uuid.lib'}
    mapfile = paths_for(module)[2]
    if mapfile and mapfile.is_file():
        for line in mapfile.read_text(encoding='latin1').splitlines():
            match = linkcheck.PUBLIC.fullmatch(line)
            if match:
                lib, delim, member = match[6].lower().partition(':')
                if delim and member.endswith('.obj'):
                    want.add(lib + '.lib')
    env = build.toolchain_env('msvc5_sp3', 'dx6sdk')
    directories = [Path(p) for p in env['LIB'].split(';') if p]
    rsp = folder.parent / 'link.rsp'
    if rsp.is_file():
        libpaths = re.findall(r'/libpath:(?:"([^"]+)"|([^\s]+))',
                              rsp.read_text(encoding='latin1'),re.I)
        directories = [Path(quoted or bare) for quoted,bare in libpaths] + directories
    if module in build_all.SUITE and build_all.SUITE[module] == 'renderer':
        cfg = suites.manifest('renderer')['modules'][module]
        directories += [Path(p) for p in build.toolchain_env(cfg['toolchain'], cfg.get('dx'))['LIB'].split(';') if p]
    for directory in directories:
        for lib in sorted(want):
            path = directory / lib
            if path.is_file() and not any(p.name.lower() == lib for p in paths):
                paths.add(path)
    return sorted(paths)


def artifacts(image, mapfile, folder, libs):
    return hashes([image, mapfile, *folder.glob('*.obj'), *folder.glob('*.res'), *libs])


def layout_trace(folder):
    log, rsp = folder.parent / 'build.log', folder.parent / 'link.rsp'
    if not (log.is_file() and rsp.is_file()):
        return None
    _, marker, trace = log.read_text(encoding='utf-8', errors='replace').rpartition(' @link.rsp\n')
    if not marker or 'End Pass2' not in trace:
        return None
    trace = re.sub(r'Start Generating \.exp file.*?End Generating \.exp file', '', trace, flags=re.S)
    search, _, selection = trace.partition('End Pass1')
    libraries, loaded, found = {}, [], None
    for line in search.splitlines():
        if line.startswith('    Searching ') and line.endswith(':'):
            path = folder.parent / line[14:-1]
            libraries[path.name.lower()] = path
        elif line.startswith('      Found '):
            found = trace_symbol(line[12:])
        elif match := re.fullmatch(r'        Loaded (.+?)\((.+)\)', line):
            lib = libraries.get(Path(match[1]).name.lower())
            if lib is None:
                raise ValueError('loaded archive is absent from LINK search trace: ' + match[1])
            loaded.append((lib, Path(match[2]).name.lower(), found))
            found = None
    direct = [folder.parent / line.strip('"') for line in rsp.read_text(encoding='latin1').splitlines()
              if re.fullmatch(r'"[^"]+\.obj"|[^"\s]+\.obj', line, re.I)]
    exports = list(folder.parent.glob('*.imp.exp'))
    discarded = defaultdict(set)
    replaced = False
    for line in selection.splitlines():
        if line.strip() == 'Replaced symbol(s):':
            replaced = True
        elif replaced and not line.strip():
            replaced = False
        elif replaced or line.startswith('    Discarded '):
            symbol, sep, owner = line.strip().removeprefix('Discarded ').rpartition(' from ')
            if sep:
                if m := re.fullmatch(r'(.+?)\((.+)\)', owner):
                    owner = Path(m[1]).stem + ':' + Path(m[2]).name
                else:
                    owner = Path(owner).name
                discarded[owner.lower()].add(trace_symbol(symbol))
    if not loaded or not direct:
        raise ValueError('LINK trace lacks input order')
    files = [log, rsp, *direct, *exports, *{p for p, _, _ in loaded}]
    return files, exports + direct, loaded, discarded


def trace_symbol(text):
    if m := re.fullmatch(r'".*" \((.*)\)', text):
        return m[1]
    return text.strip('"')


def layout_objects(direct, loaded):
    units = {p.name.lower(): coff.CoffObj(p.read_bytes()) for p in direct}
    archives, incomplete = {}, set()
    for lib, member, symbol in loaded:
        if lib not in archives:
            members = defaultdict(list)
            for name, body in linkcheck.archive_members(lib):
                members[name].append(body)
            archives[lib] = members
        owner = lib.stem.lower() + ':' + member
        copies = archives[lib][owner]
        if not copies:
            raise ValueError('LINK trace member is missing from its archive: ' + owner)
        if len(copies) == 1:
            unit = coff.CoffObj(copies[0])
        else:
            candidates = [coff.CoffObj(body) for body in copies]
            matches = [u for u in candidates if
                       (u.data[20:].split(b'\0', 1)[0].decode('latin1') == symbol if u.is_import else
                        any(s['name'] == symbol and s['section'] > 0 and s['class'] == 2 for s in u.symbols))]
            if len(matches) != 1:
                # The short-import objects have no input section headers.
                # Repeated members with no ordinary sections cannot affect a data replay.
                if member.endswith('.dll') and all(u.is_import or
                        all(s['name'].startswith(('.idata', '.text', '.debug')) for s in u.sections)
                        for u in candidates):
                    incomplete.update(s['name'] for u in candidates for s in u.sections)
                    if any(u.is_import for u in candidates):
                        incomplete.update(('.text', '.idata$2', '.idata$3', '.idata$4', '.idata$5', '.idata$6'))
                    continue
                raise ValueError('ambiguous LINK trace member: ' + owner)
            unit = matches[0]
            owner += '!' + symbol
        if unit.is_import:
            incomplete.update(('.text', '.idata$2', '.idata$3', '.idata$4', '.idata$5', '.idata$6'))
        else:
            if owner in units:
                raise ValueError('repeated LINK trace object: ' + owner)
            units[owner] = unit
    return units, incomplete


def receipt_path(module):
    return REPORTS / (module + '.build.json')


def validate_receipt(receipt, actual, source):
    return (receipt.get('artifacts') == actual and bool(actual) and
            receipt.get('sources') == source and bool(source))


def run_build(modules, env, timeout):
    # Gate the Python child until its full descendant tree is under the job.
    # Terminating just build_all would leave build.py and compiler children.
    api = ctypes.WinDLL('kernel32', use_last_error=True)
    api.CreateJobObjectW.argtypes = (ctypes.c_void_p, wintypes.LPCWSTR)
    api.CreateJobObjectW.restype = wintypes.HANDLE
    api.AssignProcessToJobObject.argtypes = (wintypes.HANDLE, wintypes.HANDLE)
    api.TerminateJobObject.argtypes = (wintypes.HANDLE, wintypes.UINT)
    api.CloseHandle.argtypes = (wintypes.HANDLE,)
    job = api.CreateJobObjectW(None, None)
    if not job:
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        gate = "import runpy,sys; sys.stdin.readline(); sys.argv.pop(0); runpy.run_path(sys.argv[0], run_name='__main__')"
        command = [sys.executable, '-B', '-c', gate, str(ROOT / 'scripts/build_all.py'), *modules]
        with subprocess.Popen(command, cwd=ROOT, env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, text=True, errors='replace') as proc:
            if not api.AssignProcessToJobObject(job, int(proc._handle)):
                error = ctypes.get_last_error()
                proc.kill()
                raise ctypes.WinError(error)
            try:
                output, _ = proc.communicate(input='\n', timeout=timeout)
            except (subprocess.TimeoutExpired, KeyboardInterrupt):
                if not api.TerminateJobObject(job, 1):
                    raise ctypes.WinError(ctypes.get_last_error())
                output, _ = proc.communicate(timeout=5)
                print(output, end='')
                print(f'Build stopped after {timeout} seconds. No fresh-build receipt written.')
                return ''
            return output
    finally:
        api.CloseHandle(job)


def build_fresh(modules, timeout):
    if any(m in SRES for m in modules):
        raise ValueError('SRes has no build_all target')
    if len(modules) > 1 and any(m in GAME and GAME[m][1] in ('cshell', 'object') for m in modules):
        for module in modules:
            build_fresh([module], timeout)
        return
    for module in modules:
        receipt_path(module).unlink(missing_ok=True)
    env = dict(os.environ, BLOOD2_COMPILE_SLOTS=str(min(6, int(os.environ.get('BLOOD2_COMPILE_SLOTS', 6)))),
               PYTHONDONTWRITEBYTECODE='1')
    if any(module in build_all.SUITE for module in modules):
        env['_LINK_'] = (env.get('_LINK_', '') + ' /verbose').strip()
    start = time.time_ns()
    source = stamp_sources()
    output = run_build(modules, env, timeout)
    print(output, end='')
    if stamp_sources() != source:
        raise ValueError('source inputs changed during the build')
    for module in modules:
        if not re.search(r'^' + re.escape(module) + r'\s+ok\s', output, re.M):
            continue
        _, image, mapfile, folder = paths_for(module)
        if not (image.is_file() and mapfile.is_file() and folder.is_dir()):
            continue
        required = [image, mapfile, *folder.glob('*.obj'), *folder.glob('*.res')]
        if len(required) < 3 or any(p.stat().st_mtime_ns < start for p in required):
            continue
        libs = libraries_for(module, folder, capture=True)
        record = {'sources': source, 'artifacts': artifacts(image, mapfile, folder, libs)}
        if module in build_all.SUITE:
            try:
                trace = layout_trace(folder)
                if trace is None:
                    raise ValueError('missing verbose LINK trace')
                record['layout_inputs'] = hashes(trace[0])
            except (OSError, ValueError) as err:
                record['layout_problem'] = str(err)
        write_json(receipt_path(module), record)

@dataclass(frozen=True)
class Site:
    owner: str
    source: str
    function: str
    offset: int
    original_site: int
    linked_site: int
    original: int
    linked: int
    kind: int
    symbol: str
    addend: int
    coordinate: tuple | None = None
    scalar_bits: str | None = None


class Relation:
    def __init__(self, pairs, endpoints):
        self.pairs = sorted((p for p in set(pairs) if p.proven), key=lambda p: (p.old, p.size, p.new))
        self.endpoints = endpoints
        self.starts = [p.old for p in self.pairs]
        self.last = []
        end = -1
        for p in self.pairs:
            end = max(end, p.old + p.size)
            self.last.append(end)

    def supports(self, a, b, extension=0):
        """Check an interior reference, or a witnessed end coordinate of the same object."""
        if self.endpoints.get(a) == b:
            return True
        i = bisect_right(self.starts, a) - 1
        while i >= 0 and self.last[i] >= a:
            p = self.pairs[i]
            offset = a - p.old
            if (offset < p.size or (extension > 0 and offset == p.size == extension and p.kind in DATA)) and p.new + offset == b:
                return True
            i -= 1
        return False

    def boundary_base(self, site):
        if site.coordinate is not None:
            return site.coordinate[:2]
        # The encoded COFF addend must identify the endpoint of a fully paired
        # extent. A coincident symbol at the endpoint cannot veto this witness.
        if site.addend > 0 and self.supports(site.original, site.linked, site.addend):
            a, b = site.original - site.addend, site.linked - site.addend
            i = bisect_left(self.starts, a)
            for p in self.pairs[i:bisect_right(self.starts, a)]:
                if p.new == b and p.size == site.addend and p.kind in DATA and site.symbol in p.symbols:
                    return a, b
        return site.original, site.linked


def access_width(instructions, offset):
    """Bytes read or written by the instruction whose 32-bit displacement lies at OFFSET, when the operand is that address
    alone. None for an immediate, an indexed or based operand, a string instruction, an address computation or no match."""
    i = bisect_right([ins.address for ins in instructions], offset) - 1
    if i < 0:
        return None
    ins = instructions[i]
    if ins.disp_offset == 0 or ins.address + ins.disp_offset != offset or ins.id == X86_INS_LEA or ins.prefix[0]:
        return None
    memory = [op for op in ins.operands if op.type == X86_OP_MEM]
    if len(memory) != 1 or memory[0].mem.base or memory[0].mem.index or memory[0].mem.segment or not memory[0].size:
        return None
    return memory[0].size


def guarded_byte(instructions, offset, addend, size, entries):
    """Prove the accessed byte interval of a table indexed by a character that a range check admits:
    cmp r8,LOW / jl away / cmp r8,HIGH / jg away / movsx r32,r8 / access [r32+table+addend], without another way in.
    ENTRIES are the offsets that relocations of the section itself name (jump tables and their targets)."""
    at = next((i for i, ins in enumerate(instructions)
               if ins.disp_size == 4 and ins.address + ins.disp_offset == offset), None)
    if at is None or at < 5:
        return None
    low, below, high, above, widen, access = instructions[at - 5:at + 1]
    if [i.mnemonic for i in (low, below, high, above, widen)] != ['cmp', 'jl', 'cmp', 'jg', 'movsx']:
        return None
    memory = [op for op in access.operands if op.type == X86_OP_MEM]
    index, char = widen.operands
    if (len(memory) != 1 or memory[0].mem.index or memory[0].mem.segment or memory[0].mem.disp != addend or
            memory[0].mem.base != index.reg or index.size != 4 or char.type != X86_OP_REG or char.size != 1):
        return None
    limits = []
    for check in (low, high):
        left, right = check.operands
        if left.type != X86_OP_REG or left.reg != char.reg or right.type != X86_OP_IMM:
            return None
        limits.append(struct.unpack('b', struct.pack('B', right.imm & 0xFF))[0])
    if limits[0] > limits[1]:
        return None
    # Every way into the sequence must pass both checks, so the whole section has to be readable as code. Only a table
    # that the section's own relocations name may end it.
    end = instructions[-1].address + instructions[-1].size
    if end < size and not any(access.address < entry <= end for entry in entries):
        return None
    if any(low.address < entry <= access.address for entry in entries):
        return None
    for ins in instructions:
        if (ins.mnemonic.startswith(('j', 'loop')) and ins.operands[0].type == X86_OP_IMM and
                low.address < ins.operands[0].imm <= access.address):
            return None
    if any(low.address < j.operands[0].imm <= access.address for j in (below, above)):
        return None
    return limits[0] + addend, limits[1] + addend + memory[0].size, limits[1] - limits[0] + 1


def biased_loop(instructions, offset, addend):
    """Prove the accessed byte interval for an indexed Intel counted-loop operand."""
    for i, ins in enumerate(instructions):
        if ins.address + ins.disp_offset == offset and ins.disp_size == 4:
            break
    else:
        return None
    memory = [op for op in ins.operands if op.type == X86_OP_MEM]
    if len(memory) != 1 or memory[0].mem.index or not memory[0].mem.base:
        return None
    reg = memory[0].mem.base
    if memory[0].mem.disp != addend:
        return None

    def immediate(op, name):
        args = op.operands
        if (op.mnemonic == name and len(args) == 2 and args[0].type == X86_OP_REG and
                args[0].reg == reg and args[1].type == X86_OP_IMM):
            return struct.unpack('<i', struct.pack('<I', args[1].imm & 0xFFFFFFFF))[0]
        return None

    def branch(op):
        return op.operands[0].imm if op.mnemonic.startswith('j') and op.operands[0].type == X86_OP_IMM else None

    for latch in range(i + 1, len(instructions)):
        jump = instructions[latch]
        head = branch(jump)
        if jump.mnemonic not in ('jne', 'jb', 'jl') or head is None or head > ins.address:
            continue
        entry = next((p for p, op in enumerate(instructions[:i + 1]) if op.address == head), None)
        if entry is None:
            continue
        updates = [(p, immediate(op, 'add')) for p, op in enumerate(instructions)
                   if entry <= p < latch and immediate(op, 'add') is not None]
        if len(updates) != 1:
            continue
        step_at, step = updates[0]
        # These x87 instructions between the comparison and its branch leave the flags alone.
        compare = latch - 1
        while (jump.mnemonic == 'jl' and compare > step_at and instructions[compare].mnemonic in
               ('fld', 'fst', 'fstp', 'fxch', 'fadd', 'faddp', 'fsub', 'fsubp', 'fmul', 'fmulp')):
            compare -= 1
        stop = 0 if jump.mnemonic == 'jne' else immediate(instructions[compare], 'cmp')
        if step <= 0 or stop is None or (jump.mnemonic == 'jne' and step_at != latch - 1):
            continue
        if step_at >= (latch if jump.mnemonic == 'jne' else compare):
            continue
        initializer = next((p for p in range(entry - 1, -1, -1)
                            if reg in instructions[p].regs_access()[1]), None)
        if initializer is None:
            continue
        initial = instructions[initializer]
        start = immediate(initial, 'mov')
        if initial.mnemonic == 'xor' and all(o.type == X86_OP_REG and o.reg == reg for o in initial.operands):
            start = 0
        if start is None or not 0 < stop - start <= 65536 or (stop - start) % step:
            continue
        if jump.mnemonic == 'jb' and start < 0:
            continue
        middle = instructions[initializer + 1:latch]
        if any((reg in op.regs_access()[1] and op is not instructions[step_at]) or
               (op.mnemonic == 'call' and op.reg_name(reg) not in ('ebx', 'esi', 'edi', 'ebp')) or
               op.mnemonic.startswith(('ret', 'loop')) for op in middle):
            continue
        update = instructions[step_at].address
        if any((target := branch(op)) is not None and
               (target <= op.address or target > jump.address or op.address < update < target)
               for op in middle):
            continue
        if any((target := branch(op)) is not None and initial.address < target <= jump.address
               for op in instructions[:initializer] + instructions[latch + 1:]):
            continue
        bias = step if i > step_at else 0
        return start + bias + addend, stop - step + bias + addend + memory[0].size, stop - start
    return None


def reference_graph(sites, relation, out, describe):
    fwd, back = defaultdict(lambda: defaultdict(list)), defaultdict(lambda: defaultdict(list))
    for site in dict.fromkeys(sites):
        if site.scalar_bits is not None:
            continue
        a, b = relation.boundary_base(site)
        fwd[a][b].append(asdict(site))
        back[b][a].append(asdict(site))
    for kind, table in (('SPLIT', fwd), ('MERGED', back)):
        for address, choices in sorted(table.items()):
            if len(choices) < 2:
                continue
            targets = []
            for other, uses in sorted(choices.items()):
                a, b = (address, other) if kind == 'SPLIT' else (other, address)
                targets.append(dict(original=a, linked=b, symbols=describe(b), uses=uses))
            out.add(kind, 'data', targets=targets)
    return fwd, back


def functions_engine(old, new, module, folder, libs, entries, groups, objects, out):
    cfg = suites.manifest(build_all.SUITE[module])['modules'][module]
    with tempfile.TemporaryDirectory(dir=REPORTS, prefix='crt-') as scratch:
        supplemental = []
        for spec in cfg.get('crt_objects', ()):
            path, member = spec.rsplit(':', 1)
            body = next((body for owner, body in linkcheck.archive_members(Path(suites.input_path(path)))
                         if owner.rsplit(':', 1)[-1] == member.lower()), None)
            if body is None:
                out.add('MISSING', 'input', archive=path, object=member)
                continue
            p = Path(scratch) / ('crt_' + member)
            p.write_bytes(body)
            supplemental.append(p)
        evidence = linkcheck.fresh_proof(module, old, folder, supplemental=supplemental)
    accepted, proof, bindings, tus, cfg = evidence
    witnesses = {(r['obj'].lower(), ledgercheck.stable_symbol(module, r['obj'], r['func'])): r
                 for r in proof}
    rows = {(r['obj'].lower(), ledgercheck.stable_symbol(module, r['obj'], r['func'])): r
            for r in proof if r['status'] in STRICT_CLASSES}
    reviewed = defaultdict(list)
    for obj, sym, rva, size, _, _ in oracle_ledger().get(module, ()):
        r = rows.get((obj.lower(), sym))
        if r and (r['rva'], r['size']) == (rva, size):
            reviewed[rva, size].append(r)
    migrations = []
    manifest_names = defaultdict(list)
    for (member, name), r in rows.items():
        if r.get('raw_equal') and r.get('rva'):
            manifest_names[member,r['rva'],r['size']].append(r)
    matched, inventory = [], linkcheck.inventory(module, cfg)
    for obj, symbol, rva, size, _, _ in accepted:
        r = rows.get((obj.lower(), symbol))
        if r and (r['rva'], r['size']) == (rva, size):
            matched.append((int(rva, 16), size))
        elif len(reviewed[rva, size]) == 1 and (r is None or r.get('rva') == rva):
            current = reviewed[rva, size][0]
            matched.append((int(rva,16),size))
            migrations.append(dict(original=int(rva,16),size=size,local=[obj,symbol],
                                   main=[current['obj'],current['func']]))
        else:
            tu = tus.get(obj.lower(), ({},None))[0]
            locators = tu.get('functions',{}).get(module,{})
            names = [name for name, addr in locators.items()
                     if addr == rva and symbol.startswith('?'+name+'@@')]
            peers = [current for current in manifest_names[obj.lower(),rva,size]
                     if any(current['func'].startswith('?'+name+'@@') for name in names)]
            if len(peers)==1:
                current = peers[0]
                matched.append((int(rva,16),size))
                migrations.append(dict(original=int(rva,16),size=size,local=[obj,symbol],
                                       fresh=[current['obj'],current['func']],
                                       evidence='same TU and manifest function name, extent and fresh raw bytes'))
                continue
            seen = witnesses.get((obj.lower(), symbol), {})
            out.add('MISSING', 'function', original=int(rva, 16), size=size, symbol=symbol, object=obj,
                    source=next((x[5] for x in accepted if x[0:2] == [obj, symbol]), ''),
                    problem='accepted row did not reverify', observed=seen.get('status'),
                    observed_rva=seen.get('rva'), observed_size=seen.get('size'), reasons=seen.get('problems', ()))
    for member, (_, path) in tus.items():
        if not path.is_file():
            out.add('MISSING', 'input', object=member, problem='manifest object absent')
    fresh_spans = [(int(r['rva'], 16), r['size']) for r in rows.values()]
    regions = merged_intervals(fresh_spans)
    starts = [p for p, _ in regions]
    covered = {}
    strict_parts = []
    for rva, r in inventory.items():
        pos = max(0,bisect_right(starts,rva)-1)
        stop = rva + r['size']
        for p,q in regions[pos:bisect_left(starts,stop)]:
            lo,hi=max(rva,p),min(stop,q)
            if lo < hi:
                strict_parts.append((lo,hi-lo))
            if p<=rva and stop<=q:
                covered[rva]=r['size']
    for rva in sorted(inventory.keys() - covered.keys()):
        record = inventory[rva]
        overlap = [dict(symbol=r['func'], object=r['obj'], status=r['status'], size=r['size'])
                   for r in proof if r.get('rva') and int(r['rva'], 16) <= rva < int(r['rva'],16) + r['size']]
        out.add('MISSING', 'function', original=rva, size=record['size'], names=record['names'],
                boundary_method=record['boundary_method'],
                problem='inventory extent crosses a fresh strict body boundary' if overlap else
                        'inventory extent has no fresh strict body',
                witnesses=overlap)
    first = {k: v[0]['source'] for k, v in tus.items()}
    spans = []
    diagnostics = Findings()
    audit = linkcheck.full_report(old, new, entries, groups, module, folder, libs, diagnostics.legacy,
                                  observe=lambda *row: spans.append(row), evidence=evidence, objects=objects)
    audit['legacy_diagnostics'] = diagnostics.items
    audit['fresh_main_identity_matches'] = migrations
    for item in diagnostics.items:
        kind = item['diagnostic']
        if kind.startswith(('table_', 'constant_')) or kind == 'constructor_different':
            out.items.append(item)
    audit['strict_anchors'] = [dict(object=r['obj'].lower(), symbol=r['func'], rva=int(r['rva'],16), size=r['size'])
                               for r in rows.values()]
    source = {'strict_bytes': interval_union(strict_parts),
              'inventory_bytes': interval_union((p, r['size']) for p, r in inventory.items()),
              'strict_inventory_functions': len(covered), 'inventory_functions': len(inventory),
              'accepted_rows': len(accepted), 'fresh_matching_rows': len(matched)}
    return source, first, spans, bindings, audit, bool(inventory) and len(covered) == len(inventory) and not any(
        f['scope'] == 'function' for f in out.items)


def functions_game(old, new, mapfile, objects, out):
    if '.text' not in old.sections or '.text' not in new.sections:
        return {}, {}, [], {}, {}, False
    rows = compare_functions(old, new, mapfile)
    checks = verify_targets(old, new, rows, mapfile)
    log = (mapfile.parent / 'build.log').read_text(encoding='utf-8', errors='replace')
    first = {}
    for path in re.findall(r'^== (.+?) rc=0 ', log, re.M):
        source = Path(path)
        name = source.with_suffix('.obj').name.lower()
        if name in objects:
            first[name] = os.path.relpath(source, ROOT).replace(os.sep, '/')
    own = [r for r in rows if r[1].lower().rsplit(':', 1)[-1] in first]
    matched = [r for r in own if checks[r[2]][0] in STRICT_CLASSES]
    spans = []
    pubs, _ = linkcheck.linker_map(mapfile.read_text(encoding='latin1'), new)
    for sym, obj, rn, ro, size, _, _ in rows:
        possible = [(e.owner, s) for e in pubs if (e.symbol, e.rva) == (sym, rn) and e.owner in objects
                    for s in objects[e.owner].defined() if s['name'] == sym]
        if len(possible) != 1:
            continue
        owner, s = possible[0]
        lo = s['value']
        unit = objects[owner]
        hi = min(lo + size, unit.sections[s['section'] - 1]['size'])
        status = 'equal' if checks[rn][0] in STRICT_CLASSES and hi == lo + size else 'unmapped'
        spans.append((owner, first.get(owner, owner), s['section'], lo, hi, ro, rn, [sym], status, None))
    source = dict(strict_bytes=interval_union((r[2], r[4]) for r in matched),
                  inventory_bytes=interval_union((r[2], r[4]) for r in own),
                  strict_inventory_functions=len(matched), inventory_functions=len(own),
                  inventory_basis='released-game linked map, candidate side')
    return source, first, spans, {}, {}, bool(own) and len(own) == len(matched)


def own_pairs(pairs, claims, out):
    """Fold true aliases while retaining all names and reject conflicting projections."""
    both = defaultdict(list)
    for p in set(pairs):
        both[p.old, p.new, p.size, p.kind].append(p)
    for (a, b, size, kind), rows in sorted(both.items()):
        owner = ', '.join(sorted({p.owner for p in rows}))
        names = tuple(sorted({name for p in rows for name in p.symbols}))
        for i, start in enumerate((a, b)):
            claims[i].append((start, size, kind, owner, names, all(p.proven for p in rows)))
    for index, direction in ((0, 'SPLIT'), (1, 'MERGED')):
        active = []
        ordered = sorted(both, key=lambda p: p[index])
        for record in ordered:
            start = record[index]
            delta = record[1 - index] - start
            active = [p for p in active if p[index] + p[2] > start]
            for p in active:
                if delta != p[1 - index] - p[index]:
                    scope = 'code' if record[3] in CODE or p[3] in CODE else 'data'
                    out.add(direction, scope, ranges=[p, record], problem='overlapping affine projections')
            active.append(record)


def import_thunks(old, new, entries, endpoints, pairs):
    """Identify jump thunks by the relocated IAT slot and a unique native entry."""
    iat = _iat(new)
    inverse = {b: a for a, b in endpoints.items()}
    native = defaultdict(list)

    def slot(image, rva):
        body = image.get(rva, 6)
        section = image.pe.get_section_by_rva(rva)
        if section and section.Characteristics & 0x20 and len(body) == 6 and body[:2] == b'\xff\x25':
            return struct.unpack_from('<I', body, 2)[0] - image.base
        return None

    for rva in old.reloc_rvas:
        target = slot(old, rva - 2)
        if target in endpoints:
            native[target].append(rva - 2)
    if not old.relocs:
        for sec in old.pe.sections:
            if not sec.Characteristics & 0x20:
                continue
            for hit in re.finditer(rb'\xff\x25(?=....)', old.sec_bytes(sec), re.S):
                rva = sec.VirtualAddress + hit.start()
                target = slot(old, rva)
                if target in endpoints:
                    native[target].append(rva)
    for entry in entries:
        if not entry.function or not entry.owner.endswith('.dll'):
            continue
        at = slot(new, entry.rva)
        if at not in inverse or (new.relocs and entry.rva + 2 not in new.relocs):
            continue
        matches = native[inverse[at]]
        if len(matches) == 1:
            pairs.append(Pair(matches[0], entry.rva, 6, 'thunk', entry.owner,
                              (entry.symbol, iat[at]), 'unique native jump to named IAT slot', True))


def graph_anchors(old, new, spans, objects):
    anchors = []
    for owner, _, sec, lo, _, a, b, symbols, status, _ in spans:
        if a is not None and b is not None and status in ('equal', 'strict anchor'):
            if objects[owner].sections[sec - 1]['flags'] & 0x20:
                anchors.extend((a, b, name) for name in symbols)
    a, b = old.hdr('AddressOfEntryPoint'), new.hdr('AddressOfEntryPoint')
    if a and b:
        anchors.append((a, b, None))
    maps = []
    for img in old, new:
        table = getattr(img.pe, 'DIRECTORY_ENTRY_EXPORT', None)
        maps.append({(x.ordinal, x.name): x.address for x in table.symbols if not x.forwarder} if table else {})
    for label in sorted(maps[0].keys() & maps[1].keys(),key=str):
        anchors.append((maps[0][label], maps[1][label], None))
    return anchors


def graph_padding(image, placed, claims, out, side, occupied=()):
    rows = sorted(placed)
    starts, ends = [], []
    for rva,size in sorted(occupied):
        starts.append(rva)
        ends.append(max(rva+size,ends[-1] if ends else 0))
    for (lo, size, _, _), (hi, _, align, name) in zip(rows, rows[1:]):
        left = lo + size
        if not (left < hi and (left + align - 1) // align * align == hi and
                imagegraph.sector(image, lo, hi - lo + 1)):
            continue
        previous=bisect_left(starts,hi)-1
        if previous>=0 and ends[previous]>left:
            continue
        length = hi - left
        pe_section = image.pe.get_section_by_rva(left)
        if left >= pe_section.VirtualAddress + pe_section.SizeOfRawData:
            buf = bytes(length)
        else:
            buf = image.get(left, length)
        executable = bool(pe_section.Characteristics & 0x20)
        if len(buf) == length and alignment_fill(buf, executable):
            claims.append((left, length, 'alignment padding', 'linker', (name,), 'derived'))
        else:
            out.add('VALUE', 'code' if pe_section.Characteristics & 0x20 else 'data', side=side,
                    rva=left, size=length, next_contribution=name, problem='wrong alignment fill', bytes=buf.hex())

def replay_bytes(img, lo, hi, zero_fill):
    sec = imagegraph.sector(img, lo, hi - lo)
    if sec is None or any(img.relocations(lo - 3, hi)):
        return None
    raw = max(0, min(hi, sec.VirtualAddress + sec.SizeOfRawData) - lo)
    if raw < hi - lo and not zero_fill:
        return None
    return (img.get(lo, raw) if raw else b'') + bytes(hi - lo - raw)


def replay_payload(unit, index, size):
    section = unit.sections[index - 1]
    zero = bool(section['flags'] & 0x80 and not section['ptr'])
    return (bytes(size) if zero else unit.section_data(index - 1)), zero


def replay_claims(img, placed, units, claims, out, side):
    """Keep replay claims inside holes in the existing ownership map."""
    used = merged_intervals((rva, size) for rva, size, *_ in claims)
    ends = [b for _, b in used]

    def claim(lo, hi, kind, owner, names, expected, zero_fill, state):
        i = bisect_right(ends, lo)
        if i < len(used) and used[i][0] <= lo and hi <= used[i][1]:
            return
        buf = replay_bytes(img, lo, hi, zero_fill)
        if buf is None or len(buf) != hi - lo:
            return
        if buf != expected:
            code = img.pe.get_section_by_rva(lo).Characteristics & 0x20
            if kind == 'alignment padding' and code:
                return     # LINK also uses instruction fill in executable groups.
            off = next(n for n, (a, b) in enumerate(zip(buf, expected)) if a != b)
            out.add('VALUE', 'code' if code else 'data',
                    side=side, rva=lo + off, owner=owner, contribution=names[-1],
                    problem='layout replay byte differs', actual=buf[off], expected=expected[off])
            state = 'different'
        while i < len(used) and used[i][0] < hi:
            a, b = used[i]
            if a > lo:
                claims.append((lo, a - lo, kind, owner, names, state))
            lo = max(lo, b)
            i += 1
        if lo < hi:
            claims.append((lo, hi - lo, kind, owner, names, state))

    for before, at, row in placed:
        owner, i = row.key
        unit = units[owner]
        section = unit.sections[i - 1]
        name = f'{section["name"]}#{i}'
        if before < at:
            claim(before, at, 'alignment padding', 'linker',
                  ('layout replay', f'{owner} {name} alignment {row.alignment}'), bytes(at - before), True, 'derived')
        if not row.size or section['nreloc']:
            continue
        end = at + row.size
        j = bisect_right(ends, at)
        if j < len(used) and used[j][0] <= at and end <= used[j][1]:
            continue
        body, zero = replay_payload(unit, i, row.size)
        if len(body) == row.size:
            claim(at, end, classify(owner, section, (), False, ()), owner,
                  ('layout replay', name), body, zero, 'proven')


def original_replay_matches(img, placed, units, graph):
    for before, at, row in placed:
        if before < at and replay_bytes(img, before, at, True) != bytes(at - before):
            return False
        if not row.size:
            continue
        node = graph.nodes.get(row.key)
        if node and node.places[0] and node.places[0] != {at}:
            return False
        owner, i = row.key
        unit = units[owner]
        if unit.sections[i - 1]['nreloc']:
            if row.key not in graph.local or node.places[0] != {at}:
                return False
        else:
            body, zero = replay_payload(unit, i, row.size)
            if len(body) != row.size or replay_bytes(img, at, at + row.size, zero) != body:
                return False
    return True


def checked_layout(old, new, graph, groups, entries, trace, claims, out, displaced):
    """Replay separately between map group boundaries, stopping before COMMON."""
    _, direct, extracted, discarded = trace
    inputs, incomplete = layout_objects(direct, extracted)
    by_group = imagegraph.contribution_groups(inputs, entries, discarded)
    commons = sorted(e.rva for e in entries if e.owner == '<common>')
    publics = defaultdict(set)
    for e in entries:
        publics[e.owner, e.symbol].add(e.rva)
    addresses = defaultdict(set)
    for owner, unit in inputs.items():
        for sym in unit.symbols:
            if sym['section'] > 0 and sym['class'] in (2, 3):
                addresses[owner, sym['section']].update(rva - sym['value'] for rva in publics[owner, sym['name']])

    report, original_runs, segments = [], [], []
    for name, start, size in groups:
        end = start + size
        if name == '.bss':
            end = min((at for at in commons if start <= at < end), default=end)
        if name in incomplete:
            report.append(dict(group=name, start=start, end=end, problem='LINK import contributions require synthesis'))
            continue
        rows = by_group.get(name, ())
        if not rows or start == end:
            report.append(dict(group=name, start=start, end=end, problem='no replayable COFF contributions'))
            continue
        keys = {r.key for r in rows}
        known = {}
        for key in keys:
            node = graph.nodes.get(key)
            positions = addresses[key] | (node.places[1] if node else set())
            if positions:
                known[key] = positions
        for key, positions in addresses.items():
            if (key not in keys and positions and inputs[key[0]].sections[key[1] - 1]['name'] == name and
                    any(start <= at < end for at in positions)):
                known[key] = positions
        if not known:
            report.append(dict(group=name, start=start, end=end, problem='no independent contribution address'))
            continue
        placed, error = imagegraph.replay(start, end, rows, known)
        summary = dict(group=name, start=start, end=end, anchors=len(known))
        if error:
            report.append(dict(summary, mismatch=error))
            continue
        sec = imagegraph.sector(new, start, end - start)
        if sec is None:
            report.append(dict(summary, problem='map group crosses its PE section'))
            continue
        summary['contributions'] = [dict(object=r.key[0], index=r.key[1], rva=at, size=r.size,
                                         alignment=r.alignment) for _, at, r in placed]
        report.append(summary)
        if segments and segments[-1][1] == start and segments[-1][0] == sec.Name:
            segments[-1][2].extend(placed)
            segments[-1] = sec.Name, end, segments[-1][2]
        else:
            segments.append((sec.Name, end, placed))

    common = {next(iter(n.places[1])): next(iter(n.places[0])) for n in graph.nodes.values()
              if n.key[0] == '<common>' and n.key in graph.local and n.key not in graph.bad and
              all(len(p) == 1 for p in n.places)}
    for section, end, placed in segments:
        # A checked full contribution can bracket a run even when its
        # references were proved by the displaced-parts check.
        anchors = []
        for i, (_, at, row) in enumerate(placed):
            node = graph.nodes.get(row.key)
            if (row.key in graph.local and row.key not in graph.bad and node.size == row.size and
                    node.places[1] == {at} and len(node.places[0]) == 1):
                anchors.append((i, next(iter(node.places[0])), row.size))
            elif node and node.places[1] == {at}:
                parts = displaced.get(row.key)
                if parts and len(parts) == 1:
                    off, size, originals = parts[0]
                    if off == 0 and size == row.size and len(originals) == 1:
                        anchors.append((i, originals[0], row.size))
        if end in common:
            anchors.append((len(placed), common[end], 0))
        previous = None
        for i, a, size in anchors:
            if previous:
                j, left = previous
                window = [row for _, _, row in placed[j + 1:i]]
                known = {}
                if i < len(placed):
                    right = placed[i][2]
                    window.append(imagegraph.Contribution(right.key, 0, right.alignment))
                    known[right.key] = {a}
                sec = imagegraph.sector(old, left, a + size - left) if left < a else None
                if sec is not None and sec.Name == section:
                    placed_old, _ = imagegraph.replay(left, a, window, known)
                    if placed_old and original_replay_matches(old, placed_old, inputs, graph):
                        original_runs.append((left, a, placed_old))
            previous = i, a + size
    # Independently placed runs may cross after a reorder in the original.
    # Neither run can give the same holes a second owner.
    original_rows = []
    furthest = 0
    original_runs.sort(key=lambda run: run[:2])
    for i, (start, end, rows) in enumerate(original_runs):
        if start >= furthest and (i + 1 == len(original_runs) or end <= original_runs[i + 1][0]):
            original_rows.extend(rows)
        furthest = max(furthest, end)
    linked_rows = [row for _, _, placed in segments for row in placed]
    for img, rows, sink, side in zip((old, new), (original_rows, linked_rows), claims, ('original', 'linked')):
        replay_claims(img, rows, inputs, sink, out, side)
    return report


def alignment_fill(buf, executable):
    if not executable:
        return not any(buf)
    if set(buf) <= {0,0x90,0xcc}:
        return True
    md = Cs(CS_ARCH_X86,CS_MODE_32)
    md.detail=True
    position=0
    while position<len(buf):
        if buf[position] in (0,0x90,0xcc):
            position+=1
            continue
        ins=next(md.disasm(buf[position:],position,count=1),None)
        if ins is None:
            return False
        args=ins.operands
        if ins.mnemonic=='lea' and len(args)==2 and args[0].type==X86_OP_REG and args[1].type==X86_OP_MEM:
            mem=args[1].mem
            if args[0].size!=4 or mem.base!=args[0].reg or mem.index or mem.disp:
                return False
        elif ins.mnemonic!='nop':
            return False
        position+=ins.size
    return True


def graph_relocations(img, known, claims, out, side):
    if not getattr(img.pe, 'DIRECTORY_ENTRY_BASERELOC', None):
        candidates = []
        width = img.hdr('SizeOfImage')
        for sec in img.pe.sections:
            if sec.Name.startswith((b'.rsrc', b'.reloc')):
                continue
            body = img.sec_bytes(sec)[:sec.Misc_VirtualSize or sec.SizeOfRawData]
            for off in range(max(0, len(body) - 3)):
                addr = sec.VirtualAddress + off
                if addr in known:
                    continue
                value, = struct.unpack_from('<I', body, off)
                if img.base + 4096 <= value < img.base + width:
                    candidates.append(addr)
        return dict(method='weaker heuristic: unexplained in-image dwords', explained=len(known),
                    candidate_sites=candidates)
    actual = img.relocs
    missing, extra = sorted(actual - known), sorted(known - actual)
    if missing or extra:
        out.add('TARGET', 'image', side=side, problem='PE HIGHLOW site set differs from placed COFF nodes',
                unowned_sites=missing, unrecorded_sites=extra)
    else:
        directory = img.pe.OPTIONAL_HEADER.DATA_DIRECTORY[5]
        blocks = defaultdict(list)
        for rva in sorted(known):
            blocks[rva & ~4095].append(0x3000 | (rva & 4095))
        parts = []
        for page, entries in blocks.items():
            entries = entries + [0] * (len(entries) % 2)
            parts.append(struct.pack('<II' + 'H' * len(entries), page, 8 + 2 * len(entries), *entries))
        generated = b''.join(parts)
        actual_bytes = img.get(directory.VirtualAddress, directory.Size)
        end = len(generated)
        if end and actual_bytes[:end] == generated and not any(actual_bytes[end:]):
            claims[:] = [claim for claim in claims if claim[2] != 'relocation table']
            claims.append((directory.VirtualAddress, directory.Size, 'relocation table', 'PE', (), 'derived'))
            # LINK reserves more room than the table needs. Only zero bytes may follow it, up to the end of its section.
            at = directory.VirtualAddress + directory.Size
            for sec in img.pe.sections:
                if sec.VirtualAddress <= directory.VirtualAddress < sec.VirtualAddress + sec.Misc_VirtualSize:
                    rest = img.sec_bytes(sec)[at - sec.VirtualAddress:sec.Misc_VirtualSize]
                    if rest and not any(rest):
                        claims.append((at, len(rest), 'relocation table', 'PE', ('unused end',), 'derived'))
        elif actual_bytes and actual_bytes != generated:
            out.add('ORDER', 'image', side=side, problem='regenerated PE relocation encoding differs')
    return dict(observed=len(actual), generated=len(known), missing=missing, extra=extra)


def checked_imports(old, new, claims, out):
    """Check descriptor, ILT, IAT and hint/name records through decoded identities."""
    if Counter((dll, name) for dll, names in old.imports() for name in names) != Counter(
            (dll, name) for dll, names in new.imports() for name in names):
        return
    planned = [dict(), dict()]
    for side, img in enumerate((old, new)):
        dirs = getattr(img.pe, 'DIRECTORY_ENTRY_IMPORT', ())
        if not dirs:
            continue
        def put(rva, size, kind, symbol):
            if imagegraph.sector(img, rva, size) is None or len(img.get(rva, size)) != size:
                raise ValueError(f'Truncated {kind} RVA {rva:#x}')
            key = rva, size, kind
            planned[side].setdefault(key, set()).add(symbol)
        start = img.pe.OPTIONAL_HEADER.DATA_DIRECTORY[1].VirtualAddress
        for index, dll in enumerate(dirs):
            desc = dll.struct
            label = dll.dll.decode('latin1')
            base = start + 20 * index
            if desc.get_file_offset() != img.pe.get_offset_from_rva(base):
                raise ValueError('import descriptor order/extent cannot be reproduced')
            put(base, 20, 'import table', label)
            put(desc.Name, len(dll.dll) + 1, 'import table', label)
            ilt = desc.OriginalFirstThunk or desc.FirstThunk
            for n, imp in enumerate(dll.imports):
                irva, arva = ilt + n * 4, desc.FirstThunk + n * 4
                if imp.address - img.base != arva:
                    raise ValueError('IAT slot is inconsistent with its descriptor')
                val, = struct.unpack('<I', img.get(irva, 4))
                imported = label + '!' + (imp.name.decode('latin1') if imp.name else f'#{imp.ordinal}')
                # Unbound IAT is exactly the lookup word. Bound imports need a
                # separate loader-directory proof and remain open.
                if img.get(irva,4) == img.get(arva,4):
                    put(arva, 4, 'IAT', imported)
                if irva != arva:
                    put(irva, 4, 'import table', imported)
                if imp.name and val < 0x80000000:
                    put(val, 2 + len(imp.name)+1, 'import table', imported)
                elif val != (0x80000000 | (imp.ordinal or 0)):
                    raise ValueError('ordinal or import name lookup word differs')
            for table, kind in {(ilt, 'import table' if ilt != desc.FirstThunk else 'IAT'),
                                (desc.FirstThunk, 'IAT')}:
                end = table + 4*len(dll.imports)
                if img.get(end,4) == bytes(4):
                    put(end, 4, kind, label + ' terminator')
        end = start + len(dirs)*20
        if img.get(end,20) == bytes(20):
            put(end,20,'import table','terminator')
    for side, plan in enumerate(planned):
        if not plan:
            continue
        claims[side][:] = [c for c in claims[side] if c[2] not in ('import table','IAT')]
        for (rva, size, kind), labels in sorted(plan.items()):
            claims[side].append((rva,size,kind,'PE',tuple(sorted(labels)),'derived'))


def rich_record(img):
    """Decode LINK's DOS-stub metadata and independently regenerate its key and length."""
    data = img.data
    pe = img.pe.DOS_HEADER.e_lfanew
    start = 0x80
    if pe <= start:
        return None
    if not start < pe <= min(len(data) - 4, img.hdr('SizeOfHeaders')) or data[pe:pe+4] != b'PE\0\0':
        raise ValueError('invalid PE offset for Rich record')
    for stop in range(start + 16, pe - 7, 8):
        if data[stop:stop+4] != b'Rich':
            continue
        words = struct.unpack_from('<' + 'I' * ((stop + 8 - start) // 4), data, start)
        key = words[-1]
        if tuple(w ^ key for w in words[:4]) != (0x536e6144, 0, 0, 0):
            continue
        entries = [(tag >> 16, tag & 0xffff, count) for tag, count in
                   zip((w ^ key for w in words[4:-2:2]), (w ^ key for w in words[5:-2:2]))]
        break
    else:
        raise ValueError('missing or malformed Rich framing')

    def rol(word, count):
        count %= 32
        return ((word << count) | (word >> (32 - count))) & 0xffffffff

    seed = start
    if (img.hdr('MajorLinkerVersion'), img.hdr('MinorLinkerVersion')) != (5, 10):
        seed += sum(rol(value, i) for i, value in enumerate(data[:start]) if not 0x3c <= i < 0x40)
    # VC5 starts with the DOS header and stub length. The default 0x80-byte
    # stub is copied separately and its bytes do not enter that linker's key.
    expected = (seed + sum(rol(tool << 16 | build, count) for tool, build, count in entries)) & 0xffffffff
    end = stop + 8
    length = end + 8 * (1 + (expected >> 5) % 3)
    valid = (key == expected and pe == length and not any(data[end:pe]) and
             all(count for _, _, count in entries) and len({(t, b) for t, b, _ in entries}) == len(entries))
    return dict(entries=[dict(tool=t, build=b, count=n) for t, b, n in entries],
                unmarked_objects=next((n for t, b, n in entries if t == b == 0), 0),
                key=key, expected_key=expected, pe_offset=pe, expected_pe_offset=length, valid=valid)


def checked_rich(old, new, claims, out):
    stub = [img.data[0x40:0x80] for img in (old, new)]
    if all(img.pe.DOS_HEADER.e_lfanew >= 0x80 for img in (old, new)):
        same = stub[0] == stub[1]
        if not same:
            out.add('VALUE', 'image', field='DOS stub', original=stub[0].hex(), linked=stub[1].hex())
        for side in claims:
            side.append((0x40, 0x40, 'headers', 'LINK', ('DOS stub',), 'proven' if same else 'different'))
    records = {}
    for side, img in zip(('original', 'linked'), (old, new)):
        try:
            record = rich_record(img)
        except ValueError as err:
            out.add('RICH', 'image', side=side, problem=str(err))
            record = None
        records[side] = record
        if record and not record['valid']:
            out.add('RICH', 'image', side=side, problem='Rich checksum, entries or padding do not regenerate',
                    key=record['key'], expected_key=record['expected_key'],
                    pe_offset=record['pe_offset'], expected_pe_offset=record['expected_pe_offset'])
    a, b = records.values()
    if a is None or b is None:
        if a or b:
            out.add('RICH', 'image', problem='missing or invalid peer record', original=a, linked=b)
        return records
    same = a['entries'] == b['entries']
    if not same:
        # A change in the key can alter every encoded word. Name the semantic
        # differences, including build changes of the same tool.
        tools = sorted({e['tool'] for r in (a, b) for e in r['entries']})
        for tool in tools:
            lhs, rhs = ([e for e in r['entries'] if e['tool'] == tool] for r in (a, b))
            if lhs != rhs:
                out.add('RICH', 'image', tool=tool, original=lhs, linked=rhs)
        if sorted(a['entries'], key=lambda e: e['tool']) == sorted(b['entries'], key=lambda e: e['tool']):
            out.add('RICH', 'image', problem='entry order differs', original=a['entries'], linked=b['entries'])
    status = 'derived' if same and a['valid'] and b['valid'] else 'different' if not same else 'unexplained'
    for side, record in zip(claims, (a, b)):
        side.append((0x80, record['pe_offset'] - 0x80, 'Rich record', 'LINK', (), status))
    return records


def checked_headers(old, new, claims, out, rich):
    """Pair corresponding header fields and check layout-derived physical coordinates."""
    derived = {'TimeDateStamp', 'MajorLinkerVersion', 'MinorLinkerVersion',
               'VirtualAddress', 'PointerToRawData', 'Misc_VirtualSize', 'SizeOfRawData',
               'SizeOfImage', 'SizeOfHeaders', 'SizeOfCode', 'SizeOfInitializedData',
               'SizeOfUninitializedData', 'AddressOfEntryPoint', 'BaseOfCode', 'BaseOfData',
               'NumberOfSections', 'NumberOfRvaAndSizes'}
    checked_layout = []
    sums = []
    for img in old, new:
        bad = Findings()
        physical(img, bad)
        align = img.hdr('SectionAlignment')
        real_end = max((s.VirtualAddress + max(s.Misc_VirtualSize,s.SizeOfRawData) for s in img.pe.sections),
                       default=img.hdr('SizeOfHeaders'))
        checked_layout.append(not bad.items and align and (real_end + align - 1)//align*align == img.hdr('SizeOfImage')
                              and all(s.VirtualAddress % align == 0 for s in img.pe.sections))
        file_align = img.hdr('FileAlignment')
        sums.append({
            'SizeOfCode': sum(s.SizeOfRawData for s in img.pe.sections if s.Characteristics & 0x20),
            'SizeOfInitializedData': sum((max(s.Misc_VirtualSize,s.SizeOfRawData)+file_align-1)//file_align*file_align
                                         for s in img.pe.sections if s.Characteristics & 0x40) if file_align else -1,
            'BaseOfCode': min((s.VirtualAddress for s in img.pe.sections if s.Characteristics & 0x20),default=0),
            'BaseOfData': min((s.VirtualAddress for s in img.pe.sections if s.Characteristics & 0xc0),default=0),
        })
    for a,b in [(old.pe.DOS_HEADER,new.pe.DOS_HEADER), (old.pe.NT_HEADERS,new.pe.NT_HEADERS),
                (old.pe.FILE_HEADER,new.pe.FILE_HEADER),(old.pe.OPTIONAL_HEADER,new.pe.OPTIONAL_HEADER),
                *[(old.sections[name],new.sections[name]) for name in old.sections.keys() & new.sections.keys()]]:
        left, right = a.get_file_offset(), b.get_file_offset()
        if a.sizeof() != b.sizeof():
            continue
        # The PE parser provides field offsets and declarations. A union field
        # shares storage, so select one label for that interval.
        fields = {}
        for fmt in a.__keys__:
            name = fmt[0]
            fields[a.get_field_relative_offset(name)] = name
        points = sorted(fields) + [a.sizeof()]
        for start,end in zip(points,points[1:]):
            name = fields[start]
            lhs, rhs = old.data[left+start:left+end], new.data[right+start:right+end]
            if lhs == rhs:
                state = 'proven'
            elif name in derived and (all(checked_layout) and name not in (
                    'SizeOfCode', 'SizeOfInitializedData', 'SizeOfUninitializedData',
                    'AddressOfEntryPoint','BaseOfCode','BaseOfData') or name in (
                    'TimeDateStamp','MajorLinkerVersion','MinorLinkerVersion')):
                state = 'derived'
            elif name in sums[0] and all(img.hdr(name) == spec[name] for img,spec in zip((old,new),sums)):
                state = 'derived'
            else:
                state = 'different'
                evidence = ({side: row['expected_pe_offset'] for side, row in rich.items() if row and row['valid']}
                            if name == 'e_lfanew' else {})
                out.add('VALUE','image',field=name,original=lhs.hex(),linked=rhs.hex(),
                        **({'expected_pe_offsets': evidence} if evidence else {}))
            for i,base in enumerate((left,right)):
                claims[i].append((base+start,end-start,'headers','PE',(name,),state))
    directories=[img.pe.OPTIONAL_HEADER.DATA_DIRECTORY for img in (old,new)]
    for k,(a,b) in enumerate(zip(*directories)):
        if (a.VirtualAddress,a.Size)==(b.VirtualAddress,b.Size):
            status='proven'
        else:
            closed=[]
            for idx,d in enumerate((a,b)):
                covered=merged_intervals([(r,n) for r,n,kind,_,_,proof in claims[idx]
                                          if proof in (True,'proven','derived') and kind!='headers'])
                closed.append((not d.VirtualAddress and not d.Size) or any(
                    lo<=d.VirtualAddress<d.VirtualAddress+d.Size<=hi for lo,hi in covered))
            status='derived' if all(closed) and k!=4 else 'unexplained'
        for i,d in enumerate((a,b)):
            claims[i].append((d.get_file_offset(),d.sizeof(),'headers','PE',(d.name,),status))
    for i,img in enumerate((old,new)):
        end=max((s.get_file_offset()+s.sizeof() for s in img.pe.sections),default=0)
        stop,align=img.hdr('SizeOfHeaders'),img.hdr('FileAlignment')
        if end<stop and align and (end+align-1)//align*align==stop and not any(img.data[end:stop]):
            claims[i].append((end,stop-end,'alignment padding','linker',('PE header alignment',),'derived'))
        for header in physical(img, Findings()):
            if header.kind == 'alignment padding':
                claims[i].append((header.rva,header.end-header.start,'alignment padding','linker',(),'derived'))


def checked_exports(old, new, graph, claims, out):
    dirs = [getattr(img.pe,'DIRECTORY_ENTRY_EXPORT',None) for img in (old,new)]
    if not all(dirs) or linkcheck.exports(old) != linkcheck.exports(new):
        return
    locations = {(next(iter(n.places[0])),next(iter(n.places[1])))
                 for n in graph.nodes.values() if all(len(p)==1 for p in n.places)
                 and n.key in graph.local and n.key not in graph.bad}
    exports = [{(e.ordinal,e.name):e for e in directory.symbols} for directory in dirs]
    for i,(img,directory) in enumerate(zip((old,new),dirs)):
        claims[i][:] = [r for r in claims[i] if r[2]!='export table']
        d=directory.struct
        root=img.pe.OPTIONAL_HEADER.DATA_DIRECTORY[0].VirtualAddress
        def put(rva,size,name,status='derived'):
            if imagegraph.sector(img,rva,size) and len(img.get(rva,size))==size:
                claims[i].append((rva,size,'export table','PE',(name,),status))
        other=dirs[1-i].struct
        if (d.Base,d.NumberOfFunctions,d.NumberOfNames,d.Characteristics,d.MajorVersion,d.MinorVersion)==(
                other.Base,other.NumberOfFunctions,other.NumberOfNames,other.Characteristics,
                other.MajorVersion,other.MinorVersion):
            put(root,d.sizeof(),'export directory')
        put(d.Name,len(directory.name)+1,'export DLL name')
        for identity,a in exports[0].items():
            b=exports[1][identity]
            e=a if i==0 else b
            label=e.name.decode('latin1') if e.name else f'#{e.ordinal}'
            if a.forwarder == b.forwarder and (a.forwarder or (a.address,b.address) in locations):
                put(d.AddressOfFunctions+4*(e.ordinal-d.Base),4,label)
                if e.forwarder:
                    put(e.address,len(e.forwarder)+1,label+' forwarder')
            elif i==0:
                out.add('TARGET','code',export=label,original=a.address,linked=b.address,
                        problem='export entry does not resolve to a checked contribution')
        names={e.name:e for e in directory.symbols if e.name is not None}
        for n in range(d.NumberOfNames):
            pointer,ordr=d.AddressOfNames+4*n,d.AddressOfNameOrdinals+2*n
            if len(img.get(pointer,4))!=4 or len(img.get(ordr,2))!=2:
                break
            rva,=struct.unpack('<I',img.get(pointer,4))
            ordinal,=struct.unpack('<H',img.get(ordr,2))
            name=img.pe.get_string_at_rva(rva)
            if name in names and ordinal+d.Base==names[name].ordinal:
                label=name.decode('latin1')
                put(pointer,4,label+' name RVA')
                put(ordr,2,label+' ordinal index')
                put(rva,len(name)+1,label+' name')


def checked_resource_tree(old,new,claims):
    dirs=[getattr(img.pe,'DIRECTORY_ENTRY_RESOURCE',None) for img in (old,new)]
    if not all(dirs):
        return
    left,right=resource_rows(old),resource_rows(new)
    def walk(a,b,path):
        meta=('Characteristics','MajorVersion','MinorVersion','NumberOfNamedEntries','NumberOfIdEntries')
        if all(getattr(a.struct,n)==getattr(b.struct,n) for n in meta):
            yield a.struct,b.struct,path+('directory',)
        def identity(e):
            return str(e.name) if e.name is not None else e.id
        am,bm=({identity(e):e for e in directory.entries} for directory in (a,b))
        for key in am.keys() & bm.keys():
            x,y=am[key],bm[key]
            if hasattr(x,'directory') and hasattr(y,'directory'):
                yield x.struct,y.struct,path+(key,)
                yield from walk(x.directory,y.directory,path+(key,))
            elif hasattr(x,'data') and hasattr(y,'data') and path+(key,) in left and path+(key,) in right:
                if left[path+(key,)][1:] == right[path+(key,)][1:]:
                    yield x.struct,y.struct,path+(key,)
                    yield x.data.struct,y.data.struct,path+(key,'data entry')
    for a,b,path in walk(*dirs,()):
        if a.sizeof() != b.sizeof():
            continue
        label='/'.join(map(str,path))
        for side,(img,st) in enumerate(zip((old,new),(a,b))):
            rva=img.pe.get_rva_from_offset(st.get_file_offset())
            if rva is not None and imagegraph.sector(img,rva,st.sizeof()):
                claims[side].append((rva,st.sizeof(),'resource','PE',(label,),'derived'))



def graph_report(old, new, entries, groups, objects, first, spans, endpoints, pairs, claims, out, strict=()):
    iats = [_iat(img) for img in (old, new)]
    graph = imagegraph.make_graph(old, new, objects, entries, first,
                                  [(a, b, iats[0][a]) for a, b in endpoints.items()], out)
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = True
    decoded = {}
    def window(node, fixup):
        if node.key not in decoded:
            decoded[node.key] = list(md.disasm(node.body,0))
        entries = {f.local[1] + f.addend for f in node.fixups if f.local and f.local[0] == node.key}
        return (biased_loop(decoded[node.key],fixup.offset,fixup.addend) or
                guarded_byte(decoded[node.key],fixup.offset,fixup.addend,len(node.body),entries))
    graph.bias_window = window
    def width(node, fixup):
        if node.key not in decoded:
            decoded[node.key] = list(md.disasm(node.body, 0))
        return access_width(decoded[node.key], fixup.offset)
    graph.access_width = width
    for p in pairs:
        if p.kind == 'thunk':
            imagegraph.add_thunk(graph, p)
    pairs[:] = [p for p in pairs if p.kind != 'thunk']
    anchors = graph_anchors(old, new, spans, objects)
    starts = defaultdict(list)
    for k, node in graph.nodes.items():
        for b in node.places[1]:
            starts[b].append(k)
    for a, b, label in anchors:
        if label is None:
            for k in starts[b]:
                graph.place(k, 0, a, ('PE entry/export',))
    for r in strict:
        owner, sym = r['object'], r['symbol']
        owners = [owner] if owner in objects else [
            k for k in objects if owner.startswith('crt_') and k == 'libcmt:' + owner[4:]]
        for owner in owners:
            unit = objects[owner]
            locators = [(s['section'], s['value']) for s in unit.symbols if s['name'] == sym and s['section'] > 0]
            if not locators and (m := re.fullmatch(r'\.text\$x#(\d+)', sym)):
                locators = [(int(m[1]), 0)]
            for sec, displacement in locators:
                key = owner, sec
                if key in graph.nodes and graph.nodes[key].size - displacement >= r['size']:
                    graph.place(key, 0, r['rva'] - displacement, ('strict function', sym))
    imagegraph.seed(graph, [(a,b,label) for a,b,label in anchors if label is not None])
    imagegraph.seed_unique(graph)
    imagegraph.seed_ordered_tables(graph, groups)
    alive = graph.finish()
    placed = imagegraph.Displaced(graph)
    causes = placed.causes()
    rows = []
    for key, node in graph.nodes.items():
        if not node.places[1] and key not in graph.local:
            continue
        status = imagegraph.state(graph, alive, key)
        root = graph.blocked_by.get(key)
        rows.append(dict(**node.info(), state=status, original=sorted(node.places[0]), linked=sorted(node.places[1]),
                         alignment=node.alignment, edges=graph.edges[key],
                         blocked_by=graph.nodes[root].info() if root else None,
                         displaced=None if status in SETTLED else [r for r in placed.rows(key) if r[2]],
                         cause=None if status in SETTLED else causes.get(key)))
    highlow, padding, layouts = [set(), set()], [set(), set()], [defaultdict(list), defaultdict(list)]
    for k, node in graph.nodes.items():
        status = imagegraph.state(graph, alive, k)
        if status not in SETTLED and any(r[2] for r in placed.rows(k)):
            kind = classify(k[0], dict(flags=node.flags, name=node.name), node.symbols, node.source != k[0], node.fixups)
            for lo, size, originals in placed.rows(k):
                linked = next(iter(node.places[1])) + lo
                for side, starts_ in enumerate((originals, [linked])):
                    for start in starts_:
                        layouts[side][start, size].append((node, kind, 'displaced' if originals else status))
                    if k in graph.local or originals:
                        highlow[side].update(start + f.offset - lo for start in starts_ for f in node.fixups
                                             if f.kind == 6 and f.absolute is None and lo <= f.offset < lo + size)
            continue
        for side, img in enumerate((old, new)):
            places = node.places[side]
            if len(places) != 1:
                continue
            start = next(iter(places))
            if imagegraph.sector(img, start, node.size) is None:
                continue
            kind = node.synthetic or classify(k[0], dict(flags=node.flags, name=node.name), node.symbols,
                                             node.source != k[0], node.fixups)
            if kind == 'IAT':
                # Import identity proves the slot. Substitute it for the
                # enclosing unproven IAT claim after retaining its zero terminators separately.
                continue
            layouts[side][start, node.size].append((node, kind, status))
            if k in graph.local:
                highlow[side].update(start + f.offset for f in node.fixups if f.kind == 6 and f.absolute is None)
            if status in ('proven', 'one_reference'):
                padding[side].add((start, node.size, node.alignment, node.source))
        if k in alive and not node.synthetic:
            a, b = (next(iter(p)) for p in node.places)
            kind = classify(k[0], dict(flags=node.flags, name=node.name), node.symbols,
                            node.source != k[0], node.fixups)
            pairs.append(Pair(a, b, node.size, kind, k[0], node.symbols,
                              'COFF contribution bisimulation', status == 'proven'))
    for side, img in enumerate((old, new)):
        for (start, size), candidates in sorted(layouts[side].items()):
            # A copy that the linker left out can match the same original bytes. The linked copy speaks for them.
            candidates = [c for c in candidates if c[0].places[1]] or candidates
            owners = ', '.join(sorted({n.key[0] for n, _, _ in candidates}))
            names = tuple(sorted({s for n, _, _ in candidates for s in n.symbols}))
            statuses = {s for _, _, s in candidates}
            state = 'different' if 'different' in statuses else 'proven' if statuses == {'proven'} else (
                'one_reference' if statuses <= {'proven', 'one_reference'} else
                'displaced' if statuses <= {*SETTLED, 'displaced'} else 'unexplained')
            claims[side].append((start, size, candidates[0][1], owners, names, state))
        graph_padding(img, padding[side], claims[side], out, side, layouts[side])
    relocs = [graph_relocations(img, highlow[i], claims[i], out, i) for i, img in enumerate((old,new))]
    return dict(nodes=rows, counts=dict(Counter(r['state'] for r in rows)),
                folded_groups=graph.folded, relocation_census=relocs), graph


def largest_open(ranges):
    def describe(row):
        return {key: row[key] for key in ('rva', 'start', 'end', 'domain', 'section', 'kind', 'owner', 'symbols')}
    entries = []
    for i, row in enumerate(ranges):
        if row['status'] != 'unexplained':
            continue
        left = describe(ranges[i-1]) if i and ranges[i-1]['domain'] == row['domain'] else None
        right = describe(ranges[i+1]) if i+1 < len(ranges) and ranges[i+1]['domain'] == row['domain'] else None
        entries.append(dict(**describe(row), size=row['end']-row['start'], before=left, after=right))
    return sorted(entries, key=lambda x: -x['size'])[:20]

def group_unresolved_symbols(out):
    grouped = defaultdict(list)
    remaining = []
    for row in out.items:
        if row.get('problem') == 'COFF destination absent from the selected inputs':
            grouped[row['scope'], row['symbol'], row['original_target'], row['linked_target']].append(row)
        else:
            remaining.append(row)
    out.items = remaining
    for (scope,symbol,a,b), uses in sorted(grouped.items()):
        detail = [{k: row[k] for k in ('object','source','section','index','original','linked','offset','addend')}
                  for row in uses]
        out.add('TARGET',scope,symbol=symbol,original_target=a,linked_target=b,uses=detail,
                problem='COFF destination absent from the selected inputs')


def audit(module, reviewed=None):
    out = Findings()
    original, image, mapfile, folder = paths_for(module)
    result = dict(module=module, original=str(original), linked=str(image), coverage={}, first_party={})
    old, new = (Image(p) if p.is_file() else None for p in (original, image))
    result['sha256'] = {side: digest(img.data) for side, img in (('original', old), ('linked', new)) if img}
    for label, p, obj in (('original', original, old), ('linked', image, new)):
        if obj is None:
            out.add('MISSING', 'input', side=label, path=str(p))
        elif obj.hdr('Machine') != 0x14C or obj.pe.OPTIONAL_HEADER.Magic != 0x10B:
            raise ValueError(f'expected i386 PE32: {p}')
    source_ok = False
    pairs, claims = [], [[], []]
    if old and new:
        rich_claims = [[], []]
        result['rich'] = checked_rich(old, new, rich_claims, out)
        if module in build_all.SUITE and module != 'Client.exe':
            for side,img in (('original',old),('linked',new)):
                if not getattr(img.pe,'DIRECTORY_ENTRY_BASERELOC',None):
                    out.add('MISSING','image',side=side,problem='required engine PE base-relocation directory absent')
        result['pe'], result['base_relocations'], endpoints = compare_pe(old, new, out, pairs, claims)
        if mapfile and mapfile.is_file() and folder.is_dir():
            libs = libraries_for(module, folder)
            receipt = receipt_path(module)
            current = artifacts(image, mapfile, folder, libs)
            result['build_artifacts'] = current
            recorded = json.loads(receipt.read_text(encoding='utf-8')) if receipt.is_file() else {}
            trusted = validate_receipt(recorded, current, stamp_sources())
            if not trusted:
                out.add('TARGET', 'input', problem='missing or stale fresh-build receipt', map=str(mapfile))
            result['fresh_build'] = trusted
            try:
                entries, groups = linkcheck.linker_map(mapfile.read_text(encoding='latin1'), new)
                objects = linkcheck.read_objects(folder, libs, entries)
                function_check = (functions_engine(old, new, module, folder, libs, entries, groups, objects, out)
                                  if module in build_all.SUITE else functions_game(old, new, mapfile, objects, out))
                source, first, spans, bindings, detail, source_ok = function_check
                objects.update(linkcheck.merged_members({*libs, *folder.parent.glob('*.lib')}, entries, objects))
                result.update(first_party=source, linkcheck=detail)
                if module in GAME and GAME[module][1] == 'cres':
                    source_ok = exact_resource_image(old, new, pairs, claims, out)
                    result['first_party'] = dict(strict_bytes=0, inventory_bytes=0,
                                                 inventory_basis='resource-only PE')
                if not (module in GAME and GAME[module][1] == 'cres'):
                    checked_imports(old, new, claims, out)
                    import_thunks(old, new, entries, endpoints, pairs)
                    result['graph'], graph = graph_report(old, new, entries, groups, objects, first, spans,
                                                          endpoints, pairs, claims, out,
                                                          detail.get('strict_anchors', ()))
                    checked_exports(old,new,graph,claims,out)
                    checked_resource_tree(old,new,claims)
                    for dest, rows in zip(claims, rich_claims):
                        dest.extend(rows)
                    checked_headers(old, new, claims, out, result['rich'])
                    if trusted and recorded.get('layout_inputs'):
                        try:
                            trace = layout_trace(folder)
                            if trace is None or hashes(trace[0]) != recorded['layout_inputs']:
                                raise ValueError('stale LINK input trace')
                            displaced = {(row['object'], row['index']): row['displaced']
                                         for row in result['graph']['nodes'] if row['displaced']}
                            result['layout_replay'] = checked_layout(old, new, graph, groups, entries, trace, claims,
                                                                     out, displaced)
                        except (OSError, ValueError, IndexError, struct.error) as err:
                            result['layout_replay'] = dict(problem=str(err))
                    elif trusted and recorded.get('layout_problem'):
                        result['layout_replay'] = dict(problem=recorded['layout_problem'])
            except (OSError, ValueError, RuntimeError, KeyError, IndexError, struct.error) as err:
                out.add('TARGET', 'input', problem=str(err))
        else:
            out.add('MISSING', 'input', problem='linked map or objects absent', map=str(mapfile))
        result['correspondence'] = [asdict(p) for p in sorted(set(pairs), key=lambda r: (r.old, r.new, r.owner, r.symbols))]
        if "graph" not in result:
            own_pairs(pairs, claims, out)
            for dest, rows in zip(claims, rich_claims):
                if not any(rva == 0 and kind == 'headers' for rva, _, kind, *_ in dest):
                    dest.extend(rows)
        else:
            own_pairs([p for p in pairs if p.kind == "resource"], claims, out)
    for index, (side, img) in enumerate((('original', old), ('linked', new))):
        if img:
            result.setdefault('ranges', {})[side], result['coverage'][side] = range_map(
                img, physical(img, out), claims[index], out, side)
    result["largest_unexplained"] = {side: largest_open(rows) for side, rows in result.get("ranges", {}).items()}
    group_unresolved_symbols(out)
    out.finish(reviewed or {})
    full = all(result['coverage'].get(side, {}).get('proven', 0) + result['coverage'].get(side, {}).get('derived', 0) == result['coverage'].get(side, {}).get('bytes')
               for side in ('original', 'linked'))
    exact = bool(old and new and old.data == new.data)
    metadata = bool(old and new and only_link_timestamp(old) == only_link_timestamp(new))
    result.update(level=level(out.items, source_ok, full, exact, metadata), byte_exact=exact,
                  exact_except_link_timestamp=metadata, findings=out.items,
                  finding_counts=dict(Counter(item['kind'] for item in out.items)))
    return result


def only_link_timestamp(image):
    p = image.pe.FILE_HEADER.get_field_absolute_offset('TimeDateStamp')
    return image.data[:p] + bytes(4) + image.data[p + 4:]


def show_table(reports):
    lines = ['Bytes per image in order: proven / one reference / derived / displaced / different / unexplained',
             f'{"Module":16} {"Level":24} {"Source bytes":18} {"Original image":38} {"Linked image":38} Findings']
    for r in reports:
        def fraction(side):
            c = r['coverage'].get(side)
            return '/'.join(str(c.get(k, 0)) for k in ('proven', 'one_reference', 'derived', 'displaced',
                                                       'different', 'unexplained')) if c else '-'

        s = r['first_party']
        source = f"{s['strict_bytes']}/{s['inventory_bytes']}" if 'strict_bytes' in s else '-'
        findings = ' '.join(f'{k}={v}' for k, v in sorted(r['finding_counts'].items()))
        lines.append(f"{r['module']:16} {r['level']:24} {source:18} {fraction('original'):38} "
                     f"{fraction('linked'):38} {findings}")
    return '\n'.join(lines) + '\n'


def search_archives(modules, roots):
    paths = sorted({path for root in roots for path in root.rglob('*.lib') if path.is_file()})
    analyses = []
    for module in modules:
        report_path = REPORTS / (module + '.json')
        if not report_path.is_file():
            continue
        report = json.loads(report_path.read_bytes())
        if not report.get('graph'):
            continue
        image = Image(report['original'])
        if digest(image.data) != report['sha256']['original']:
            raise ValueError(f'stale archive-census input for {module}')
        analyses.append((module, image, report))
    candidates, errors = imagegraph.archive_candidates(paths, analyses)
    for module, _, report in analyses:
        selected = {n['object'] for n in report['graph']['nodes'] if n['linked'] and ':' in n['object']}
        located = {n['object'] for n in report['graph']['nodes'] if n['original'] and n['linked'] and ':' in n['object']}
        witnesses = candidates.get(module, [])
        for row in witnesses:
            label = Path(row['archive']).stem.lower() + ':' + Path(row['member']).name.lower()
            row['selected_member_name'] = label in selected
        prior = report.get('archive_search', {})
        prior_hits = [r for r in prior.get('masked_candidates', [])
                      if not any(Path(r['archive']).is_relative_to(p) for p in roots)]
        unique = {(r['rva'],r['size'],r['section'],r['archive'],r['member']):r for r in prior_hits + witnesses}
        report['archive_search'] = dict(
            roots=sorted(set(prior.get('roots', ())) | {str(p) for p in roots}),
            masked_candidates=list(unique.values()),
            linked_members_without_placement=sorted(selected - located),
            errors=[r for r in prior.get('errors', []) if not any(Path(r[0]).is_relative_to(p) for p in roots)] + errors)
        write_json(REPORTS / (module + '.json'), report)
    print(f'Searched {len(paths)} libraries for {len(analyses)} modules, {sum(map(len,candidates.values()))} candidates, {len(errors)} reader errors.')
    return int(bool(errors))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('modules', nargs='*', metavar='MODULE')
    parser.add_argument('--build', action='store_true', help='run build_all and record fresh artifacts before auditing')
    parser.add_argument('--build-seconds', default=48, type=int, choices=range(5, 56), metavar='SECONDS')
    parser.add_argument('--archive-root', action='append', type=Path, help='search this library tree against saved reports')
    parser.add_argument('--reviewed', type=Path, help='JSON map of finding IDs to review notes')
    args = parser.parse_args()
    modules = args.modules or MODULES
    unknown = set(modules) - set(MODULES)
    if unknown:
        parser.error('unknown modules: ' + ', '.join(sorted(unknown)))
    reviewed = json.loads(args.reviewed.read_text(encoding='utf-8')) if args.reviewed else {}
    if not isinstance(reviewed, dict) or any(not re.fullmatch('[a-f0-9]{64}', key) or
                                             not isinstance(value, str) or not value.strip()
                                             for key, value in reviewed.items()):
        parser.error('review file needs finding IDs and nonempty reasons')
    if args.archive_root:
        return search_archives(modules, args.archive_root)
    if args.build:
        build_fresh(modules, args.build_seconds)
    reports = []
    for module in modules:
        try:
            result = audit(module, reviewed)
        except (OSError, ValueError, RuntimeError, KeyError, IndexError, struct.error, PEFormatError) as err:
            result = dict(module=module, level='UNPROVEN', coverage={}, first_party={},
                          finding_counts={'TARGET': 1},
                          findings=[dict(kind='TARGET', scope='input', problem=str(err))])
        write_json(REPORTS / (module + '.json'), result)
        reports.append(result)
    print(show_table(reports), end='')
    return int(any(r['level'] != 'IMAGE_BIT_EXACT' for r in reports))


if __name__ == '__main__':
    sys.exit(main())

