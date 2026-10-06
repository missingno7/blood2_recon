"""Seed pass (RezMgr strand): compile the RezMgr/Lith candidate translation units and strictly verify them
against Blood II 2.1 (Server.dll, Client.exe) and optionally the VC5-built tools (lithrez.exe, DEdit.exe).

Usage:
  python scripts/seed_rezmgr_verify.py [--dir build/seedpass/rezmgr/candidate] [--tu rezfile ...]
         [--cflags "..."] [--image Server.dll|Client.exe|lithrez|DEdit ...] [--discover] [--json OUT] [--quiet]

- Compiles the *.cpp of --dir (or the --tu subset) with the RezMgr library flags (FLAGS: the library is a
  separately built static lib -- Server.dll (/O1) and Client.exe (/O2) contain byte-identical RezMgr code,
  which reproduces only with /GX /O2).
- Verifies with scripts/engverify.verify (the strictness of scripts/build_engine.py): wildcard pattern at the
  expected RVA (build/seedpass/rezmgr/expected.json, per image; 'not_linked' lists functions absent from an
  image) or unique, every relocation checked (imports, literals, library code names, injective+functional
  symbol binding; identical bodies folded by the linker accepted only when every folded symbol is itself
  located there).
- Additions on top of engverify (reported separately, never silently):
  * EH funclet sections (.text$x, compiler generated, named '<sec>#<n>' by engverify) get expected RVAs from
    the layout: funclets of one object are contiguous and 16-byte aligned in object order (FUNCLETS window);
    a funclet section whose bytes are absent from the window belongs to a not-linked function.
  * '' literals: VC5 emits the empty string as an uninitialised (.bss) COMDAT, which engverify reads as
    empty; such operands are re-checked as 'image bytes are zero' (status upgraded, noted in 'notes').
  * vtables (??_7...@6B@): located in the image by their already-verified slots; every slot must then point
    at the expected address of its function. This proves the identity of folded virtual functions.
- --discover: (re)writes expected.json entries for functions whose masked pattern hits exactly one place inside
  the image's RezMgr/Lith window (WINDOWS); prints the rest.
Read/verify only; nothing under recon/ is touched.
"""
import argparse, collections, glob, json, os, struct, subprocess, sys

sys.path.insert(0, os.path.dirname(__file__))
from build import toolchain_env, tool
import engverify, coff, pefile
from objmatch import patterns, find_all

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
BASE = os.path.join(ROOT, 'build', 'seedpass', 'rezmgr')
FLAGS = '/nologo /MT /W3 /GX /O2 /D WIN32 /D NDEBUG /D _WINDOWS /D _MBCS'
IMAGES = {
    'Server.dll': os.path.join(ROOT, 'assets', 'b2.1', 'Server.dll'),
    'Client.exe': os.path.join(ROOT, 'assets', 'b2.1', 'Client.exe'),
    'lithrez': os.path.join(ROOT, 'assets', 'b2-tools', 'Bin', 'lithrez.exe'),
    'DEdit': os.path.join(ROOT, 'assets', 'b2-tools', 'Bin', 'DEdit.exe'),
}
# RezMgr + Lith library window per image (rva range), from string xrefs / layout (docs/seed_pass/rezmgr.md)
WINDOWS = {'Server.dll': (0x3d3b0, 0x406d0), 'Client.exe': (0x68fa0, 0x6c2c0)}
FUNCLETS = {'Server.dll': (0x41800, 0x41c00), 'Client.exe': (0x7df00, 0x7e300)}
LINK_ORDER = ['rezmgr', 'rezhash', 'basehash', 'dprintf', 'rezfile', 'baselist', 'virtlist']


def compile_all(srcs, cflags, incs, outdir):
    env = toolchain_env('msvc5_sp3', None)
    os.makedirs(outdir, exist_ok=True)
    objs = []
    for s in srcs:
        obj = os.path.join(outdir, os.path.splitext(os.path.basename(s))[0] + '.obj')
        cmd = [tool(env, 'cl')] + cflags.split() + sum([['/I', i] for i in incs], []) + ['/c', '/Fo' + obj, s]
        r = subprocess.run(cmd, env=env, capture_output=True, text=True, errors='replace')
        if r.returncode:
            print('COMPILE FAILED', s); print(r.stdout[-3000:]); sys.exit(1)
        objs.append(obj)
    return objs


def text_of(image):
    pe = pefile.PE(image, fast_load=True)
    ts = next(s for s in pe.sections if s.Characteristics & 0x20)
    return pe, ts, ts.get_data()[:ts.Misc_VirtualSize]


def discover(image, objs, win):
    pe, ts, text = text_of(image)
    out, rest = {}, []
    for objpath in objs:
        o = coff.CoffObj(open(objpath, 'rb').read())
        for i, sname, funcs, data, mask in patterns(o):
            if not funcs:
                continue
            fname = funcs[0][0]
            hits = [ts.VirtualAddress + h for h in find_all(text, data, mask, limit=64)]
            inw = [h for h in hits if win is None or win[0] <= h < win[1]]
            if len(inw) == 1:
                out[fname] = hex(inw[0])
            else:
                rest.append((fname, len(data), [hex(h) for h in inw][:6], len(hits)))
    return out, rest


def funclet_layout(image, objs, win):
    """Expected RVAs of .text$x sections by layout; returns (expected, absent)."""
    pe, ts, text = text_of(image)
    tv = ts.VirtualAddress
    exp, absent = {}, set()

    def key(p):
        n = os.path.splitext(os.path.basename(p))[0].lower()
        return LINK_ORDER.index(n) if n in LINK_ORDER else 99
    order = sorted(objs, key=key)
    cursor = win[0]

    def match_at(rva, data, mask):
        o0 = rva - tv
        return 0 <= o0 and o0 + len(data) <= len(text) and all(text[o0 + k] == data[k] for k in range(len(data)) if mask[k])
    for objpath in order:
        o = coff.CoffObj(open(objpath, 'rb').read())
        first = True
        for i, sname, funcs, data, mask in patterns(o):
            if funcs:
                continue
            name = '%s#%d' % (sname, i + 1)
            here = (cursor + 15) & ~15
            if match_at(here, data, mask):
                exp[name] = here; cursor = here + len(data); first = False; continue
            hits = [tv + h for h in find_all(text, data, mask, limit=64)]
            hits = [h for h in hits if win[0] <= h < win[1] and h % 16 == 0 and h >= cursor]
            if not hits:
                absent.add(name)
            elif first:
                exp[name] = hits[0]; cursor = hits[0] + len(data); first = False
            else:
                absent.add(name)       # reported as UNPROVEN/NOT_LINKED by engverify; inspect manually
    return exp, absent


def bss_literals(objs):
    out = {}
    for objpath in objs:
        o = coff.CoffObj(open(objpath, 'rb').read())
        for s in o.symbols:
            if s['name'].startswith('??_C@') and s['section'] > 0:
                sec = o.sections[s['section'] - 1]
                if sec['flags'] & 0x80:            # IMAGE_SCN_CNT_UNINITIALIZED_DATA
                    out[s['name']] = sec['size']
    return out


def recheck_bss(image, res, bss):
    pe = pefile.PE(image, fast_load=True)
    for r in res:
        if r['status'] != 'CODEGEN_EQUIVALENT':
            continue
        notes, okn = [], set()
        for name, tgt, what in r['checks']:
            if what == 'literal differs' and name in bss and tgt is not None:
                t = int(tgt, 16)
                if pe.get_data(t, bss[name]) == b'\0' * bss[name]:
                    notes.append('%s: uninitialised literal, image bytes zero at %s' % (name, tgt)); okn.add(name)
        other = [p for p in r['problems'] if not (p.endswith('literal differs') and p.split(':')[0] in okn)]
        if notes and not other:
            r['status'] = 'EXACT_MATCH' if r['raw_equal'] else 'FUNCTION_MATCH_STRICT'
            r['problems'] = []
            r['notes'] = sorted(set(notes))


def check_vtables(image, objs, located, module):
    """located: func symbol -> verified image rva. Returns list of (vtable, rva|None, [(slot, sym, addr, ok)]).
    The vector deleting destructor ??_E<cls> of a class never allocated as an array is the scalar one (??_G)
    in VC5; CRT entries (__purecall) are looked up in the inventory's library names or recognised by bytes."""
    located = dict(located)
    for k, v in list(located.items()):
        if k.startswith('??_G'):
            located.setdefault('??_E' + k[4:], v)
    for rva, names in engverify.load_atlas_names(module).items():
        for nm in names:
            located.setdefault(nm if nm.startswith('_') else '_' + nm, rva)
    pe = pefile.PE(image, fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    rd = [s for s in pe.sections if not s.Characteristics & 0x20 and s.Characteristics & 0x40]
    out = []
    for objpath in objs:
        o = coff.CoffObj(open(objpath, 'rb').read())
        sym_by_index = {s['index']: s for s in o.symbols}
        for s in o.symbols:
            if not (s['name'].startswith('??_7') and s['section'] > 0):
                continue
            si = s['section'] - 1
            slots = {}
            for va, symidx, typ in o.relocs(si):
                if typ == 0x06:
                    slots[(va - s['value']) // 4] = sym_by_index[symidx]['name']
            n = max(slots) + 1 if slots else 0
            known = {k: located[v] for k, v in slots.items() if v in located}
            if not known:
                out.append((s['name'], None, [])); continue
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
                out.append((s['name'], [hex(c[0]) for c in cands], [])); continue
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
            out.append((s['name'], hex(start), rows))
    return out


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--dir', default=os.path.join(BASE, 'candidate'))
    ap.add_argument('--tu', action='append'); ap.add_argument('--cflags', default=FLAGS)
    ap.add_argument('--image', action='append'); ap.add_argument('--discover', action='store_true')
    ap.add_argument('--json'); ap.add_argument('--quiet', action='store_true')
    ap.add_argument('--inc', action='append', default=[], help='extra include directories (after --dir)')
    a = ap.parse_args(argv)
    d = os.path.abspath(a.dir)
    srcs = sorted(glob.glob(os.path.join(d, '*.cpp')))
    if a.tu:
        srcs = [s for s in srcs if os.path.splitext(os.path.basename(s))[0].lower() in [t.lower() for t in a.tu]]
    tag = os.path.basename(d)
    objs = compile_all(srcs, a.cflags, [d] + [os.path.abspath(i) for i in a.inc], os.path.join(BASE, 'obj', tag))
    exp_path = os.path.join(BASE, 'expected.json')
    expected_all = json.load(open(exp_path)) if os.path.exists(exp_path) else {}
    bss = bss_literals(objs)
    report = {}
    for img in a.image or ['Server.dll', 'Client.exe']:
        if a.discover:
            found, rest = discover(IMAGES[img], objs, WINDOWS.get(img))
            expected_all.setdefault(img, {}).update(found)
            print('%s: discovered %d unique; not unique/absent: %d' % (img, len(found), len(rest)))
            for r in rest:
                print('   ', r)
            json.dump(expected_all, open(exp_path, 'w'), indent=1, sort_keys=True)
        expected = {k: int(v, 16) for k, v in expected_all.get(img, {}).items()}
        absent = set(expected_all.get('not_linked', {}).get(img, []))
        if img in FUNCLETS:
            fexp, fabs = funclet_layout(IMAGES[img], objs, FUNCLETS[img])
            expected.update(fexp); absent |= fabs
        res, binds, conf = engverify.verify(IMAGES[img], img, objs, expected, absent)
        recheck_bss(IMAGES[img], res, bss)
        located = {r['func']: int(r['rva'], 16) for r in res
                   if r['status'] in ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT') and r.get('rva')}
        vt = check_vtables(IMAGES[img], objs, located, img)
        by = collections.Counter(); n = collections.Counter()
        for r in res:
            by[r['status']] += r['size']; n[r['status']] += 1
        print('%s: bytes %s  funcs %s' % (img, dict(by), dict(n)))
        for r in sorted(res, key=lambda r: (r['status'], r['func'])):
            if a.quiet and r['status'] in ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT', 'NOT_LINKED'):
                continue
            print('   %-28s %-5d %-60s %s %s' % (r['status'], r['size'], r['func'][:60], r.get('rva', r.get('hits')),
                                               '; '.join(r.get('problems', []) + r.get('notes', []))[:160]))
        for name, where, rows in vt:
            bad = [x for x in rows if x[3] is False]
            unk = [x for x in rows if x[3] is None]
            if not a.quiet or bad or unk or not isinstance(where, str):
                print('   vtable %-40s at %s  slots %d, mismatching %s, unverified %s' % (
                    name, where, len(rows), [(x[1], x[2]) for x in bad], [(x[1], x[2]) for x in unk]))
        if conf:
            print('   binding conflicts:', conf)
        report[img] = {'results': res, 'bindings': binds, 'conflicts': conf,
                       'vtables': [{'vtable': v[0], 'rva': v[1], 'slots': v[2]} for v in vt]}
    if a.json:
        json.dump(report, open(a.json, 'w'), indent=1)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
