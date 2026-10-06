"""Fresh strict acceptance and atomic publication of one engine-function candidate.

Usage:
  python scripts/agent/promote.py FUNC WINNER [--patch] [--tu TU] [--rva MODULE=0xRVA ...] [--verify-only]
  python scripts/agent/promote.py --recover

Under one global promotion lock (build/agent/promotion.lock):
 1. Fresh baseline: the canonical tree is materialized into scratch and built clean (no object cache) for
    every engine module; it must build without errors. When analysis/engine_recon_status.json is a
    complete build of a module, every function it records as strict must be strict in the fresh baseline
    too (otherwise canonical state is inconsistent -- refuse).
 2. Candidate: applied in a second scratch tree (bodies: no preprocessor/asm/volatile/pragma/declspec;
    patches: may not introduce those tokens; only the TU text and its private headers). Edited seeded
    files are re-derived into copy-range edits.json (materialize_seeded logic) and the tree is
    re-materialized from that stored form, so exactly what would be stored is what is verified.
    Strict-peer bodies in edited files must keep their text.
 3. Clean full build + engverify of both modules: FUNC must become strict (EXACT_MATCH /
    FUNCTION_MATCH_STRICT) in at least one module where the baseline was not strict and may not weaken in
    any module; no function strict in the baseline may lose strictness (EXACT_MATCH stays EXACT_MATCH),
    no NOT_LINKED / IGNORED fact may change, no fully verified vtable may regress, no new binding
    conflict may appear.
 4. Reproducibility: a third independent clean tree, built from the stored form, must give identical
    objects (modulo the COFF timestamp) and identical statuses.
 5. Licence hygiene: scripts/seedtext_audit.py on the stored forms (plain source; our text ops and own
    files of the seeded unit) -- no stored file may gain verbatim seed lines beyond the audit limits.
 6. Canonical inputs and the status file are re-checked, then the source (or seed.json/edits.json/own),
    the manifest (only with --rva) and analysis/engine_recon_status.json (the fresh candidate status) are
    published together with a durable rollback journal. --verify-only stops before publishing.
"""
import argparse, json, os, shutil, sys, tempfile
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agentlib as A
import scratch as S
import evidence as E
import seeded as SD
import transaction as T
from search import parse_rvas, with_rvas, candidate_tree


def same_object(a, b):
    a, b = Path(a).read_bytes(), Path(b).read_bytes()
    return len(a) == len(b) and a[:4] == b[:4] and a[8:] == b[8:]


def protect(base, cand, fn):
    """Refusal reasons for strict/NOT_LINKED/IGNORED regressions, vtables and binding conflicts."""
    bad = []
    me = (fn['obj'], fn['symbol'])
    for mod in base:
        b, c = S.rows(base, mod), S.rows(cand, mod)
        for k, r in b.items():
            if k == me:
                continue
            st, cr = r['status'], c.get(k)
            cst = cr['status'] if cr else 'MISSING'
            if st in A.STRICT and A.RANK.get(cst, 0) < A.RANK[st]:
                bad.append('%s %s!%s: %s -> %s' % (mod, k[0], k[1], st, cst))
            elif st in ('NOT_LINKED', 'IGNORED') and cst != st:
                bad.append('%s %s!%s: %s -> %s' % (mod, k[0], k[1], st, cst))
        vb = {v['vtable']: v for v in base[mod].get('vtables', [])}
        vc = {v['vtable']: v for v in cand.get(mod, {}).get('vtables', [])}
        for name, v in vb.items():
            full = isinstance(v['rva'], str) and v['slots'] and all(x[3] for x in v['slots'])
            w = vc.get(name)
            if full and not (w and isinstance(w['rva'], str) and w['slots'] and all(x[3] for x in w['slots'])):
                bad.append('%s vtable %s no longer fully verified' % (mod, name))
        new_conf = set(cand.get(mod, {}).get('conflicts', {})) - set(base[mod].get('conflicts', {}))
        if new_conf:
            bad.append('%s new binding conflicts: %s' % (mod, sorted(new_conf)[:8]))
    return bad


def target_gate(base, cand, fn):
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


def manifest_bytes(man_new):
    raw = A.MANIFEST.read_bytes()
    fmt = SD.json_format(raw)
    if fmt is None:
        raise RuntimeError('recon/engine/manifest.json does not round-trip through json; refusing to rewrite it')
    return raw, SD.dump_like(man_new, fmt)


def promote(func, winner, patch=False, tu_hint=None, rvas=None, verify_only=False, pin_rev=None, failpoint=None, log=print):
    A.ensure_consistent()
    if A.RECOVERY_LOCK.exists():
        raise RuntimeError('Promotion recovery in progress')
    with A.exclusive(A.LOCK):
        if A.RECOVERY_LOCK.exists():
            raise RuntimeError('Promotion recovery in progress')
        inputs = A.canonical_inputs(pin_rev)
        status_before = A.STATUS.read_bytes() if A.STATUS.exists() else None
        man = A.manifest()
        fn = A.resolve(func, None, tu_hint, man)
        sym, tu = fn['symbol'], fn['tu']
        rv = parse_rvas(rvas, fn)
        cand_man, _ = with_rvas(man, tu, sym, rv)
        report = {'function': sym, 'tu': A.tu_key(tu)}

        # 1. fresh clean baseline
        with S.tree(label='accept-base') as broot:
            B = S.build(broot, pin_rev=pin_rev)
            if B['rc']:
                raise RuntimeError('Canonical baseline does not build cleanly (rc %s); refusing:\n%s' % (B['rc'], B['log'][-2000:]))
            canon = A.read_status()
            for mod, ok in A.status_complete(canon, man).items():
                if not ok:
                    log('note: analysis/engine_recon_status.json is not a complete %s build; fresh baseline is the authority' % mod)
                    continue
                missing = S.strict_set(canon, mod) - S.strict_set(B['status'], mod)
                if missing:
                    raise RuntimeError('Status file claims strict %s functions the fresh canonical baseline does not '
                                       'reproduce (stale status or uncommitted work-in-progress tree): %s'
                                       % (mod, sorted('%s!%s' % k for k in missing)[:8]))
            report['baseline'] = {m: E.module_counts(B['status'], m) for m in B['status']}

            # 2. candidate text in scratch
            with S.tree(man=cand_man, label='accept-cand') as croot:
                originals = {}
                files, data, kind = None, None, None
                pre = {}
                for rel in A.private_files(croot, man, tu):
                    pre[rel] = (croot / rel).read_bytes()
                files, data, kind = candidate_tree(croot, man, tu, sym, winner, patch)
                if kind == 'body':
                    A.acceptance_syntax_body(data.decode('latin-1'))
                else:
                    A.acceptance_syntax_patch(A.load_patch(winner)['edits'])
                originals = {rel: pre.get(rel) or (broot / rel).read_bytes() for rel in files}
                peers_before = strict_bodies(broot, man, fn, B['status'], files)
                peers_after = strict_bodies(croot, man, fn, B['status'], files)
                respelled = sorted('%s' % s for (rel, s), t in peers_before.items() if peers_after.get((rel, s)) != t)
                if respelled:
                    raise RuntimeError('Candidate changes the text of strict peer functions: %s' % respelled[:8])
                # storage: plain recon/engine files are published as they are; seeded files are re-derived
                publish, seeded_dirs, plain = {}, {}, {}
                by_unit = {}
                for rel, new in files.items():
                    if rel.startswith('build/seeded/'):
                        unit, fname = rel.split('/')[2], '/'.join(rel.split('/')[3:])
                        by_unit.setdefault(unit, {})[fname] = new
                    elif rel.startswith('recon/engine/'):
                        plain[rel] = new
                        publish[rel] = new
                    else:
                        raise RuntimeError('Candidate edits a file outside recon/engine and the seeded units: %s' % rel)
                derived_report = {}
                for unit, ch in by_unit.items():
                    udir, pub, rep = SD.rederive(unit, ch)
                    seeded_dirs[unit] = udir
                    publish.update(pub)
                    derived_report[unit] = rep
                    # re-materialize the stored form: what is verified is what would be stored
                    shutil.rmtree(croot / 'build' / 'seeded' / unit)
                    S.materialize_unit(unit, croot / 'build' / 'seeded' / unit, udir)
                report['seeded'] = derived_report
                if rv:
                    publish['recon/engine/manifest.json'] = manifest_bytes(cand_man)[1]

                # 3. clean candidate build
                C = S.build(croot, pin_rev=pin_rev)
                if C['rc']:
                    raise RuntimeError('Candidate tree does not build cleanly:\n%s' % C['log'][-2000:])
                gained, weakened, per = target_gate(B['status'], C['status'], fn)
                report['target'] = per
                if weakened:
                    raise RuntimeError('Target weakens in %s: %s' % (weakened, per))
                if not gained:
                    raise RuntimeError('Target gains strictness in no module: %s' % per)
                bad = protect(B['status'], C['status'], fn)
                if bad:
                    raise RuntimeError('Strict peers regressed:\n  ' + '\n  '.join(bad[:20]))
                report['peer_gains'] = {m: S.peer_delta(B['status'], C['status'], m)[0] for m in C['status']}

                # 4. reproducibility from the stored form, independent clean tree
                overrides = dict(plain)
                with S.tree(man=cand_man, seeded_dirs=seeded_dirs, overrides=overrides, label='accept-repro') as rroot:
                    for rel, new in plain.items():
                        if (rroot / rel).read_bytes() != new:
                            raise RuntimeError('Stored form of %s differs from the verified text' % rel)
                    R = S.build(rroot, pin_rev=pin_rev)
                    if R['rc'] or json.dumps(R['status'], sort_keys=True) != json.dumps(C['status'], sort_keys=True):
                        raise RuntimeError('Candidate statuses are not reproducible from a clean stored-form tree')
                    for mod in C['objects']:
                        if set(C['objects'][mod]) != set(R['objects'].get(mod, {})):
                            raise RuntimeError('Object set differs between clean candidate builds (%s)' % mod)
                        for n, p in C['objects'][mod].items():
                            if not same_object(p, R['objects'][mod][n]):
                                raise RuntimeError('Object %s/%s is not reproducible (beyond the COFF timestamp)' % (mod, n))

                # 5. licence hygiene on stored forms
                aud = Path(tempfile.mkdtemp(prefix='audit-', dir=A.TMP))
                try:
                    for rel, new in plain.items():
                        (aud / 'after' / rel).parent.mkdir(parents=True, exist_ok=True)
                        (aud / 'after' / rel).write_bytes(new)
                        (aud / 'before' / rel).parent.mkdir(parents=True, exist_ok=True)
                        (aud / 'before' / rel).write_bytes(originals[rel])
                    for unit, ch in by_unit.items():
                        SD.stored_forms(seeded_dirs[unit], ch, aud / 'after' / 'recon' / 'seeded' / unit)
                        SD.stored_forms(A.SEEDED / unit, ch, aud / 'before' / 'recon' / 'seeded' / unit)
                    before, after = SD.audit(aud / 'before', aud / 'after')
                    bad = SD.audit_gate(before, after)
                    report['seedtext_audit'] = {f: {'verbatim': v, 'substantive': n} for f, (v, n, r) in after.items()}
                    if bad:
                        raise RuntimeError('Seed-text audit refuses the stored form:\n  ' + '\n  '.join(bad))
                finally:
                    shutil.rmtree(aud, ignore_errors=True)

                # 6. publish
                changed = A.changed_inputs(inputs, A.canonical_inputs(pin_rev))
                if changed:
                    raise RuntimeError('Canonical inputs changed during acceptance: %s' % changed[:8])
                if (A.STATUS.read_bytes() if A.STATUS.exists() else None) != status_before:
                    raise RuntimeError('analysis/engine_recon_status.json changed during acceptance')
                status_new = json.dumps(C['status'], indent=1).encode()
                changes = []
                for rel, new in sorted(publish.items()):
                    p = A.ROOT / rel
                    changes.append((rel, p.read_bytes() if p.exists() else None, new))
                changes.append(('analysis/engine_recon_status.json', status_before, status_new))
                report['publish'] = [c[0] for c in changes]
                report['verdict'] = {'gained_in': gained, 'per_module': per}
                if verify_only:
                    report['result'] = 'Strict acceptance passed; --verify-only leaves canonical state unchanged.'
                    return report
                T.publish(changes, failpoint=failpoint)
                report['result'] = 'PROMOTED %s (%s): strict in %s; peers, NOT_LINKED/IGNORED facts, vtables, ' \
                                   'reproducibility and seed-text audit protected.' % (sym, A.tu_key(tu), ', '.join(gained))
                return report


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('function', nargs='?')
    ap.add_argument('winner', nargs='?', type=Path)
    ap.add_argument('--patch', action='store_true')
    ap.add_argument('--tu')
    ap.add_argument('--rva', action='append')
    ap.add_argument('--verify-only', action='store_true')
    ap.add_argument('--recover', action='store_true')
    ap.add_argument('--pin-rev', help='use build_engine.py/engverify.py as committed at this git revision')
    a = ap.parse_args(argv)
    if a.recover:
        if a.function or a.winner:
            ap.error('--recover takes no candidate')
        rolled = T.recover()
        print('Interrupted promotion rolled back; canonical state is consistent.' if rolled else
              'No pending journal; stale lock (if any) removed.')
        return
    if not a.function or not a.winner:
        ap.error('Supply FUNC and the winning candidate')
    r = promote(a.function, a.winner, a.patch, a.tu, a.rva, a.verify_only, a.pin_rev)
    print(json.dumps(r, indent=1))


if __name__ == '__main__':
    main(sys.argv[1:])
