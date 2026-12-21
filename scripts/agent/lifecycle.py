"""Coordinator-only consolidation and deterministic GC. Dry-run is the default.

Deletion requires an exact Git blob in the cold archive. Unique uncommitted evidence,
publication journals and another worker's scratch tree are never garbage.
"""
import collections, json, re, subprocess
from pathlib import Path
import agentlib as A
import knowledge as K
import evidence as E
import progress as G


def git(*args):
    r = subprocess.run(['git', '-C', str(A.ROOT), *args], capture_output=True)
    if r.returncode: raise RuntimeError(r.stderr.decode(errors='replace')[-1000:])
    return r.stdout


def archived(path, rev='HEAD'):
    """Prove worktree content is preserved by Git, honoring the path's text filter."""
    path = Path(path).resolve()
    if not path.is_relative_to(A.ROOT.resolve()): raise ValueError('Outside checkout')
    rel = path.relative_to(A.ROOT).as_posix()
    commit = git('rev-parse', rev).decode().strip()
    blob = git('rev-parse', commit + ':' + rel).decode().strip()
    current = git('hash-object', '--path=' + rel, str(path)).decode().strip()
    if current != blob:
        raise ValueError('Unique/uncommitted evidence retained: ' + rel)
    return {'git': commit + ':' + rel, 'blob': blob, 'worktree_sha256': A.sha(path.read_bytes())}


def _row(record, suite, obj, sym, tu, ref):
    keep = ('round','variant','family','prediction','falsifier','environment','candidate_sha256',
            'candidate_kind','effective_output_id','outcome','insight','conclusion','verdict',
            'stagnant_rounds','productive_round','new_discriminator','new_evidence','blocker')
    r = {k:record[k] for k in keep if record.get(k) is not None}
    r.update(function=sym, suite=suite, obj=obj, tu=tu, archive_ref=ref)
    if r.get('candidate_sha256'):
        directory = 'patches' if r.get('candidate_kind') == 'tu_patch' else 'bodies'
        suffix = '.json' if directory == 'patches' else '.cpp'
        candidate = A.EXPERIMENTS/directory/(r['candidate_sha256']+suffix)
        if candidate.exists():
            r['candidate_ref'] = archived(candidate)['git']
    if not r.get('family'):
        r['family'] = str(record.get('hypothesis_family') or record.get('hypothesis') or 'historical survey')[:200]
    if not isinstance(r['family'],str): r['family'] = json.dumps(r['family'])[:200]
    for key in ('conclusion','insight'):
        if not r.get(key):
            val = next((record.get(k) for k in ('conclusions','finding','diagnosis','interpretation','summary','result_note','reason')
                        if record.get(k)), None)
            if val: r[key] = json.dumps(val,ensure_ascii=False)[:1000] if not isinstance(val,str) else val[:1000]
    if not r.get('prediction') and record.get('predictions'): r['prediction'] = str(record['predictions'])[:800]
    if not r.get('falsifier') and record.get('falsifiers'): r['falsifier'] = str(record['falsifiers'])[:800]
    if isinstance(record.get('outcome'),str) and record['outcome'] not in ('observed','compile_error','rejected'):
        r['conclusion'] = record['outcome'][:1000]
        r['outcome'] = 'historical-note'
    modules = record.get('modules')
    if isinstance(modules,dict):
        r['modules'] = {}
        for m,v in modules.items():
            if not isinstance(v,dict): continue
            kept = ('status','baseline_status','strict','differing_bytes','first_difference',
                    'candidate_size','original_size','peer_gains','peer_losses','effective_output_id','expected_rva')
            r['modules'][m] = {k:v[k] for k in kept if k in v}
            r['modules'][m]['residual'] = K.residual(v)
    return r


def _manifest_targets():
    out = []
    for suite in A.suites.SUITES:
        for tu in A.suites.manifest(suite)['translation_units']:
            symbols = {s for ff in tu.get('functions',{}).values() for s in ff}
            for sym in sorted(symbols):
                out.append({'suite':suite, 'obj':A.tu_obj(tu), 'function':sym, 'tu':A.tu_key(tu),
                            'source':tu['source'], 'modules':list(tu.get('modules',[])),
                            'name':A.undecorate(sym,name_only=True)})
    return out


def _matches(record, targets):
    names = [record.get(k) for k in ('function','func','symbol','target','name','short_name','task') if isinstance(record.get(k),str)]
    hits = [t for t in targets if t['function'] in names or t['name'] in names]
    if not hits:
        # A short name is used only when unique: common methods such as Load/Init are ambiguous.
        hits = [t for t in targets if t['name'].split('::')[-1] in names]
        if len({t['function'] for t in hits}) != 1: hits = []
    hint = record.get('tu') or record.get('source')
    if isinstance(hint,str):
        hint = A.migrate_tu_key(hint)
        scoped = [t for t in hits if hint in (t['tu'],t['source'])]
        if scoped: hits = scoped
        if not hits and not record.get('function'):
            hits = [t for t in targets if hint in (t['tu'],t['source'])]
    return hits


def _notes(value, inherited=None, name=None, names=()):
    if isinstance(value,dict):
        inherited = dict(inherited or {})
        for k in ('tu','source','suite','function'):
            if isinstance(value.get(k),str): inherited[k] = value[k]
        # Named dictionary children (PopSmallest, HNode::Load) are legacy target identities.
        if name and name in names:
            if not inherited.get('function'): inherited['function'] = name
        record = inherited | value
        yield record
        for key,v in value.items():
            if key == 'falsified_hypotheses' and isinstance(v,list):
                for family in v:
                    if isinstance(family,str):
                        yield inherited | {'family':family,'verdict':'falsified',
                                           'conclusion':'Explicitly recorded as falsified in the historical TU receipt.'}
            elif isinstance(v,(dict,list)): yield from _notes(v,inherited,key,names)
    elif isinstance(value,list):
        for v in value: yield from _notes(v,inherited,names=names)


def _supplement_cold_history(targets):
    """Preserve nested wave/family knowledge missed by the old function-only schema.
    Existing migration receipts stay immutable; supplements replace no accepted facts.
    """
    report = A.EXPERIMENTS/'consolidation-migration.json'
    if not report.exists(): return 0
    count = 0
    names = {n for t in targets for n in (t['function'],t['name'],t['name'].split('::')[-1])}
    for entry in A.read_json(report)['files']:
        revpath = entry['archive']['git']
        dest = A.RESULTS/('cold-knowledge-'+A.sha(revpath.encode())[:20]+'.json')
        if dest.exists(): continue
        raw = git('show',revpath).decode('utf-8-sig')
        if entry['path'].endswith('.jsonl'):
            values = [json.loads(line) for line in raw.splitlines() if line.strip()]
        elif entry['path'].endswith('.json'):
            values = [json.loads(raw)]
        else: continue
        rows = []
        for value in values:
            for record in _notes(value,names=names):
                if not any(record.get(k) for k in ('family','hypothesis_family','falsified_hypotheses','conclusion','diagnosis','finding','prediction','predictions')):
                    continue
                for t in _matches(record,targets):
                    r = _row(record,t['suite'],t['obj'],t['function'],t['tu'],revpath)
                    # These are durable notes, not duplicate compile events or extra progress.
                    r.pop('round',None); r.pop('modules',None); r.pop('effective_output_id',None)
                    r.pop('candidate_sha256',None); r.pop('candidate_kind',None)
                    r['outcome'] = 'cold-knowledge'
                    r['knowledge_scope'] = 'reported legacy function/TU context; not fresh compiler evidence'
                    rows.append(r)
        unique = {A.digest(r):r for r in rows}
        if unique:
            K.write_receipt({'version':1,'kind':'cold-knowledge','archive':entry['archive'],
                             'observations':list(unique.values())},dest)
            count += len(unique)
    return count


def _archive_outputs():
    """Retain identities even when a legacy symbol cannot be mapped to today's TU.
    This compact receipt replaces rediscovering effective outputs by scanning cold logs.
    It provides novelty evidence only; it cannot authorize build/result cache reuse.
    """
    report = A.EXPERIMENTS/'consolidation-migration.json'
    if not report.exists(): return 0
    entries = A.read_json(report)['files']
    key = A.digest([e['archive'] for e in entries])[:20]
    dest = A.RESULTS/('cold-output-identities-'+key+'.json')
    if dest.exists(): return 0
    outputs = {}
    for entry in entries:
        ref = entry['archive']['git']
        raw = git('show',ref).decode('utf-8-sig')
        if entry['path'].endswith('.jsonl'):
            values = [json.loads(line) for line in raw.splitlines() if line.strip()]
        elif entry['path'].endswith('.json'): values = [json.loads(raw)]
        else: continue
        for value in values:
            for row in _notes(value):
                ident = row.get('effective_output_id')
                if isinstance(ident,str): outputs.setdefault(ident,ref)
    K.write_receipt({'version':1,'kind':'archived-output-identities',
                     'archived_outputs':[{'id':ident,'ref':ref} for ident,ref in sorted(outputs.items())]},dest)
    return len(outputs)


def migrate(apply=False):
    """One-time, lossless-via-pinned-Git migration, with conservative verdicts.
    Natural-language failure is not automatically a universal falsification.
    """
    A.ensure_consistent()
    archive_map = A.EXPERIMENTS/'consolidation-migration.json'
    if archive_map.exists():
        existing = A.read_json(archive_map)
        entries = existing['files']
        for entry in entries:
            if not (A.ROOT/entry['result']).exists():
                raise RuntimeError('Migration receipt missing; retain originals and recover: '+entry['result'])
        if apply:
            with A.exclusive(A.AGENT/'consolidation.lock'):
                for entry in entries:
                    p=A.ROOT/entry['path']
                    if p.exists(): archived(p); p.unlink()
        return {'already_migrated':True,'files':len(entries),
                'matched_observations':existing['matched_observations'],
                'folded_observations':existing['folded_observations']}
    targets = _manifest_targets()
    files = sorted(p for p in A.EXPERIMENTS.rglob('*') if p.is_file() and
                   p.suffix.lower() in ('.json','.jsonl','.md') and
                   p.name not in ('README.md','calibration-audit.json','consolidation-migration.json') and
                   p.parent.name not in ('bodies','patches','environments'))
    plan, receipts, transformed, raw_count, output_count = [], [], [], 0, 0
    for p in files:
        archive = archived(p)
        text = p.read_text(encoding='utf-8-sig')
        if p.suffix == '.jsonl':
            objects = [(json.loads(line),i+1) for i,line in enumerate(text.splitlines()) if line.strip()]
        elif p.suffix == '.json':
            objects = [(r,None) for r in _notes(json.loads(text))]
        else:
            objects = []
        rows, loose = [], []
        for record,line in objects:
            ref = archive['git'] + (':L'+str(line) if line else '')
            hits = _matches(record,targets)
            if not hits:
                if any(record.get(k) for k in ('function','target','hypothesis','conclusion','diagnosis','finding')):
                    loose.append({'target':record.get('function') or record.get('target') or record.get('name'),
                                  'note':str(record.get('conclusion') or record.get('diagnosis') or record.get('outcome') or record.get('finding') or '')[:1200],
                                  'ref':ref})
                continue
            for t in hits:
                rows.append(_row(record,t['suite'],t['obj'],t['function'],t['tu'],ref))
        raw_count += len(rows)
        # Fold duplicate observations only when both effective output and hypothesis agree.
        # All rounds survive in compact form, so stagnation can still be recomputed.
        groups = {}
        for r in rows:
            key = A.digest({k:r.get(k) for k in ('suite','obj','function','effective_output_id','family',
                           'prediction','falsifier','outcome','insight','conclusion')})
            if r.get('effective_output_id') and isinstance(r.get('round'),int):
                if key in groups:
                    groups[key].setdefault('legacy_rounds',[]).append(r['round'])
                    continue
                r['legacy_rounds'] = [r['round']]
            groups[key] = r
        folded = list(groups.values())
        output_count += len(folded)
        rid = 'legacy-' + p.stem[:65] + '-' + A.sha(p.read_bytes())[:12]
        receipt = {'version':1,'kind':'migration','archive':archive,'observations':folded,
                   'unassigned_notes':loose[:50], 'unassigned_total':len(loose),
                   'note':'Full unique evidence and exact candidate text are retained at the pinned Git reference.'}
        destination = A.RESULTS / (rid+'.json')
        receipts.append((destination,receipt))
        plan.append({'path':p.relative_to(A.ROOT).as_posix(),'archive':archive,
                     'result':destination.relative_to(A.ROOT).as_posix(),'records':len(rows),'folded':len(folded)})
        transformed.append(p)
    report = {'version':1, 'files':plan, 'matched_observations':raw_count,
              'folded_observations':output_count,'duplicate_observations_removed':raw_count-output_count,
              'cold_markdown':'LOG and phase documents are frozen; matching negative sections imported by refresh.',
              'apply':apply}
    if not apply: return {k:v for k,v in report.items() if k != 'files'} | {'files':len(plan)}
    with A.exclusive(A.AGENT/'consolidation.lock'):
        for p,value in receipts:
            if p.exists():
                if K.read_receipt(p) != value: raise RuntimeError('Immutable migration receipt differs: '+str(p))
            else: K.write_receipt(value,p)
        # A durable map exists before retiring any file. Git identity is checked again at deletion.
        A.write_json(A.EXPERIMENTS/'consolidation-migration.json',report)
        for p in transformed:
            archived(p)
            p.unlink()
    return {k:v for k,v in report.items() if k != 'files'} | {'files':len(plan)}


def refresh(apply=False):
    """Build current canonical evidence, fingerprint every emitted UNPROVEN function.
    Coordinator operation; it does not write accepted claims or invent target RVAs.
    """
    if not apply: return {'action':'refresh current residuals, cold negative knowledge and ancestry routes', 'apply':False}
    import scratch as S
    base = E.baseline()
    before = A.canonical_inputs()
    targets = _manifest_targets()
    ledger = A.ledgercheck.load()
    supplemental = _supplement_cold_history(targets)
    archived_outputs = _archive_outputs()
    idx = K.index()
    cold = [A.ROOT/'recon/engine/LOG.md', *sorted((A.ROOT/'docs/seed_pass').glob('*phase*.md')),
            *sorted((A.ROOT/'recon/experiments').glob('*.md'))]
    cold_text = [(p,p.read_text(encoding='utf-8-sig').splitlines()) for p in cold if p.exists() and p.name != 'README.md']
    cold_identity = A.digest({str(p):A.sha(p.read_bytes()) for p,_ in cold_text})
    observations = {}
    for suite in A.suites.SUITES:
        man = A.suites.manifest(suite)
        owner = {A.tu_obj(t):t for t in man['translation_units']}
        for module, status in base['status'].items():
            if module not in man['modules']: continue
            for r in status['results']:
                if r['obj'] not in owner or r['status'] in A.STRICT+('IGNORED','NOT_LINKED','NOT_LINKED_UNCONFIRMED'): continue
                sym = A.ledgercheck.stable_symbol(module,r['obj'],r['func'])
                tu = owner[r['obj']]
                tid = K.target_id(suite,r['obj'],sym)
                k = observations.setdefault(tid,{'id':tid,'suite':suite,'obj':r['obj'],'function':sym,
                      'tu':A.tu_key(tu),'modules':list(tu['modules']), 'residuals':{},'observations':{},
                      'source_identity':A.sha((A.ROOT/tu['source']).read_bytes()),'build_identity':base['digest']})
                located = r.get('rva') or r.get('expected')
                if not located:
                    located = tu.get('functions',{}).get(module,{}).get(sym)
                rva = int(located,16) if isinstance(located,str) else located
                obj = base['objects'].get(module,{}).get(r['obj'])
                response = S.compare(module,A.suites.input_path(A.module_config(module)['image']),obj,r['func'],rva) if obj and rva is not None else {}
                k['residuals'][module] = response.get('residual',K.residual(response))
                k['observations'][module] = {key:r.get(key) for key in ('status','rva','size','problems')}
                atlas = E.atlas_row(module,rva) or {}
                seeds = E.seed_rows(module,rva)
                if atlas.get('primary_seed') or atlas.get('layout_known') or seeds:
                    k['seed_support'] = {'primary_seed':atlas.get('primary_seed'),'layout_known':atlas.get('layout_known'),
                                         'seeds':seeds[:2], 'confidence':'ancestry guidance, not proof'}
    for tid,k in observations.items():
        prior = idx['targets'].get(tid,{})
        # Frontiers/families/stagnation are always derived from receipts, never synchronized here.
        k.update({name:prior[name] for name in ('cold_insights','blockers','new_evidence','bounded_discriminator') if name in prior})
        name = A.undecorate(k['function'],name_only=True)
        terms = [k['function'],name]
        if len(name.split('::')[-1]) >= 7: terms.append(name.split('::')[-1])
        if prior.get('cold_identity') == cold_identity:
            k['cold_refs'] = prior.get('cold_refs',[])
            k['cold_identity'] = cold_identity
            A.write_json(A.KNOWLEDGE/(tid+'.json'),k)
            continue
        refs, insights = [], k.setdefault('cold_insights',[])
        for p,lines in cold_text:
            heading = ''
            for i,line in enumerate(lines):
                if line.startswith('#'): heading = line
                if any(re.search(r'(?<![A-Za-z0-9_])'+re.escape(term)+r'(?![A-Za-z0-9_])',line,re.I) for term in terms):
                    snippet = ' '.join(lines[max(0,i-1):min(len(lines),i+3)])
                    if re.search('residu|fail|falsif|unchanged|plateau|regress|block|hypothes|UNPROVEN',heading+' '+snippet,re.I):
                        ref = p.relative_to(A.ROOT).as_posix()+':L'+str(i+1)
                        if ref not in refs: refs.append(ref)
                        insight = (heading+' '+snippet).strip()[:700]
                        if insight not in insights and len(insights)<12: insights.append(insight)
        k['cold_refs'] = refs[:12]
        k['cold_identity'] = cold_identity
        A.write_json(A.KNOWLEDGE/(tid+'.json'),k)
    # Regions already described by leverage are scheduling guidance, kept once per coherent TU.
    leverage = A.ROOT/'analysis/leverage.json'
    regions = 0
    if leverage.exists():
        lev = A.read_json(leverage)
        functions = lev.get('functions',[])
        for c in lev.get('clusters',[]):
            if c.get('leverage',0) <= 0: continue
            members = [f for f in functions if f.get('module') == c['module'] and f.get('cluster') == c['label'] and
                       f.get('route') in ('SEED_NEAR','SEED_RELATED','BINARY_GUIDED')]
            if not members: continue
            tid = 'regions/'+A.slug(c['module']+'!'+c['label'])
            value = {'id':tid,'kind':'region','modules':[c['module']],'subsystem':c['label'],
                     'tu':c['label'],'seed_support':{'routes':c['routes'],'source':'analysis/leverage.json'},
                     'members':[{'rva':f['rva'],'name':f.get('name'),'route':f['route']} for f in members],
                     'leverage':c['leverage'],'uncertainty':'Derived atlas region; source/TU ownership must be confirmed before editing.'}
            rvas = {f['rva'].lower() for f in members}
            value['sources'] = sorted({t['source'] for suite in A.suites.SUITES for t in A.suites.manifest(suite)['translation_units']
                if c['module'] in t['modules'] and any(rv.lower() in rvas for rv in t.get('functions',{}).get(c['module'],{}).values())})
            A.write_json(A.KNOWLEDGE/(tid+'.json'),value); regions += 1
    if A.canonical_inputs() != before:
        raise RuntimeError('Canonical inputs changed during knowledge refresh; results are historical only')
    return {'targets':len(observations),'regions':regions,'supplemental_cold_notes':supplemental,
            'archived_output_identities':archived_outputs,'build_identity':base['digest'],
            'classes':dict(collections.Counter(r['class'] for k in observations.values() for r in k['residuals'].values()))}


def gc(apply=False):
    """Deterministic archive-proven collection. Frontier bodies and explicit proof refs survive.
    Full legacy TU source snapshots live only at pinned Git refs, including frontier snapshots.
    """
    A.ensure_consistent()
    idx = K.index()
    keep = {r['candidate_sha256'] for k in idx['targets'].values() if not k.get('closed')
            for r in k.get('frontier',[]) if r.get('candidate_kind') != 'source'}
    for p in A.RESULTS.glob('*.json'):
        keep.update(K.read_receipt(p).get('proof_artifacts',[]))
    plan, retained, collapse = [], [], []
    for p in sorted(A.KNOWLEDGE.rglob('*.json')):
        if p.is_relative_to(K.R.fact_dir()): continue
        value = A.read_json(p)
        current = idx['targets'].get(value.get('id'),{})
        if current.get('closed') and not value.get('collapsed'):
            try: archive = archived(p)
            except (ValueError,RuntimeError): continue
            collapse.append({'path':p.relative_to(A.ROOT).as_posix(),'archive':archive,
                             'provenance':{'id':value['id'],'suite':value['suite'],'obj':value['obj'],
                                           'function':value['function'],'tu':value['tu'],
                                           'modules':value.get('modules',[]),'collapsed':True,'archive':archive}})
    for directory in ('bodies','patches','environments'):
        for p in sorted((A.EXPERIMENTS/directory).glob('*')):
            if not p.is_file() or p.stem in keep: continue
            try: archive = archived(p)
            except (ValueError,RuntimeError) as e:
                retained.append({'path':p.relative_to(A.ROOT).as_posix(),'reason':str(e)}); continue
            plan.append({'path':p.relative_to(A.ROOT).as_posix(),'bytes':p.stat().st_size,'archive':archive,
                         'reason':'legacy TU snapshot in cold Git' if directory=='bodies' else 'unreachable/dominated or closed'})
    if apply:
        with A.exclusive(A.AGENT/'consolidation.lock'):
            # Immutable receipt precedes deletion; recovery is simply rerunning deterministic GC.
            K.write_receipt({'version':1,'kind':'gc','removed':plan,'collapsed':collapse,'retained':retained})
            for item in plan:
                p = (A.ROOT/item['path']).resolve()
                if not p.is_relative_to(A.EXPERIMENTS.resolve()): raise ValueError('GC outside experiment artifacts')
                archived(p)
                p.unlink()
            for item in collapse:
                p = A.ROOT/item['path']; archived(p)
                A.write_json(p,item['provenance'])
    return {'apply':apply,'remove_files':len(plan),'remove_bytes':sum(x['bytes'] for x in plan),
            'collapse_closed':len(collapse),'retained_unarchived':retained,'plan':plan}
