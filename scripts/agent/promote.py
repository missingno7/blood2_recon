"""Journaled ordinary-source promotion: ledger + fresh baseline, strict peers, clean reproducibility."""
import argparse, json, os, shutil, sys, tempfile
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agentlib as A
import scratch as S
import evidence as E
import ledgercheck
import transaction as T
from search import parse_rvas, with_rvas, candidate_tree, failure_summary


def same_object(a, b):
    import coff, struct, collections
    def normalized(path):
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
    return normalized(a) == normalized(b)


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
    return A.MANIFEST.read_bytes(), (json.dumps(man_new, indent=1) + '\n').encode()

def promote(func, winner, patch=False, tu_hint=None, rvas=None, verify_only=False, pin_rev=None, failpoint=None, log=print, allow_neutral=False):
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
                raise RuntimeError('Canonical baseline does not build cleanly (rc %s); refusing:\n%s' % (B['rc'], failure_summary(B['log'])))
            ledger_before = A.LEDGER.read_bytes()
            ledger = json.loads(ledger_before)
            bad = ledgercheck.compare(ledgercheck.expand(ledger), B['status'])
            if bad: raise RuntimeError('Fresh baseline does not reproduce the strict ledger:\n' + '\n'.join(bad[:20]))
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
                elif kind == 'source':
                    A.acceptance_syntax_patch([{'old': pre[A.tu_text_path(tu)].decode('latin-1'), 'new': data.decode('latin-1')}])
                else:
                    A.acceptance_syntax_patch(A.load_patch(winner)['edits'])
                originals = {rel: pre.get(rel) or (broot / rel).read_bytes() for rel in files}
                plain = dict(files)
                publish = dict(files)
                if any(not r.startswith(('recon/engine/', 'recon/renderer/', 'recon/drivers/', 'recon/libs/')) for r in files):
                    raise RuntimeError('Candidate edits outside ordinary reconstructed source trees')
                if rv:
                    publish[A.MANIFEST.relative_to(A.ROOT).as_posix()] = manifest_bytes(cand_man)[1]
                    # Driver fragments are merged for experiments; publication must not duplicate them.
                    for p in A.MANIFEST.parent.glob('manifest*.json'):
                        if p != A.MANIFEST: publish[p.relative_to(A.ROOT).as_posix()] = None
                # 3. clean candidate build
                C = S.build(croot, pin_rev=pin_rev)
                if C['rc']:
                    raise RuntimeError('Candidate tree does not build cleanly:\n%s' % failure_summary(C['log']))
                gained, weakened, per = target_gate(B['status'], C['status'], fn)
                report['target'] = per
                if weakened:
                    raise RuntimeError('Target weakens in %s: %s' % (weakened, per))
                if not gained and not allow_neutral:
                    raise RuntimeError('Target gains strictness in no module: %s' % per)
                bad = protect(B['status'], C['status'], fn) + ledgercheck.compare(ledgercheck.expand(ledger), C['status'])
                if bad:
                    raise RuntimeError('Strict peers regressed:\n  ' + '\n  '.join(bad[:20]))
                report['peer_gains'] = {m: S.peer_delta(B['status'], C['status'], m)[0] for m in C['status']}

                # 4. reproducibility from the stored form, independent clean tree
                overrides = dict(plain)
                with S.tree(man=cand_man, overrides=overrides, label='accept-repro') as rroot:
                    for rel, new in plain.items():
                        if (rroot / rel).read_bytes() != new:
                            raise RuntimeError('Stored form of %s differs from the verified text' % rel)
                    R = S.build(rroot, pin_rev=pin_rev)
                    if R['rc'] or ledgercheck.canonical_status(R['status']) != ledgercheck.canonical_status(C['status']):
                        raise RuntimeError('Candidate statuses are not reproducible from a clean stored-form tree')
                    for mod in C['objects']:
                        if set(C['objects'][mod]) != set(R['objects'].get(mod, {})):
                            raise RuntimeError('Object set differs between clean candidate builds (%s)' % mod)
                        for n, p in C['objects'][mod].items():
                            if not same_object(p, R['objects'][mod][n]):
                                raise RuntimeError('Object %s/%s is not reproducible (beyond the COFF timestamp)' % (mod, n))

                # 6. publish
                changed = A.changed_inputs(inputs, A.canonical_inputs(pin_rev))
                if changed:
                    raise RuntimeError('Canonical inputs changed during acceptance: %s' % changed[:8])
                if (A.STATUS.read_bytes() if A.STATUS.exists() else None) != status_before:
                    raise RuntimeError('analysis/engine_recon_status.json changed during acceptance')
                for suite in A.suites.SUITES:
                    ledger = ledgercheck.updated(ledger, C['status'], suite, croot)
                publish['recon/strict_ledger.json'] = A.json_bytes(ledger)
                changes = []
                for rel, new in sorted(publish.items()):
                    p = A.ROOT / rel
                    changes.append((rel, p.read_bytes() if p.exists() else None, new))
                for suite in A.suites.SUITES:
                    rel = 'analysis/' + suite + '_recon_status.json'
                    p = A.ROOT / rel
                    mods = A.suites.manifest(suite, croot)['modules']
                    detail = {m:v for m,v in C['status'].items() if m in mods}
                    changes.append((rel, p.read_bytes() if p.exists() else None, json.dumps(detail, indent=1).encode()))
                report['publish'] = [c[0] for c in changes]
                report['verdict'] = {'gained_in': gained, 'per_module': per}
                if verify_only:
                    report['result'] = 'Strict acceptance passed; --verify-only leaves canonical state unchanged.'
                    return report
                T.publish(changes, failpoint=failpoint)
                report['result'] = 'PROMOTED %s (%s): strict in %s; peers, NOT_LINKED/IGNORED facts, vtables, ' \
                                   'reproducibility and ledger protected.' % (sym, A.tu_key(tu), ', '.join(gained))
                return report


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('function', nargs='?')
    ap.add_argument('winner', nargs='?', type=Path)
    ap.add_argument('--patch', action='store_true')
    ap.add_argument('--tu')
    ap.add_argument('--rva', action='append')
    ap.add_argument('--verify-only', action='store_true')
    ap.add_argument('--allow-neutral', action='store_true', help='permit source maintenance with no strict gain; all protection and reproducibility checks still apply')
    ap.add_argument('--recover', action='store_true')
    ap.add_argument('--pin-rev', help='use build_engine.py/engverify.py as committed at this git revision')
    ap.add_argument('--suite', choices=A.suites.SUITES, default='engine')
    a = ap.parse_args(argv)
    A.configure(a.suite)
    if a.recover:
        if a.function or a.winner:
            ap.error('--recover takes no candidate')
        rolled = T.recover()
        print('Interrupted promotion rolled back; canonical state is consistent.' if rolled else
              'No pending journal; stale lock (if any) removed.')
        return
    if not a.function or not a.winner:
        ap.error('Supply FUNC and the winning candidate')
    r = promote(a.function, a.winner, a.patch, a.tu, a.rva, a.verify_only, a.pin_rev, allow_neutral=a.allow_neutral)
    print(json.dumps(r, indent=1))


if __name__ == '__main__':
    main(sys.argv[1:])
