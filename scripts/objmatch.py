"""Locate COFF object code (.obj or .lib members) inside a PE image's code section.

Usage:
  python scripts/objmatch.py IMAGE INPUT [INPUT...] [--json OUT] [--min 12] [--label NAME] [--quiet]
     INPUT: .obj, .lib, or a directory of .obj files

Each code section of each object (and, if the whole section is not found, each function inside it)
is turned into a byte pattern in which every relocation target dword is a wildcard (DIR32 / DIR32NB /
REL32 fixups are resolved by the linker, so they legitimately differ). The pattern is searched in the
image .text. Results:
  EXACT_SECTION   whole object code section found (all non-fixup bytes identical)
  EXACT_FUNCTION  individual function found
  NOT_FOUND       no occurrence
Fixup *targets* are not yet cross-checked (a match proves instruction bytes, not that each call goes
to the corresponding function) -- tracked as a known limitation in docs/STATUS.md.
"""
import argparse, collections, json, os, sys

sys.path.insert(0, os.path.dirname(__file__))
import coff, pefile

FIXUP_LEN = {0x06: 4, 0x07: 4, 0x14: 4, 0x0A: 2, 0x0B: 4}   # DIR32, DIR32NB, REL32, SECTION, SECREL


def load_inputs(paths):
    for p in paths:
        if os.path.isdir(p):
            for n in sorted(os.listdir(p)):
                if n.lower().endswith('.obj'):
                    yield os.path.basename(p), n, open(os.path.join(p, n), 'rb').read()
        elif p.lower().endswith('.lib'):
            for name, body in coff.read_archive(open(p, 'rb').read()):
                yield os.path.basename(p), name, body
        else:
            yield '', os.path.basename(p), open(p, 'rb').read()


def patterns(o):
    """Yield (secidx, sec_name, [(func_name, start, end)], bytes, mask) per code section."""
    for i, s in enumerate(o.sections):
        if not s['flags'] & 0x20 or not s['size']:
            continue
        data = o.section_data(i)
        mask = bytearray(b'\x01' * len(data))
        for va, sym, typ in o.relocs(i):
            for k in range(FIXUP_LEN.get(typ, 4)):
                if va + k < len(mask):
                    mask[va + k] = 0
        fn = sorted((sy['value'], sy['name']) for sy in o.symbols
                    if sy['section'] == i + 1 and sy['class'] in (2, 3) and sy['type'] == 0x20)
        funcs = []
        for k, (v, n) in enumerate(fn):
            e = fn[k + 1][0] if k + 1 < len(fn) else len(data)
            if e > v:
                funcs.append((n, v, e))
        yield i, s['name'], funcs, data, bytes(mask)


def find_all(text, data, mask, limit=8):
    """All offsets in text where data matches under mask."""
    n = len(data)
    best, bs, run, rs = 0, 0, 0, 0
    for k in range(n):
        if mask[k]:
            if run == 0:
                rs = k
            run += 1
            if run > best:
                best, bs = run, rs
        else:
            run = 0
    if best < 4:
        return []
    anchor = data[bs:bs + best]
    out, pos = [], text.find(anchor)
    while pos != -1 and len(out) < limit:
        start = pos - bs
        if start >= 0 and start + n <= len(text):
            seg = text[start:start + n]
            if all(seg[k] == data[k] for k in range(n) if mask[k]):
                out.append(start)
        pos = text.find(anchor, pos + 1)
    return out


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('image'); ap.add_argument('inputs', nargs='+')
    ap.add_argument('--json'); ap.add_argument('--min', type=int, default=12)
    ap.add_argument('--quiet', action='store_true')
    a = ap.parse_args(argv)
    pe = pefile.PE(a.image, fast_load=True)
    ts = next(s for s in pe.sections if s.Characteristics & 0x20)
    text = ts.get_data()[:ts.Misc_VirtualSize]
    trva = ts.VirtualAddress
    covered = bytearray(len(text))        # 0 = unknown, 1 = matched
    results = []
    stats = collections.Counter()
    for lib, member, body in load_inputs(a.inputs):
        o = coff.CoffObj(body)
        if o.is_import:
            continue
        for i, sname, funcs, data, mask in patterns(o):
            label = '%s:%s' % (lib, member) if lib else member
            hits = find_all(text, data, mask) if len(data) >= a.min else []
            if hits:
                for h in hits[:1]:
                    covered[h:h + len(data)] = b'\x01' * len(data)
                results.append({'obj': label, 'section': i + 1, 'size': len(data), 'class': 'EXACT_SECTION',
                                'rva': [hex(trva + h) for h in hits], 'funcs': [f[0] for f in funcs]})
                stats['EXACT_SECTION'] += 1; stats['bytes_section'] += len(data)
                continue
            if not funcs:
                results.append({'obj': label, 'section': i + 1, 'size': len(data), 'class': 'NOT_FOUND'})
                stats['NOT_FOUND'] += 1; stats['bytes_not_found'] += len(data)
                continue
            for fname, s0, e0 in funcs:
                n = e0 - s0
                hits = find_all(text, data[s0:e0], mask[s0:e0]) if n >= a.min else []
                if hits:
                    covered[hits[0]:hits[0] + n] = b'\x01' * n
                    results.append({'obj': label, 'func': fname, 'size': n, 'class': 'EXACT_FUNCTION',
                                    'rva': [hex(trva + h) for h in hits]})
                    stats['EXACT_FUNCTION'] += 1; stats['bytes_function'] += n
                else:
                    results.append({'obj': label, 'func': fname, 'size': n, 'class': 'NOT_FOUND'})
                    stats['NOT_FOUND'] += 1; stats['bytes_not_found'] += n
    cov = sum(covered)
    summary = {'image': a.image, 'text_bytes': len(text), 'covered_bytes': cov,
               'covered_pct': round(100.0 * cov / len(text), 2), 'stats': dict(stats)}
    print(json.dumps(summary))
    if not a.quiet:
        for r in results:
            if r['class'] == 'NOT_FOUND' and r['size'] >= 64:
                print('  NOT_FOUND %6d %s %s' % (r['size'], r['obj'], r['func'] if 'func' in r else 'sec%d' % r['section']))
    if a.json:
        # coverage as merged rva ranges
        ranges, k = [], 0
        while k < len(covered):
            if covered[k]:
                j = k
                while j < len(covered) and covered[j]:
                    j += 1
                ranges.append([trva + k, trva + j]); k = j
            else:
                k += 1
        json.dump({'summary': summary, 'ranges': ranges, 'results': results}, open(a.json, 'w'), indent=0)


if __name__ == '__main__':
    main(sys.argv[1:])
