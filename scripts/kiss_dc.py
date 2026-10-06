"""KISS Psycho Circus Dreamcast (WinCE / SH-4) -> Blood II 2.1: translation-unit and name evidence.

Usage:
  python scripts/kiss_dc.py [--report]
Inputs: build/candidates/kiss_dc/fs/APPLICATIONS/CLIENTDC.EXE (extracted with scripts/gdrom.py from the retail
        GD-ROM, docs/kiss_dreamcast.md), its features (scripts/shsyms.py), assets/b2.1 Client.exe / Server.dll
        (features via scripts/sibling_symbols.pe_features), analysis/engine_functions.json, analysis/engine_errnames.json,
        analysis/atlas.json (held names / TUs / strict reconstruction), analysis/nearmap/Client.exe__kiss_client.json
        (KISS PC demo correspondence, for the triangle check), build/candidates/kiss_demo/client.exe.
Output: analysis/kiss_dc_evidence.json (generated); method and numbers: docs/kiss_dreamcast.md.
        Layout: {"Client.exe": {rva: [entry]}, "Server.dll": {...}, "calibration", "summary", "dc_tu_markers", ...}
        (same module -> rva -> [entries] shape as analysis/sibling_symbols.json); entry: sibling_addr/size,
        pair_confidence, method, evidence[], optional name / name_confidence / name_evidence / agrees_with_held_name,
        optional tu / tu_confidence / tu_evidence (class SIBLING_TU), new_tu / new_name (vs atlas), held (atlas snapshot).

CLIENTDC.EXE is the LithTech 1.5 client with the server linked in ("MiniServ"), built with the WinCE SH-4
compiler; no symbols, no RTTI, no debug directory. Its evidence is
 (a) __FILE__ strings of 22 engine TUs (E:\\Projects\\KissDC\\Code\\LITH\\DE\\...) -- mostly left in .data by
     asserts that the release build compiled out (no code reference), plus PD\\*.cpp / "PDVIDEO.CPP :" strings of
     the Dreamcast renderer;
 (b) RETURN_ERROR fnName strings (the same macro as Blood II; 202 functions print one).
TU inference (DC side, independent of Blood II): the linker lays out .text and .data in the same object order
(measured: function order vs referenced-string order is monotone except 38 / 504 steps), so a string between two
__FILE__ markers of the same TU belongs to that TU's .data contribution:
  dc_assert_file          the function references the path string itself                       high
  dc_data_bracketed       all its uniquely located strings lie between two markers of one TU   high if one string
                          is referenced by this function only, else medium
  dc_text_interpolated    between two functions of the same TU in .text (no other TU between)   medium if both
                          ends are high, else low
Correspondence: scripts/sibling_symbols.Aligner (compiler-independent tokens: strings, constants, floats,
C-library calls; call graph; link order; tables). A blind pass (no anchors, name-like strings dropped) is
calibrated against Blood II names held (RETURN_ERROR, strict reconstruction symbols, exports, interface slots);
the TU transfer is calibrated against Blood II TUs held (strict reconstruction objects, atlas TU >= medium).
Triangle check: DC->Blood II pairs vs DC->KISS PC client.exe (same aligner) composed with the KISS PC->Blood II
nearmap (instruction-feature correspondence, independent method).
Evidence classes produced (never Blood II proofs, GOALS.md 4/7): SIBLING_TU (DC TU carried over by our
correspondence), SIBLING_BINARY_NAME (DC RETURN_ERROR name carried over).
"""
import argparse, bisect, collections, json, os, re, sys

sys.path.insert(0, os.path.dirname(__file__))
import pefile
import shsyms
import sibling_symbols as SS
import x86disc

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
DCEXE = os.path.join(ROOT, 'build', 'candidates', 'kiss_dc', 'fs', 'APPLICATIONS', 'CLIENTDC.EXE')
KISSPC = os.path.join(ROOT, 'build', 'candidates', 'kiss_demo', 'client.exe')
ORDER = ['low', 'medium', 'high']
ADJ = 64
PATHM = re.compile(rb'E:\\Projects\\KissDC\\Code\\([^\0]*)\0')
PREFM = re.compile(rb'\0([A-Z_]+\.(?:CPP|C)) ?[:\-]')


def tu_base(s):
    b = re.split(r'[\\/]', s.strip())[-1].lower()
    b = re.sub(r'\.(obj|cpp|c)$', '', b)
    return b


def lower_conf(a, b):
    return ORDER[min(ORDER.index(a), ORDER.index(b))]


# ----------------------------------------------------------------------------- DC-side TU inference
def dc_tus(E):
    pe = pefile.PE(DCEXE)
    base = pe.OPTIONAL_HEADER.ImageBase
    mem = pe.get_memory_mapped_image()
    marks = []
    for m in PATHM.finditer(mem):
        p = m.group(1).decode('latin-1').split('"')[0].strip()
        if p.lower().endswith('.h'):
            continue
        marks.append((base + m.start(), p, tu_base(p)))
    for m in PREFM.finditer(mem):
        marks.append((base + m.start() + 1, m.group(1).decode('latin-1'), tu_base(m.group(1).decode('latin-1'))))
    marks.sort()
    maddr = [m[0] for m in marks]
    F = E['functions']
    users = collections.Counter(a for f in F for a in set(f.get('string_addrs', [])))
    full = {}
    for m in marks:
        full.setdefault(m[2], m[1])
    out = {}
    for f in F:
        if f.get('tu_evidence') == 'dc_assert_file':
            out[f['addr']] = (tu_base(f['tu']), 'high', 'dc_assert_file', [f['tu']])
            continue
        votes, uniq, cands = collections.Counter(), False, set()
        for a in set(f.get('string_addrs', [])):
            i = bisect.bisect_right(maddr, a) - 1
            if i < 0 or i + 1 >= len(marks):
                continue
            if marks[i][2] == marks[i + 1][2]:
                votes[marks[i][2]] += 1
                if users[a] == 1:
                    uniq = True
            else:
                cands |= {marks[i][2], marks[i + 1][2]}
        if len(votes) == 1:
            t = next(iter(votes))
            out[f['addr']] = (t, 'high' if uniq else 'medium', 'dc_data_bracketed',
                              ['%d string(s) between two __FILE__ markers of %s' % (votes[t], full.get(t, t))])
            continue
        # adjacency: a rarely shared string within ADJ bytes of a single marker (same string cluster); calibrated
        # against Blood II strict/atlas TUs at ~87 % (34/39), failures = TUs without a marker -> low
        near = set()
        for a in set(f.get('string_addrs', [])):
            if users[a] > 2:
                continue
            i = bisect.bisect_left(maddr, a)
            for j in (i - 1, i):
                if 0 <= j < len(marks) and abs(marks[j][0] - a) < ADJ:
                    near.add(marks[j][2])
        if len(near) == 1 and not votes:
            t = next(iter(near))
            out[f['addr']] = (t, 'low', 'dc_data_adjacent', ['string within %d bytes of the __FILE__ marker of %s' % (ADJ, full.get(t, t))])
    # text-order interpolation
    order = sorted(f['addr'] for f in F)
    assigned = [(a, out[a]) for a in order if a in out]
    for (a1, t1), (a2, t2) in zip(assigned, assigned[1:]):
        if t1[0] != t2[0]:
            continue
        conf = 'medium' if t1[1] == 'high' and t2[1] == 'high' else 'low'
        for a in order[bisect.bisect_right(order, a1):bisect.bisect_left(order, a2)]:
            if a not in out:
                out[a] = (t1[0], conf, 'dc_text_interpolated', ['between DC %#x and %#x (%s) in link order' % (a1, a2, t1[0])])
    return out, marks, full


# ----------------------------------------------------------------------------- correspondence
def b2_side(wmod, inv):
    efuncs = [f for f in inv if f['module'] == wmod]
    Wf, Wwords = SS.pe_features(wmod, efuncs)
    Wf = {r: dict(v) for r, v in Wf.items()}
    wfirst = {int(f['rva'], 16) for f in efuncs if f['state'] != 'THIRD_PARTY_EXTERNAL'}
    return efuncs, Wf, Wwords, wfirst


def held_names(wmod, efuncs, atlas):
    held = SS.known_names(wmod, efuncs)
    for r in atlas:
        if r['module'] == wmod and r['status'] in ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT') and r.get('reconstruction'):
            n = SS.msvc_name(r['reconstruction']['symbol'])
            if n and not n.startswith('?'):
                held[int(r['rva'], 16)].append((n, 'strict_symbol', 'high'))
    return held


def run(E, wside, held, blind):
    L = {f['addr']: dict(f) for f in E['functions'] if f['size'] >= 2}
    efuncs, Wf, Wwords, wfirst = wside
    drop = SS.name_like_strings(L, held) if blind else frozenset()
    seeds = {} if blind else SS.make_seeds(L, held, wfirst)
    al = SS.Aligner(L, E.get('data_words', []), [], {r: dict(v) for r, v in Wf.items()}, Wwords, wfirst, seeds=seeds,
                    drop_strings=drop)
    al.run()
    return al


def pair_conf(al, a):
    """Aligner confidence; interface/function-table slot pairs are always low for this sibling: the LT1.5 interfaces
    gained slots (Canvas, UserFlags2, video, thread loading), and every table pair checked against a held Blood II
    name disagreed (0 / 10, docs/kiss_dreamcast.md)."""
    return 'low' if al.how.get(a) == 'table' else al.confidence(a)


def name_check(al, held):
    """DC RETURN_ERROR name vs Blood II held name, per confidence."""
    res = collections.defaultdict(collections.Counter)
    bad = []
    for a, r in al.pairs.items():
        f = al.L[a]
        if not f.get('errname') or r not in held:
            continue
        g = 'differ'
        for n, src, _ in held[r]:
            x = SS.agreement(f['errname'], n)
            if x == 'exact' or (x == 'base' and g != 'exact'):
                g = x
        c = pair_conf(al, a)
        res[c][g] += 1
        res['method:' + al.how[a]][g] += 1
        res['all'][g] += 1
        if g == 'differ':
            bad.append({'dc': hex(a), 'dc_name': f['errname'], 'rva': hex(r), 'held': [n for n, _, _ in held[r]], 'confidence': c,
                        'how': al.how[a]})
    return res, bad


def kiss_pc_side():
    img = x86disc.PEImg(KISSPC)
    bodies = x86disc.discover(img)[0]
    efuncs = [{'rva': hex(r), 'size': f.end - r, 'names': [], 'state': 'UNKNOWN', 'module': 'kiss_client'}
              for r, f in sorted(bodies.items()) if f.end > r]
    Wf, Wwords = SS.pe_features_path(KISSPC, efuncs, 'pe_kiss_demo_client.json')
    return efuncs, {r: dict(v) for r, v in Wf.items()}, Wwords, {int(f['rva'], 16) for f in efuncs}


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--report', action='store_true')
    args = ap.parse_args(argv)
    E = shsyms.load('CLIENTDC.EXE')
    inv = SS.load_inventory()
    atlas = json.load(open(os.path.join(ROOT, 'analysis', 'atlas.json')))['functions']
    arow = {(r['module'], int(r['rva'], 16)): r for r in atlas}
    tus, marks, fullpath = dc_tus(E)
    out = {'_doc': __doc__, 'source': {'image': 'CLIENTDC.EXE', 'disc': 'KISS Psycho Circus - The Nightmare Child (USA), '
                                       'Redump, T41901N V1.000 (2000-10-18)', 'build_date': '2000-10-18 21:32:59 UTC'},
           'dc_tu_markers': [{'addr': hex(a), 'path': p, 'tu': t} for a, p, t in marks],
           'dc_tu_summary': {}, 'calibration': {}, 'summary': {}}
    cnt = collections.Counter((v[2], v[1]) for v in tus.values())
    dcsize = {f['addr']: f['size'] for f in E['functions']}
    out['dc_tu_summary'] = {'%s/%s' % k: {'functions': n, 'bytes': sum(dcsize[a] for a, v in tus.items() if (v[2], v[1]) == k)}
                            for k, n in sorted(cnt.items())}
    print('DC TU attribution:', {k: v['functions'] for k, v in out['dc_tu_summary'].items()})
    # KISS PC triangle
    pcmap = {}
    nm = os.path.join(ROOT, 'analysis', 'nearmap', 'Client.exe__kiss_client.json')
    if os.path.exists(nm) and os.path.exists(KISSPC):
        d = json.load(open(nm))
        for rva, m in d['functions'].items():
            if m['class'] == 'NEAR_UNIQUE':
                pcmap.setdefault(int(m['sibling_rva'], 16), []).append(int(rva, 16))
        pcmap = {k: v[0] for k, v in pcmap.items() if len(v) == 1}
        alpc = run(E, kiss_pc_side(), {}, blind=False)
        dc2pc = dict(alpc.pairs)
        out['calibration']['dc_to_kiss_pc'] = {'pairs': len(dc2pc), 'by_confidence': dict(collections.Counter(alpc.confidence(a) for a in dc2pc))}
        print('DC -> KISS PC client.exe pairs: %d %s' % (len(dc2pc), out['calibration']['dc_to_kiss_pc']['by_confidence']))
    else:
        dc2pc, alpc = {}, None
    ev = collections.defaultdict(list)
    for wmod in ('Client.exe', 'Server.dll'):
        wside = b2_side(wmod, inv)
        held = held_names(wmod, wside[0], atlas)
        alb = run(E, wside, held, blind=True)
        res_b, bad_b = name_check(alb, held)
        al = run(E, wside, held, blind=False)
        res_a, bad_a = name_check(al, held)
        blind_pairs = dict(alb.pairs)
        # TU calibration and triangle check on the final pass
        tucal = collections.defaultdict(collections.Counter)
        tri = collections.defaultdict(collections.Counter)
        tubad = []
        for a, r in al.pairs.items():
            c = pair_conf(al, a)
            if a in blind_pairs and blind_pairs[a] != r:
                c = 'low'
            row = arow.get((wmod, r)) or {}
            known = None
            if row.get('reconstruction'):
                known = (tu_base(row['reconstruction']['tu_object']), 'strict')
            elif row.get('tu') and row.get('tu_confidence') in ('high', 'medium'):
                known = (tu_base(row['tu']), 'atlas_' + row['tu_confidence'])
            t = tus.get(a)
            if t and known:
                tc = lower_conf(c, t[1])
                ok = t[0] == known[0]
                tucal['%s|%s' % (t[2], tc)]['agree' if ok else 'differ'] += 1
                tucal['by_ref:' + known[1]]['agree' if ok else 'differ'] += 1
                if not ok:
                    tubad.append({'dc': hex(a), 'rva': hex(r), 'dc_tu': t[0], 'held_tu': known[0], 'held_from': known[1],
                                  'dc_tu_evidence': t[2], 'pair_confidence': c})
            if wmod == 'Client.exe' and a in dc2pc:
                p = pcmap.get(dc2pc[a])
                if p is not None:
                    tri[c]['agree' if p == r else 'differ'] += 1
        out['calibration'][wmod] = {
            'blind_pairs': len(alb.pairs), 'blind_by_confidence': dict(collections.Counter(alb.confidence(a) for a in alb.pairs)),
            'blind_name_check': {k: dict(v) for k, v in res_b.items()}, 'blind_name_disagreements': bad_b,
            'final_pairs': len(al.pairs), 'final_by_method': dict(collections.Counter(al.how.values())),
            'final_name_check': {k: dict(v) for k, v in res_a.items()},
            'tu_check': {k: dict(v) for k, v in sorted(tucal.items())}, 'tu_disagreements': tubad,
            'triangle_vs_kiss_pc_nearmap': {k: dict(v) for k, v in tri.items()}}
        print('%-10s blind pairs %d %s | blind name check %s' % (wmod, len(alb.pairs), out['calibration'][wmod]['blind_by_confidence'],
                                                               {k: dict(v) for k, v in res_b.items()}))
        print('%-10s final pairs %d | name check %s' % (wmod, len(al.pairs), {k: dict(v) for k, v in res_a.items()}))
        print('%-10s TU check %s' % (wmod, {k: dict(v) for k, v in sorted(tucal.items())}))
        if tri:
            print('%-10s triangle (DC->B2 vs DC->KISS PC->B2) %s' % (wmod, {k: dict(v) for k, v in tri.items()}))
        if args.report:
            for b in bad_b:
                print('   blind name differ', b)
            for b in tubad:
                print('   TU differ', b)
        for a, r in al.pairs.items():
            f = al.L[a]
            c = pair_conf(al, a)
            evl = list(al.ev[a])
            if a in blind_pairs:
                evl.append('blind pass: %s' % ('same pair' if blind_pairs[a] == r else 'different pair %#x' % blind_pairs[a]))
                if blind_pairs[a] != r:
                    c = 'low'
            if wmod == 'Client.exe' and a in dc2pc and pcmap.get(dc2pc[a]) is not None:
                ok = pcmap[dc2pc[a]] == r
                evl.append('triangle: DC->KISS PC %#x -> Blood II %#x (%s)' % (dc2pc[a], pcmap[dc2pc[a]], 'agree' if ok else 'DIFFER'))
                if not ok:
                    c = 'low'
            row = arow.get((wmod, r)) or {}
            t = tus.get(a)
            rec = {'source': 'kiss_dc', 'sibling_module': 'CLIENTDC.EXE', 'module': wmod, 'rva': hex(r),
                   'size': row.get('size') or al.Wf[r]['size'], 'sibling_addr': hex(a), 'sibling_size': f['size'],
                   'evidence_class': 'SIBLING_CORRESPONDENCE', 'pair_confidence': c, 'method': al.how[a], 'evidence': evl}
            if t:
                rec['tu'] = fullpath.get(t[0], t[0])
                rec['tu_confidence'] = lower_conf(c, t[1])
                rec['tu_evidence'] = '%s (%s)' % (t[2], '; '.join(t[3]))
                rec['tu_evidence_class'] = 'SIBLING_TU'
            if f.get('errname'):
                rec['name'] = f['errname']
                rec['name_evidence'] = 'SIBLING_BINARY_NAME: KISS DC RETURN_ERROR fnName'
                ag = None
                for n, src, _ in held.get(r, []):
                    x = SS.agreement(f['errname'], n)
                    ag = x if x != 'differ' else (ag or 'differ')
                rec['agrees_with_held_name'] = ag
                rec['name_confidence'] = c if ag != 'differ' else 'low'
            # novelty vs what Blood II evidence already holds
            tu_known = bool(row.get('reconstruction')) or row.get('tu_confidence') in ('high', 'medium')
            name_known = row.get('name_confidence') in ('high', 'medium') or bool(row.get('reconstruction'))
            rec['new_tu'] = bool(t) and not tu_known
            rec['new_name'] = bool(f.get('errname')) and not name_known
            rec['held'] = {'name': row.get('name'), 'name_confidence': row.get('name_confidence'), 'tu': row.get('tu'),
                           'tu_confidence': row.get('tu_confidence'), 'status': row.get('status'), 'class': row.get('class'),
                           'subsystem': row.get('subsystem')}
            ev[wmod].append(rec)
    # summaries (first-party runtime bytes)
    for wmod in ('Client.exe', 'Server.dll'):
        fp = [r for r in atlas if r['module'] == wmod and r['class'] != 'THIRD_PARTY']
        tot = sum(r['size'] for r in fp)
        S = collections.defaultdict(lambda: [0, 0])
        sub = collections.defaultdict(lambda: collections.defaultdict(lambda: [0, 0]))
        tun = collections.defaultdict(lambda: [0, 0])
        for e in ev[wmod]:
            row = arow.get((wmod, int(e['rva'], 16))) or {}
            if row.get('class') == 'THIRD_PARTY':
                continue
            sz = e['size']
            S['paired_' + e['pair_confidence']][0] += 1; S['paired_' + e['pair_confidence']][1] += sz
            if e.get('tu'):
                k = 'tu_' + e['tu_confidence']
                S[k][0] += 1; S[k][1] += sz
                if e['new_tu']:
                    S['NEW_' + k][0] += 1; S['NEW_' + k][1] += sz
                    sub[row.get('subsystem')]['NEW_' + k][0] += 1; sub[row.get('subsystem')]['NEW_' + k][1] += sz
                    tun[e['tu'] + '|' + e['tu_confidence']][0] += 1; tun[e['tu'] + '|' + e['tu_confidence']][1] += sz
            if e.get('name'):
                k = 'name_' + e['name_confidence']
                S[k][0] += 1; S[k][1] += sz
                if e['new_name']:
                    S['NEW_' + k][0] += 1; S['NEW_' + k][1] += sz
                    sub[row.get('subsystem')]['NEW_' + k][0] += 1; sub[row.get('subsystem')]['NEW_' + k][1] += sz
        out['summary'][wmod] = {'first_party_bytes': tot,
                                'counts': {k: {'functions': v[0], 'bytes': v[1]} for k, v in sorted(S.items())},
                                'new_by_subsystem': {s: {k: {'functions': v[0], 'bytes': v[1]} for k, v in d.items()}
                                                     for s, d in sorted(sub.items(), key=lambda kv: -sum(x[1] for x in kv[1].values()))},
                                'new_tu_by_file': {k: {'functions': v[0], 'bytes': v[1]} for k, v in sorted(tun.items(), key=lambda kv: -kv[1][1])}}
        print('%s (first-party %d B):' % (wmod, tot))
        for k, v in sorted(S.items()):
            print('   %-18s %4d fn %7d B (%.1f %%)' % (k, v[0], v[1], 100.0 * v[1] / tot))
        for k, v in sorted(tun.items(), key=lambda kv: -kv[1][1]):
            print('   new TU %-50s %3d fn %6d B' % (k, v[0], v[1]))
        for sname, dd in list(out['summary'][wmod]['new_by_subsystem'].items())[:12]:
            print('   new by subsystem %-40s %s' % (sname, {k: '%d fn/%d B' % (x['functions'], x['bytes']) for k, x in dd.items()}))
    # atlas-ingestible layout (same shape as analysis/sibling_symbols.json): module -> rva -> [entries]
    for m, v in ev.items():
        out[m] = {e['rva']: [e] for e in sorted(v, key=lambda e: int(e['rva'], 16))}
    json.dump(out, open(os.path.join(ROOT, 'analysis', 'kiss_dc_evidence.json'), 'w'), indent=1)


if __name__ == '__main__':
    main(sys.argv[1:])
