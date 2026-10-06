"""Renderer seed report: AVP2 d3d.ren (LT2.2 Talon) as a seed for Blood II's d3d.ren / soft.ren
(exploratory leverage layer; NOT a proof metric -- strict status comes from scripts/build_renderer.py).

Usage:
  python scripts/seedsweep.py --seed avp2_d3dren --module d3d.ren --module soft.ren
  python scripts/seedsweep.py --seed avp2_d3dren --module d3d.ren --module soft.ren --features-only
  python scripts/renseed.py [--json analysis/seedsweep/renseed.json]

Reads analysis/seedsweep/avp2_d3dren__<module>.json (name + feature pairing) and
analysis/seedsweep/features_only/avp2_d3dren__<module>.json (feature pairing only) and reports:
  1. bytes per delta class (scripts/deltaclass.py classes), per AVP2 source file
  2. pairing precision against two independent truth sets:
       slot truth    the 34 / 32 renderer slot functions of the verified LT1 ABI (analysis/seed_pass/
                     renderer.json) and the three DLL exports <-> the function the AVP2 RenderDLLSetup stores
                     in the same RenderStruct member (parsed from the seed source at run time)
       string truth  a string literal referenced by exactly one Blood II function and by exactly one seed
                     function (Blood II's own RETURN_ERROR / console / assert text and the seed's literals)
     precision = share of the sweep's pairs on truth functions that pick the truth seed function;
     the feature-only run is the honest measure (the name run pairs the slot functions by construction)
  3. Blood II regions (link order = RVA order): runs of consecutive paired functions from one AVP2 unit
     (TU-cluster hypotheses) and, per AVP2 unit, the RVA span of its pairs.
"""
import argparse, collections, json, os, re, struct, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import coff
import deltaclass as D
import x86disc

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
SEED = 'avp2_d3dren'
SEED_SRC = os.path.join(ROOT, 'assets', 'external', 'gh_avp2_recon', 'src', 'd3dren')
OBJDIR = os.path.join(ROOT, 'build', 'seedsweep', SEED, 'obj')
MODULES = ('d3d.ren', 'soft.ren')
NEAR = D.NEAR_CLASSES
ORDER = list(NEAR) + ['STRUCTURALLY_RELATED', 'MAJOR_SOURCE_DELTA']
# LT1 slot name (docs/seed_pass/renderer.md) -> Talon RenderStruct member, where they differ
SLOT_TO_TALON = {'GetBufferFormat': 'GetScreenFormat', 'DeoptimizeSurface': 'UnoptimizeSurface'}


def load_sweep(module, features_only):
    p = os.path.join(ROOT, 'analysis', 'seedsweep', *(['features_only'] if features_only else []),
                     '%s__%s.json' % (SEED, module))
    return json.load(open(p))['functions'] if os.path.exists(p) else None


def talon_slots():
    """{Talon RenderStruct member: seed function name} from the AVP2 RenderDLLSetup (RS_SET lines)."""
    t = open(os.path.join(SEED_SRC, 'sys', 'd3d', 'common_init.cpp'), encoding='latin-1').read()
    body = t[t.index('void RenderDLLSetup('):]
    body = body[:body.index('\n}')]
    out = {m.group(1): m.group(2) for m in re.finditer(r'RS_SET\((\w+),\s*(\w+)\)', body)}
    pads = {m.group(1): m.group(2) for m in re.finditer(r'RS_SET_PAD\((0x[0-9a-f]+),\s*(\w+)\)', body)}
    # the padded Talon slots: IsInOptimized2D and GetInfoFlags (named by their function)
    for fn in pads.values():
        out[fn.replace('d3d_', '')] = fn
    return out


def slot_truth(module):
    """{rva: seed function key} for the ABI slot functions + exports of a Blood II renderer."""
    ren = json.load(open(os.path.join(ROOT, 'analysis', 'seed_pass', 'renderer.json')))
    tal = talon_slots()
    truth = {}
    for f in ren['named_functions']:
        if f['module'] != module or f.get('kind') != 'slot':
            continue
        member = SLOT_TO_TALON.get(f['name'], f['name'])
        if member in tal:
            truth[int(f['rva'], 16)] = (f['name'], D.name_key(tal[member]))
    img = x86disc.PEImg(os.path.join(ROOT, 'assets', 'b2.1', module))
    for name, rva in exports(os.path.join(ROOT, 'assets', 'b2.1', module)).items():
        truth[rva] = (name, D.name_key(name))
    return truth


def exports(path):
    import pefile
    pe = pefile.PE(path)
    return {e.name.decode(): e.address for e in pe.DIRECTORY_ENTRY_EXPORT.symbols if e.name}


# ---------------------------------------------------------------------------------------------
# string anchors

def cstr(buf, off):
    end = buf.find(b'\0', off)
    if end < 0 or end - off < 6:
        return None
    s = buf[off:end]
    if not all(32 <= c < 127 or c in (9, 10, 13) for c in s):
        return None
    if not re.search(rb'[A-Za-z]{3}', s):
        return None
    return s.decode('latin-1')


def image_strings(module, inv):
    """{rva: set(strings)} referenced by Blood II functions (relocated operands into data sections)."""
    path = os.path.join(ROOT, 'assets', 'b2.1', module)
    img = x86disc.PEImg(path)
    mem = bytes(img.mem)
    out = {}
    for f in inv:
        rva, size = int(f['rva'], 16), f['size']
        S = set()
        for r in range(rva, rva + size):
            if r in img.relocs:
                v = struct.unpack_from('<I', mem, r)[0] - img.base
                if 0 < v < len(mem):
                    s = cstr(mem, v)
                    if s:
                        S.add(s)
        if S:
            out[rva] = S
    return out


def seed_strings():
    """{(unit, function name): set(strings)} from the compiled seed objects."""
    out = {}
    used = json.load(open(os.path.join(OBJDIR, '_toolchains.json')))
    for rel in used:
        path = os.path.join(OBJDIR, rel.replace('/', '__')[:-4] + '.obj')
        if not os.path.exists(path):
            continue
        o = coff.CoffObj(open(path, 'rb').read())
        byidx = {s['index']: s for s in o.symbols}
        for fname, i, s0, e0 in D.obj_functions(o):
            data = o.section_data(i)
            S = set()
            for va, si, typ in o.relocs(i):
                if not (s0 <= va < e0) or typ != 6:
                    continue
                sy = byidx.get(si)
                if not sy or sy['section'] <= 0:
                    continue
                sec = o.sections[sy['section'] - 1]
                if sec['flags'] & 0x20 or sec['flags'] & 0x80:
                    continue
                add = struct.unpack_from('<I', data, va)[0]
                s = cstr(o.section_data(sy['section'] - 1), sy['value'] + add)
                if s:
                    S.add(s)
            if S:
                out[(rel, fname)] = S
    return out


def string_truth(module, inv, sstr):
    istr = image_strings(module, inv)
    icount = collections.Counter(s for S in istr.values() for s in S)
    scount = collections.Counter(s for S in sstr.values() for s in S)
    owner = {}
    for k, S in sstr.items():
        for s in S:
            if scount[s] == 1:
                owner[s] = k
    truth = {}
    for rva, S in istr.items():
        cands = {owner[s] for s in S if icount[s] == 1 and s in owner}
        if len(cands) == 1:
            k = next(iter(cands))
            truth[rva] = (sorted(s for s in S if owner.get(s) == k)[0][:60], D.name_key(k[1]), k[0])
    return truth


def precision(sweep, truth, inv_size):
    rows = {'truth_functions': len(truth), 'truth_bytes': sum(inv_size.get(r, 0) for r in truth)}
    paired = right = 0
    pb = rb = 0
    wrong = []
    near_p = near_r = 0
    for rva, t in truth.items():
        v = sweep.get(hex(rva))
        if not v:
            continue
        paired += 1
        pb += v['size']
        ok = D.name_key(v['seed_func']) == t[1]
        if v['class'] in NEAR:
            near_p += 1
            near_r += ok
        if ok:
            right += 1
            rb += v['size']
        else:
            wrong.append((hex(rva), t[0], v['seed_func'][:60], v['class']))
    rows.update({'paired': paired, 'correct': right, 'paired_bytes': pb, 'correct_bytes': rb,
                 'precision': round(right / paired, 3) if paired else None,
                 'near_paired': near_p, 'near_correct': near_r,
                 'recall': round(right / len(truth), 3) if truth else None, 'wrong': wrong})
    return rows


def regions(sweep, inv, keep=ORDER[:-1], gap=2):
    """Runs of consecutive (RVA order) paired functions whose seed unit is the same, allowing up to
    `gap` unpaired functions between members."""
    fs = sorted(inv, key=lambda f: int(f['rva'], 16))
    runs, cur, miss = [], None, 0
    for f in fs:
        v = sweep.get(f['rva'])
        u = v['seed_unit'] if v and v['class'] in keep else None
        if u and cur and u == cur['unit'] and miss <= gap:
            cur['funcs'] += 1
            cur['bytes'] += f['size']
            cur['end'] = int(f['rva'], 16) + f['size']
            cur['classes'][v['class']] += f['size']
            miss = 0
            continue
        if u:
            if cur:
                runs.append(cur)
            cur = {'unit': u, 'start': int(f['rva'], 16), 'end': int(f['rva'], 16) + f['size'], 'funcs': 1,
                   'bytes': f['size'], 'classes': collections.Counter({v['class']: f['size']})}
            miss = 0
        else:
            miss += 1
    if cur:
        runs.append(cur)
    return runs


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--json', default=os.path.join(ROOT, 'analysis', 'seedsweep', 'renseed.json'))
    a = ap.parse_args(argv)
    allinv = json.load(open(os.path.join(ROOT, 'analysis', 'engine_functions.json')))['functions']
    sstr = seed_strings()
    report = {}
    for module in MODULES:
        inv = [f for f in allinv if f['module'] == module and f['state'] != 'THIRD_PARTY_EXTERNAL' and f['size'] >= 8]
        size = {int(f['rva'], 16): f['size'] for f in inv}
        tot = sum(size.values())
        sw, swf = load_sweep(module, False), load_sweep(module, True)
        if sw is None:
            raise SystemExit('run scripts/seedsweep.py --seed %s --module %s first' % (SEED, module))
        print('== %s: %d first-party bytes in %d functions' % (module, tot, len(inv)))
        rep = {'first_party_bytes': tot, 'first_party_functions': len(inv)}
        for label, s in (('name+features', sw), ('features_only', swf)):
            if s is None:
                continue
            byc = collections.Counter()
            nfc = collections.Counter()
            for v in s.values():
                byc[v['class']] += v['size']
                nfc[v['class']] += 1
            rep['classes_' + label] = {c: {'bytes': byc[c], 'functions': nfc[c]} for c in ORDER if byc[c]}
            print('  delta classes (%s):' % label)
            for c in ORDER:
                if byc[c]:
                    print('    %-26s %3d fn %7d B  %5.2f %%' % (c, nfc[c], byc[c], 100.0 * byc[c] / tot))
        # per AVP2 source file (name+features run)
        per = collections.defaultdict(collections.Counter)
        for v in sw.values():
            per[v['seed_unit']][v['class']] += v['size']
        rep['per_seed_unit'] = {u: dict(c) for u, c in per.items()}
        print('  per AVP2 unit (bytes: near / related / major):')
        for u, c in sorted(per.items(), key=lambda kv: -sum(kv[1][x] for x in NEAR)):
            print('    %-40s %6d %6d %6d' % (u.replace('src/d3dren/', ''), sum(c[x] for x in NEAR),
                                             c['STRUCTURALLY_RELATED'], c['MAJOR_SOURCE_DELTA']))
        # precision
        st = slot_truth(module)
        tt = string_truth(module, inv, sstr)
        rep['precision'] = {}
        for tname, truth in (('slots_exports', st), ('strings', tt)):
            for label, s in (('name+features', sw), ('features_only', swf)):
                if s is None:
                    continue
                p = precision(s, truth, size)
                rep['precision']['%s/%s' % (tname, label)] = p
                print('  precision %-14s %-14s truth %3d fn: paired %3d, correct %3d (precision %s, recall %s); '
                      'near-class pairs %d, correct %d' % (tname, label, p['truth_functions'], p['paired'], p['correct'],
                                                           p['precision'], p['recall'], p['near_paired'], p['near_correct']))
                for w in p['wrong'][:8]:
                    print('      wrong: %s %-22s -> %s (%s)' % w)
        rep['string_truth'] = {hex(k): v for k, v in sorted(tt.items())}
        # regions
        runs = regions(sw, inv)
        rep['regions'] = [dict(r, start=hex(r['start']), end=hex(r['end']), classes=dict(r['classes'])) for r in runs]
        print('  regions (runs of >= 2 paired functions from one AVP2 unit, link order):')
        for r in runs:
            if r['funcs'] >= 2:
                print('    %#7x-%#7x %3d fn %6d B  %-36s %s' % (r['start'], r['end'], r['funcs'], r['bytes'],
                                                             r['unit'].replace('src/d3dren/', ''),
                                                             ', '.join('%s %d' % (k[:10], v) for k, v in r['classes'].items())))
        span = collections.defaultdict(list)
        for rva, v in sw.items():
            if v['class'] != 'MAJOR_SOURCE_DELTA':
                span[v['seed_unit']].append(int(rva, 16))
        rep['unit_spans'] = {u: [hex(min(x)), hex(max(x)), len(x)] for u, x in span.items()}
        report[module] = rep
    os.makedirs(os.path.dirname(a.json), exist_ok=True)
    json.dump(report, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main(sys.argv[1:])
