"""Held-out test of compiler_kb retrieval on the perturbation corpus (scripts/vc5mine.py).

A perturbed strict function is a mismatch whose cause is known: the transformation. Retrieval sees only what an
agent would see (native-vs-ours symptom tags and the optimisation mode) and must rank a rule whose
evidence.corpus_transforms names that transformation. TUs are split train/test by a hash of the TU path
(vc5mine.split_of); rule predicates may be tuned on train rows only, accuracy is reported on test rows.

Controls:
  semantic   const_bump / cmp_relax rows must retrieve a semantic-difference rule, not a source-form lever
  context    count_shift losses (source unchanged, only TU context) must retrieve a TU-context rule
  prior      the same accuracy for "always answer the most frequent rule of the train split" (no symptoms used)

  python scripts/compiler_kb_eval.py [FILE] [--split test|train|all] [--k 3] [--json OUT]
  python scripts/compiler_kb_eval.py --history [--k 3]

--history replays real strict gains (recon/knowledge/compiler/vc5_history_cases.json): the parent commit's tree is
exported with `git archive` into ignored build/vc5mine/history/, the TU is compiled there with that commit's manifest,
and the KB ranks the pre-fix symptoms. A hit means the rule that names the lever which actually fixed the function
is ranked; this is the real-world positive control (no perturbation, no padding).
"""
import argparse, collections, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import compiler_kb as KB

DEFAULT = os.path.join(KB.ROOT, 'build', 'vc5mine', 'perturb.jsonl')


def cases(rows, split):
    """(transform, opt, tags, target) for every observed mismatch with symptoms."""
    for r in rows:
        if split != 'all' and r.get('split') != split:
            continue
        if r['transform'] == 'count_shift':
            for f, sm in (r.get('symptoms') or {}).items():
                if sm.get('tags'):
                    yield 'count_shift', r['opt'], sm['tags'], f, r
            continue
        if r.get('compiled') and not r.get('target_strict') and (r.get('target_symptoms') or {}).get('tags'):
            yield r['transform'], r['opt'], r['target_symptoms']['tags'], r['target'], r


def expected(rules):
    out = collections.defaultdict(set)
    for r in rules:
        for t in r.get('evidence', {}).get('corpus_transforms', []):
            out[t].add(r['id'])
    return out


def evaluate(rows, split='test', k=3):
    rules = KB.load('vc5')
    exp = expected(rules)
    train_prior = collections.Counter()
    for t, opt, tags, f, r in cases(rows, 'train'):
        for rid in exp.get(t, ()):
            train_prior[rid] += 1
    prior = [rid for rid, _ in train_prior.most_common(k)]
    per = collections.defaultdict(lambda: collections.Counter())
    confusions = collections.defaultdict(collections.Counter)
    for t, opt, tags, f, r in cases(rows, split):
        want = exp.get(t)
        c = per[t]
        c['cases'] += 1
        ids = KB.ranked_ids(tags, opt, 'vc5', top=k)
        if not ids:
            c['no_hint'] += 1
        if not want:
            c['unmapped'] += 1
            continue
        if ids[:1] and ids[0] in want: c['top1'] += 1
        if set(ids) & want: c['topk'] += 1
        if set(prior[:1]) & want: c['prior_top1'] += 1
        if set(prior) & want: c['prior_topk'] += 1
        if ids and ids[0] not in want:
            confusions[t][ids[0]] += 1
    return per, confusions, prior


def report(per, confusions, prior, k):
    print('%-22s %6s %7s %7s %7s %7s %7s' % ('transform', 'cases', 'top1', 'top%d' % k, 'prior1', 'prior%d' % k, 'nohint'))
    tot = collections.Counter()
    for t, c in sorted(per.items(), key=lambda kv: -kv[1]['cases']):
        n = c['cases'] - c['unmapped']
        if not n:
            print('%-22s %6d   (no rule claims this transformation; %d without hint)' % (t, c['cases'], c['no_hint']))
            continue
        print('%-22s %6d %6.1f%% %6.1f%% %6.1f%% %6.1f%% %6d' % (t, n, 100.0 * c['top1'] / n, 100.0 * c['topk'] / n,
              100.0 * c['prior_top1'] / n, 100.0 * c['prior_topk'] / n, c['no_hint']))
        tot.update({x: c[x] for x in ('top1', 'topk', 'prior_top1', 'prior_topk')}); tot['n'] += n
        if confusions.get(t):
            print('%-22s        top-1 confusions: %s' % ('', ', '.join('%s x%d' % kv for kv in confusions[t].most_common(3))))
    n = max(1, tot['n'])
    print('%-22s %6d %6.1f%% %6.1f%% %6.1f%% %6.1f%%' % ('ALL (mapped)', tot['n'], 100.0 * tot['top1'] / n,
          100.0 * tot['topk'] / n, 100.0 * tot['prior_top1'] / n, 100.0 * tot['prior_topk'] / n))
    print('prior (train-split most frequent rules): %s' % ', '.join(prior))


HISTORY = os.path.join(KB.RULES_DIR, 'vc5_history_cases.json')


def _parent_tree(commit):
    import subprocess, tarfile, io
    import suites
    out = os.path.join(KB.ROOT, 'build', 'vc5mine', 'history', commit)
    legacy_engine, _, _, legacy_libs, _ = suites.LEGACY_SOURCE_DIRS
    if not any(os.path.isdir(os.path.join(out, path)) for path in (legacy_engine, suites.MANIFEST_DIR)):
        for paths in ([suites.SOURCE_DIR, suites.MANIFEST_DIR, suites.PATH_MIGRATIONS],
                      [legacy_engine, legacy_libs], [legacy_engine]):
            data = subprocess.run(['git', '-C', KB.ROOT, 'archive', '--format=tar', commit + '^'] + paths,
                                  capture_output=True).stdout
            if data:
                tarfile.open(fileobj=io.BytesIO(data)).extractall(out)
                break
    return out


def replay(case):
    """Symptoms of case['function'] compiled from the parent commit's source, against the oracle."""
    import subprocess, tempfile, shutil
    sys.path.insert(0, os.path.join(KB.ROOT, 'scripts', 'agent'))
    import suites, agentlib as A
    from build import toolchain_env, tool
    root = _parent_tree(case['commit'])
    man = suites.manifest('engine', root)
    source = suites.migrated_path(case['tu'], root)
    tus = [t for t in man['translation_units'] if t['source'] == source and case['image'] in t['modules']]
    if len(tus) != 1:
        return {'skip': 'TU not in the parent manifest'}
    tu, mod = tus[0], case['image']
    cfg = man['modules'][mod]
    env = toolchain_env(cfg['toolchain'], None)
    lib = man.get('libraries', {}).get(tu.get('lib'), {})
    cflags = tu.get('cflags', {}).get(mod, lib.get('cflags', cfg['cflags']))
    incs = ['/I', os.path.dirname(os.path.join(root, tu['source']))] +         [x for d in tu.get('include_dirs', man['include_dirs']) for x in ('/I', suites.include_path(root, d))]
    defs = [x for d in tu.get('defines', {}).get(mod, []) for x in ('/D', d)]
    d = tempfile.mkdtemp(prefix='kbhist_')
    try:
        obj = os.path.join(d, 'x.obj')
        from build import run_compiler
        r = run_compiler([tool(env, 'cl')] + cflags.split() + defs + incs + ['/c', '/Fo' + obj, os.path.join(root, tu['source'])],
                           env=env, cwd=os.path.dirname(os.path.join(root, tu['source'])), capture_output=True, text=True, errors='replace')
        if r.returncode:
            return {'skip': 'parent TU does not compile'}
        cur = A.resolve(case['function'])
        rva = cur['modules'][mod]['expected']
        if rva is None:
            return {'skip': 'no RVA'}
        image = suites.input_path(A.module_config(mod)['image'])
        sm = KB.symptoms_for(mod, image, obj, case['function'], rva)
        if sm is None:
            return {'skip': 'function absent from the parent object'}
        return {'symptoms': sm, 'opt': KB.opt_of(cflags)}
    finally:
        shutil.rmtree(d, ignore_errors=True)


def history(k=3, verbose=False):
    sys.path.insert(0, os.path.join(KB.ROOT, 'scripts', 'agent'))
    import agentlib as A
    A.configure('engine')
    cases = KB._json(HISTORY)['cases']
    tot = collections.Counter()
    by = collections.defaultdict(collections.Counter)
    for c in cases:
        try:
            r = replay(c)
        except Exception as e:
            r = {'skip': 'replay error %s' % type(e).__name__}
        if 'skip' in r:
            tot['skipped: ' + r['skip']] += 1
            continue
        tags = r['symptoms'].get('tags') or []
        if r['symptoms'].get('identical') or not tags:
            tot['identical before the fix (gain came from context elsewhere)'] += 1
            continue
        ids = KB.ranked_ids(tags, r['opt'], 'vc5', top=5)
        hit1 = bool(ids) and ids[0] in c['rules']
        hitk = bool(set(ids[:k]) & set(c['rules']))
        hit5 = bool(set(ids) & set(c['rules']))
        tot['cases'] += 1; tot['top1'] += hit1; tot['topk'] += hitk; tot['top5'] += hit5
        b = by[c['lever']]; b['cases'] += 1; b['top1'] += hit1; b['topk'] += hitk; b['top5'] += hit5
        if verbose:
            print('%-5s %-12s %-44s %s -> %s' % ('HIT' if hitk else 'miss', c['image'][:12], c['function'][:44], ','.join(tags), ','.join(ids)))
    print('%-44s %5s %6s %6s %6s' % ('lever (historical strict gains)', 'cases', 'top1', 'top%d' % k, 'shown'))
    for lever, b in sorted(by.items(), key=lambda kv: -kv[1]['cases']):
        print('%-44s %5d %5.0f%% %5.0f%% %5.0f%%' % (lever[:44], b['cases'], 100.0 * b['top1'] / b['cases'],
              100.0 * b['topk'] / b['cases'], 100.0 * b['top5'] / b['cases']))
    n = max(1, tot['cases'])
    print('%-44s %5d %5.0f%% %5.0f%% %5.0f%%' % ('ALL', tot['cases'], 100.0 * tot['top1'] / n, 100.0 * tot['topk'] / n,
          100.0 * tot['top5'] / n))
    print('(shown = any of the <= 5 rules a hint packet shows: 3 calibrated + 2 uncalibrated)')
    for key, v in sorted(tot.items()):
        if key not in ('cases', 'top1', 'topk', 'top5'): print('  %s: %d' % (key, v))
    return tot, by


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('file', nargs='?', default=DEFAULT)
    ap.add_argument('--split', default='test', choices=('test', 'train', 'all'))
    ap.add_argument('--k', type=int, default=3)
    ap.add_argument('--json')
    ap.add_argument('--history', action='store_true')
    ap.add_argument('-v', '--verbose', action='store_true')
    a = ap.parse_args(argv)
    if a.history:
        history(a.k, a.verbose)
        return
    with open(a.file) as f:
        rows = [json.loads(l) for l in f]
    per, conf, prior = evaluate(rows, a.split, a.k)
    report(per, conf, prior, a.k)
    if a.json:
        json.dump({'split': a.split, 'k': a.k, 'per_transform': {t: dict(c) for t, c in per.items()},
                   'confusions': {t: dict(c) for t, c in conf.items()}, 'prior': prior}, open(a.json, 'w'), indent=1)


if __name__ == '__main__':
    main(sys.argv[1:])
