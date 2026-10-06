"""Strict verification of reconstructed engine objects against a shipping image (no rebuilt image).

Usage:
  python scripts/engverify.py IMAGE MANIFEST_MODULE_KEY OBJ [OBJ ...] [--json OUT]
  (normally called by scripts/build_engine.py)

For each function (COMDAT) in the objects:
  1. locate it in the image: relocation-wildcarded byte pattern; must hit the expected RVA from
     recon/engine/manifest.json when one is given, otherwise must be unique;
  2. verify every relocation:
       __imp_* symbols      -> the image IAT slot names the same DLL function
       ??_C@ / $SG literals -> referenced image contents equal the object's literal bytes
       other symbols        -> bound to the image address the operand resolves to; across ALL
                               verified objects a symbol must bind to one address and an address to
                               one symbol (bijection); atlas library names (e.g. _malloc) must agree
  3. classify: EXACT_MATCH (raw bytes identical apart from relocation fields, all relocations
     verified), FUNCTION_MATCH_STRICT (same, function located by wildcard pattern), CODEGEN_EQUIVALENT
     (bytes match under masking, some relocation unverified / inconsistent), CONTENT_EQUIVALENT_AMBIGUOUS
     (pattern hits several places and no expected RVA), UNPROVEN (not found).
Bindings of reconstructed symbols to image addresses are reported (they name image functions and
globals -- the *names* keep the provenance of the reconstruction that introduced them).
"""
import argparse, collections, json, os, struct, sys

sys.path.insert(0, os.path.dirname(__file__))
import coff, pefile
from objmatch import patterns, find_all

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))


def load_atlas_names(module):
    p = os.path.join(ROOT, 'analysis', 'engine_functions.json')
    out = {}
    if os.path.exists(p):
        for f in json.load(open(p))['functions']:
            if f['module'] == module and f['state'] in ('THIRD_PARTY_EXTERNAL', 'FIRST_PARTY_LIBRARY'):
                lib = [n['name'] for n in f['names'] if n.get('source') in ('library_symbol', 'first_party_library')]
                if lib:
                    out[int(f['rva'], 16)] = lib[0]
    return out


def verify(image_path, module, objs, expected):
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
    for objpath in objs:
        o = coff.CoffObj(open(objpath, 'rb').read())
        sym_by_index = {s['index']: s for s in o.symbols}
        for i, sname, funcs, data, mask in patterns(o):
            fname = funcs[0][0] if funcs else '%s#%d' % (sname, i + 1)
            hits = find_all(text, data, mask, limit=16)
            hit_rvas = [trva + h for h in hits]
            exp = expected.get(fname)
            if exp is not None:
                where = exp if exp in hit_rvas else None
                ambiguous = False
            else:
                where = hit_rvas[0] if len(hit_rvas) == 1 else None
                ambiguous = len(hit_rvas) > 1
            if where is None:
                results.append({'obj': os.path.basename(objpath), 'func': fname, 'size': len(data),
                                'status': 'CONTENT_EQUIVALENT_AMBIGUOUS' if ambiguous else 'UNPROVEN',
                                'hits': [hex(h) for h in hit_rvas][:8], 'expected': hex(exp) if exp else None})
                continue
            raw_equal = all(text[where - trva + k] == data[k] for k in range(len(data)) if mask[k])
            checks = []
            for va, symidx, typ in o.relocs(i):
                sym = sym_by_index.get(symidx, {'name': '?', 'section': 0, 'value': 0})
                name = sym['name']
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
                if name.startswith('__imp_'):
                    want = name[len('__imp_'):].lstrip('_').split('@')[0]
                    ok = iat.get(tgt) == want
                    checks.append((name, tgt, 'import ok' if ok else 'import mismatch: %s' % iat.get(tgt)))
                elif name.startswith('??_C@') or name.startswith('$SG'):
                    sec = sym['section'] - 1
                    lit = o.section_data(sec)[sym['value']:] if sec >= 0 else b''
                    lit = lit[:lit.find(b'\0') + 1] if b'\0' in lit else lit
                    ok = bool(lit) and img(tgt, len(lit)) == lit
                    checks.append((name, tgt, 'literal ok' if ok else 'literal differs'))
                else:
                    if tgt in libnames:
                        ok = libnames[tgt].lstrip('_') == name.lstrip('_').split('@')[0]
                        checks.append((name, tgt, 'library ok' if ok else 'library mismatch: %s' % libnames[tgt]))
                    else:
                        bindings[name].add(tgt)
                        checks.append((name, tgt, 'bind'))
            pending.append({'obj': os.path.basename(objpath), 'func': fname, 'size': len(data),
                            'rva': hex(where), 'raw_equal': raw_equal, 'checks': checks,
                            'unique_hit': len(hit_rvas) == 1})
    owner = collections.defaultdict(set)
    for s, addrs in bindings.items():
        for a in addrs:
            owner[a].add(s)
    for p in pending:
        bad = []
        for name, tgt, what in p['checks']:
            if what == 'bind':
                if len(bindings[name]) != 1 or len(owner[tgt]) != 1:
                    bad.append('%s: binding not bijective' % name)
            elif not what.endswith('ok'):
                bad.append('%s: %s' % (name, what))
        if bad:
            st = 'CODEGEN_EQUIVALENT'
        else:
            st = 'EXACT_MATCH' if p['raw_equal'] else 'FUNCTION_MATCH_STRICT'
        p['status'] = st
        p['problems'] = bad
        p['checks'] = [(n, hex(t) if t is not None else None, w) for n, t, w in p['checks']]
        results.append(p)
    bind_table = {s: hex(next(iter(a))) for s, a in bindings.items() if len(a) == 1 and len(owner[next(iter(a))]) == 1}
    conflicts = {s: [hex(x) for x in a] for s, a in bindings.items() if len(a) != 1 or any(len(owner[x]) != 1 for x in a)}
    return results, bind_table, conflicts


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('image'); ap.add_argument('module'); ap.add_argument('objs', nargs='+')
    ap.add_argument('--json')
    a = ap.parse_args(argv)
    man = json.load(open(os.path.join(ROOT, 'recon', 'engine', 'manifest.json')))
    expected = {}
    for tu in man['translation_units']:
        for fn, rv in tu.get('functions', {}).get(a.module, {}).items():
            expected[fn] = int(rv, 16)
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
