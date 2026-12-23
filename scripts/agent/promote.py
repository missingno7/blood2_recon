"""Journaled ordinary-source promotion: ledger + fresh baseline, strict peers, clean reproducibility."""
import argparse, contextlib, json, os, shutil, sys, tempfile
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agentlib as A
import scratch as S
import evidence as E
import discarded
import ledgercheck
from correction import section as correction_section
import transaction as T
import knowledge as K
from search import (parse_rvas, with_rvas, prepare_candidate, region_feedback, failure_summary,
                    review_changes, review_images, write_review)


def normalized_object(path):
    import coff, struct, collections
    p = Path(path)
    data = bytearray(p.read_bytes())
    data[4:8] = b'\0' * 4
    o = coff.CoffObj(data)
    for sec in o.sections:
        if sec['name'] == '.comment' and p.parents[2].name == 'build':
            # ICL records the command line in .comment, including the scratch root.
            # Normalize only that literal root, leaving every other byte checked.
            lo, hi = sec['ptr'], sec['ptr'] + sec['size']
            raw = bytes(data[lo:hi])
            for root in (str(p.parents[3]), p.parents[3].as_posix()):
                # ICL 2.4 can truncate its command record in the middle of the root.
                for length in range(len(root),len(str(p.parents[3].parent))+1,-1):
                    prefix=root[:length].encode()
                    raw=raw.replace(prefix,b'@'*length)
            data[lo:hi] = raw
    aliases={s['name']:ledgercheck.stable_symbol(p.parent.name,p.name,s['name']) for s in o.symbols}
    counts=collections.Counter(aliases.values())
    _,_,_,symptr,nsym,_,_=struct.unpack_from('<HHIIIHH',data)
    strptr=symptr+nsym*18
    for sym in o.symbols:
        name=sym['name']; alias=aliases[name]
        if name==alias: continue
        if counts[alias]!=1: raise RuntimeError('Non-unique generated object symbol: '+alias)
        offset=symptr+sym['index']*18
        if data[offset:offset+4]==b'\0'*4:
            offset=strptr+struct.unpack_from('<I',data,offset+4)[0]
        token=(A.sha(alias.encode())*((len(name)+63)//64)).encode()[:len(name)]
        data[offset:offset+len(name)]=token
    return data


def object_identity(path):
    return A.sha(normalized_object(path))


def same_object(a, b):
    return normalized_object(a) == normalized_object(b)


def reproducibility_status(status):
    """Canonical build facts, allowing only observed size/problem drift on UNPROVEN rows.

    ICL 2.4 can choose a different code-generation result for an unproven function when the
    otherwise identical scratch tree has a different path. Keep all row statuses, every other
    row field, module-level binding/conflict/vtable details, and the complete facts for strict
    and protected rows. A row's size and free-text mismatch description are not proof facts when
    its status is UNPROVEN; strict verification is still rerun independently in both builds.
    """
    out = ledgercheck.canonical_status(status)
    for detail in out.values():
        for row in detail.get('results', []):
            if row.get('status') == 'UNPROVEN':
                row.pop('size', None)
                row.pop('problems', None)
    return out


def same_object_inventory(a, b):
    """Require identical module/object names while allowing unproven function codegen drift."""
    return {m: set(v) for m, v in a.items()} == {m: set(v) for m, v in b.items()}


def retain_refusal(reason, inputs=None, **roots):
    """Keep the exact refused sources, manifests, objects and verifier statuses for diagnosis.

    This runs only on refusal and changes no verification or publication decision.
    Original scratch path spellings are recorded because copied COFF metadata keeps them.
    """
    try:
        parent = A.AGENT / 'refusals'
        parent.mkdir(parents=True, exist_ok=True)
        dest = Path(tempfile.mkdtemp(prefix='gate-', dir=parent))
        roots = {label: Path(root) for label, root in roots.items()}
        (dest / 'roots.json').write_text(json.dumps({k: str(v) for k, v in roots.items()}, indent=2))
        (dest / 'reason.txt').write_text(reason)
        if inputs is not None:
            (dest / 'inputs.json').write_text(json.dumps(inputs, indent=2))
        for label, root in roots.items():
            shutil.copytree(root, dest / label)
        return str(dest)
    except OSError as error:
        return 'diagnostic capture failed: %s' % error


def vtable_full(v):
    """Located at one address, and every slot points at the verified address of its function."""
    return bool(v and isinstance(v['rva'], str) and v['slots'] and all(x[3] for x in v['slots']))


def vtable_renamed(name, v, old, new):
    """The class of a verified vtable got another name: NAME is gone from the candidate's vtables NEW, and exactly one name the
    baseline (OLD) does not know is fully verified at the same address with the same number of slots and the same targets."""
    places = lambda x: (x['rva'], [(s[0], s[2]) for s in x['slots']])
    return name not in new and sum(n not in old and vtable_full(w) and places(w) == places(v) for n, w in new.items()) == 1


def protect(base, cand, fn):
    """Refusal reasons for strict/NOT_LINKED/IGNORED regressions, vtables and binding conflicts."""
    bad = []
    me = (fn.get('obj'), fn.get('symbol'))
    current = ledgercheck.rows(cand)
    for mod in base:
        b, c = S.rows(base, mod), S.rows(cand, mod)
        for k, r in b.items():
            if k == me:
                continue
            st = r['status']
            # Accepted rows resolve reviewed identity corrections; NOT_LINKED/IGNORED rows a reviewed delta moved
            # resolve only with exactly the same status, RVA and size (ledgercheck.kept_key).
            resolved = (ledgercheck.proof_key if st in A.STRICT else ledgercheck.kept_key)((mod, *k), r, current)
            cr = c.get(resolved[1:])
            cst = cr['status'] if cr else 'MISSING'
            if st in A.STRICT and A.RANK.get(cst, 0) < A.RANK[st]:
                bad.append('%s %s!%s: %s -> %s' % (mod, k[0], k[1], st, cst))
            elif st in ('NOT_LINKED', 'IGNORED') and cst != st:
                bad.append('%s %s!%s: %s -> %s' % (mod, k[0], k[1], st, cst))
        vb = {v['vtable']: v for v in base[mod].get('vtables', [])}
        vc = {v['vtable']: v for v in cand.get(mod, {}).get('vtables', [])}
        for name, v in vb.items():
            if vtable_full(v) and not vtable_full(vc.get(name)) and not vtable_renamed(name, v, vb, vc):
                bad.append('%s vtable %s no longer fully verified' % (mod, name))
        new_conf = set(cand.get(mod, {}).get('conflicts', {})) - set(base[mod].get('conflicts', {}))
        if new_conf:
            bad.append('%s new binding conflicts: %s' % (mod, sorted(new_conf)[:8]))
    return bad


def target_gate(base, cand, fn):
    if fn.get('kind') in ('TU','cluster'):
        objects = {A.tu_obj(t) for t in fn['tus']}
        gained,weakened,per = [],[],{}
        current = ledgercheck.rows(cand)
        for mod in fn['modules']:
            old,new = S.rows(base,mod),S.rows(cand,mod)
            resolved = {k:(ledgercheck.proof_key if r['status'] in A.STRICT else ledgercheck.kept_key)((mod,*k),r,current)[1:]
                        for k,r in old.items()}
            corrections = {v for k,v in resolved.items() if k != v}
            gains = [k for k,r in new.items() if k[0] in objects and k not in corrections and r['status'] in A.STRICT and
                     A.RANK.get(r['status'],0)>A.RANK.get(old.get(k,{}).get('status'),0)]
            losses = [k for k,r in old.items() if k[0] in objects and
                      (r['status'] in A.STRICT and A.RANK.get(new.get(resolved[k],{}).get('status'),0)<A.RANK[r['status']] or
                       r['status'] in ('IGNORED','NOT_LINKED') and new.get(resolved[k],{}).get('status')!=r['status'])]
            per[mod] = {'gains':[o+'!'+s for o,s in gains],'losses':[o+'!'+s for o,s in losses]}
            if gains: gained.append(mod)
            if losses: weakened.append(mod)
        return gained,weakened,per
    gained, weakened, per = [], [], {}
    for mod in fn['modules']:
        b = E.result_row(base, mod, fn['obj'], fn['symbol'])
        c = E.result_row(cand, mod, fn['obj'], fn['symbol'])
        bs, cs = (b or {}).get('status', 'MISSING'), (c or {}).get('status', 'MISSING')
        per[mod] = {'baseline': bs, 'candidate': cs, 'problems': (c or {}).get('problems', [])[:4]}
        if cs in A.STRICT and bs not in A.STRICT:
            gained.append(mod)
        if bs in A.RANK and A.RANK.get(cs, 0) < A.RANK[bs] or bs in ('NOT_LINKED', 'IGNORED') and cs != bs:
            weakened.append(mod)
    return gained, weakened, per


def strict_bodies(root, man, fn, status, files):
    """{(rel, symbol): body text} of baseline-strict functions of FUNC's object locatable in FILES."""
    out = {}
    syms = {k[1] for mod in fn['modules'] for k in S.strict_set(status, mod) if k[0] == fn['obj']} - {fn['symbol']}
    for rel in files:
        text = (Path(root) / rel).read_bytes().decode('latin-1')
        for s in syms:
            sp = A.function_spans(text, s)
            if len(sp) == 1:
                out[(rel, s)] = text[sp[0][0]:sp[0][1]]
    return out


def emitted_target(sym, fn):
    """Refuse a manifest key that differs from the emitted (decorated) status symbol before any build: such a
    target is MISSING in baseline and candidate and costs a full gate run. A symbol with no similar status row
    is allowed (a newly written function appears only in the candidate)."""
    if not A.STATUS.exists():
        return
    status = json.loads(A.STATUS.read_text(encoding='utf-8'))
    names = {n for m in fn['modules'] for r in (status.get(m) or {}).get('results', [])
             for n in (r.get('func'), r.get('qfunc')) if n}
    if sym in names:
        return
    near = sorted(n for n in names if n.split('!', 1)[-1].startswith('?' + sym + '@'))
    if near:
        raise ValueError('Target %s is not an emitted status symbol; use the decorated name: %s'
                         % (sym, ', '.join(near[:3])))


def manifest_bytes(man_new):
    return A.MANIFEST.read_bytes(), (json.dumps(man_new, indent=1) + '\n').encode()


def promote_inventory(path, verify_only, allow_neutral, failpoint):
    """Publish only inventory overrides and their evidence under the promotion lock."""
    from correction import stage_inventory

    if not allow_neutral:
        raise ValueError('Inventory-only corrections need --allow-neutral')
    inputs = A.canonical_inputs()
    status_paths = [A.ROOT / 'analysis' / (s + '_recon_status.json') for s in A.suites.SUITES]
    before = {p: p.read_bytes() if p.exists() else None for p in status_paths}
    current = {m: rows for data in before.values() if data is not None for m, rows in json.loads(data).items()}
    ledger = ledgercheck.load(A.ROOT)
    raw, value, changes, proofs = stage_inventory(path, ledger, current)
    identity = A.sha(raw)
    record = A.suites.correction_path(A.SUITE, identity + '.json', A.ROOT)
    report = {
        'scope': 'native inventory', 'kind': 'inventory-only', 'tus': [], 'row_changes': [],
        'strict_rows': {m: len(rows) for m, rows in ledger['images'].items()},
        'correction': {'record': record, 'sha256': identity, 'content': value, 'proofs': proofs,
                       'inputs_sha256': A.inputs_digest(inputs), 'outputs': {rel: A.sha(new) for rel, _, new in changes}},
        'publish': [rel for rel, _, _ in changes] + [record],
    }
    if (A.ROOT / record).exists():
        raise RuntimeError('Correction record already exists: ' + record)
    changes.append((record, None, (json.dumps(report, indent=1) + '\n').encode()))
    if A.changed_inputs(inputs, A.canonical_inputs()) or any(
            (p.read_bytes() if p.exists() else None) != data for p, data in before.items()):
        raise RuntimeError('Canonical inputs changed during inventory correction')
    kind = 'promotion-check' if verify_only else 'promotion'
    if verify_only:
        report['result'] = 'Inventory correction check passed. Canonical files are unchanged.'
    else:
        T.publish(changes, failpoint=failpoint)
        report['result'] = 'Published inventory correction ' + identity
    receipt = K.write_receipt({'version': 1, 'kind': kind, 'report': report})
    report['result_file'] = str(receipt)
    review = {'variant': Path(path).stem, 'protected': 'unchanged',
              'images': {m: {'gains': 0, 'losses': 0} for m in ledger['images']}}
    report['review_card'] = str(write_review(receipt, report['scope'], [review]))
    return report


def game_shared_sources(*roots):
    import mktree
    return {source for root in roots for source in mktree.shared_headers(root).values()}


def promote(func, winner, patch=False, tu_hint=None, rvas=None, verify_only=False, pin_rev=None, failpoint=None, log=print, allow_neutral=False, cluster=None, delta=None, correction=None):
    A.ensure_consistent()
    if A.RECOVERY_LOCK.exists():
        raise RuntimeError('Promotion recovery in progress')
    with A.exclusive(A.LOCK), contextlib.ExitStack() as gate:
        if A.RECOVERY_LOCK.exists():
            raise RuntimeError('Promotion recovery in progress')
        if correction and not (tu_hint or cluster):
            if func or winner or patch or rvas or pin_rev or delta:
                raise ValueError('Inventory-only corrections take no candidate or other delta options')
            return promote_inventory(correction, verify_only, allow_neutral, failpoint)
        inputs = A.canonical_inputs(pin_rev)
        status_before = A.STATUS.read_bytes() if A.STATUS.exists() else None
        man = A.manifest()
        scope = A.resolve_scope(func,tu_hint,cluster)
        region = scope['kind'] != 'function'
        if delta and not region: raise ValueError('A manifest delta needs a --tu/--cluster region scope')
        # A reviewed TU structure change: what the candidate/reproduction trees build and what is published with them.
        if correction and (not region or delta or pin_rev or func or rvas):
            raise ValueError('Corrections need a region, current proof tools and no other delta or --rva')
        unit = A.load_delta(correction, correction=True) if correction else A.load_delta(delta) if delta else None
        moves = A.delta_moves(unit, ledgercheck.load()) if delta else {}
        if unit:
            scope = A.delta_scope(scope, unit)
            gate.enter_context(ledgercheck.reviewed_moves(moves))
        fn = scope if region else scope['functions'][0]
        tu = scope['tus'][0]
        sym = scope['id'] if region else fn['symbol']
        if region and rvas: raise ValueError('Region location evidence needs a reviewed manifest edit; use FUNC --rva')
        if not region:
            emitted_target(sym, fn)
        rv = {} if region else parse_rvas(rvas,fn)
        for module, address in rv.items():
            if A.locator_rva(tu, module, sym) not in (None, address) or any(
                    A.symbol_matches(name, sym) for field in ('not_linked', 'ignore')
                    for name in tu.get(field, {}).get(module, [])):
                raise ValueError('Replacing an existing manifest fact requires --correction')
        cand_man = unit['manifest'] if unit else man if region else with_rvas(man,tu,sym,rv)[0]
        report = {'scope':scope['id'],'kind':scope['kind'],'function':sym,'tus':[A.tu_key(t) for t in scope['tus']]}

        # Stage and validate the submission under the promotion lock before any compiler runs.
        croot = gate.enter_context(S.tree(man=cand_man, overrides=unit and unit['files'], label='accept-cand'))
        if unit:
            A.delta_tree(croot, unit)
        private = A.private_files_many(croot, cand_man, scope['tus'])
        files, submission, _, _ = prepare_candidate(croot, cand_man if region else man, scope, winner, patch, unit)
        if correction:
            from correction import Review, check_submission
            check_submission(unit, submission, scope, patch)

        # 1. fresh clean baseline
        with S.tree(label='accept-base') as broot:
            B = S.build(broot, pin_rev=pin_rev)
            if B['rc']:
                raise RuntimeError('Canonical baseline does not build cleanly (rc %s); refusing:\n%s' % (B['rc'], failure_summary(B['log'])))
            ledger = ledgercheck.load()
            obligations = ledgercheck.expand(ledger)
            audit = None
            if correction:
                audit = Review(unit, submission, ledger, B, man)
                obligations = audit.unchanged(obligations)
            bad = ledgercheck.compare(obligations, B['status'])
            if bad:
                retained = retain_refusal('baseline-ledger', inputs=inputs, baseline=broot)
                raise RuntimeError('Fresh baseline does not reproduce the strict ledger:\n' + '\n'.join(bad[:20]) + '\nRefusal evidence: ' + retained)
            report['baseline'] = {m: E.module_counts(B['status'], m) for m in B['status']}
            if unit:
                kept = A.delta_kept(unit, B['status']) if delta else {}
                gate.enter_context(ledgercheck.reviewed_moves({}, kept))
                report['manifest_delta'] = A.delta_record(unit, moves, kept)

            # Shared/created headers: gains and losses are counted over every consumer TU (all suites); the
            # strict-peer, NOT_LINKED/IGNORED, vtable and conflict protections below are image-wide anyway.
            shared = sorted(set(files) - private)
            if shared:
                consumers = A.affected_tus(croot, shared)
                report['shared_headers'] = shared
                report['affected_tus'] = [A.tu_key(t) for t in consumers]
                if region:
                    tus = list(scope['tus']) + [t for t in consumers if t not in scope['tus']]
                    fn = dict(fn, tus=tus, modules={m: {} for t in tus for m in t['modules']})
            plain = dict(files)
            publish = dict(files)
            if unit:
                plain.update(unit['files'])
                publish.update(unit['files'])
                publish.update(dict.fromkeys(unit['deleted']))
            if any(not r.startswith(A.suites.source_prefixes(A.ROOT)) for r in publish):
                raise RuntimeError('Candidate edits outside ordinary reconstructed source trees')
            if rv or unit:
                publish[A.MANIFEST.relative_to(A.ROOT).as_posix()] = manifest_bytes(cand_man)[1]
                # Driver fragments are merged for experiments; publication must not duplicate them.
                for p in A.suites.manifest_paths(A.SUITE, A.ROOT):
                    if p != A.MANIFEST: publish[p.relative_to(A.ROOT).as_posix()] = None
            # 3. clean candidate build
            C = S.build(croot, pin_rev=pin_rev)
            if C['rc']:
                raise RuntimeError('Candidate tree does not build cleanly:\n%s' % failure_summary(C['log']))
            if unit: A.delta_inert(unit, C['status'])         # a locator of no emitted row does nothing: refuse before the repro build
            gained, weakened, per = target_gate(B['status'], C['status'], fn)
            report['target'] = per
            protected = B['status']
            listed = discarded.load()
            if audit:
                report['row_changes'] = audit.transitions(C)
                proofs = audit.check(C)
                listed += [dict(zip(discarded.COLUMNS, (*p['key'], *map(str, p['covered']), op['accepted'][0], p['linked_object'],
                                                        unit['identity'], op['reason'])))
                           for op, p in zip(audit.ops, proofs) if p.get('status') == 'DIVERGENT_DISCARDED_COPY']
                protected = audit.unchanged(B['status'])
                # Keep raw departures and arrivals in row_changes. Relabelling an
                # existing strict extent is not a target gain.
                for op in audit.ops:
                    old, new = op['old'], op['new']
                    folded = (op['module'], new['object'], new['symbol']) in audit.folds
                    if folded or op['accepted'] and op['accepted'] == new['row']:
                        label = new['object'] + '!' + new['symbol']
                        counts = per[op['module']]
                        if label in counts['gains']:
                            counts['gains'].remove(label)
                            counts.setdefault('folded' if folded else 'reidentified', []).append(label)
                        if folded and label in counts['losses']:
                            counts['losses'].remove(label)  # IGNORED departure is explicit in row_changes
                gained = [m for m in gained if per[m]['gains']]
            if weakened and not audit:
                retained = retain_refusal('target-weakens', inputs=inputs, baseline=broot, candidate=croot)
                raise RuntimeError('Target weakens in %s: %s\nRefusal evidence: %s' % (weakened, per, retained))
            if not gained and not allow_neutral:
                raise RuntimeError('Target gains strictness in no module: %s' % per)
            bad = protect(protected, C['status'], fn) + ledgercheck.compare(obligations, C['status'])
            if bad:
                retained = retain_refusal('strict-peers', inputs=inputs, baseline=broot, candidate=croot)
                raise RuntimeError('Strict peers regressed:\n  ' + '\n  '.join(bad[:20]) + '\nRefusal evidence: ' + retained)
            # A listed copy that differs must still be one that the linker discards, whatever this change was.
            checked = discarded.verify(C, listed, correction_section)
            listed = discarded.current(listed, checked)
            if checked:
                report['discarded_copies'] = checked
            report['peer_gains'] = {m: S.peer_delta(B['status'], C['status'], m)[0] for m in C['status']}
            if region and not audit:
                report['region_feedback'] = region_feedback(C,B,scope)[0]

            # 4. reproducibility from the stored form, independent clean tree
            overrides = dict(plain)
            with S.tree(man=cand_man, overrides=overrides, label='accept-repro') as rroot:
                if unit:
                    A.delta_retire(rroot, unit)
                    A.delta_tree(rroot, unit)
                for rel, new in plain.items():
                    if (rroot / rel).read_bytes() != new:
                        raise RuntimeError('Stored form of %s differs from the verified text' % rel)
                R = S.build(rroot, pin_rev=pin_rev)
                if R['rc'] or reproducibility_status(R['status']) != reproducibility_status(C['status']):
                    retained = retain_refusal('stored-reproduction', inputs=inputs, baseline=broot, candidate=croot, reproduction=rroot)
                    raise RuntimeError('Strict/protected facts or row statuses are not reproducible from a clean stored-form tree\nRefusal evidence: ' + retained)
                if not same_object_inventory(C['objects'], R['objects']):
                    retained = retain_refusal('object-inventory', inputs=inputs, baseline=broot, candidate=croot, reproduction=rroot)
                    raise RuntimeError('Object inventory differs between clean candidate builds\nRefusal evidence: ' + retained)
                if audit:
                    if audit.check(R) != proofs or audit.transitions(R) != report['row_changes']:
                        raise RuntimeError('Correction transitions differ in stored reproduction')
                    report['correction'] = {
                        'proofs': proofs,
                        'inputs_sha256': A.inputs_digest(inputs),
                        'builds': [{'compiled': len(x['compiled']), 'cache': x['cache'],
                                    'proof_sha256': A.digest(reproducibility_status(x['status']))}
                                   for x in (B, C, R)],
                        'after': {m: E.module_counts(C['status'], m) for m in C['status']},
                        'outputs': {p: A.sha(v) for p, v in publish.items() if v is not None}}

            # 5. headers that the game modules share: their linked images must not change
            game = sorted(set(publish) & game_shared_sources(broot, croot))
            if game:
                import library_gate
                bad = library_gate.game_guard(library_gate.game_build(broot), library_gate.game_build(croot))
                if bad:
                    raise RuntimeError('Shared game header changes the game modules: ' + str(bad[:20]))
                report['game_modules'] = {'shared_headers': game, 'images': 'unchanged except timestamps'}

            # 6. publish
            changed = A.changed_inputs(inputs, A.canonical_inputs(pin_rev))
            if changed:
                raise RuntimeError('Canonical inputs changed during acceptance: %s' % changed[:8])
            if (A.STATUS.read_bytes() if A.STATUS.exists() else None) != status_before:
                raise RuntimeError('analysis/engine_recon_status.json changed during acceptance')
            for suite in A.suites.SUITES:
                ledger = ledgercheck.updated(ledger, C['status'], suite, croot)
            sources = dict(publish)
            publish.update(ledgercheck.state_files(ledger))
            if listed != discarded.load():
                publish[discarded.TABLE] = discarded.text(listed)
            if audit:
                # The evidence and the exact changes belong to the same rollback journal as the ledger.
                record = A.suites.correction_path(A.SUITE, unit['identity'] + '.json', A.ROOT)
                report['correction']['record'] = record
                publish[record] = (json.dumps({k: report[k] for k in ('manifest_delta', 'row_changes', 'correction')},
                                              indent=1) + '\n').encode()
            changes = []
            for rel, new in sorted(publish.items()):
                p = A.ROOT / rel
                old = p.read_bytes() if p.exists() else None
                if audit and rel == record and old is not None:
                    raise RuntimeError('Correction record already exists: ' + record)
                if old != new:
                    changes.append((rel, old, new))
            for suite in A.suites.SUITES:
                rel = 'analysis/' + suite + '_recon_status.json'
                p = A.ROOT / rel
                mods = A.suites.manifest(suite, croot)['modules']
                detail = {m:v for m,v in C['status'].items() if m in mods}
                changes.append((rel, p.read_bytes() if p.exists() else None, json.dumps(detail, indent=1).encode()))
            report['publish'] = [c[0] for c in changes]
            report['verdict'] = {'gained_in': gained, 'per_module': per}
            review = {'variant': Path(winner).stem, 'changes': review_changes(sources),
                      'images': review_images(B['status'], C['status'], C['status']), 'protected': 'passed'}
            if audit:
                withdrawn = [change for change in report['row_changes'] if change['accepted'] and
                             (not change['candidate'] or change['candidate'][0] not in A.STRICT)]
                review['protected'] = 'passed with correction %s (%d accepted keys withdrawn or replaced)' % (
                    unit['identity'], len(withdrawn))
                for proof in proofs:
                    if 'fold' in proof:
                        review['protected'] += ('\n\nFolded `%s` onto the retained %s (%d bytes). '
                                                'Zero additional image bytes.' %
                                                ('!'.join(proof['key']), *proof['fold']['extent']))
                    if proof.get('status') == 'DIVERGENT_DISCARDED_COPY':
                        review['protected'] += ('\n\nThe discarded copy `%s` differs now and is no longer counted as strict. The '
                                                'linked program has the exact copy of `%s`. %s lists it.' %
                                                ('!'.join(proof['key']), proof['linked_object'], discarded.TABLE))
                    if proof.get('status') == 'RETIRED_COMDAT':
                        review['protected'] += ('\n\nRetired duplicate COMDAT `%s` at %s. '
                                                'All %d bytes remain strict in %d retained copies.' %
                                                ('!'.join(proof['key']), *proof['covered'], len(proof['retained'])))
            if verify_only:
                report['result'] = 'Strict acceptance passed; --verify-only leaves canonical state unchanged.'
                path = K.write_receipt({'version':1, 'kind':'promotion-check', 'report':report})
                report['result_file'] = str(path)
                report['review_card'] = str(write_review(path, scope['id'], [review]))
                return report
            T.publish(changes, failpoint=failpoint)
            ledgercheck.status_report(apply=True)
            # The clean candidate build is the published tree: keep the baseline cache current for rankings.
            try:
                report['baseline_cache'] = E.seed(C, A.canonical_inputs(pin_rev), pin_rev)
            except Exception as e:                 # advisory cache only; publication already succeeded
                report['baseline_cache'] = 'not seeded: %s' % e
            report['result'] = 'PROMOTED %s (%s): %s; peers, NOT_LINKED/IGNORED facts, vtables, ' \
                               'reproducibility and ledger protected.' % (
                                   sym, A.tu_key(tu) if len(scope['tus']) == 1 else '%d TUs' % len(scope['tus']), 'strict in ' + ', '.join(gained) if gained
                                   else 'no new strict rows (neutral maintenance)')
            if audit:
                report['result'] = 'Published correction %s. %d accepted keys withdrawn or replaced. See row_changes.' % (
                    unit['identity'], len(withdrawn))
            path = K.write_receipt({'version':1, 'kind':'promotion', 'report':report})
            report['result_file'] = str(path)
            report['review_card'] = str(write_review(path, scope['id'], [review]))
            return report


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('function', nargs='?')
    ap.add_argument('winner', nargs='?', type=Path)
    ap.add_argument('--patch', action='store_true')
    ap.add_argument('--tu')
    ap.add_argument('--cluster')
    ap.add_argument('--library', choices=['BareList'], help='source-close a first-party library with additional linked game checks')
    ap.add_argument('--resources', choices=['Server', 'DE_Msg'], help='source-close a pinned resource component with native payload and natural-link checks')
    ap.add_argument('--rva', action='append')
    ap.add_argument('--verify-only', action='store_true')
    ap.add_argument('--allow-neutral', action='store_true', help='permit source maintenance with no strict gain; all protection and reproducibility checks still apply')
    ap.add_argument('--recover', action='store_true')
    ap.add_argument('--pin-rev', help='use build_engine.py/engverify.py as committed at this git revision')
    ap.add_argument('--suite', choices=A.suites.SUITES, default='engine')
    ap.add_argument('--manifest-delta', type=Path, help='reviewed TU structure change (JSON, agentlib.apply_delta) '
                    'built, gated and published with a --tu/--cluster winner')
    ap.add_argument('--correction', type=Path, help='evidence-backed interpretation correction (docs/CORRECTIONS.md)')
    a = ap.parse_args(argv)
    A.configure(a.suite)
    if a.correction and (a.recover or a.library or a.resources or a.manifest_delta or a.pin_rev or a.rva):
        ap.error('--correction needs current proof tools and excludes other delta options')
    if a.manifest_delta and (a.recover or a.library or a.resources or a.rva or not (a.tu or a.cluster)):
        ap.error('--manifest-delta needs --tu/--cluster and the winning candidate, without --rva/--library/--resources')
    if a.recover:
        if a.function or a.winner:
            ap.error('--recover takes no candidate')
        rolled = T.recover()
        print('Interrupted promotion rolled back; canonical state is consistent.' if rolled else
              'No pending journal; stale lock (if any) removed.')
        return
    if (a.tu or a.cluster or a.library or a.resources) and a.function and not a.winner:
        a.winner, a.function = Path(a.function), None
    if a.resources:
        if (not a.winner or a.function or a.tu or a.cluster or a.library or a.patch or a.rva or a.verify_only or a.pin_rev):
            ap.error('Resource promotion needs --resources Server|DE_Msg WINNERDIR --allow-neutral, without function/TU/library options')
        from resource_gate import promote as promote_resources
        print(json.dumps(promote_resources(a.winner, a.allow_neutral, component=a.resources), indent=1))
        return
    if a.library:
        if (not a.winner or a.function or a.tu or a.cluster or a.patch or a.rva or a.verify_only or a.pin_rev):
            ap.error('Library promotion needs --library BareList WINNER --allow-neutral, without function/TU options')
        from library_gate import promote as promote_library
        print(json.dumps(promote_library(a.winner,a.allow_neutral),indent=1))
        return
    if not (a.correction and not (a.tu or a.cluster)) and (
            (not a.function and not a.tu and not a.cluster) or not a.winner):
        ap.error('Supply FUNC and the winning candidate')
    r = promote(a.function, a.winner, a.patch, a.tu, a.rva, a.verify_only, a.pin_rev, allow_neutral=a.allow_neutral,cluster=a.cluster,
                delta=a.manifest_delta, correction=a.correction)
    print(json.dumps(r, indent=1))


if __name__ == '__main__':
    main(sys.argv[1:])
