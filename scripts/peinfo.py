"""PE fingerprinting: structural metadata for matching work.

Usage:
  python scripts/peinfo.py FILE [FILE...]        # print JSON summary

As a module: peinfo.describe(data: bytes) -> dict (or None if not PE/NE).
"""
import datetime, hashlib, json, struct, sys
import pefile

RICH_PRODIDS = {
    # comp.id product ids of the VC5/VC6 era (well documented in Rich-header research)
    0: 'Unmarked', 1: 'Import0', 2: 'Linker510', 3: 'Cvtomf510', 4: 'Linker600',
    5: 'Cvtomf600', 6: 'Cvtres500', 7: 'Utc11_Basic', 8: 'Utc11_C', 9: 'Utc12_Basic',
    10: 'Utc12_C', 11: 'Utc12_CPP', 12: 'AliasObj60', 13: 'VisualBasic60',
    14: 'Masm613', 15: 'Masm710', 16: 'Linker511', 17: 'Cvtomf511', 18: 'Masm614',
    19: 'Linker512', 20: 'Cvtomf512',
}

SCN_FLAGS = [(0x20, 'code'), (0x40, 'idata'), (0x80, 'udata'), (0x02000000, 'discard'),
             (0x10000000, 'shared'), (0x20000000, 'x'), (0x40000000, 'r'), (0x80000000, 'w')]


def sha256(b):
    return hashlib.sha256(b).hexdigest()


def utc(ts):
    try:
        return datetime.datetime.fromtimestamp(ts, datetime.timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ')
    except (OverflowError, OSError, ValueError):
        return None


def _ne(data):
    off = struct.unpack_from('<I', data, 0x3C)[0]
    if off + 2 > len(data) or data[off:off + 2] != b'NE':
        return None
    linker = '%d.%d' % (data[off + 2], data[off + 3])
    return {'format': 'NE', 'ne_linker': linker, 'target_os': data[off + 0x36]}


def describe(data):
    if data[:2] != b'MZ' or len(data) < 0x40:
        return None
    try:
        pe = pefile.PE(data=data, fast_load=True)
    except pefile.PEFormatError:
        return _ne(data)
    fh, oh = pe.FILE_HEADER, pe.OPTIONAL_HEADER
    pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY[d] for d in (
        'IMAGE_DIRECTORY_ENTRY_IMPORT', 'IMAGE_DIRECTORY_ENTRY_EXPORT', 'IMAGE_DIRECTORY_ENTRY_DEBUG',
        'IMAGE_DIRECTORY_ENTRY_RESOURCE', 'IMAGE_DIRECTORY_ENTRY_BASERELOC')])
    r = {
        'format': 'PE',
        'machine': hex(fh.Machine),
        'characteristics': hex(fh.Characteristics),
        'is_dll': bool(fh.Characteristics & 0x2000),
        'timestamp': fh.TimeDateStamp,
        'timestamp_utc': utc(fh.TimeDateStamp),
        'linker': '%d.%02d' % (oh.MajorLinkerVersion, oh.MinorLinkerVersion),
        'os_version': '%d.%d' % (oh.MajorOperatingSystemVersion, oh.MinorOperatingSystemVersion),
        'subsystem': oh.Subsystem,
        'subsystem_version': '%d.%d' % (oh.MajorSubsystemVersion, oh.MinorSubsystemVersion),
        'image_base': hex(oh.ImageBase),
        'entry_rva': hex(oh.AddressOfEntryPoint),
        'section_alignment': hex(oh.SectionAlignment),
        'file_alignment': hex(oh.FileAlignment),
        'size_of_image': hex(oh.SizeOfImage),
        'size_of_code': oh.SizeOfCode,
        'checksum': hex(oh.CheckSum),
        'stack': [hex(oh.SizeOfStackReserve), hex(oh.SizeOfStackCommit)],
        'heap': [hex(oh.SizeOfHeapReserve), hex(oh.SizeOfHeapCommit)],
        'dll_characteristics': hex(oh.DllCharacteristics),
        'overlay_size': max(0, len(data) - (pe.get_overlay_data_start_offset() or len(data))),
    }
    r['sections'] = [{
        'name': s.Name.rstrip(b'\0').decode('latin-1'),
        'vaddr': hex(s.VirtualAddress), 'vsize': s.Misc_VirtualSize,
        'raw_off': hex(s.PointerToRawData), 'raw_size': s.SizeOfRawData,
        'flags': ','.join(n for b, n in SCN_FLAGS if s.Characteristics & b),
        'sha256': sha256(s.get_data()),
    } for s in pe.sections]
    rich = pe.parse_rich_header()
    if rich:
        v = rich['values']
        r['rich'] = [{'prodid': v[i] >> 16, 'tool': RICH_PRODIDS.get(v[i] >> 16, '?'),
                      'build': v[i] & 0xFFFF, 'count': v[i + 1]} for i in range(0, len(v), 2)]
        r['rich_key'] = hex(rich['key'] if isinstance(rich['key'], int) else struct.unpack('<I', rich['key'])[0])
    imps = {}
    for d in getattr(pe, 'DIRECTORY_ENTRY_IMPORT', []):
        imps.setdefault(d.dll.decode('latin-1'), []).extend(
            i.name.decode('latin-1') if i.name else '#%d' % i.ordinal for i in d.imports)
    r['imports'] = imps
    exp = getattr(pe, 'DIRECTORY_ENTRY_EXPORT', None)
    if exp:
        r['export_name'] = exp.name.decode('latin-1') if exp.name else None
        r['export_timestamp_utc'] = utc(exp.struct.TimeDateStamp)
        r['exports'] = [{'ord': e.ordinal, 'name': e.name.decode('latin-1') if e.name else None,
                         'rva': hex(e.address)} for e in exp.symbols]
    dbg = []
    for d in getattr(pe, 'DIRECTORY_ENTRY_DEBUG', []):
        e = {'type': d.struct.Type, 'timestamp_utc': utc(d.struct.TimeDateStamp), 'size': d.struct.SizeOfData}
        raw = data[d.struct.PointerToRawData:d.struct.PointerToRawData + d.struct.SizeOfData]
        if raw[:4] in (b'NB10', b'NB09', b'NB11', b'RSDS'):
            e['cv'] = raw[:4].decode()
            if raw[:4] == b'NB10':
                e['pdb'] = raw[16:].split(b'\0')[0].decode('latin-1')
        if d.struct.Type == 4:   # MISC: image name
            e['misc'] = raw[12:].split(b'\0')[0].decode('latin-1')
        dbg.append(e)
    r['debug'] = dbg
    relocs = getattr(pe, 'DIRECTORY_ENTRY_BASERELOC', None)
    r['reloc_count'] = sum(len(b.entries) for b in relocs) if relocs else 0
    res = []
    if hasattr(pe, 'DIRECTORY_ENTRY_RESOURCE'):
        for t in pe.DIRECTORY_ENTRY_RESOURCE.entries:
            tname = str(t.name) if t.name else pefile.RESOURCE_TYPE.get(t.id, str(t.id))
            n = sum(len(e.directory.entries) if hasattr(e, 'directory') else 1 for e in t.directory.entries)
            res.append('%s:%d' % (tname, n))
        r['resources'] = res
        try:
            pe.parse_version_information(pe.DIRECTORY_ENTRY_RESOURCE) if hasattr(pe, 'parse_version_information') else None
        except Exception:
            pass
    vi = {}
    try:
        pe.full_load()
        for fi in getattr(pe, 'FileInfo', []) or []:
            for x in fi:
                for st in getattr(x, 'StringTable', []):
                    for k, val in st.entries.items():
                        vi[k.decode('latin-1')] = val.decode('latin-1')
        if hasattr(pe, 'VS_FIXEDFILEINFO'):
            f = pe.VS_FIXEDFILEINFO[0]
            vi['_FileVersion'] = '%d.%d.%d.%d' % (f.FileVersionMS >> 16, f.FileVersionMS & 0xFFFF,
                                                  f.FileVersionLS >> 16, f.FileVersionLS & 0xFFFF)
    except Exception:
        pass
    if vi:
        r['version_info'] = vi
    return r


if __name__ == '__main__':
    for fn in sys.argv[1:]:
        print(json.dumps({fn: describe(open(fn, 'rb').read())}, indent=1))
