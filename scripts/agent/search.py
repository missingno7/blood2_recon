"""Private ordinary-source or function-body experiments; compact tracked history; whole-module verification. Use --suite engine|renderer|drivers."""
import argparse, contextlib, json, os, re, sys
from pathlib import Path

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agentlib as A
import scratch as S
import evidence as E
import progress as G
import knowledge as K
import compiler_kb as KB


def failure_summary(log):
    """Keep actual compiler/worker errors before the unrelated verifier tail (diagnostics only)."""
    errors = [line for line in log.splitlines()
              if re.search(r'\b(?:fatal )?error(?:\s+(?:[A-Z]+\d+|#\d+))?\s*:|COMPILE FAILED|worker exception:',
                           line, re.IGNORECASE)]
    if not errors:
        return log[-2500:]
    return ('Build diagnostics:\n' + '\n'.join(errors))[:1800] + '\nBuild log tail:\n' + log[-650:]


def parse_rvas(items, fn):
    out = {}
    for it in items or []:
        mod, _, rv = it.partition('=')
        if mod not in fn['modules']:
            raise ValueError('--rva module %s: the TU is not compiled into it' % mod)
        if mod not in A.manifest()['modules']:
            raise ValueError('--rva %s belongs to another suite; select that suite for location publication' % mod)
        out[mod] = int(rv, 16)
    return out


def with_rvas(man, tu, sym, rvas):
    """Manifest copy with FUNC's expected RVAs added/overridden for the given modules. A function keyed by its
    plain name (renderer manifests) keeps that single key: it is updated, never shadowed by a decorated twin,
    unless an overload makes the plain name ambiguous."""
    man = json.loads(json.dumps(man))
    t = next(x for x in man['translation_units'] if A.tu_key(x) == A.tu_key(tu))
    for mod, rva in rvas.items():
        fs = t.setdefault('functions', {}).setdefault(mod, {})
        key = A.locator_key(fs, sym)            # the rule the locate_functions delta op shares
        if key != sym:
            fs.pop(sym, None)                   # a decorated twin added before this rule existed
        fs[key] = '0x%x' % rva
    return man, t


def candidate_tree(root, man, tu, sym, path, patch):
    """Apply a candidate to populated scratch ROOT; returns ({relpath: new bytes}, candidate bytes, kind)."""
    if patch:
        p = A.load_patch(path)
        files = A.apply_patch(root, man, tu, p)
        data, kind = Path(path).read_bytes(), 'tu_patch'
        created = [rel for rel in files if not (Path(root) / rel).exists()]
    else:
        data = Path(path).read_bytes()
        if A.sanitized(data.decode('latin-1')).strip().startswith('{'):
            body = A.fragment(path)
            files = A.overlay_body(root, man, tu, sym, body)
            data, kind = body.encode('latin-1'), 'body'
        else:
            rel = A.tu_text_path(tu)
            A.preserve_line_endings((Path(root) / rel).read_bytes(), data, rel)
            files, kind = {rel: data}, 'source'
    files = {rel: b for rel, b in files.items()
             if not (Path(root) / rel).exists() or (Path(root) / rel).read_bytes() != b}   # no-op edits dropped
    for rel, b in files.items():
        (Path(root) / rel).parent.mkdir(parents=True, exist_ok=True)
        (Path(root) / rel).write_bytes(b)
    if patch:
        A.verify_created(root, created)
    return files, data, kind


def respond(build, base, fn, man, sym, scratch_man):
    """Per-module response of FUNC in a scratch build."""
    tu = fn['tu']
    out = {}
    for mod in fn['modules']:
        exp = next(x for x in scratch_man['translation_units'] if A.tu_key(x) == A.tu_key(tu)).get('functions', {}).get(mod, {}).get(sym)
        if mod not in man['modules']:
            peer_suite=next(s for s in A.suites.SUITES if mod in A.suites.manifest(s)['modules'])
            image=A.suites.manifest(peer_suite)['modules'][mod]['image']
        else:
            image=man['modules'][mod]['image']
        row = E.result_row(build['status'], mod, fn['obj'], sym)
        brow = E.result_row(base['status'], mod, fn['obj'], sym)
        rva = int(exp, 16) if exp else (int(row['rva'], 16) if row and row.get('rva') else None)
        m = {'status': row['status'] if row else 'MISSING', 'baseline_status': brow['status'] if brow else 'MISSING',
             'expected_rva': exp, 'problems': (row or {}).get('problems', [])[:6]}
        objpath = build['objects'].get(mod, {}).get(fn['obj'])
        if objpath and rva is not None:
            m.update(S.compare(mod, A.suites.input_path(image), objpath, sym, rva))
            if m['status'] not in A.STRICT:
                # Selective compiler knowledge (recon/knowledge/compiler): tags + rule ids, never proof.
                m['compiler_hints'] = KB.hint_ids(mod, A.suites.input_path(image), objpath, sym, rva)
        gains, losses = S.peer_delta(base['status'], build['status'], mod)
        me = '%s!%s' % (fn['obj'], sym)
        m['peer_gains'] = [g for g in gains if g != me]
        m['peer_losses'] = [l for l in losses if l != me]
        m['tu_strict'] = '%d -> %d' % (len({k for k in S.strict_set(base['status'], mod) if k[0] == fn['obj']}),
                                       len({k for k in S.strict_set(build['status'], mod) if k[0] == fn['obj']}))
        m['strict'] = m['status'] in A.STRICT
        out[mod] = m
    return out


def pareto(records):
    valid = [r for r in records if r.get('modules')]

    def costs(r):
        ms = r['modules'].values()
        return (sum(not m['strict'] for m in ms), sum(len(m['peer_losses']) for m in ms),
                sum(m.get('differing_bytes') or 0 for m in ms),
                sum(abs((m.get('candidate_size') or 0) - (m.get('original_size') or m.get('candidate_size') or 0)) for m in ms),
                sum(m.get('mismatch_island_count') or 0 for m in ms))
    return [r['variant'] for r in valid
            if not any(all(x <= y for x, y in zip(costs(q), costs(r))) and costs(q) != costs(r) for q in valid)]


def source_artifact(tu, before, after):
    """Hash-checked unique replacement hunks; no temporary full-TU snapshots.
    Context expands only to distinguish repeated source text. Replay is asserted before
    storage, using the existing sequential private-patch format.
    """
    import difflib
    current, desired = before.decode('latin-1'), after.decode('latin-1')
    edits=[]
    while current != desired:
        oldlines,newlines=current.splitlines(True),desired.splitlines(True)
        _,lo,hi,nlo,nhi=next(op for op in difflib.SequenceMatcher(None,oldlines,newlines,autojunk=False).get_opcodes() if op[0]!='equal')
        start,stop=lo,hi
        while not ''.join(oldlines[start:stop]) or current.count(''.join(oldlines[start:stop]))!=1:
            if start: start-=1
            elif stop<len(oldlines): stop+=1
            else: raise ValueError('Cannot identify a unique replacement in empty TU; reviewed new-source integration required')
        old=''.join(oldlines[start:stop])
        new=''.join(oldlines[start:lo]+newlines[nlo:nhi]+oldlines[hi:stop])
        edits.append({'file':A.tu_text_path(tu),'base_sha256':A.sha(before),'old':old,'new':new})
        current=current.replace(old,new,1)
    assert current.encode('latin-1')==after
    return {'tu':A.tu_key(tu),'edits':edits}


def region_candidate(root, man, scope, path, patch=False):
    """Whole TU source or hash-checked edits across the claimed TUs/private headers, the shared headers of the
    dependency graph and created headers (agentlib.apply_edits); other files are refused.
    """
    if not patch:
        claimed = [t for t in scope['tus'] if A.tu_key(t) not in scope.get('created', ())]  # a delta's new TUs bring text
        if len(claimed) != 1: raise ValueError('Multi-TU cluster candidates require --patch')
        data = Path(path).read_bytes()
        if A.sanitized(data.decode('latin-1')).strip().startswith('{'):
            raise ValueError('Region candidates need complete ordinary source or --patch; bodies need FUNC')
        tu = claimed[0]
        rel = A.tu_text_path(tu)
        old = (root/rel).read_bytes()
        A.preserve_line_endings(old, data, rel)
        (root/rel).write_bytes(data)
        files = {rel:data} if old != data else {}
        artifact = source_artifact(tu,old,data) if files else None
        return files,data,'region_source',artifact
    value = A.load_patch(path)
    private = {rel for t in scope['tus'] for rel in A.private_files(root,man,t)}
    new_files = {A.tu_text_path(t) for t in scope['tus'] if A.tu_key(t) in scope.get('created', ())}
    files, created = A.apply_edits(root, value['edits'], private, allow_dormant=True, new_files=new_files)
    files = {rel:b for rel,b in files.items() if not (root/rel).exists() or (root/rel).read_bytes()!=b}
    for rel,b in files.items():
        (root/rel).parent.mkdir(parents=True, exist_ok=True)
        (root/rel).write_bytes(b)
    A.verify_created(root, created)
    return files,Path(path).read_bytes(),'region_patch',value


def region_feedback(candidate, base, scope):
    """Whole-module exploratory checks grouped by owning region and residual shape."""
    objects = {A.tu_obj(t):t for t in scope['tus']}
    summary, observations, groups = {}, {}, {}
    current = A.ledgercheck.rows(candidate['status'])
    for mod in scope['modules']:
        old, new = S.rows(base['status'],mod), S.rows(candidate['status'],mod)
        corrections = {}
        for k,r in old.items():   # reviewed identity corrections; protected rows a reviewed delta moved (kept_key)
            moved = (A.ledgercheck.proof_key if r['status'] in A.STRICT else A.ledgercheck.kept_key)((mod,*k),r,current)
            if moved != (mod,*k): corrections[moved[1:]] = k
        buckets = {k:[] for k in ('newly_strict','unchanged_strict','improved_non_strict','unchanged',
                                  'regressed','reference_failures','structural_mismatches')}
        gone = {o for m,o in scope.get('dropped',()) if m==mod}    # objects a reviewed delta stopped building for this image
        if gone: buckets['dropped'] = []
        for key,r in new.items():
            if key[0] not in objects: continue
            before = old.get(key,old.get(corrections.get(key),{}))
            fn = key[1]
            obs = observations.setdefault(key,{'function':fn,'obj':key[0],'suite':A.SUITE,
                               'tu':A.tu_key(objects[key[0]]),'modules':{}})
            m = {'status':r['status'],'baseline_status':before.get('status','MISSING'),
                 'strict':r['status'] in A.STRICT,'rva':r.get('rva'),'size':r['size'],
                 'peer_gains':[],'peer_losses':[],'problems':r.get('problems',[])[:6]}
            located = r.get('rva') or r.get('expected') or objects[key[0]].get('functions',{}).get(mod,{}).get(fn)
            rva = int(located,16) if isinstance(located,str) else located
            path = candidate['objects'].get(mod,{}).get(key[0])
            oldpath = base['objects'].get(mod,{}).get(before.get('obj',key[0]))
            if path and rva is not None:
                image = A.suites.input_path(A.module_config(mod)['image'])
                needs_detail = r['status'] not in A.STRICT or before.get('status') not in A.STRICT
                m.update(S.compare(mod,image,path,r['func'],rva,with_delta=needs_detail))
                bm = S.compare(mod,image,oldpath,before.get('func',fn),rva,with_delta=False) if oldpath and needs_detail else {}
                m['baseline_difference'] = bm.get('differing_bytes')
            obs['modules'][mod] = m
            label = key[0]+'!'+fn
            if before.get('status') in A.STRICT:
                buckets['unchanged_strict' if A.RANK.get(r['status'],0)>=A.RANK[before['status']] and
                        before.get('rva')==r.get('rva') and before.get('size')==r['size'] else 'regressed'].append(label)
            elif r['status'] in A.STRICT: buckets['newly_strict'].append(label)
            elif isinstance(m.get('differing_bytes'),int) and isinstance(m.get('baseline_difference'),int):
                bucket = 'improved_non_strict' if m['differing_bytes']<m['baseline_difference'] else (
                         'regressed' if m['differing_bytes']>m['baseline_difference'] else 'unchanged')
                buckets[bucket].append(label)
            else: buckets['unchanged'].append(label)
            if r.get('problems') and any(re.search('reloc|bind|refer|conflict|data',p,re.I) for p in r['problems']):
                buckets['reference_failures'].append(label)
            residual = m.get('residual')
            if residual and r['status'] not in A.STRICT+('IGNORED','NOT_LINKED','NOT_LINKED_UNCONFIRMED'):
                mode = objects[key[0]].get('cflags',{}).get(mod) or A.module_config(mod).get('cflags')
                group = A.digest([mod,key[0],mode,residual['class'],residual.get('shape_hash'),
                                  before.get('status') in A.STRICT])[:16]
                g = groups.setdefault(group,{'image':mod,'object':key[0],'compiler_mode':mode,
                        'residual':residual,'members':[],'classification':'heuristic guidance'})
                g['members'].append(label)
                if residual['class']=='structural source': buckets['structural_mismatches'].append(label)
        # Missing rows and collateral losses are always visible, including outside the region.
        for key,r in old.items():
            if key[0] in objects and key not in new and key not in corrections.values():
                # A dropped object's accepted and protected rows must have moved (corrections); its other rows (a stray
                # duplicate copy, an ambiguous copy) go with its link, which is no regression.
                if key[0] in gone and r['status'] not in A.STRICT+('IGNORED','NOT_LINKED'):
                    buckets['dropped'].append(key[0]+'!'+key[1]+' [dropped]')
                else: buckets['regressed'].append(key[0]+'!'+key[1]+' [missing]')
        gains,losses = S.peer_delta(base['status'],candidate['status'],mod)
        for key,obs in observations.items():
            if mod in obs['modules']:
                me = key[0]+'!'+key[1]
                obs['modules'][mod]['peer_gains'] = [x for x in gains if x!=me]
                obs['modules'][mod]['peer_losses'] = [x for x in losses if x!=me]
        summary[mod] = {'counts':{k:len(v) for k,v in buckets.items()}, 'items':buckets,
                        'identity_corrections':{o+'!'+s:n+'!'+f for (n,f),(o,s) in corrections.items()},
                        'whole_module_gains':gains,'whole_module_losses':losses,
                        'binding_conflicts':candidate['status'].get(mod,{}).get('conflicts',{})}
    from promote import protect
    bad = protect({m:base['status'][m] for m in scope['modules']},candidate['status'],scope)
    bad += A.ledgercheck.compare({m:base['status'][m] for m in scope['modules']},candidate['status'])
    safe = not bad and not candidate['rc']
    return {'scope':scope['id'],'kind':scope['kind'],'images':summary,'residual_groups':groups,
            'strict_safe_exploratory':safe,'protected_failures':bad,
            'retain':'Strict-safe frontier and useful source/layout facts; full all-eight gate still required' if safe else
                     'Keep diagnosis/negative knowledge; candidate is ineligible for acceptance',
            'delegate':'Bounded source discriminators with explicit predictions; deterministic compiles and comparisons',
            'strong_pass':'Shared unexplained residual / TU declaration or inline context; inspect group members together'}, list(observations.values())


def local_discriminator(local_builds, base, scope):
    """Reject guaranteed accepted-byte loss before whole-module work.
    Local binding failures alone are insufficient: other objects may resolve them.
    Missing outside objects are baseline placeholders, never newly verified evidence.
    """
    owners = {A.tu_obj(t) for t in scope['tus']}
    emitted, objects, losses = {}, {}, []
    for local in local_builds:
        for module,status in local['status'].items():
            emitted.setdefault(module,{}).update({k:r for k,r in S.rows(local['status'],module).items() if k[0] in owners})
        for module,oo in local['objects'].items(): objects.setdefault(module,{}).update({o:p for o,p in oo.items() if o in owners})
    for module in scope['modules']:
        for key,row in S.rows(base['status'],module).items():
            if key[0] not in owners or row['status'] not in A.STRICT: continue
            path = objects.get(module,{}).get(key[0])
            if not path: continue
            response = S.compare(module,A.suites.input_path(A.module_config(module)['image']),path,row['func'],int(row['rva'],16),with_delta=False,expected_size=row['size'])
            if not response.get('present'):
                corrected = A.ledgercheck.identity_target((module,*key),row)
                replacement = objects.get(module,{}).get(corrected[1])
                if corrected != (module,*key) and replacement:
                    response = S.compare(module,A.suites.input_path(A.module_config(module)['image']),replacement,corrected[2],int(row['rva'],16),with_delta=False,expected_size=row['size'])
            if (not response.get('present') or response.get('candidate_size') != row['size'] or
                    response.get('differing_bytes',0)>0):
                losses.append(module+':'+key[0]+'!'+key[1])
    if not losses: return None
    status = {}
    for module in scope['modules']:
        prior = dict(base['status'][module])
        prior['results'] = [r for r in prior['results'] if r['obj'] not in owners] + list(emitted.get(module,{}).values())
        status[module] = prior
    return {'rc':1,'status':status,'objects':objects,'known_strict_byte_losses':losses,
            'uncertainty':'Local TU verdicts only; outside-region rows are baseline placeholders; whole-module binding checks skipped'}


def search_region(paths, tu_hint=None, cluster=None, patch=False, meta=None, keep=False, pin_rev=None, quiet=False,
                  delta=None):
    """DELTA: a reviewed manifest delta (agentlib.load_delta) applied to each candidate's scratch manifest and tree.
    Accepted rows of the functions it moves keep their claims only under the reviewed identity-move rule."""
    A.ensure_consistent()
    unit = A.load_delta(delta) if delta else None
    moves = A.delta_moves(unit, A.ledgercheck.load()) if unit else {}
    with contextlib.ExitStack() as gate:
        gate.enter_context(A.ledgercheck.reviewed_moves(moves))
        return _search_region(paths, tu_hint, cluster, patch, meta, keep, pin_rev, quiet, unit, moves, gate)


def _search_region(paths, tu_hint, cluster, patch, meta, keep, pin_rev, quiet, unit, moves, gate):
    A.ensure_consistent()
    meta = meta or {}
    scope = A.resolve_scope(tu_hint=tu_hint,cluster=cluster)
    if unit: scope = A.delta_scope(scope,unit)
    man = unit['manifest'] if unit else A.manifest()
    prior = K.index()
    negative = {fn['obj']+'!'+fn['symbol']:K.guard_family(fn,meta,prior) for fn in scope['functions']}
    negative = {fn:families for fn,families in negative.items() if families}
    if negative and not quiet: print('Relevant prior families: '+json.dumps(negative),flush=True)
    inputs = A.canonical_inputs(pin_rev)
    base = E.baseline(inputs,pin_rev=pin_rev)
    kept = A.delta_kept(unit,base['status']) if unit else {}
    gate.enter_context(A.ledgercheck.reviewed_moves({},kept))
    prior = K.index()
    analysis_id = A.digest([A.sha(Path(__file__).read_bytes()),A.sha(Path(K.__file__).read_bytes())])
    previous_receipts = [value for _,value in prior.get('_regions',{}).get(scope['id'],[])]
    round_id = meta.get('round') or max([(r.get('round') or 0) for rr in prior['histories'].values() for r in rr
                                   if r.get('tu') in {A.tu_key(t) for t in scope['tus']} and isinstance(r.get('round'),int)]+[0])+1
    if not isinstance(round_id,int) or round_id<1: raise ValueError('Round must be a positive integer')
    recent = {}
    records, summaries, artifacts, output_ids = [], [], {}, set()
    if unit:
        delta_id = E.put('patches',A.json_bytes({'manifest_delta':unit['value'],
                         'files':{rel:b.decode('latin-1') for rel,b in unit['files'].items()}}),'.json')
        artifacts[delta_id] = {'kind':'manifest_delta','files':sorted(unit['files'])}
    for path in paths:
        with S.tree(keep=keep,label='region-search',man=unit and unit['manifest'],overrides=unit and unit['files']) as root:
            if unit: A.delta_tree(root,unit)
            files,data,kind,artifact = region_candidate(root,man,scope,path,patch)
            if unit: A.delta_defined(root,unit)
            private_identity = A.digest({rel:A.sha(b) for rel,b in files.items() if rel not in {t['source'] for t in scope['tus']}})
            aid = E.put('patches',A.json_bytes(artifact),'.json') if artifact else None
            if aid: artifacts[aid] = {'kind':'region_patch','files':sorted(files)}
            local = None
            local_builds = []
            # Multiple owning TUs are compiled together; stage-one evidence stays local.
            for tu in scope['tus']:
                local = S.build(root,modules=list(scope['modules']),cache=E.OBJCACHE,pin_rev=pin_rev,tu_filter=tu['source'])
                local_builds.append(local)
                if local['rc']: break
            if local and local['rc']:
                summaries.append({'variant':Path(path).stem,'outcome':'local_build_error','error':failure_summary(local['log'])})
                continue
            try:
                if unit: A.delta_inert(unit,*[b['status'] for b in local_builds])     # a locator of no emitted row does nothing
            except ValueError as e:
                message = str(e)
                outcome = ('not_linked_unconfirmed' if 'NOT_LINKED_UNCONFIRMED' in message else
                           'invalid_not_linked_declaration' if 'declare_not_linked' in message or
                           'declares not_linked' in message else 'inert_locator')
                summaries.append({'variant':Path(path).stem,'outcome':outcome,'error':message[:1800]})
                continue
            from promote import object_identity
            # Objects of every claimed TU, code + data + relocations, under the same baseline.
            region_id = A.digest({m:{obj:object_identity(root/'build'/next(s for s in A.suites.SUITES if m in A.suites.manifest(s)['modules'])/m/obj)
                                for obj in {A.tu_obj(t) for t in scope['tus']} if (root/'build'/next(s for s in A.suites.SUITES if m in A.suites.manifest(s)['modules'])/m/obj).exists()}
                               for m in scope['modules']})
            if unit: region_id = A.digest({'objects':region_id,'manifest_delta':unit['identity']})
            reusable = next((r for r in previous_receipts
                             if r.get('kind')=='region-search' and r.get('scope')==scope['id'] and
                             r.get('analysis_identity')==analysis_id and r.get('baseline')==base['digest'] and
                             any(s.get('region_output_id')==region_id and s.get('private_header_identity')==private_identity
                                 for s in r.get('summaries',[]))),None)
            rejected = local_discriminator(local_builds,base,scope)
            if (region_id,private_identity) in recent:
                feedback,observed = recent[region_id,private_identity]
                observed = json.loads(json.dumps(observed))
                stage,build = 'identical-region/regression-reused',None
            elif rejected:
                feedback,observed = region_feedback(rejected,base,scope)
                feedback['known_strict_byte_losses'] = rejected['known_strict_byte_losses']
                feedback['uncertainty'] = rejected['uncertainty']
                stage,build = 'local-TU/accepted-byte-loss',None
                recent[region_id,private_identity] = feedback,json.loads(json.dumps(observed))
            elif reusable:
                feedback = next(s['feedback'] for s in reusable['summaries'] if s.get('region_output_id')==region_id and
                                s.get('private_header_identity')==private_identity)
                observed = [r for r in reusable['observations'] if r.get('region_output_id')==region_id]
                observed = json.loads(json.dumps(observed))
                stage = 'identical-region/regression-reused'
                build = None
            else:
                build = S.build(root,modules=list(scope['modules']),cache=E.OBJCACHE,pin_rev=pin_rev)
                feedback,observed = region_feedback(build,base,scope)
                stage = 'whole-module/regression-checked'
                recent[region_id,private_identity] = feedback,json.loads(json.dumps(observed))
            stages = local_builds + ([build] if build else [])
            summary = {'variant':Path(path).stem,'candidate_sha256':aid,'region_output_id':region_id,
                       'feedback':feedback,'stage':stage,'build':{'seconds':sum(b['seconds'] for b in stages),
                       'cache':{k:sum(b['cache'][k] for b in stages) for k in ('hits','misses')},
                       'stages':len(stages)}}
            summary['private_header_identity'] = private_identity
            summaries.append(summary)
            for r in observed:
                r.update(variant=Path(path).stem,candidate_sha256=aid,candidate_kind='region_patch',
                         family=meta.get('family','unspecified'),prediction=meta.get('prediction'),falsifier=meta.get('falsifier'),
                         round=round_id,region_output_id=region_id,verification_context=base['digest'],outcome='observed',
                         **{k:meta[k] for k in ('verdict','new_discriminator','new_evidence','blocker','conclusion','model','tokens',
                                             'bounded_discriminator','reentry_condition','compiler_search') if k in meta})
                r['effective_output_id'] = K.output_identity(r['modules'])
                r['new_effective_output'] = bool(r['effective_output_id']) and r['effective_output_id'] not in prior['outputs'] and r['effective_output_id'] not in output_ids
                output_ids.add(r['effective_output_id'])
                records.append(r)
            if A.canonical_inputs(pin_rev)!=inputs: raise RuntimeError('Canonical inputs changed during region search')
    receipt = {'version':1,'kind':'region-search','scope':scope['id'],'scope_kind':scope['kind'],
               'suite':A.SUITE,'baseline':base['digest'],'analysis_identity':analysis_id,
               'source_identity':{t['source']:inputs.get(t['source']) for t in scope['tus']},
               **({'manifest_delta':A.delta_record(unit,moves,kept)} if unit else {}),
               'lane':meta.get('lane','region-owner'),'model':meta.get('model'),'tokens':meta.get('tokens'),
               'round':round_id,'matching_negative_knowledge':negative,
               'observations':records,'summaries':summaries,'artifacts':artifacts,
               'handoff':{'claimed_region':scope['id'],'baseline_identity':base['digest'],
                          'current_source_identity':{t['source']:inputs.get(t['source']) for t in scope['tus']},
                          'candidate_identity':list(artifacts),'tested_hypothesis':meta,
                          'strict_safe_frontier':K.region_frontier([('this result',{'summaries':summaries})]),
                          'negative_knowledge':[{'candidate':s.get('candidate_sha256'),'failures':s.get('feedback',{}).get('protected_failures',[])}
                              for s in summaries if not s.get('feedback',{}).get('strict_safe_exploratory')],
                          'blockers':meta.get('blocker'),'next_discriminator':meta.get('next_discriminator'),
                          'status':'working',
                          'ungated_work':meta.get('ungated_work'),'last_verified_checkpoint':'exploratory whole-module checks; no publication'}}
    path = K.write_receipt(receipt)
    out = {'result_file':str(path),'scope':scope['id'],'candidates':len(paths),
           **({'manifest_delta':{'sha256':unit['sha256'],'identity_moves':len(moves),'kept_moves':len(kept),
                                 'located':sum(len(x['functions']) for x in unit['located']),
                                 'folded':sum(len(x['functions']) for x in unit['folded']),
                                 'not_linked_declared':sum(len(x['functions']) for x in unit['not_linked_declared']),
                                 'dropped':sum(len(x['modules']) for x in unit['dropped'])}} if unit else {}),
           'summaries':[{'variant':s.get('variant'),'outcome':s.get('outcome'),'stage':s.get('stage'),'error':s.get('error'),
                         'counts':{m:v['counts'] for m,v in s.get('feedback',{}).get('images',{}).items()},
                         'safe':s.get('feedback',{}).get('strict_safe_exploratory'),
                         'residual_groups':len(s.get('feedback',{}).get('residual_groups',{}))} for s in summaries]}
    if not quiet: print(json.dumps(out,indent=1))
    return records,out


def search(func, paths, patch=False, tu_hint=None, meta=None, insight=None, rvas=None, keep=False, pin_rev=None,
           quiet=False):
    A.ensure_consistent()
    man = A.manifest()
    fn = A.resolve(func, None, tu_hint, man)
    sym, tu = fn['symbol'], fn['tu']
    meta = meta or {}
    negative = K.guard_family(fn, meta)
    if negative and not quiet:
        print('Relevant prior families: ' + json.dumps(negative, separators=(',', ':')), flush=True)
    rv = parse_rvas(rvas, fn)
    scratch_man, _ = with_rvas(man, tu, sym, rv)
    inputs = A.canonical_inputs(pin_rev)
    base = E.baseline(inputs, pin_rev=pin_rev)
    prior = E.history(sym, fn['obj'])
    round_id = meta.get('round') or max([r.get('round') or 0 for r in prior] + [0]) + 1
    if not isinstance(round_id, int) or round_id < 1:
        raise ValueError('Round must be a positive integer')
    environment = {'function': sym, 'tu': A.tu_key(tu), 'tu_entry': A.digest(tu), 'canonical_inputs': A.inputs_digest(inputs),
                   'baseline': base['digest'], 'tools': base.get('tools'), 'pin_rev': pin_rev, 'rvas': {k: hex(v) for k, v in rv.items()},
                    'search_tools': {n: A.sha((A.SCRIPTS / 'agent' / n).read_bytes())
                                     for n in ('search.py', 'scratch.py', 'agentlib.py', 'progress.py')}}
    env_id = A.digest(environment)
    all_history = K.index()
    analysis_id = A.digest([A.sha(Path(__file__).read_bytes()),A.sha(Path(K.__file__).read_bytes())])
    observed = set(all_history['outputs'])
    reusable = [r for rr in all_history['histories'].values() for r in rr
                if r.get('verification_context') == base['digest'] and r.get('analysis_identity') == analysis_id and
                   r.get('tu_output_id') and r.get('modules')]
    records = []
    with A.exclusive(A.AGENT / 'locks' / ('search-%s.lock' % A.slug(sym))):
        if E.history(sym, fn['obj']) != prior:
            raise RuntimeError('History changed; retry the round')
        for path in paths:
            record = {'function': sym, 'suite': A.SUITE, 'obj': fn['obj'], 'tu': A.tu_key(tu), 'round': round_id, 'variant': Path(path).stem,
                      'parent': meta.get('parent'), 'family': meta.get('family', 'unspecified'),
                      'description': meta.get('description', Path(path).name), 'prediction': meta.get('prediction'),
                      'falsifier': meta.get('falsifier'), 'environment': env_id,
                      'verification_context': base['digest'],
                      'analysis_identity':analysis_id,
                      **{k:meta[k] for k in ('verdict','new_discriminator','new_evidence','blocker','conclusion',
                                           'bounded_discriminator','reentry_condition','compiler_search') if k in meta}}
            try:
                with S.tree(man=scratch_man, keep=keep, label='search') as root:
                    original_source = (root / A.tu_text_path(tu)).read_bytes()
                    files, data, kind = candidate_tree(root, man, tu, sym, path, patch)
                    record['candidate_kind'] = kind
                    record['submitted_sha256'] = A.sha(data)
                    if kind == 'source' and files:
                        data = A.json_bytes(source_artifact(tu, original_source, files[A.tu_text_path(tu)]))
                        record['candidate_kind'] = 'tu_patch'
                    if files or kind == 'body':
                        artifact_patch = record['candidate_kind'] == 'tu_patch'
                        record['candidate_sha256'] = E.put('patches' if artifact_patch else 'bodies', data, '.json' if artifact_patch else '.cpp')
                    record['files'] = sorted(files)
                    record['private_header_identity'] = A.digest({rel:A.sha(b) for rel,b in files.items() if rel!=A.tu_text_path(tu)})
                    # Local TU compilation rejects compiler errors cheaply. Only an identical
                    # whole-TU object under the same baseline/proof context can reuse regression
                    # evidence. Equal target bytes alone never imply unchanged peers.
                    local = S.build(root, modules=list(fn['modules']), cache=E.OBJCACHE, pin_rev=pin_rev,
                                    tu_filter=tu['source'])
                    if keep:
                        record['scratch'] = str(root)
                    if local['rc'] or not all(local['objects'].get(m, {}).get(fn['obj']) for m in fn['modules']):
                        record.update(outcome='compile_error', compiler_error=failure_summary(local['log']), stage='local-TU')
                    else:
                        from promote import object_identity
                        record['tu_output_id'] = A.digest({m:object_identity(local['objects'][m][fn['obj']]) for m in fn['modules']})
                        reuse = next((r for r in reusable if r['tu_output_id'] == record['tu_output_id'] and
                                      r['obj'] == fn['obj'] and r['function'] == sym and
                                      r.get('private_header_identity') == record['private_header_identity']), None)
                        if reuse:
                            record['modules'] = reuse['modules']
                            record['reuse_ref'] = reuse.get('ref')
                            record['build'] = {'rc': 0, 'seconds': local['seconds'], 'cache': local['cache']}
                            record['stage'] = 'identical-TU/regression-reused'
                        else:
                            b = S.build(root, modules=list(fn['modules']), cache=E.OBJCACHE, pin_rev=pin_rev)
                            record['modules'] = respond(b, base, fn, man, sym, scratch_man)
                            record['build'] = {'rc': b['rc'], 'seconds': local['seconds'] + b['seconds'],
                                              'cache': {k:local['cache'][k] + b['cache'][k] for k in ('hits','misses')}}
                            record['stage'] = 'whole-module/regression-checked'
                            reusable.append(record)
                        record['effective_output_id'] = K.output_identity(record['modules'])
                        record['outcome'] = 'observed'
                        record['new_effective_output'] = bool(record['effective_output_id']) and record['effective_output_id'] not in observed
                        record['duplicate_refs'] = all_history['outputs'].get(record['effective_output_id'], [])[:3]
                        observed.add(record['effective_output_id'])
            except ValueError as e:                 # candidate does not apply (span, patch base, private rule)
                record.update(outcome='rejected', error=str(e)[:1000])
            changed = A.changed_inputs(inputs, A.canonical_inputs(pin_rev))
            if changed:
                raise RuntimeError('Canonical inputs changed during scratch search: %s' % changed[:8])
            records.append(record)
            if not quiet:
                parts = [record['variant'], record['outcome']]
                for mod, m in (record.get('modules') or {}).items():
                    parts.append('%s:%s diff=%s first=%s losses=%d gains=%d' % (
                        mod, m['status'], m.get('differing_bytes'), m.get('first_difference'), len(m['peer_losses']),
                        len(m['peer_gains'])))
                    if m.get('compiler_hints'):
                        parts.append('hints=%s' % ','.join(m['compiler_hints']['rules'][:3]))
                if record.get('error'):
                    parts.append(record['error'][:200])
                print('  '.join(str(p) for p in parts), flush=True)
        all_rows = prior + records
        productive = G.classify_rounds(all_rows).get(round_id, False)
        novel_output = any(r.get('new_effective_output') for r in records)
        stagnant = G.stagnant_tail(all_rows)
        for r in records:
            r.update(productive_round=productive, productivity_rule=G.PRODUCTIVITY_RULE,
                     insight=insight, stagnant_rounds=stagnant)
        receipt = K.write_receipt({'version': 1, 'kind': 'search', 'suite': A.SUITE, 'obj': fn['obj'],
                     'function': sym, 'lane': meta.get('lane', 'worker'), 'environment': environment,
                     'model':meta.get('model'),'tokens':meta.get('tokens'),
                     'observations': records})
    result = {'function': sym, 'round': round_id, 'variants': len(records), 'result_file': str(receipt),
              'effective_groups': len({r.get('effective_output_id') for r in records if r.get('effective_output_id')}),
              'pareto_variants': pareto(records), 'productive': productive, 'novel_output': novel_output,
              'stagnant_rounds': stagnant, 'productivity_rule': G.PRODUCTIVITY_RULE,
              'strict_in_all_modules': [r['variant'] for r in records if r.get('modules') and all(m['strict'] for m in r['modules'].values())],
              'guidance': 'Demonstrated stagnation: consider a new hypothesis family or meta-analysis (no enforced stop).'
              if stagnant >= 10 else 'Continue while experiments yield useful information.'}
    if not quiet:
        print(json.dumps(result, indent=1))
    return records, result


def main(argv):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('items', nargs='+')
    ap.add_argument('--patch', action='store_true')
    ap.add_argument('--tu')
    ap.add_argument('--cluster')
    ap.add_argument('--meta', type=Path)
    ap.add_argument('--insight')
    ap.add_argument('--rva', action='append')
    ap.add_argument('--keep', action='store_true', help='keep the scratch trees (paths in the history record)')
    ap.add_argument('--pin-rev', help='use build_engine.py/engverify.py as committed at this git revision')
    ap.add_argument('--suite', choices=A.suites.SUITES, default='engine')
    ap.add_argument('--manifest-delta', type=Path, help='reviewed TU structure change (JSON, agentlib.apply_delta) '
                    'applied with a --tu/--cluster region candidate')
    a = ap.parse_args(argv)
    A.configure(a.suite)
    region = bool(a.cluster or (a.tu and Path(a.items[0]).exists()))
    function = None if region else a.items[0]
    candidates = [Path(x) for x in (a.items if region else a.items[1:])]
    paths = []
    for p in candidates:
        paths.extend(sorted(p.glob('*.json' if a.patch else '*.cpp')) if p.is_dir() else [p])
    if not paths:
        ap.error('No candidates found')
    meta = A.read_json(a.meta) if a.meta else None
    if a.manifest_delta and not region:
        ap.error('--manifest-delta needs a --tu/--cluster region candidate')
    if region:
        if a.rva: ap.error('Region --rva needs a reviewed manifest edit; use FUNC --rva')
        search_region(paths,a.tu,a.cluster,a.patch,meta,a.keep,a.pin_rev,delta=a.manifest_delta)
    else:
        search(function,paths,a.patch,a.tu,meta,a.insight,a.rva,a.keep,a.pin_rev)


if __name__ == '__main__':
    main(sys.argv[1:])
