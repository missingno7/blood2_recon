"""OURS: read-only Blood II blocker census; no build, acceptance, or canonical writes.

Run from any directory: python -B scripts/agent/census.py [--output build/census/census.json --report build/census/REPORT.md]
(Ported from Codex lane codex-census, 2026-10-29; Hercules blocker_queue.py idea. Diagnostic only.)
Outputs census.json and REPORT.md beside this file. All class/ranking names are
ours; strict status remains exclusively the existing verifier/accepted ledger.
"""
from __future__ import annotations

import argparse
import collections
import csv
import hashlib
import io
import json
from pathlib import Path
import re
import struct
import sys
import time

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[2]
LANE = ROOT / 'build' / 'census'
sys.path.insert(0, str(ROOT / 'scripts'))
import coff
import engverify
import pefile
import suites
import ledgercheck
from objmatch import patterns, find_all
from deltaclass import name_key

STRICT = {'EXACT_MATCH', 'FUNCTION_MATCH_STRICT'}
CLASSES = ('CODE_DIFFERS', 'BINDING_ONLY', 'AMBIGUOUS_DUPLICATE',
           'UNLOCATED_NO_LOCATOR', 'UNLOCATED_NO_NATIVE', 'OTHER')
IDENTITIES = {}


def read(path):
    path = Path(path).resolve()
    blob = path.read_bytes()
    IDENTITIES[str(path)] = {'sha256': hashlib.sha256(blob).hexdigest(),
                             'bytes': len(blob), 'mtime_ns': path.stat().st_mtime_ns}
    return blob


def load(path):
    return json.loads(read(path))


def relpath(path):
    try:
        return Path(path).resolve().relative_to(ROOT).as_posix()
    except ValueError:
        return str(Path(path).resolve())


def hx(n):
    return hex(n) if n is not None else None


def integer(n):
    return int(n, 0) if isinstance(n, str) else n


def rid(module, row):
    return module + '|' + row['obj'] + '|' + row['func']


def manifest(suite):
    out = {'modules': {}, 'translation_units': [], 'libraries': {}}
    for p in sorted((ROOT / 'recon' / suite).glob('manifest*.json')):
        m = load(p)
        for k in ('modules', 'libraries'):
            out[k].update(m.get(k, {}))
        for tu in m.get('translation_units', []):
            out['translation_units'].append(dict(tu, _manifest=relpath(p)))
    return out


def search_all(text, data, mask):
    """Complete diagnostic search, including <4-byte anchors skipped by objmatch.

    A regex of fixed runs plus exactly one wildcard per relocation byte has the
    same byte predicate as engverify, but counts every overlapping occurrence.
    No guessed instruction boundaries or identity acceptance are added.
    """
    if not data or len(data) > len(text):
        return []
    chunks, i = [], 0
    while i < len(data):
        j = i + 1
        while j < len(data) and bool(mask[j]) == bool(mask[i]):
            j += 1
        chunks.append(re.escape(data[i:j]) if mask[i] else b'.{' + str(j-i).encode() + b'}')
        i = j
    rx = re.compile(b'(?=(' + b''.join(chunks) + b'))', re.S)
    return [m.start() for m in rx.finditer(text)]


def byte_diff(data, mask, native):
    different = [i for i, b in enumerate(data) if i >= len(native) or b != native[i]]
    code = [i for i in different if mask[i]]
    first = code[0] if code else None
    return {'compared_extent_bytes': len(data), 'native_read_bytes': len(native),
            'unmasked_bytes': sum(mask), 'different_unmasked_bytes': len(code),
            'first_unmasked_offset': hx(first), 'different_raw_bytes': len(different),
            'first_raw_offset': hx(different[0]) if different else None,
            'first_object_byte': hx(data[first]) if first is not None else None,
            'first_native_byte': hx(native[first]) if first is not None and first < len(native) else None,
            'object_code_sha256': hashlib.sha256(data).hexdigest(),
            'native_extent_sha256': hashlib.sha256(native).hexdigest()}


def cached_snapshot(statuses):
    """Find retained clean-build objects whose complete report equals this snapshot.

    Match all images together, not a convenient per-row object from unrelated
    experiments. This is a cache selection criterion, never strict proof.
    """
    folder = ROOT / 'build/agent/baseline'
    for meta in sorted(folder.glob('*/baseline.json'), key=lambda p: p.stat().st_mtime_ns, reverse=True):
        try:
            info = load(meta)
            if info.get('rc') != 0:
                continue
            saved = load(meta.parent / 'status.json')
            if saved == statuses and all((meta.parent / mod / ob).is_file()
                for mod, s in statuses.items() for ob in {r['obj'] for r in s['results']}):
                return meta.parent, {'method': 'all eight complete status documents equal retained clean baseline',
                    'root': relpath(meta.parent), 'digest': info['digest']}
        except (OSError, ValueError, KeyError):
            continue
    return None, {'method': 'no complete status-identical baseline found; use ordinary last-build directories',
                  'root': 'build/{engine,renderer,drivers}/<image>'}


def objects(suite, mod, status, man, snapshot):
    loaded, errors = {}, {}
    tus = collections.defaultdict(list)
    for tu in man['translation_units']:
        if mod in tu['modules']:
            tus[suites.object_name(tu)].append(tu)
    for ob in sorted({r['obj'] for r in status['results']}):
        path = snapshot / mod / ob if snapshot else ROOT / 'build' / suite / mod / ob
        try:
            obj = coff.CoffObj(read(path))
            entries = {}
            for si, sn, funcs, data, mask in patterns(obj):
                fn = funcs[0][0] if funcs else '%s#%d' % (sn, si + 1)
                if fn in entries:
                    raise ValueError('duplicate section row name: ' + fn)
                entries[fn] = (si, data, mask)
            loaded[ob] = {'path': path, 'object': obj, 'patterns': entries,
                          'symbols': {s['index']: s for s in obj.symbols}}
        except (OSError, ValueError, struct.error) as exc:
            errors[ob] = str(exc)
    return loaded, tus, errors


def expectations(suite, mod, cfg, man, loaded, tus):
    exp, absent, ignore, missing = {}, set(), set(), []
    libs = collections.defaultdict(list)
    for ob, ts in tus.items():
        if ob not in loaded:
            continue
        names = list(loaded[ob]['patterns'])
        for tu in ts:
            def resolve(n):
                if n in names or suite != 'renderer':
                    return n
                hits = [s for s in names if re.match(n[3:], s)] if n.startswith('re:') else [
                    s for s in names if name_key(s) == name_key(n)]
                return hits[0] if len(hits) == 1 else None
            for fn, rv in tu.get('functions', {}).get(mod, {}).items():
                symbol = resolve(fn)
                if symbol:
                    exp[(ob, symbol)] = integer(rv)
                else:
                    missing.append({'obj': ob, 'manifest_symbol': fn})
            for key, dest in (('not_linked', absent), ('ignore', ignore)):
                for fn in tu.get(key, {}).get(mod, []):
                    symbol = resolve(fn)
                    if symbol:
                        dest.add((ob, symbol))
            if tu.get('lib'):
                libs[tu['lib']].append(str(loaded[ob]['path']))
    for key, obs in libs.items():
        lib = man['libraries'].get(key, {})
        win = lib.get('funclet_window', {}).get(mod)
        if win:
            more, no = engverify.funclet_layout(suites.input_path(cfg['image']), obs,
                tuple(integer(v) for v in win), lib.get('link_order', []))
            for k, v in more.items():
                exp.setdefault(k, v)
            absent |= no
    for fn, rv in cfg.get('crt_functions', {}).items():
        for ob in loaded:
            if ob.startswith('crt_'):
                exp[(ob, fn)] = integer(rv)
    return exp, absent, ignore, missing


def replay(suite, mod, cfg, loaded, exp, absent, ignore):
    """Call the unmodified verifier; reproduce only the build driver's wrappers."""
    original = engverify.load_atlas_names
    if suite == 'drivers':
        fp = {rv: fn for (ob, fn), rv in exp.items() if not ob.startswith('crt_')}
        def names(module):
            out = original(module)
            return {rv: ns for rv, ns in out.items()
                    if rv not in fp or engverify.lib_name_ok(ns, fp[rv])}
        engverify.load_atlas_names = names
    try:
        res, binds, conflicts = engverify.verify(suites.input_path(cfg['image']), mod,
            [str(o['path']) for o in loaded.values()], exp, absent, ignore, cfg.get('coff_aliases', ()))
    finally:
        engverify.load_atlas_names = original
    for r in res:
        if suite == 'drivers' and r['status'] == 'CODEGEN_EQUIVALENT':
            fixed = []
            for nm, tgt, what in r.get('checks', []):
                if nm.startswith('__imp_') and what == 'import mismatch: ' + nm[6:]:
                    what = 'import ok (decorated export name)'
                fixed.append([nm, tgt, what])
            r['checks'] = fixed
            pr = [p for p in r.get('problems', []) if not any(
                p.startswith(nm + ': import mismatch: ' + nm[6:])
                for nm, _, _ in fixed if nm.startswith('__imp_'))]
            if not pr and pr != r.get('problems', []):
                r['status'] = 'EXACT_MATCH' if r.get('raw_equal') else 'FUNCTION_MATCH_STRICT'
            r['problems'] = pr
        if (r['obj'], r['func']) in ignore:
            r['status'] = 'IGNORED'
    # Status JSON serializes check tuples as arrays; compare that public form.
    return json.loads(json.dumps(res)), binds, conflicts


def qualified(obj, ob, name, section_names):
    matches = [s for s in obj.symbols if s['name'] == name and s['section'] > 0]
    local = any(s['class'] == 3 and not name.startswith(('$SG', '??_C@'))
                and (not name.startswith('.') or section_names[name] > 1) for s in matches)
    return ob + '!' + name if local else name


def conflict_components(conflicts):
    byaddr = collections.defaultdict(set)
    for nm, addrs in conflicts.items():
        for a in addrs:
            byaddr[a].add(nm)
    groups, visited = {}, set()
    for nm in sorted(conflicts):
        if nm in visited:
            continue
        todo, group = [nm], set()
        while todo:
            n = todo.pop()
            if n in group:
                continue
            group.add(n)
            for a in conflicts[n]:
                todo.extend(byaddr[a] - group)
        visited |= group
        names = sorted(group)
        for n in group:
            groups[n] = names
    return groups


def refs(objinfo, ob, fn, si, data, native_rva, pe, section_names, all_defs):
    obj = objinfo['object']
    out = []
    for off, symidx, typ in obj.relocs(si):
        sy = objinfo['symbols'].get(symidx, {'name': '?', 'section': 0, 'value': 0})
        name = qualified(obj, ob, sy['name'], section_names)
        target = None
        if off + 4 <= len(data) and native_rva is not None:
            n = pe.get_data(native_rva + off, 4)
            if len(n) == 4:
                if typ == 0x14:
                    target = (native_rva + off + 4 + struct.unpack('<i', n)[0]
                              - struct.unpack_from('<i', data, off)[0]) & 0xffffffff
                elif typ == 6:
                    target = (struct.unpack('<I', n)[0] - pe.OPTIONAL_HEADER.ImageBase
                              - struct.unpack_from('<I', data, off)[0]) & 0xffffffff
        defs = all_defs.get(name, [])
        isfunc = bool(sy.get('type', 0) & 0x20) or any(d['code'] for d in defs)
        kind = ('IAT' if name.startswith('__imp_') else
                'literal' if sy['name'].startswith(('??_C@', '$SG')) else
                'callee' if isfunc else 'data_or_untyped_external')
        out.append({'symbol': name, 'offset': hx(off), 'coff_type': hx(typ),
                    'kind': kind, 'implied_target_rva': hx(target),
                    'owner_objects': sorted({d['obj'] for d in defs})})
    return out


# OURS: reviewed native candidates from the requested read-only lane report.
# These are diagnostic evidence, never manifest additions or accepted locators.
REVIEWED = {
    ('Client.exe', '?ReallySendPacket@CNetMgr@@QAEHPAVCPacket@@PAVCBaseConn@@@Z'):
        (0x40290, 1145, 'NetMgr.obj', 'string/call comparison with strict Server 0x1933f; callers 0x3ef00, 0x3fc40'),
    ('Client.exe', '?CheckUnguaranteedInternal@CNetMgr@@QAEHPAVCBaseConn@@PAVCPacket@@@Z'):
        (0x40a50, 1414, 'NetMgr.obj', 'eight string references; HandleReceivedPacket 0x40710 calls twice; strict Server 0x1995a'),
    ('Client.exe', '?sm_SetPortalFlags@@YAKPAVCServerMgr@@PADK@Z'):
        (0x582a0, 420, 'ServerMgr.obj', 'unique ServerDE::SetPortalFlags string; callers 0x49320, 0x50530; strict Server 0x283b6'),
    ('Server.dll', '?MatMul@@YAXPAUDMatrix@@00@Z'):
        (0x8670, 532, None, 'four calls from obj_SetupWorldModelTransform 0x838a; owner remains unproven'),
}


def native_candidates(mod, row, qfn, recorded, bindings, witnesses, strict_own, invnames,
                      exp, pe, review_available):
    found = collections.defaultdict(list)
    for rv in strict_own.get(qfn, []):
        found[rv].append({'method': 'same-image strict body in another object', 'symbol': qfn})
    target = bindings.get(qfn)
    if isinstance(target, str) and witnesses.get((qfn, target)):
        found[integer(target)].append({'method': 'independent ledger-backed strict caller binding',
            'symbol': qfn, 'witness_rows': sorted(set(witnesses[(qfn, target)]))})
    # Only exact decorated names: demangled short keys can merge overloads.
    for f in invnames.get(row['func'], []):
        found[integer(f['rva'])].append({'method': 'exact symbol in engine_functions inventory',
            'inventory_state': f['state'], 'boundary_method': f.get('boundary_method'),
            'native_size_estimate': f['size']})
    review = REVIEWED.get((mod, row['func'])) if review_available else None
    if review and (review[2] is None or review[2] == row['obj']):
        rv, sz, _, why = review
        found[rv].append({'method': 'reviewed native candidate', 'native_size': sz,
                         'evidence': 'candidates/codex-unlocated/REPORT.md', 'basis': why})
    return [{'rva': hx(rv), 'evidence': ev} for rv, ev in sorted(found.items())
            if any(s.Characteristics & 0x20 and s.VirtualAddress <= rv <
                   s.VirtualAddress + s.Misc_VirtualSize for s in pe.sections)]


def classify_image(suite, mod, cfg, status, man, inventory, ledger, review_available, snapshot):
    loaded, tus, errors = objects(suite, mod, status, man, snapshot)
    exp, absent, ignore, missing = expectations(suite, mod, cfg, man, loaded, tus)
    image_path = Path(suites.input_path(cfg['image']))
    read(image_path)
    pe = pefile.PE(str(image_path))
    ts = next(s for s in pe.sections if s.Characteristics & 0x20)
    text, trva = ts.get_data()[:ts.Misc_VirtualSize], ts.VirtualAddress
    if errors:
        fresh, binds, conflicts = [], status['bindings'], status['conflicts']
    else:
        fresh, binds, conflicts = replay(suite, mod, cfg, loaded, exp, absent, ignore)
    fresh_by = {(r['obj'], r['func']): r for r in fresh}
    section_names = collections.Counter()
    for o in loaded.values():
        section_names.update({s['name'] for s in o['object'].symbols
            if s['class'] == 3 and s['section'] > 0 and s['name'].startswith('.')})
    all_defs = collections.defaultdict(list)
    for ob, oi in loaded.items():
        # Include section symbols: CoffObj.defined() omits Intel .data1 owners.
        for sy in oi['object'].symbols:
            if sy['section'] <= 0 or sy['class'] not in (2, 3):
                continue
            all_defs[qualified(oi['object'], ob, sy['name'], section_names)].append(
                {'obj': ob, 'code': bool(oi['object'].sections[sy['section']-1]['flags'] & 0x20),
                 'section': oi['object'].sections[sy['section']-1]['name'],
                 'section_size': oi['object'].sections[sy['section']-1]['size'],
                 'symbol_offset': sy['value']})
    groups = conflict_components(conflicts)
    witnesses, strict_own = collections.defaultdict(list), collections.defaultdict(list)
    drift = []
    for r in status['results']:
        key = (r['obj'], r['func'])
        fr = fresh_by.get(key)
        reasons = []
        if not fr:
            reasons.append('row not reproduced from cached objects')
        else:
            for field in ('size', 'status', 'rva', 'expected', 'checks', 'problems'):
                # Build wrappers add this note after engverify returns.
                if field == 'problems' and r['status'] == 'IGNORED':
                    continue
                if fr.get(field) != r.get(field):
                    reasons.append(field + ' differs')
        if reasons:
            drift.append({'id': rid(mod, r), 'reasons': reasons,
                          'recorded_status': r['status'], 'cached_status': fr.get('status') if fr else None})
        ledger_key = (r['obj'], ledgercheck.stable_symbol(mod, r['obj'], r['func']))
        if r['status'] in STRICT and not reasons and ledger_key in ledger:
            qfn = r.get('qfunc', r['func'])
            strict_own[qfn].append(integer(r['rva']))
            for nm, tgt, what in r.get('checks', []):
                if what == 'bind':
                    witnesses[(nm, tgt)].append(rid(mod, r))
    drift_by = {d['id']: d for d in drift}
    invnames = collections.defaultdict(list)
    for f in inventory:
        if f['module'] == mod:
            for n in f.get('names', []):
                invnames[n['name']].append(f)
    out, controls = [], []
    for index, r in enumerate(status['results']):
        ident = rid(mod, r)
        if r['status'] in STRICT:
            if (mod == 'Client.exe' and (r['obj'] in ('palette_mgr.obj', 'Huffman.obj') or
                    'cm_SetMasterPalette' in r['func'])):
                controls.append({'id': ident, 'status': r['status'], 'size': r['size'],
                    'rva': r.get('rva'), 'cached_replay_agrees': ident not in drift_by,
                    'in_accepted_ledger': (r['obj'], ledgercheck.stable_symbol(mod, r['obj'], r['func'])) in ledger})
            continue
        ob, fn = r['obj'], r['func']
        row = {'id': ident, 'module': mod, 'status_index': index, 'obj': ob, 'func': fn,
               'size': r['size'], 'recorded_status': r['status'], 'class': 'OTHER',
               'classification_reason': '', 'blockers': [], 'flags': [],
               'recorded_facts': r, 'sources': [t['source'] for t in tus.get(ob, [])],
               'manifest_locator': hx(exp.get((ob, fn))),
               'declared_not_linked': (ob, fn) in absent, 'declared_ignore': (ob, fn) in ignore}
        out.append(row)
        def blocker(kind, key, label, **extra):
            b = {'key': mod + '|' + kind + '|' + key, 'kind': kind,
                 'label': label, **extra}
            row['blockers'].append(b)
        if ob not in loaded or fn not in loaded[ob]['patterns']:
            row['classification_reason'] = 'cached object/section missing: ' + errors.get(ob, fn)
            continue
        oi = loaded[ob]
        si, data, mask = oi['patterns'][fn]
        row['cached_object'] = relpath(oi['path'])
        if len(data) != r['size'] or ident in drift_by:
            row['classification_reason'] = 'CACHE_STATUS_DRIFT: current cached object does not reproduce recorded facts'
            row['cache_drift'] = drift_by.get(ident, {'size': len(data)})
            continue
        qfn = qualified(oi['object'], ob, fn, section_names)
        row['qualified_symbol'] = qfn
        hits = [trva + o for o in search_all(text, data, mask)]
        row['pattern_hits'] = [hx(v) for v in hits[:32]]
        row['pattern_hit_count'] = len(hits)
        row['pattern_hits_truncated'] = len(hits) > 32
        vhit = [trva + v for v in find_all(text, data, mask, limit=16)]
        if not vhit and hits:
            row['flags'].append('verifier_search_has_no_hits_but_complete_diagnostic_search_does')
        native_rva = integer(r.get('rva') or r.get('expected'))
        row['native_candidates'] = []
        if native_rva is None and not row['declared_ignore']:
            row['native_candidates'] = native_candidates(mod, row, qfn, r, binds, witnesses,
                strict_own, invnames, exp, pe, review_available)
            if len(row['native_candidates']) == 1:
                native_rva = integer(row['native_candidates'][0]['rva'])
        row['comparison_rva'] = hx(native_rva)
        if native_rva is not None:
            row['byte_comparison'] = byte_diff(data, mask, pe.get_data(native_rva, len(data)))
        row['relocations'] = refs(oi, ob, fn, si, data, native_rva, pe, section_names, all_defs)
        if row['declared_ignore']:
            row['classification_reason'] = 'protected IGNORED COMDAT; manifest says linker kept another TU copy'
            continue
        if row['declared_not_linked']:
            if not hits:
                row['class'] = 'UNLOCATED_NO_NATIVE'
                row['classification_reason'] = ('existing manifest/layout absence declaration plus no complete '
                    'relocation-masked section occurrence; does not independently distinguish inlining from elimination')
            else:
                row['classification_reason'] = ('protected absence declaration has diagnostic pattern occurrences; '
                    'tiny/generic bytes do not identify the original function')
            continue
        # Location ownership is a separate dimension: code can also differ.
        if row['manifest_locator'] is None and not r.get('rva'):
            row['flags'].append('missing_manifest_locator')
        is_owner = any('duplicate COMDAT' in p for p in r.get('problems', []))
        if r['status'] == 'CONTENT_EQUIVALENT_AMBIGUOUS':
            row['class'] = 'AMBIGUOUS_DUPLICATE'
            row['classification_reason'] = ('multiple owner objects at one native address' if is_owner else
                                             'equal non-relocation bytes at several native addresses')
            row['ambiguity_kind'] = 'owner' if is_owner else 'native_address'
            if is_owner:
                row['exclusive_choice_group'] = mod + '|' + fn + '|' + str(r.get('rva'))
                owners = sorted({rr['obj'] for rr in status['results'] if rr['func'] == fn and
                                 rr.get('rva') == r.get('rva') and rr['status'] != 'IGNORED'})
                declared = [oo for oo in owners if exp.get((oo, fn)) == integer(r.get('rva'))]
                row['equal_native_owner_objects'] = owners
                row['declared_owner_objects'] = declared
                if len(declared) == 1 and declared[0] != ob:
                    row['strict_unlock_eligible'] = False
                    row['classification_reason'] = ('discarded COMDAT copy; linked owner already declared as ' + declared[0])
                    blocker('duplicate_shadow', qfn, 'Review shadow-copy disposition of ' + qfn)
                else:
                    blocker('duplicate_owner', qfn, 'Choose retained owner of ' + qfn)
            else:
                blocker('duplicate_location', qfn, 'Locate duplicate body ' + qfn)
                row['target_checks_after_location_unmeasured'] = bool(row['relocations'])
            row['code_equal'] = True
            continue
        comp = row.get('byte_comparison')
        if comp and comp['different_unmasked_bytes']:
            # An unlocated native identified by independent evidence keeps its
            # location class; its simultaneous code debt is explicit below.
            row['class'] = 'UNLOCATED_NO_LOCATOR' if row['manifest_locator'] is None and not r.get('rva') else 'CODE_DIFFERS'
            row['code_equal'] = False
            row['classification_reason'] = ('native candidate independently identified but locator absent; code differs' if
                row['class'] == 'UNLOCATED_NO_LOCATOR' else 'non-relocation bytes differ at the declared native RVA')
            blocker('code', ob, 'Recover code in ' + ob)
            if row['class'] == 'UNLOCATED_NO_LOCATOR':
                blocker('locator', ob, 'Missing function locator(s) in ' + ob)
            continue
        if r['status'] == 'CODEGEN_EQUIVALENT':
            if not comp or comp['different_unmasked_bytes']:
                row['classification_reason'] = 'code-equality premise not reproduced'
                continue
            row['class'], row['code_equal'] = 'BINDING_ONLY', True
            row['classification_reason'] = 'complete non-relocation byte equality; verifier rejects listed target checks'
            badsymbols = set()
            for p in r.get('problems', []):
                for nm, _, _ in r.get('checks', []):
                    if p.startswith(nm + ':'):
                        badsymbols.add(nm)
            for nm in sorted(badsymbols):
                group = groups.get(nm, [nm])
                key = ' / '.join(group)
                blocker('binding', key, 'Resolve target ownership: ' + key,
                        symbols=group, failed_symbol=nm,
                        checks=[c for c in r.get('checks', []) if c[0] == nm],
                        owner_definitions={n: all_defs.get(n, []) for n in group},
                        conflicting_bindings={n: conflicts.get(n, []) for n in group})
            if not row['blockers']:
                row['class'] = 'OTHER'
                row['classification_reason'] = 'CODEGEN_EQUIVALENT without attributable target problem'
            continue
        if row['manifest_locator'] is None and native_rva is not None:
            row['class'], row['code_equal'] = 'UNLOCATED_NO_LOCATOR', True
            row['classification_reason'] = 'native candidate independently identified; no manifest locator'
            blocker('locator', ob, 'Missing function locator(s) in ' + ob)
        elif len(hits) > 1:
            row['class'], row['code_equal'] = 'AMBIGUOUS_DUPLICATE', True
            row['classification_reason'] = 'diagnostic complete search finds several equal byte sequences; verifier search skipped them'
            blocker('duplicate_location', qfn, 'Locate duplicate body ' + qfn)
        elif len(hits) == 1 and row['manifest_locator'] is None:
            row['class'], row['code_equal'] = 'UNLOCATED_NO_LOCATOR', True
            row['comparison_rva'] = hx(hits[0])
            row['byte_comparison'] = byte_diff(data, mask, pe.get_data(hits[0], len(data)))
            row['classification_reason'] = 'unique complete diagnostic masked pattern; no manifest locator; verifier search skipped it'
            row['native_candidates'].append({'rva': hx(hits[0]), 'evidence': [
                {'method': 'unique complete relocation-masked section pattern (diagnostic only)'}]})
            blocker('locator', ob, 'Missing function locator(s) in ' + ob)
        else:
            row['classification_reason'] = ('native identity unresolved: no locator, no independent strict caller/body '
                'or reviewed native candidate, and no diagnostic equal-byte hit; absence is not proven')
            blocker('native_identity', ob, 'Establish native identity or absence in ' + ob)
    led_drift = []
    recorded_by = {(r['obj'], ledgercheck.stable_symbol(mod, r['obj'], r['func'])): r for r in status['results']}
    for k, led in ledger.items():
        r = recorded_by.get(k)
        if not r or any(str(r.get(a, '')) != led[b] for a, b in
                        (('status', 'status'), ('rva', 'rva'), ('size', 'size'))):
            led_drift.append({'object': k[0], 'symbol': k[1], 'ledger': led,
                              'recorded_status': r.get('status') if r else None})
    ordinary_drift = []
    if snapshot:
        for ob, oi in loaded.items():
            p = ROOT / 'build' / suite / mod / ob
            if not p.exists() or read(p) != oi['object'].data:
                ordinary_drift.append(ob)
    tu_diagnoses = []
    for ob in sorted({r['obj'] for r in out}):
        rs = [r for r in out if r['obj'] == ob]
        differences = [dict(symbol=r['func'], rva=r.get('comparison_rva'), **r['byte_comparison'])
                       for r in rs if r.get('byte_comparison', {}).get('different_unmasked_bytes')]
        tu_diagnoses.append({'object': ob, 'sources': rs[0]['sources'], 'rows': len(rs),
            'classes': dict(collections.Counter(r['class'] for r in rs)),
            'bytes': sum(r['size'] for r in rs), 'differences': differences,
            'unknown_native_rows': sum(r['class'] == 'OTHER' and bool(r['blockers']) for r in rs)})
    summary = {'suite': suite, 'oracle': relpath(image_path), 'total_rows': len(status['results']),
        'strict_rows': sum(r['status'] in STRICT for r in status['results']),
        'strict_bytes': sum(r['size'] for r in status['results'] if r['status'] in STRICT),
        'non_strict_rows': len(out), 'non_strict_bytes': sum(r['size'] for r in out),
        'classes': {c: {'rows': sum(r['class'] == c for r in out),
                       'bytes': sum(r['size'] for r in out if r['class'] == c)} for c in CLASSES},
        'original_status_counts': dict(collections.Counter(r['status'] for r in status['results'])),
        'cached_replay_drift': drift, 'object_errors': errors, 'ledger_status_drift': led_drift,
        'missing_manifest_symbols': missing, 'ordinary_cache_objects_differing_from_snapshot': ordinary_drift,
        'tu_diagnoses': tu_diagnoses,
        'manifest_objects_missing_from_status': sorted(set(tus) - {r['obj'] for r in status['results']}),
        'other_reasons': dict(collections.Counter(r['classification_reason'] for r in out if r['class'] == 'OTHER')),
        'code_differs_also_missing_locator': sum(r['class'] == 'UNLOCATED_NO_LOCATOR' and not r.get('code_equal') for r in out)}
    return out, summary, controls


def rank(rows):
    bykey = collections.defaultdict(dict)
    descriptors = {}
    for r in rows:
        for b in r['blockers']:
            bykey[b['key']][r['id']] = r
            descriptors[b['key']] = {k: v for k, v in b.items() if k in ('kind', 'label', 'symbols')}
    out = []
    for key, mapping in bykey.items():
        affected = list(mapping.values())
        # Rows require all blockers. Code work has no reference-only unlock;
        # unknown identity cannot yet assert that a native equal body exists.
        ready = [r for r in affected if r.get('code_equal') and r.get('strict_unlock_eligible', True) and
                 len({b['key'] for b in r['blockers']}) == 1]
        units = {}
        for r in ready:
            units.setdefault(r.get('exclusive_choice_group', r['id']), r['size'])
        out.append({'key': key, **descriptors[key], 'module': affected[0]['module'],
            'affected_rows': len(affected), 'affected_bytes': sum(r['size'] for r in affected),
            'instruction_equal_rows': sum(bool(r.get('code_equal')) for r in affected),
            'sole_blocker_candidate_rows': len(ready),
            'unlock_rows_upper_bound': len(units), 'unlock_bytes_upper_bound': sum(units.values()),
            'conditional_rows': len(affected) - len(ready),
            'row_ids': sorted(mapping)})
    return sorted(out, key=lambda b: (-b['unlock_rows_upper_bound'], -b['unlock_bytes_upper_bound'],
                                     -b['affected_rows'], -b['affected_bytes'], b['key']))


def validate(rows, controls):
    out = []
    for c in controls:
        if 'Decode@' in c['id'] or 'cm_SetMasterPalette' in c['id'] or 'pal_GetPalette' in c['id']:
            out.append({'test': 'strict control', **c,
                'pass': c['cached_replay_agrees'] and c['in_accepted_ledger']})
    checks = [
        ('Client.exe', 'NetMgr.obj', '?ReallySendPacket@', 'UNLOCATED_NO_LOCATOR', False),
        ('Client.exe', 'NetMgr.obj', '?CheckUnguaranteedInternal@', 'UNLOCATED_NO_LOCATOR', False),
        ('Client.exe', 'ServerMgr.obj', '?sm_SetPortalFlags@@', 'UNLOCATED_NO_LOCATOR', False),
        ('Server.dll', 'de_objects.obj', '?MatMul@@', 'UNLOCATED_NO_LOCATOR', False),
        ('soft.ren', 'soft_gradients_affine.obj', '??0CGradientsAffine@@', 'BINDING_ONLY', True),
        ('soft.ren', 'soft_gradients_affine.obj', '?Init@CGradientsAffine@@', 'BINDING_ONLY', True),
        ('soft.ren', 'soft_gradients_perspective.obj', '??0CGradientsPerspective@@', 'BINDING_ONLY', True),
        ('soft.ren@sdk24.2a', 'soft_gradients_perspective.obj', '?SetupRoundingModifiers@', 'BINDING_ONLY', True),
        ('ima.dll', 'ima.obj', '?AddPlayList@', 'CODE_DIFFERS', False),
        # The SDK copy moved from d3d_clip.obj into the model-draw unit when the clipper twins were retired (2026-11-01).
        ('d3d.ren@sdk24.2a', 'd3d_model_draw.obj', '?d3d_CopyNoExtra@@', 'AMBIGUOUS_DUPLICATE', True),
        ('softsnd.dll', 'struct_bank.obj', '?sb_FreeAll@@', 'UNLOCATED_NO_NATIVE', None),
        ('Server.dll', 'MoveObject.obj', '?MatMul@@', 'OTHER', None),
    ]
    for mod, ob, prefix, want, equal in checks:
        found = [r for r in rows if r['module'] == mod and r['obj'] == ob and r['func'].startswith(prefix)]
        r = found[0] if len(found) == 1 else {}
        ok = r.get('class') == want and r.get('code_equal') == equal
        if prefix == '?ReallySendPacket@':
            ok = ok and r.get('comparison_rva') == '0x40290' and r.get('byte_comparison', {}).get('different_unmasked_bytes', 0) > 0
        if prefix == '?MatMul@@' and ob == 'de_objects.obj':
            ok = ok and r.get('byte_comparison', {}).get('different_unmasked_bytes') == 11 and r.get('byte_comparison', {}).get('first_unmasked_offset') == '0x1b'
        if prefix == '?AddPlayList@':
            ok = ok and r.get('byte_comparison', {}).get('different_unmasked_bytes') == 14
        out.append({'test': mod + ' ' + ob + ' ' + prefix, 'expected_class': want,
                    'actual_class': r.get('class'), 'pass': ok, 'row_id': r.get('id'),
                    'comparison': r.get('byte_comparison'), 'reason': r.get('classification_reason')})
    return out


FAMILY_ORDER = ('regalloc_only', 'reorder_only', 'reorder_regalloc', 'block_reorder', 'x87_operand_order')


PEER_IMAGE = {'Client.exe': 'Server.dll', 'Server.dll': 'Client.exe'}


def families(rows, images, ledgers=None):
    """Residual families of CODE_DIFFERS rows: compiler_kb symptoms of each cached object at its declared RVA.

    A family shared by several rows of one object (or one call delta shared across objects) points at a common
    cause (TU context, header form, unit shape) to investigate before per-function work. A row whose same object
    symbol is strict in the other engine image has a proven body there: its residue is image context (flags,
    conditionals, header ids), not the function's statements. Diagnostic only."""
    import compiler_kb
    summary, clusters, calls = collections.Counter(), collections.defaultdict(list), collections.Counter()
    peer, ledgers = collections.Counter(), ledgers or {}
    for r in rows:
        if r['class'] != 'CODE_DIFFERS':
            continue
        other = ledgers.get(PEER_IMAGE.get(r['module']), {})
        r['other_image_strict'] = ((r['obj'], r['qualified_symbol']) in other or (r['obj'], r['func']) in other)
        if r['other_image_strict']:
            peer[r['module'], 'rows'] += 1
            peer[r['module'], 'bytes'] += r['size'] or 0
        rva = integer(r.get('comparison_rva'))
        try:
            # object-qualified identities (obj!symbol) name the plain COFF symbol inside the cached object; size
            # None compares the native function's own extent (engine_functions.json), not our possibly shorter body
            s = compiler_kb.symptoms_for(r['module'], images[r['module']], str(ROOT / r['cached_object']),
                                         r['qualified_symbol'].split('!', 1)[-1], rva, None)
        except Exception as e:                              # a row we cannot decode stays visible as unmeasured
            s = {'error': type(e).__name__ + ': ' + str(e)[:160]}
        if not s:
            fam, keep = 'unmeasured', {'note': 'symbol or location missing in the cached object'}
        elif 'error' in s:
            fam, keep = 'unmeasured', s
        elif s.get('identical'):
            fam, keep = 'identical_instructions', {'tags': []}
        else:
            tags = s['tags']
            fam = next((t for t in FAMILY_ORDER if t in tags),
                       'size_differs' if 'size_differs' in tags else 'same_size_other')
            keep = {k: s.get(k) for k in ('tags', 'size_delta', 'native_insns', 'ours_insns', 'sib_swaps',
                                          'ours_only_calls', 'native_only_calls')}
            for c in s.get('ours_only_calls') or []:
                calls[(r['module'], 'ours', c)] += 1
            for c in s.get('native_only_calls') or []:
                calls[(r['module'], 'native', c)] += 1
        r['family'], r['symptoms'] = fam, keep
        summary[(r['module'], fam)] += 1
        clusters[(r['module'], r['obj'], fam)].append(r['id'])
    return {'other_image_strict': [{'module': m, 'rows': peer[m, 'rows'], 'bytes': peer[m, 'bytes']}
                                   for m in sorted({m for m, _ in peer})],
            'per_image': [{'module': m, 'family': f, 'rows': n,
                           'bytes': sum(x['size'] or 0 for x in rows if x['module'] == m and x.get('family') == f)}
                          for (m, f), n in sorted(summary.items())],
            'clusters': [{'module': m, 'object': o, 'family': f, 'rows': ids}
                         for (m, o, f), ids in sorted(clusters.items(), key=lambda kv: -len(kv[1])) if len(ids) > 1
                         and f not in ('size_differs', 'same_size_other', 'unmeasured')],
            'call_deltas': [{'module': m, 'side': side, 'callee': c, 'rows': n}
                            for (m, side, c), n in calls.most_common() if n > 2]}


def markdown(report):
    totals = collections.Counter(r['class'] for r in report['rows'])
    binding_bytes = sum(r['size'] for r in report['rows'] if r['class'] == 'BINDING_ONLY')
    binding_components = len({b['key'] for r in report['rows'] if r['class'] == 'BINDING_ONLY' for b in r['blockers']})
    shadow_rows = sum(r.get('strict_unlock_eligible') is False for r in report['rows'])
    locator_code = sum(r['class'] == 'UNLOCATED_NO_LOCATOR' and r.get('code_equal') is False for r in report['rows'])
    lines = ['# Blood II blocker census', '',
        'Diagnostic only. Run `python -B scripts/agent/census.py` to regenerate both outputs. '
        'No compilation, oracle mutation, verifier change, ledger publication, promotion, or acceptance is performed.', '',
        f"All {len(report['rows'])} non-strict rows across eight images are classified. "
        f"The binding-only frontier is {totals['BINDING_ONLY']} rows / {binding_bytes} B in {binding_components} "
        'same-object `.data1` / `cppeh1.0.3` target-conflict components. '
        f"{totals['CODE_DIFFERS']} rows have declared-location code differences; another {locator_code} "
        f"of {totals['UNLOCATED_NO_LOCATOR']} identified missing-locator rows also differ in code. "
        f"{shadow_rows} ambiguous owner rows already have a declared retained owner, so they offer zero new strict rows. "
        'The measured Blood II backlog differs substantially from the Hercules reference-only backlog.', '',
        '## Method', '',
        'All eight image result arrays are enumerated by `(image, object, symbol)`; strict means only '
        '`EXACT_MATCH` or `FUNCTION_MATCH_STRICT`. Counts/bytes below are emitted COFF rows/extents, including '
        'padding, duplicate copies, protected NOT_LINKED and IGNORED rows; they are not unique native function coverage.', '',
        'The ordinary object caches are `build/engine/<image>`, `build/renderer/<image>` and '
        '`build/drivers/<image>`. Promotion also retains clean snapshots under `build/agent/baseline/<digest>`. '
        'The census first selects a coherent retained baseline whose complete eight-image status equals all '
        'current reports, falling back to the ordinary caches only when no such snapshot exists. '
        'Only objects named by the status snapshot enter the replay, so old extra cache '
        'files do not contaminate the census. Manifests supply locators, owner names, absence and ignore declarations; '
        'library funclet layout and renderer symbol resolution follow the existing build scripts. '
        'The ledger uses the existing ledgercheck.stable_symbol identity for uniquely declared generated-name regexes. The unchanged '
        '`engverify.verify` is replayed sequentially against cached objects, with the existing driver wrappers. '
        'Every recorded row is compared for status, size, location, checks and problems; drift is OTHER and cannot '
        'enter a reference-only unlock count. Accepted TSV claims are cross-checked against the snapshot.', '',
        'CODE_DIFFERS reports differing non-relocation bytes and the first section-relative offset over the '
        'entire object extent at the declared RVA. Raw differences are also retained in JSON. BINDING_ONLY '
        'means equality outside COFF relocation fields plus a named failing verifier target check; '
        'masked equality grants no acceptance. AMBIGUOUS_DUPLICATE separates several byte locations from '
        'several possible retained COMDAT owners. A complete overlapping diagnostic search includes the tiny '
        'patterns skipped by objmatch and counts all hits (JSON lists the first 32). It never accepts a tiny match.', '',
        'For unlocated rows, candidate locations can come from a same-image ledger-backed strict body, an '
        'independent ledger-backed strict caller binding, an exact decorated inventory symbol, or the requested '
        '`codex-unlocated/REPORT.md` native review. Evidence is recorded per candidate. Missing-locator rows '
        'remain UNLOCATED_NO_LOCATOR even when their simultaneous code debt is nonzero. A native candidate '
        'is not an accepted locator. UNLOCATED_NO_NATIVE is restricted to an existing manifest/layout absence '
        'declaration with no complete pattern hit; it does not claim new proof of inlining or elimination. '
        'No-hit rows lacking that evidence are OTHER (native identity unresolved), never guessed NOT_LINKED.', '',
        '## Snapshot and validation', '',
        f"Input files hashed: {len(report['input_identities'])}. Inputs stable during run: {report['inputs_stable']}. "
        f"Runtime: {report['elapsed_seconds']:.2f} s. Rebuilds: 0. Gate: not run (diagnostic lane).", '',
        'Selected cache: `' + report['cache_selection']['root'] + '`. ' + report['cache_selection']['method'] + '.', '',
        '| Image | Strict rows / bytes, before = after snapshot | Cache replay drift | Ledger drift |',
        '|---|---:|---:|---:|']
    for m, s in report['images'].items():
        lines.append(f"| {m} | {s['strict_rows']} / {s['strict_bytes']} | {len(s['cached_replay_drift'])} | {len(s['ledger_status_drift'])} |")
    lines += ['', '"After" means this read-only census observed the same input hashes, not a fresh build or promoted result.', '',
        '| Validation | Result | Actual |', '|---|---|---|']
    for v in report['validation']:
        title = v.get('id', v['test']).replace('|', ' / ')
        detail = v.get('actual_class', v.get('status'))
        c = v.get('comparison')
        if c:
            detail += f"; {c['different_unmasked_bytes']} B differ, first {c['first_unmasked_offset']}"
        lines.append(f"| {title} | {'PASS' if v['pass'] else 'FAIL'} | {detail} |")
    lines += ['', '## Per-image classes', '', '| Image | Non-strict | ' + ' | '.join(CLASSES) + ' |',
              '|---|' + '---:|' * (len(CLASSES)+1)]
    for m, s in report['images'].items():
        lines.append('| ' + m + ' | ' + str(s['non_strict_rows']) + ' | ' + ' | '.join(
            f"{s['classes'][c]['rows']} / {s['classes'][c]['bytes']} B" for c in CLASSES) + ' |')
    lines += ['', 'Every cell is rows / object bytes. All non-strict rows, source identities, first differences, '
              'relocation symbols/owner objects and classification reasons are in `census.json`.', '',
              '## Top 30 blockers', '',
              'Sorted by sole-blocker instruction-equal unlock upper bound (rows, then bytes), then affected rows/bytes. '
              '"Unlock" is conditional on a correct evidence-backed resolution and a fresh strict gate; it is never '
        'an acceptance prediction. Ambiguous-location rows can expose further target checks once located. '
              'A retained-owner choice counts at most one row per competing owner group; '
              'other copies may need IGNORED rather than strict status. Copies whose retained owner is already '
              'declared have zero strict unlock. Affected rows include joint prerequisites '
              'and code debt, so summing blocker columns double-counts rows. Code work and unknown native identity '
              'have zero reference-only unlock. Missing locators with differing code also have zero immediate unlock.', '',
              '| # | Image | Blocker | Unlock ceiling rows / B | Affected rows / B |',
              '|---:|---|---|---:|---:|']
    for i, b in enumerate(report['ranking'][:30], 1):
        lines.append(f"| {i} | {b['module']} | {b['kind']}: `{b['label']}` | "
                     f"{b['unlock_rows_upper_bound']} / {b['unlock_bytes_upper_bound']} | {b['affected_rows']} / {b['affected_bytes']} |")
    lines += ['', 'Binding-target definitions (the JSON retains every check and conflict set):', '',
              '| Image | Conflicting symbols | Object section definitions | Native bases |',
              '|---|---|---|---|']
    seen = set()
    for r in report['rows']:
        if r['class'] != 'BINDING_ONLY':
            continue
        for b in r['blockers']:
            if b['key'] in seen:
                continue
            seen.add(b['key'])
            defs = '; '.join(n + ': ' + ', '.join(f"{d['obj']} {d['section']}+{hex(d['symbol_offset'])}"
                for d in ds) for n, ds in b.get('owner_definitions', {}).items())
            bases = sorted({a for xs in b.get('conflicting_bindings', {}).values() for a in xs})
            lines.append(f"| {r['module']} | {' / '.join(b['symbols'])} | {defs} | {', '.join(bases)} |")
    lines += ['', 'The current `.data1` / `cppeh1.0.3` pairs are aliases at section offset zero. '
              'A reviewed identity/ownership resolution is still required; this tool adds no alias rule to verification.', '',
              'Secondary locator queue (joint code/location debt except the tiny visit_pvs rows):', '',
              '| Image | Missing-locator TU | Affected rows / bytes | Locator-only unlock ceiling |',
              '|---|---|---:|---:|']
    for b in sorted((b for b in report['ranking'] if b['kind'] == 'locator'),
                    key=lambda b: (-b['affected_rows'], -b['affected_bytes'], b['key']))[:10]:
        lines.append(f"| {b['module']} | {b['label']} | {b['affected_rows']} / {b['affected_bytes']} | {b['unlock_rows_upper_bound']} |")
    lines += ['', '## TU diagnoses and limitations', '']
    for m, s in report['images'].items():
        reasons = '; '.join(f'{n} x {r}' for r, n in s['other_reasons'].items()) or 'none'
        lines.append(f"- **{m}:** {s['code_differs_also_missing_locator']} identified missing-locator rows also differ in code. "
                     f"{len(s['ordinary_cache_objects_differing_from_snapshot'])} ordinary cache object hashes differ from the selected baseline "
                     f"(including COFF metadata differences). OTHER: {reasons}.")
    lines += ['', '| Image | TU (largest non-strict extents) | Rows / bytes | Classes | First measured code residue |',
              '|---|---|---:|---|---|']
    for m, s in report['images'].items():
        for t in sorted(s['tu_diagnoses'], key=lambda t: (-t['bytes'], t['object']))[:3]:
            d = t['differences'][0] if t['differences'] else None
            residue = (f"`{d['symbol']}`: {d['different_unmasked_bytes']} B, +{d['first_unmasked_offset']}" if d else 'none / not located')
            cats = ', '.join(f'{c}={n}' for c, n in sorted(t['classes'].items()))
            lines.append(f"| {m} | {t['object']} | {t['rows']} / {t['bytes']} | {cats} | {residue} |")
    fam = report.get('families')
    if fam:
        lines += ['', '## Residual families (CODE_DIFFERS)', '',
                  'compiler_kb symptoms of each cached object against the native bytes at its declared RVA. '
                  '`regalloc_only` = same instructions up to registers; `reorder_only` = same instructions in another '
                  'order; `reorder_regalloc` = both. Several rows of one object in one family, or one call delta across '
                  'many rows, suggest a shared cause (TU context, header form, unit shape): investigate that first. '
                  'Call names come from the atlas and can be wrong; verify a call delta before trusting it.', '',
                  '| Image | Family | Rows | Bytes |', '|---|---|---:|---:|']
        lines += [f"| {f['module']} | {f['family']} | {f['rows']} | {f['bytes']} |" for f in fam['per_image']]
        lines += ['', 'Rows whose same object symbol is strict in the other engine image (the body is proven there; '
                  'the residue is image context):', '', '| Image | Rows | Bytes |', '|---|---:|---:|']
        lines += [f"| {p['module']} | {p['rows']} | {p['bytes']} |" for p in fam.get('other_image_strict', [])]
        lines += ['', '| Image | Object | Family | Rows |', '|---|---|---|---:|']
        lines += [f"| {c['module']} | {c['object']} | {c['family']} | {len(c['rows'])} |" for c in fam['clusters'][:25]]
        lines += ['', '| Image | Only in | Callee | Rows |', '|---|---|---|---:|']
        lines += [f"| {c['module']} | {c['side']} | `{c['callee']}` | {c['rows']} |" for c in fam['call_deltas'][:25]]
    skipped_absent = [r for r in report['rows'] if r['recorded_status'] == 'NOT_LINKED' and r.get('pattern_hit_count')]
    if skipped_absent:
        lines += ['', 'Tiny-pattern diagnostic: these recorded NOT_LINKED rows have byte occurrences that '
                  'the verifier search skips. Generic occurrences do not establish a linked native counterpart; '
                  'the census records OTHER and leaves protected declarations unchanged.', '',
                  '| Image / object / symbol | Diagnostic hits |', '|---|---:|']
        for r in skipped_absent:
            lines.append(f"| {r['module']} / {r['obj']} / `{r['func']}` | {r['pattern_hit_count']} |")
    lines += ['', 'Hypothesis: a Hercules-like backlog of instruction-equal binding failures would appear as '
        'BINDING_ONLY with shared target components. Prediction: replayed equality and repeated failed target '
        'checks dominate the ranking. Falsifier: measured non-relocation differences or unresolved native '
        'identity dominate. The observed class table is the discriminator; no source/compiler family was tested.', '',
        'No source winner or promotion receipt exists; the deliverable is this classifier and its reproducible '
        'diagnostic snapshot. The coordinator owns any locator/owner integration and the unchanged promotion gate. '
        'Native size claims from the older unlocated report remain reviewed candidates; byte comparisons deliberately '
        'use the full current object extent, so a larger candidate may read into following native alignment/code. '
        'No-hit/unknown cases need identity research before source work or NOT_LINKED decisions. '
        'Input hashes detect concurrent changes, but cached-object replay does not prove that current sources '
        'and headers generated those objects. Only a clean build/gate establishes that.', '']
    return '\n'.join(lines)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--output', type=Path, default=LANE / 'census.json')
    ap.add_argument('--report', type=Path, default=LANE / 'REPORT.md')
    args = ap.parse_args()
    for p in (args.output, args.report):
        if not p.resolve().is_relative_to(LANE.resolve()):
            ap.error('all output must remain under build/census/')
    start = time.monotonic()
    read(Path(__file__))
    for p in ('scripts/engverify.py', 'scripts/objmatch.py', 'scripts/coff.py',
              'scripts/build_engine.py', 'scripts/build_renderer.py', 'scripts/build_drivers.py',
              'scripts/suites.py', 'scripts/deltaclass.py', 'scripts/ledgercheck.py', 'scripts/agent/evidence.py'):
        read(ROOT / p)
    inventory = load(ROOT / 'analysis/engine_functions.json')['functions']
    reviewed = ROOT / 'candidates/codex-unlocated/REPORT.md'
    review_available = reviewed.exists()
    if review_available:
        read(reviewed)
    ledgers = {}
    for p in sorted((ROOT / 'recon/state').glob('*.tsv')):
        ls = list(csv.DictReader(io.StringIO(read(p).decode('utf-8-sig')), delimiter='\t'))
        ledgers[p.stem] = {(r['object'], r['symbol']): r for r in ls}
    engverify.ROOT = str(suites.oracle_root())
    rows, images, controls, image_paths = [], {}, [], {}
    all_status, suite_status = {}, {}
    for suite in ('engine', 'renderer', 'drivers'):
        suite_status[suite] = load(ROOT / 'analysis' / (suite + '_recon_status.json'))
        all_status.update(suite_status[suite])
    snapshot, cache_selection = cached_snapshot(all_status)
    print('Selected cache: ' + cache_selection['root'], flush=True)
    for suite in ('engine', 'renderer', 'drivers'):
        status = suite_status[suite]
        man = manifest(suite)
        for mod, cfg in man['modules'].items():
            print('Classifying ' + mod + ' (cached objects, no build)...', flush=True)
            more, summary, ctrl = classify_image(suite, mod, cfg, status[mod], man, inventory,
                                                ledgers.get(mod, {}), review_available, snapshot)
            rows.extend(more)
            images[mod] = summary
            image_paths[mod] = suites.input_path(cfg['image'])
            controls.extend(ctrl)
            print(f"  {len(more)} non-strict; {len(summary['cached_replay_drift'])} replay drift", flush=True)
    changed = [relpath(p) for p, v in IDENTITIES.items() if hashlib.sha256(Path(p).read_bytes()).hexdigest() != v['sha256']]
    validation = validate(rows, controls)
    residual_families = families(rows, image_paths, {m: set(v) for m, v in ledgers.items()})
    report = {'schema': 'blood2-blocker-census-v1',
        'scope': 'Diagnostic only. No acceptance, build, source or oracle mutation.',
        'rows': rows, 'images': images, 'ranking': rank(rows), 'validation': validation,
        'families': residual_families,
        'strict_controls': controls, 'inputs_stable': not changed, 'changed_inputs': changed,
        'cache_selection': cache_selection,
        'input_identities': {relpath(p): v for p, v in IDENTITIES.items()},
        'elapsed_seconds': round(time.monotonic() - start, 2)}
    report['snapshot_consistent'] = not changed and not any(
        s['cached_replay_drift'] or s['ledger_status_drift'] or s['object_errors'] for s in images.values())
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=1) + '\n', encoding='utf-8')
    args.report.write_text(markdown(report), encoding='utf-8')
    print(f"{len(rows)} non-strict rows; {sum(v['pass'] for v in validation)}/{len(validation)} validation checks pass")
    print('Output: ' + relpath(args.output) + ', ' + relpath(args.report))
    return 0 if report['snapshot_consistent'] and all(v['pass'] for v in validation) else 1


if __name__ == '__main__':
    raise SystemExit(main())
