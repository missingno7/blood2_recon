"""Structural PE comparison: original (oracle) vs rebuilt.

Usage:
  python scripts/pecompare.py ORIG REBUILT [--map REBUILT.map] [--json OUT.json] [--list-unmatched N]

Reports, independently:
  headers   - differing optional/file header fields (timestamp/checksum reported separately)
  sections  - per section: size, raw identity, % identical bytes at same offset, reloc-masked identity
  imports   - DLL/function set + order differences
  exports   - differences
  resources - (type,name,lang) entries and data hashes
  relocs    - count and set differences
  functions - with --map: each rebuilt function's bytes, with relocated dwords and out-of-function
              rel32 branch operands masked, is located in the original .text. Classes:
                SAME_ADDR_EXACT  identical raw bytes at identical RVA
                MASKED_MATCH     identical after masking (layout/address differences only)
                UNMATCHED        no reloc-normalized match found
"""
import argparse, bisect, collections, hashlib, json, re, struct, sys
import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

HDR_FIELDS = ['Machine', 'Characteristics', 'MajorLinkerVersion', 'MinorLinkerVersion', 'SizeOfCode',
              'SizeOfInitializedData', 'SizeOfUninitializedData', 'AddressOfEntryPoint', 'BaseOfCode',
              'BaseOfData', 'ImageBase', 'SectionAlignment', 'FileAlignment', 'MajorOperatingSystemVersion',
              'MinorOperatingSystemVersion', 'MajorImageVersion', 'MinorImageVersion',
              'MajorSubsystemVersion', 'MinorSubsystemVersion', 'SizeOfImage', 'SizeOfHeaders',
              'Subsystem', 'DllCharacteristics', 'SizeOfStackReserve', 'SizeOfStackCommit',
              'SizeOfHeapReserve', 'SizeOfHeapCommit', 'NumberOfRvaAndSizes', 'NumberOfSections']


class Image:
    def __init__(self, path):
        self.path = path
        with open(path, 'rb') as stream:
            self.data = stream.read()
        self.pe = pefile.PE(data=self.data)
        self.base = self.pe.OPTIONAL_HEADER.ImageBase
        self.relocs = frozenset(e.rva for b in getattr(self.pe, 'DIRECTORY_ENTRY_BASERELOC', [])
                                for e in b.entries if e.type == 3)
        self.reloc_rvas = tuple(sorted(self.relocs))
        self.sections = {s.Name.rstrip(b'\0').decode('latin-1'): s for s in self.pe.sections}

    def relocations(self, start, stop):
        """Relocation RVAs in the half-open interval [start, stop)."""
        left = bisect.bisect_left(self.reloc_rvas, start)
        right = bisect.bisect_left(self.reloc_rvas, stop, lo=left)
        return self.reloc_rvas[left:right]

    def hdr(self, f):
        for st in (self.pe.FILE_HEADER, self.pe.OPTIONAL_HEADER):
            if hasattr(st, f):
                return getattr(st, f)

    def sec_bytes(self, s):
        return self.data[s.PointerToRawData:s.PointerToRawData + s.SizeOfRawData]

    def get(self, rva, n):
        try:
            return self.pe.get_data(rva, n)
        except pefile.PEFormatError:
            return b''          # e.g. uninitialized data (.bss tail) or an out-of-image value

    def imports(self):
        out = []
        for d in getattr(self.pe, 'DIRECTORY_ENTRY_IMPORT', []):
            out.append((d.dll.decode().lower(), [i.name.decode() if i.name else '#%d' % i.ordinal for i in d.imports]))
        return out

    def exports(self):
        e = getattr(self.pe, 'DIRECTORY_ENTRY_EXPORT', None)
        return [(x.ordinal, x.name.decode() if x.name else None) for x in e.symbols] if e else []

    def resources(self):
        out = {}
        def walk(d, path):
            for e in d.entries:
                k = path + [str(e.name) if e.name else str(e.id)]
                if hasattr(e, 'directory'):
                    walk(e.directory, k)
                else:
                    ds = e.data.struct
                    out['/'.join(k)] = hashlib.sha256(self.pe.get_data(ds.OffsetToData, ds.Size)).hexdigest()[:16]
        if hasattr(self.pe, 'DIRECTORY_ENTRY_RESOURCE'):
            walk(self.pe.DIRECTORY_ENTRY_RESOURCE, [])
        return out


def normalized(img):
    """File bytes with build-time-only fields zeroed: COFF TimeDateStamp, CheckSum, export/resource/
    debug directory TimeDateStamps. Equality of normalized bytes == 'identical except timestamps'."""
    b = bytearray(img.data)
    pe = img.pe
    def zero(off, n=4):
        b[off:off + n] = b'\0' * n
    zero(pe.FILE_HEADER.get_field_absolute_offset('TimeDateStamp'))
    zero(pe.OPTIONAL_HEADER.get_field_absolute_offset('CheckSum'))
    if hasattr(pe, 'DIRECTORY_ENTRY_EXPORT'):
        zero(pe.DIRECTORY_ENTRY_EXPORT.struct.get_field_absolute_offset('TimeDateStamp'))
    def rdir(d):
        zero(d.struct.get_field_absolute_offset('TimeDateStamp'))
        for e in d.entries:
            if hasattr(e, 'directory'):
                rdir(e.directory)
    if hasattr(pe, 'DIRECTORY_ENTRY_RESOURCE'):
        rdir(pe.DIRECTORY_ENTRY_RESOURCE)
    for d in getattr(pe, 'DIRECTORY_ENTRY_DEBUG', []):
        zero(d.struct.get_field_absolute_offset('TimeDateStamp'))
    return bytes(b)


_MDD = None


def _pseudo_relocs(img, rva, b):
    """For images without a .reloc table (EXEs): offsets of imm/disp operands that hold an
    absolute address inside the image -- the bytes a relocation would have covered."""
    global _MDD
    from capstone.x86 import X86_OP_IMM, X86_OP_MEM
    if _MDD is None:
        _MDD = Cs(CS_ARCH_X86, CS_MODE_32)
        _MDD.detail = True
    lo, hi = img.base, img.base + img.pe.OPTIONAL_HEADER.SizeOfImage
    out = []
    for insn in _MDD.disasm(bytes(b), rva):
        for op in insn.operands:
            if op.type == X86_OP_IMM and lo <= (op.imm & 0xFFFFFFFF) < hi and insn.imm_size == 4:
                out.append(insn.address - rva + insn.imm_offset)
            elif op.type == X86_OP_MEM and lo <= (op.mem.disp & 0xFFFFFFFF) < hi and insn.disp_size == 4:
                out.append(insn.address - rva + insn.disp_offset)
                # switch jump table inside this range (jmp [reg*4 + table]): its entries are absolute
                # code addresses, i.e. relocations the stripped EXE no longer lists
                t = (op.mem.disp & 0xFFFFFFFF) - lo - rva
                if insn.mnemonic == 'jmp' and op.mem.scale == 4 and 0 <= t < len(b):
                    while t + 4 <= len(b) and lo + rva <= struct.unpack_from('<I', b, t)[0] < lo + rva + len(b):
                        out.append(t)
                        t += 4
    return sorted(set(out))


def mask_range(img, rva, size, md):
    """Bytes of [rva, rva+size) with relocated dwords and external rel32 operands zeroed."""
    b = bytearray(img.get(rva, size))
    if not img.relocs:
        for o in _pseudo_relocs(img, rva, b):
            b[o:o + 4] = b'\0\0\0\0'
    for r in img.relocations(rva - 3, rva + size):
        for k in range(4):
            if 0 <= r - rva + k < size:
                b[r - rva + k] = 0
    try:
        for insn in md.disasm(bytes(b), rva):
            op = insn.bytes
            rel32 = (op[0] in (0xE8, 0xE9) and insn.size == 5) or (op[0] == 0x0F and 0x80 <= op[1] <= 0x8F and insn.size == 6)
            if rel32:
                tgt = (insn.address + insn.size + struct.unpack_from('<i', op, insn.size - 4)[0]) & 0xFFFFFFFF
                if not (rva <= tgt < rva + size):
                    o = insn.address - rva + insn.size - 4
                    b[o:o + 4] = b'\0\0\0\0'
    except Exception:
        pass
    return bytes(b)


def parse_map(path, image_base):
    funcs = []
    for ln in open(path, encoding='latin-1'):
        m = re.match(r'\s*0001:([0-9a-fA-F]{8})\s+(\S+)\s+([0-9a-fA-F]{8})\s+(f\s+)?(i\s+)?(\S+)?', ln)
        if m:
            va = int(m.group(3), 16)
            funcs.append((va - image_base, m.group(2), m.group(6) or ''))
    funcs = sorted(set(funcs))
    return funcs


def compare_functions(orig, new, mapfile, syms=None):
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    if syms is None:
        syms = parse_map(mapfile, new.base)
    t_new, t_orig = new.sections['.text'], orig.sections['.text']
    end_new = t_new.VirtualAddress + t_new.Misc_VirtualSize
    o_start, o_size = t_orig.VirtualAddress, t_orig.Misc_VirtualSize
    # masked original text, computed lazily per candidate
    otext = orig.get(o_start, o_size)
    prefix_index = collections.defaultdict(list)
    K = 8
    for i in range(0, o_size - K):
        prefix_index[otext[i:i + K]].append(o_start + i)
    res = []
    delta = 0
    for idx, (rva, name, objname) in enumerate(syms):
        nxt = syms[idx + 1][0] if idx + 1 < len(syms) else end_new
        size = nxt - rva
        if size <= 0:
            continue
        nb = new.get(rva, size)
        # trim int3/nop padding at tail
        core = len(nb.rstrip(b'\xcc'))
        if core == 0:
            continue
        if orig.get(rva, core) == nb[:core] and o_start <= rva < o_start + o_size:
            res.append((name, objname, rva, rva, core, 'SAME_ADDR_EXACT', 1)); delta = 0; continue
        nm = mask_range(new, rva, core, md)
        found = None
        cands = []
        for c in (rva + delta, rva):
            if o_start <= c < o_start + o_size and c not in cands:
                cands.append(c)
        # anchor: the rarest K-byte window of the function that contains no masked byte
        live = [nm[k] == nb[k] for k in range(core)]
        best = None
        for k in range(0, max(core - K, 0) + 1):
            if all(live[k:k + K]):
                hits = prefix_index.get(nb[k:k + K], [])
                if best is None or len(hits) < len(best[1]):
                    best = (k, hits)
                    if len(hits) <= 2:
                        break
        if best:
            cands += [p - best[0] for p in best[1][:256]]
        matches = []
        for c in dict.fromkeys(cands):
            if c + core <= o_start + o_size and mask_range(orig, c, core, md) == nm:
                matches.append(c)
        if matches:
            # several byte-identical copies: prefer the one continuing the current layout delta
            found = rva + delta if rva + delta in matches else matches[0]
            delta = found - rva
            res.append((name, objname, rva, found, core, 'MASKED_MATCH', len(matches)))
        else:
            res.append((name, objname, rva, None, core, 'UNMATCHED', 0))
    return res


def parse_map_all(path, image_base):
    """Every public and static symbol in the map: sorted [(rva, name, section_index)]."""
    out = set()
    for ln in open(path, encoding='latin-1'):
        m = re.match(r'\s*(000[1-9]):([0-9a-fA-F]{8})\s+(\S+)\s+([0-9a-fA-F]{8})\s', ln)
        if m and int(m.group(4), 16) >= image_base:
            out.add((int(m.group(4), 16) - image_base, m.group(3), int(m.group(1))))
    return sorted(out)


def _iat(img):
    d = {}
    for imp in getattr(img.pe, 'DIRECTORY_ENTRY_IMPORT', []):
        for i in imp.imports:
            d[i.address - img.base] = '%s!%s' % (imp.dll.decode().lower(), i.name.decode() if i.name else '#%d' % i.ordinal)
    return d


def _sites(img, rva, size, md):
    """(offset, target_rva, kind) of every address-bearing operand in [rva, rva+size)."""
    out = []
    data = img.get(rva, size)
    offs = [r - rva for r in img.relocations(rva, rva + size - 3)] if img.relocs else _pseudo_relocs(img, rva, data)
    covered = set()
    for k in offs:
        out.append((k, (struct.unpack_from('<I', data, k)[0] - img.base) & 0xFFFFFFFF, 'abs'))
        covered.update(range(k, k + 4))
    try:
        for insn in md.disasm(data, rva):
            b = insn.bytes
            o = insn.address - rva
            # linear sweep also walks jump tables embedded after the code: ignore "instructions"
            # overlapping relocated dwords (they are table data, not branches)
            if any(x in covered for x in range(o, o + insn.size)):
                continue
            if (b[0] in (0xE8, 0xE9) and insn.size == 5) or (b[0] == 0x0F and 0x80 <= b[1] <= 0x8F and insn.size == 6):
                tgt = (insn.address + insn.size + struct.unpack_from('<i', b, insn.size - 4)[0]) & 0xFFFFFFFF
                if not (rva <= tgt < rva + size):
                    out.append((o + insn.size - 4, tgt, 'rel32'))
    except Exception:
        pass
    return sorted(out)


STRICT_CLASSES = ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')


def display_pct(done, total, digits=2):
    scale = 10 ** digits
    percent = round(100 * scale * done / max(total, 1))
    if done < total:
        percent = min(percent, 100 * scale - 1)
    return percent / scale


def extent_sha256(img, rva, size):
    data = img.get(rva, size)
    if len(data) != size:
        raise ValueError(f'Incomplete PE extent at 0x{rva:x}, size {size}')
    return hashlib.sha256(data).hexdigest()


def identification(res):
    """How each located function is tied to its original counterpart:
    'unique' (only one original location matches), 'same_address' (raw-identical at the same RVA),
    'positional' (several identical copies; the chosen copy continues the layout delta of the
    nearest preceding uniquely identified function), else 'ambiguous'."""
    ident, last_delta = {}, None
    for name, obj, rn, ro, size, cls, nm in res:
        if ro is None:
            continue
        if cls == 'SAME_ADDR_EXACT':
            ident[rn] = 'same_address'; last_delta = 0
        elif nm == 1:
            ident[rn] = 'unique'; last_delta = ro - rn
        elif last_delta is not None and ro - rn == last_delta:
            ident[rn] = 'positional'
        else:
            ident[rn] = 'ambiguous'
    return ident


def _count(hay, needle):
    n, p = 0, hay.find(needle)
    while p != -1 and n < 2:
        n += 1; p = hay.find(needle, p + 1)
    return n


REASONS = collections.Counter()


def _fixed_coff_literals(orig, new, rn, ro, size, name, owner, syms, sites):
    """Prove false positives in the range scanner on a stripped, fixed-base image.

    The SP3 CRT uses 4 MiB as both a size and a pointer increment (SBHEAP.C).
    Require a complete matching COFF contribution and independently resolve every
    DIR32 through the MAP. Only non-relocated dwords in that exact contribution
    can be literals. No proof is inferred from numeric equality with ImageBase.
    """
    import os
    from pathlib import Path
    if (new.relocs or orig.relocs or new.base != orig.base or rn != ro or
            not (new.pe.FILE_HEADER.Characteristics & orig.pe.FILE_HEADER.Characteristics & 1)):
        return set()
    lib, _, obj = owner.lower().partition(':')
    if lib != 'libcmt' or not obj.endswith('.obj'):
        return set()
    archive = Path(os.environ.get('B2_TOOLS') or r'C:\tools') / 'msvc5_sp3/VC/LIB/LIBCMT.LIB'
    try:
        data = archive.read_bytes()
    except OSError:
        return set()
    if hashlib.sha256(data).hexdigest() != '200eb3e8aa6744fdd6dc1726911e16c58ee4d25b338f4677e8621f334aa280b3':
        return set()
    import coff
    members = [body for path, body in coff.read_archive(data)
               if path.replace('\\', '/').split('/')[-1].lower() == obj]
    if len(members) != 1:
        return set()
    unit = coff.CoffObj(members[0])
    defs = [s for s in unit.defined() if s['name'] == name and s['class'] == 2 and
            s['type'] == 32 and s['value'] == 0]
    if len(defs) != 1 or unit.machine != 0x14c:
        return set()
    index = defs[0]['section'] - 1
    section = unit.sections[index]
    if not section['flags'] & 0x20 or section['size'] != size or not section['nreloc']:
        return set()
    addresses = collections.defaultdict(set)
    for rva, symbol, _ in syms:
        addresses[symbol].add(rva)
    if addresses[name] != {rn}:
        return set()
    symbols = {s['index']: s['name'] for s in unit.symbols}
    code = bytearray(unit.section_data(index))
    covered = set()
    for off, sym, typ in unit.relocs(index):
        if typ != 6 or off + 4 > size or covered.intersection(range(off, off + 4)):
            return set()
        targets = addresses[symbols[sym]]
        if len(targets) != 1:
            return set()
        target = next(iter(targets)) + struct.unpack_from('<I', code, off)[0]
        if (off, target, 'abs') not in sites or new.base + target > 0xffffffff:
            return set()
        struct.pack_into('<I', code, off, new.base + target)
        covered.update(range(off, off + 4))
    if code != new.get(rn, size) or code != orig.get(ro, size):
        return set()
    return {off for off, _, kind in sites if kind == 'abs' and off + 4 <= size
            and covered.isdisjoint(range(off, off + 4))}


def verify_targets(orig, new, res, mapfile):
    """Strict classification (docs/GOALS.md section 6; masked equality is never a match).
    Every address operand of a located function must resolve to the *corresponding* target:
      - code: the original location of the same rebuilt symbol (+ same offset), where that symbol
        is itself identified (unique / same address / positional);
      - import slots: the same DLL!function in both import tables;
      - data with a map symbol: one consistent original base per symbol, injective across symbols;
      - unnamed data (literals): identical referenced content occurring once in the original.
    Classes: EXACT_MATCH (strict + raw-identical at the same RVA), FUNCTION_MATCH_STRICT,
    CONTENT_EQUIVALENT_AMBIGUOUS (targets equivalent, but some only up to duplicate content, or the
    function's own identity is ambiguous), CODEGEN_EQUIVALENT (bytes equal under masking, some
    target unproven/different), UNPROVEN (not located).
    Returns {rebuilt_rva: (class, n_sites, n_unverified, n_ambiguous)}."""
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    syms = parse_map_all(mapfile, new.base)
    srva = [s[0] for s in syms]
    located = {r[2]: r[3] for r in res if r[3] is not None}
    ident = identification(res)
    iat_n, iat_o = _iat(new), _iat(orig)
    odata = b''.join(s.get_data() for s in orig.pe.sections if not s.Characteristics & 0x20)
    data_pairs = collections.defaultdict(set)
    pending = {}
    for name, obj, rn, ro, size, cls, nmatch in res:
        if ro is None:
            continue
        sn = _sites(new, rn, size, md)
        so = {k: (to, kind) for k, to, kind in _sites(orig, ro, size, md)}
        literals = set()
        if (cls == 'SAME_ADDR_EXACT' and srva and
                any(kind == 'abs' and tn < srva[0] for _, tn, kind in sn)):
            literals = _fixed_coff_literals(orig, new, rn, ro, size, name, obj, syms, sn)
        unver, amb, refs = 0, int(ident[rn] == 'ambiguous'), []
        for k, tn, kind in sn:
            if k not in so or so[k][1] != kind:
                unver += 1; REASONS['operand-missing'] += 1; continue
            to = so[k][0]
            if tn in iat_n or to in iat_o:
                bad = iat_n.get(tn) != iat_o.get(to) or tn not in iat_n
                unver += bad; REASONS['iat-mismatch'] += bad
                continue
            i = bisect.bisect_right(srva, tn) - 1
            if i < 0:
                if k in literals and tn == to:
                    REASONS['coff-proven-literal'] += 1
                else:
                    unver += 1
                continue
            s_rva, s_name, s_sec = syms[i]
            off = tn - s_rva
            if s_rva in located:                 # a located function (or code inside it)
                if located[s_rva] + off == to:
                    x = ident.get(s_rva) == 'ambiguous'; amb += x; REASONS['amb:callee-identity'] += x
                elif s_rva != rn and to - off >= 0 and \
                        mask_range(orig, to - off, 16, md) == mask_range(new, s_rva, 16, md):
                    amb += 1; REASONS['amb:other-copy'] += 1
                else:
                    unver += 1; REASONS['code-target-differs'] += 1
            elif s_sec == 1:
                unver += 1; REASONS['code-target-unlocated'] += 1
            else:
                refs.append((s_rva, tn, to, off))
                data_pairs[s_rva].add(to - off)
        nk = {k for k, _, _ in sn}
        unver += sum(1 for k, (_, kind) in so.items() if kind == 'abs' and k not in nk)
        pending[rn] = (len(sn), unver, amb, refs, cls)
    base_owner = collections.Counter(next(iter(v)) for v in data_pairs.values() if len(v) == 1)
    good_data = {s for s, v in data_pairs.items() if len(v) == 1 and base_owner[next(iter(v))] == 1}
    # address-level correspondence for targets the map does not name (file-static data, literals):
    # the original operand names its target, so a rebuilt address is proven to correspond when the
    # rebuilt->original address mapping is a consistent bijection over every reference in the image
    fwd, rev = collections.defaultdict(set), collections.defaultdict(set)
    for _, _, _, refs, _ in pending.values():
        for s_rva, tn, to, off in refs:
            fwd[tn].add(to); rev[to].add(tn)

    def initialized(img, rva, n):
        for sec in img.pe.sections:
            if sec.VirtualAddress <= rva and rva + n <= sec.VirtualAddress + sec.SizeOfRawData:
                return True
        return False
    out = {}
    for rn, (n, unver, amb, refs, cls) in pending.items():
        for s_rva, tn, to, off in refs:
            if s_rva in good_data:
                continue
            j = bisect.bisect_right(srva, tn)
            lim = min(64, (srva[j] - tn) if j < len(srva) else 64)
            if initialized(new, tn, 1) and initialized(orig, to, 1):
                a, b = new.get(tn, lim), orig.get(to, lim)
                if a.find(b'\0') >= 0:
                    a = a[:a.find(b'\0') + 1]
                same = lim > 0 and bool(a) and a == b[:len(a)]
            else:
                same = not initialized(new, tn, 1) and not initialized(orig, to, 1)   # both .bss
            consistent = len(fwd[tn]) == 1 and len(rev[to]) == 1
            if not same:
                unver += 1; REASONS['data-differs'] += 1
            elif not consistent:
                amb += 1; REASONS['amb:data-mapping-inconsistent'] += 1
        if unver:
            st = 'CODEGEN_EQUIVALENT'
        elif amb:
            st = 'CONTENT_EQUIVALENT_AMBIGUOUS'
        else:
            st = 'EXACT_MATCH' if cls == 'SAME_ADDR_EXACT' else 'FUNCTION_MATCH_STRICT'
        out[rn] = (st, n, unver, amb)
    for r in res:
        if r[3] is None:
            out[r[2]] = ('UNPROVEN', 0, 0, 0)
    return out


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('orig'); ap.add_argument('new')
    ap.add_argument('--map'); ap.add_argument('--json'); ap.add_argument('--list-unmatched', type=int, default=0)
    a = ap.parse_args(argv)
    o, n = Image(a.orig), Image(a.new)
    rep = {'orig': a.orig, 'new': a.new}
    rep['whole_file_identical'] = o.data == n.data
    no, nn = normalized(o), normalized(n)
    rep['identical_except_timestamps'] = no == nn
    hs = o.hdr('SizeOfHeaders')
    rep['header_region_identical'] = no[:hs] == nn[:hs]
    ro_, rn_ = o.pe.parse_rich_header(), n.pe.parse_rich_header()
    rep['rich_identical'] = (ro_ or {}).get('values') == (rn_ or {}).get('values')
    rep['header_diffs'] = {f: [o.hdr(f), n.hdr(f)] for f in HDR_FIELDS if o.hdr(f) != n.hdr(f)}
    rep['timestamp'] = [o.hdr('TimeDateStamp'), n.hdr('TimeDateStamp')]
    rep['checksum'] = [o.hdr('CheckSum'), n.hdr('CheckSum')]
    secs = {}
    for name in sorted(set(o.sections) | set(n.sections)):
        so, sn = o.sections.get(name), n.sections.get(name)
        if not so or not sn:
            secs[name] = {'present': [bool(so), bool(sn)]}; continue
        bo, bn = o.sec_bytes(so), n.sec_bytes(sn)
        L = min(len(bo), len(bn))
        same = sum(1 for i in range(L) if bo[i] == bn[i]) if L < 4_000_000 else None
        secs[name] = {'vsize': [so.Misc_VirtualSize, sn.Misc_VirtualSize], 'raw': [len(bo), len(bn)],
                      'rva': [hex(so.VirtualAddress), hex(sn.VirtualAddress)],
                      'identical': bo == bn, 'same_offset_pct': display_pct(same, len(bo)) if same is not None else None}
    rep['sections'] = secs
    io, inn = o.imports(), n.imports()
    rep['imports'] = {'identical': io == inn,
                      'only_orig': sorted({(d, f) for d, fs in io for f in fs} - {(d, f) for d, fs in inn for f in fs}),
                      'only_new': sorted({(d, f) for d, fs in inn for f in fs} - {(d, f) for d, fs in io for f in fs}),
                      'dll_order': [[d for d, _ in io], [d for d, _ in inn]]}
    rep['exports'] = {'identical': o.exports() == n.exports(), 'orig': o.exports(), 'new': n.exports()} if o.exports() != n.exports() else {'identical': True}
    ro, rn = o.resources(), n.resources()
    rep['resources'] = {'count': [len(ro), len(rn)], 'only_orig': sorted(set(ro) - set(rn)), 'only_new': sorted(set(rn) - set(ro)),
                        'data_differs': sorted(k for k in set(ro) & set(rn) if ro[k] != rn[k])}
    rep['relocs'] = {'count': [len(o.relocs), len(n.relocs)], 'identical_set': o.relocs == n.relocs}
    if a.map:
        map_symbols = parse_map(a.map, n.base)
        fr = compare_functions(o, n, a.map, map_symbols)
        tot = sum(f[4] for f in fr)
        by = collections.Counter(); byb = collections.Counter()
        for f in fr:
            by[f[5]] += 1; byb[f[5]] += f[4]
        rep['functions'] = {'count': len(fr), 'bytes': tot, 'by_class': dict(by), 'bytes_by_class': dict(byb),
                            'matched_byte_pct': display_pct(byb['SAME_ADDR_EXACT'] + byb['MASKED_MATCH'], tot)}
        strict = verify_targets(o, n, fr, a.map)
        sb = collections.Counter()
        sc = collections.Counter()
        for f in fr:
            sb[strict[f[2]][0]] += f[4]
            sc[strict[f[2]][0]] += 1
        rep['functions']['strict_bytes'] = dict(sb)
        strict_count = sum(sc[c] for c in STRICT_CLASSES)
        rep['functions']['strict_count'] = strict_count
        rep['functions']['reasons'] = dict(REASONS)
        rep['functions']['status'] = {'%s|%s' % (f[0], f[1]): strict[f[2]][0] for f in fr}
        aliases = collections.defaultdict(list)
        for rva, symbol, owner in map_symbols:
            aliases[rva].append((symbol, owner))
        rep['functions']['rows'] = [
            {'symbol': symbol, 'owner': owner, 'linked_rva': rn, 'native_rva': ro,
             'size': size, 'class': strict[rn][0], 'aliases': aliases[rn],
             'linked_sha256': extent_sha256(n, rn, size),
             'native_sha256': extent_sha256(o, ro, size) if strict[rn][0] in STRICT_CLASSES else None}
            for symbol, owner, rn, ro, size, _, _ in fr
        ]
        pct = display_pct(sum(sb[c] for c in STRICT_CLASSES), tot)
        rep['functions']['strict_match_pct'] = min(pct, 99.99) if strict_count < len(fr) else pct
        rep['functions']['effective_only'] = [(f[0], f[1], f[4], strict[f[2]][2], strict[f[2]][3]) for f in fr
                                              if strict[f[2]][0] in ('CODEGEN_EQUIVALENT', 'CONTENT_EQUIVALENT_AMBIGUOUS')]
        # per object: [strict-matched bytes, total bytes, effective(masked)-matched bytes]
        per_obj = collections.defaultdict(lambda: [0, 0, 0])
        for f in fr:
            per_obj[f[1]][1] += f[4]
            if f[5] != 'UNMATCHED':
                per_obj[f[1]][2] += f[4]
            if strict[f[2]][0] in STRICT_CLASSES:
                per_obj[f[1]][0] += f[4]
        rep['functions']['per_object'] = {k: v for k, v in sorted(per_obj.items())}
        rep['functions']['unmatched'] = [(f[0], f[1], f[4]) for f in sorted(fr, key=lambda f: -f[4]) if f[5] == 'UNMATCHED']
    if a.json:
        json.dump(rep, open(a.json, 'w'), indent=1)
    # human summary
    print('orig %s\nnew  %s\nwhole-file identical: %s | identical except timestamps/checksum: %s | header region: %s | rich: %s' % (
        a.orig, a.new, rep['whole_file_identical'], rep['identical_except_timestamps'],
        rep['header_region_identical'], rep['rich_identical']))
    print('header diffs:', rep['header_diffs'] or 'none', '| timestamp differs:', rep['timestamp'][0] != rep['timestamp'][1])
    for k, v in secs.items():
        print('  %-8s %s' % (k, v))
    print('imports identical:', rep['imports']['identical'], '| only_orig', rep['imports']['only_orig'][:10], '| only_new', rep['imports']['only_new'][:10])
    print('exports identical:', rep['exports']['identical'])
    print('resources:', {k: (v if isinstance(v, list) and len(v) < 8 else (len(v) if isinstance(v, list) else v)) for k, v in rep['resources'].items()})
    print('relocs:', rep['relocs'])
    if a.map:
        f = rep['functions']
        print('functions: %d, %d bytes, located %s (%.2f%%) | strict %s -> FUNCTION_MATCH %.2f%%' % (f['count'], f['bytes'], f['bytes_by_class'], f['matched_byte_pct'], f['strict_bytes'], f['strict_match_pct']))
        for u in f['unmatched'][:a.list_unmatched]:
            print('   UNMATCHED %6d %s (%s)' % (u[2], u[0], u[1]))


if __name__ == '__main__':
    main(sys.argv[1:])
