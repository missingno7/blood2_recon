"""Small active-state queries; large evidence is progressive, cold history is explicit.

Suite is inferred for module-qualified RVAs and unique renderer names when --suite is omitted.

python scripts/agent/context.py next --capability synthesis
python scripts/agent/context.py context FUNC [--more --diff --asm --callers --seed]
python scripts/agent/context.py state|best|tried|residual|similar FUNC
python scripts/agent/context.py blockers|gc|refresh
python scripts/agent/context.py record --meta insight.json
"""
import argparse, json, os, sys
from pathlib import Path
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import agentlib as A
import scratch as S
import evidence as E
import knowledge as K
import compiler_kb as KB

COMMANDS = ('context', 'hints', 'state', 'best', 'tried', 'residual', 'similar', 'blockers', 'next',
            'gc', 'refresh', 'record', 'migrate', 'claim', 'resume', 'status', 'index')


def flags(tu, module):
    man = next(A.suites.manifest(s) for s in A.suites.SUITES if module in A.suites.manifest(s)['modules'])
    peer = next(t for t in man['translation_units'] if t['source'] == tu['source'] and A.tu_obj(t) == A.tu_obj(tu))
    lib = man.get('libraries', {}).get(peer.get('lib'), {})
    return {'cflags': peer.get('cflags', {}).get(module, lib.get('cflags', man['modules'][module]['cflags'])),
            'defines': peer.get('defines', {}).get(module, []), 'include_dirs': peer.get('include_dirs', man['include_dirs'])}


def clipped(text, limit):
    if len(text) <= limit: return {'text': text}
    return {'text': text[:limit], 'truncated': True, 'full_bytes': len(text.encode('utf-8')), 'request': '--more'}


def region_packet(tu_hint=None, cluster=None, more=0, diff=False, asm=False, callers=False, seed=False):
    # A supported but unwritten region is a research packet, not permission to invent
    # ownership. Search/promotion continue to require actual manifest TUs.
    idx = K.index()
    region = idx['targets'].get(cluster) if cluster else None
    if region and region.get('kind')=='region' and not region.get('sources'):
        module = region['modules'][0]
        spans = K._union((int(m['rva'],16), int(m['rva'],16) + m['size'])
                         for m in region['members'] if m.get('size'))
        return {'scope':cluster,'kind':'cluster','owning_tus':[], 'images':region['modules'],
                'functions':region['members'], 'ancestry':region.get('seed_support'),
                'unresolved_native_bytes':{module:sum(end-start for start,end in spans)},
                'blockers':['Confirm source/TU ownership and interfaces before compiling a candidate'] if region['members'] else [],
                'uncertainty':region.get('uncertainty'),'claim':idx.get('claims',{}).get(cluster),
                'more':'--seed: ancestry records are referenced in analysis/leverage.json; integration must establish ownership'}
    scope = A.resolve_scope(tu_hint=tu_hint,cluster=cluster)
    ledger = A.ledgercheck.load()
    coverage = K.native_coverage(ledger)
    full = {}
    for suite in A.suites.SUITES:
        full.update(A.read_status(A.ROOT/'analysis'/(suite+'_recon_status.json')))
    rows, unresolved, native = [], [], {}
    for fn in scope['functions']:
        accepted = K.accepted(ledger,fn['obj'],fn['symbol'])
        per = {}
        for m in fn['modules']:
            observed = E.result_row(full,m,fn['obj'],fn['symbol']) or {}
            expected = fn['modules'][m].get('expected')
            anchor = hex(expected) if isinstance(expected,int) else expected
            located = accepted.get(m,{}).get('rva') or observed.get('rva') or observed.get('expected') or anchor
            per[m] = {'status':accepted.get(m,{}).get('status',observed.get('status','NOT_EMITTED')),
                      'accepted':m in accepted,'rva':located,'location_basis':'accepted' if m in accepted else
                          'last generated/expected' if observed else 'manifest locator; not an emitted-body claim' if anchor else
                          'no emitted result or native locator',
                      'size':accepted.get(m,{}).get('size',observed.get('size'))}
            status = per[m]['status']
            pending = (m not in accepted and status not in ('IGNORED','NOT_LINKED','NOT_LINKED_UNCONFIRMED')
                       and (status != 'NOT_EMITTED' or located)
                       and not coverage.resolved(m, fn['symbol'], observed, anchor))
            per[m]['unresolved'] = bool(pending)
            if pending and located:
                start = int(located,16)
                size = coverage.sizes.get((m, start)) or S.original_size(m,start) or 0
                native.setdefault(m,[]).extend(coverage.remaining(m, start, size))
        row = {'function':fn['symbol'],'object':fn['obj'],'images':per}
        rows.append(row)
        if any(v['unresolved'] for v in per.values()):
            k = K.record(fn,idx,ledger)
            unresolved.append({'target':k['id'],'function':fn['symbol'],'declaration':A.undecorate(fn['symbol']),'object':fn['obj'],
                               'residuals':k.get('residuals',{}),'residual_current':k.get('residual_current',False),
                               'frontier':k.get('frontier',[]),
                               'families':k.get('families',{}),'insights':k.get('insights',[])+k.get('shared_insights',[]),
                               'blockers':k.get('blockers',[]),'stagnant_rounds':k.get('stagnant_rounds',0),
                               'reentry':k.get('new_evidence') or k.get('bounded_discriminator') or
                                          'State a new discriminator/evidence before repeating a failed family',
                               'cold_refs':k.get('cold_refs',[]),'seed_support':k.get('seed_support'),
                               'compiler_hints':{m:[r['id'] for r in h['rules']] for m,h in KB.hints_from_residuals(
                                   k.get('residuals',{}),{m:flags(fn['tu'],m)['cflags'] for m in fn['modules']}).items()}})
    provenance = A.read_json(A.ROOT/'recon/provenance.json')['files']
    sources = [{ 'file':t['source'],'object':A.tu_obj(t),'sha256':A.sha((A.ROOT/t['source']).read_bytes()),
                 'provenance':{k:v for k,v in provenance.get(t['source'],{}).items() if k in ('origin','base_path','base_commit','evidence')},
                 'modes':{m:flags(t,m) for m in t['modules']}} for t in scope['tus']]
    # HOT excludes accepted bodies. Full per-function details are progressive.
    out = {'scope':scope['id'],'kind':scope['kind'],'owning_tus':sources,'images':list(scope['modules']),
           'claim':idx.get('claims',{}).get(scope['id']),
           'strict_safe_region_frontier':idx.get('region_frontiers',{}).get(scope['id'],[]) if unresolved else [],
           'interfaces':[{'file':t['source'],'direct_includes':[name for _,name in A.INCLUDE.findall((A.ROOT/t['source']).read_bytes().decode('latin-1'))]}
                         for t in scope['tus']],
           'functions':rows,'unresolved_native_bytes':{m:sum(end-start for start,end in K._union(rr))
                                                      for m,rr in native.items()},
           'opportunity_scope':'Explicit native locators, deduplicated by image/RVA; NOT_EMITTED anchors remain source/compilation work, never proof of an emitted body',
           'unresolved':unresolved if more else [{k:v for k,v in r.items() if k not in ('families','frontier','insights')}
                 | {'frontier':[{'candidate':f.get('candidate_sha256'),'unsafe':f['unsafe'],'ref':f['ref']} for f in r['frontier']],
                    'families_total':len(r['families']),
                    'families':[{ 'family':n,'verdict':v['verdict'],'attempts':v['attempts'],
                                 'conclusion':str(v.get('conclusion') or v.get('falsifier') or '')[:240]}
                                for n,v in list(r['families'].items())[:3]], 'insights':r['insights'][-2:]} for r in unresolved],
           'shared_residuals':[{ 'id':c['id'],'class':c.get('class'),'members':c.get('members',[]),'insights':c.get('insights',[])}
                     for c in idx['clusters'].values() if any(m['target'] in {r['target'] for r in unresolved} for m in c.get('members',[]))],
           'more':'--more expands useful unresolved evidence; --diff/--asm/--callers/--seed request detailed evidence'}
    if more or diff or asm or callers or seed:
        out['evidence'] = [packet(r['object']+'!'+r['function'],tu_hint=next(t['source'] for t in scope['tus'] if A.tu_obj(t)==r['object']),
                                 more=more,asm=asm,diff=diff,callers=callers,seed=seed) for r in unresolved]
    return out


def packet(func, module=None, tu_hint=None, other=False, build=False, pin_rev=None, more=0,
           asm=False, diff=False, callers=False, seed=False):
    A.ensure_consistent()
    fn = A.resolve(func, module, tu_hint)
    sym, tu = fn['symbol'], fn['tu']
    if module and module not in fn['modules']:
        raise ValueError('TU is not compiled into ' + module)
    knowledge = K.record(fn)
    mods = [module] if module and not other else list(fn['modules'])
    src = A.ROOT / tu['source']
    data = src.read_bytes()
    provenance = A.read_json(A.ROOT / 'recon/provenance.json')['files'].get(tu['source'], {})
    res = {'target': knowledge['id'], 'function': sym, 'declaration': A.undecorate(sym),
           'tu': A.tu_key(tu), 'object': fn['obj'], 'source_sha256': A.sha(data),
           'provenance': {k:v for k,v in provenance.items() if k in ('origin','base','evidence')},
           'accepted': knowledge['accepted'], 'closed': knowledge['closed'],
           'modules': {m:{'expected_rva': hex(fn['modules'][m]['expected']) if fn['modules'][m]['expected'] is not None else None,
                          'not_linked_declared': fn['modules'][m]['not_linked'], 'flags': flags(tu,m)} for m in mods},
           'tu_context': {'functions': {m:len(v) for m,v in tu.get('functions',{}).items()},
                          'not_linked': {m:len(v) for m,v in tu.get('not_linked',{}).items()},
                          'ignore': tu.get('ignore',{})}}
    limit = 6000 if not more else (24000 if more == 1 else 10**9)
    if not knowledge['closed'] or more:
        try:
            rel, lo, hi = A.locate_body(A.ROOT, A.manifest(), tu, sym)
            text = (A.ROOT / rel).read_bytes().decode('latin-1')
            res['source_span'] = {'file': rel, 'first_line': text[:lo].count('\n')+1,
                                  'last_line': text[:hi].count('\n')+1, **clipped(text[lo:hi],limit)}
        except ValueError as e:
            res['source_span'] = {'error': str(e)}
        res['residual'] = knowledge.get('residuals', {})
        res['residual_current'] = knowledge.get('residual_current',False)
        res['residual_scope'] = 'last canonical-source observation; guidance, never accepted proof; stale if source identity differs'
        res['best'] = [{k:v for k,v in r.items() if k != 'modules'} for r in knowledge.get('frontier',[])][:3]
        families = knowledge.get('families', {})
        names = sorted(families, key=lambda n:(families[n]['verdict'] != 'falsified', n))
        res['tried'] = {n:families[n] for n in names[:(12 if more else 4)]}
        res['tried_total'] = len(families)
        res['blockers'] = knowledge.get('blockers', [])
        res['insights'] = (knowledge.get('insights', []) + knowledge.get('shared_insights', []))[-(12 if more else 4):]
        res['stagnant_rounds'] = knowledge.get('stagnant_rounds',0)
        # Selective compiler knowledge (recon/knowledge/compiler): a few rule ids, never proof.
        coarse = KB.hints_from_residuals(knowledge.get('residuals',{}),{m:flags(tu,m)['cflags'] for m in mods})
        if coarse: res['compiler_hints'] = coarse
    if more:
        inc = A.include_closure(A.ROOT, src, A.tu_include_dirs(A.ROOT, A.manifest(), tu))
        res['types_and_prototypes'] = {'scope': 'source declarations; referenced headers, not inferred binary types',
                                       'headers': sorted(inc), 'signature': A.undecorate(sym)}
    if build or diff or asm:
        base = E.baseline(pin_rev=pin_rev)
        res['baseline'] = {'identity':base['digest'], 'rc':base['rc']}
        for m in mods:
            row = E.result_row(base['status'],m,fn['obj'],sym)
            obj = base['objects'].get(m,{}).get(fn['obj'])
            rva = fn['modules'][m]['expected'] or (int(row['rva'],16) if row and row.get('rva') else None)
            if row:
                res['modules'][m]['verified_observation'] = {k:row.get(k) for k in ('status','rva','size','problems')}
            if obj and rva is not None:
                image = A.suites.input_path(A.module_config(m)['image'])
                res['modules'][m]['response'] = S.compare(m,image,obj,sym,rva)
                cflags = flags(tu,m)['cflags']
                hint = KB.hints_for(KB.symptoms_for(m,image,obj,sym,rva),KB.opt_of(cflags),KB.compiler_of(m,cflags))
                if hint: res['modules'][m]['compiler_hints'] = hint
                if diff:
                    detail = S.delta_show(m,image,obj,sym,rva)
                    res['modules'][m]['diff'] = {k:v for k,v in (detail or {}).items() if k != 'diff'}
                    res['modules'][m]['diff'].update(clipped((detail or {}).get('diff',''),limit))
                if asm:
                    import deltaclass as D
                    pa = D.insns_pe(image,rva,S.original_size(m,rva) or (row or {}).get('size') or 64,D.atlas_names(m))
                    res['modules'][m]['oracle_asm'] = clipped('\n'.join('%4x %s'%(x.off,x.text) for x in pa),limit)
                    got = S.obj_function(obj,sym)
                    if got:
                        o,i,b,_,_ = got
                        pb = D.insns_obj(o,i,0,len(b))
                        res['modules'][m]['object_asm'] = clipped('\n'.join('%4x %s'%(x.off,x.text) for x in pb),limit)
    if callers or seed:
        for m in mods:
            rva = fn['modules'][m]['expected']
            if callers and rva is not None:
                g = E.callgraph(m,A.suites.input_path(A.module_config(m)['image']))
                res['modules'][m]['callers'] = [E.describe(m,x) for x in g['callers'].get(hex(rva),[])][:20 if not more else 1000]
                res['modules'][m]['callees'] = [E.describe(m,x) for x in g['callees'].get(hex(rva),[])][:20 if not more else 1000]
            if seed:
                res['modules'][m]['seeds'] = E.seed_rows(m,rva)[:3 if not more else 12]
                res['modules'][m]['atlas'] = E.atlas_row(m,rva)
    res['more'] = 'Use --more --diff --asm --callers --seed for progressive evidence; cold history via Git refs.'
    return res


def query(command, func=None, **options):
    if command == 'index':
        idx = K.index(rebuild=options.get('rebuild', False))
        return {'identity':idx['identity'], 'targets':len(idx['targets']),
                'ingest':A.read_json(A.AGENT/'knowledge-index-ingest.json')}
    if command == 'status': return A.ledgercheck.status_report(apply=options.get('apply',False))
    if not func and (options.get('tu') or options.get('cluster')):
        region_data = region_packet(options.get('tu'),options.get('cluster'),options.get('more',0),
                               options.get('diff',False),options.get('asm',False),options.get('callers',False),options.get('seed',False))
        if command == 'context': return region_data
        if command == 'state': return {k:region_data.get(k) for k in ('scope','kind','functions','unresolved_native_bytes')}
        if command == 'best': return {'scope':region_data['scope'],'region_frontier':region_data.get('strict_safe_region_frontier',[]),
                     'targets':[{k:r.get(k) for k in ('target','frontier')} for r in region_data.get('unresolved',[])]}
        if command == 'tried': return {'scope':region_data['scope'],'targets':[{k:r.get(k) for k in ('target','families','families_total')}
                                                                      for r in region_data.get('unresolved',[])]}
        if command == 'residual': return {'scope':region_data['scope'],'targets':[{k:r.get(k) for k in ('target','residuals','residual_current')}
                      for r in region_data.get('unresolved',[])],'groups':region_data.get('shared_residuals',[])}
        if command == 'similar': return {'scope':region_data['scope'],'groups':region_data.get('shared_residuals',[])}
        if command in ('claim','resume'):
            if command == 'resume':
                ref = K.index().get('claims',{}).get(region_data['scope'],{}).get('ref')
                latest = K.read_receipt(ref) if ref else {}
                prior = latest.get('source_identity') or {}
                migrated = {A.migrate_tu_key(path): digest for path, digest in prior.items()} if isinstance(prior, dict) else {}
                return {'current':region_data,'handoff':latest.get('handoff'), 'result_ref':ref,
                        'source_current':len(migrated)==len(prior) and migrated=={s['file']:s['sha256'] for s in region_data['owning_tus']},
                        'baseline_current':latest.get('handoff',{}).get('baseline_identity')==A.digest([A.inputs_digest(A.build_inputs()),None])}
            meta = A.read_json(options['meta']) if options.get('meta') else {}
            value = {'version':1,'kind':'claim','scope':region_data['scope'],'lane':meta.get('lane','region-owner'),
                     'source_identity':{s['file']:s['sha256'] for s in region_data['owning_tus']},
                     'handoff':{'claimed_region':region_data['scope'],'owner':meta.get('owner',meta.get('lane')),
                                'baseline_identity':A.inputs_digest(),'functions':len(region_data['functions']),
                                'next_discriminator':meta.get('next_discriminator'),'status':'claimed',
                                'last_verified_checkpoint':'accepted state; exploration not yet started'}}
            return {'claim_file':str(K.write_receipt(value)),'scope':region_data['scope'],'functions':len(region_data['functions'])}
    if command == 'hints':
        full = packet(func,options.get('module'),options.get('tu'),False,True,options.get('pin_rev'))
        return {'function':full['function'],'modules':{m:{k:v.get(k) for k in ('verified_observation','compiler_hints')}
                                                     for m,v in full['modules'].items()},
                'rule':'python scripts/compiler_kb.py rule ID (evidence, experiment, limits)'}
    if command == 'next': return K.next_tasks(options.get('capability'))[:options.get('top',10)]
    if command == 'blockers':
        return [{'target':tid, 'blockers':k.get('blockers',[]), 'stagnant_rounds':k.get('stagnant_rounds',0)}
                for tid,k in K.index()['targets'].items() if not k.get('closed') and
                (k.get('blockers') or k.get('stagnant_rounds',0)>=10)]
    if command in ('gc','refresh','migrate'):
        import lifecycle as L
        return getattr(L,command)(apply=options.get('apply',False))
    if command == 'record':
        value = A.read_json(options['meta'])
        fn = A.resolve(value['function']) if value.get('function') else None
        if fn:
            value = {'version':1, 'kind':'insight', 'suite':A.SUITE, 'obj':fn['obj'],
                     'observations':[dict(value, function=fn['symbol'], tu=A.tu_key(fn['tu']),
                                          source_identity=A.sha((A.ROOT/fn['tu']['source']).read_bytes()))]}
        elif value.get('scope') and value.get('kind') in ('handoff','claim'):
            if not value.get('handoff'): raise ValueError('Region handoff needs a handoff object')
        elif value.get('kind') != 'cluster' or not value.get('id'):
            raise ValueError('Insight needs function, or kind=cluster and id')
        return {'result_file':str(K.write_receipt(value))}
    fn = A.resolve(func, options.get('module'), options.get('tu'))
    k = K.record(fn)
    if command == 'state': return {key:k.get(key) for key in ('id','accepted','modules','closed','tu')}
    if command == 'best': return {'accepted':k['accepted'], 'frontier':k.get('frontier',[])}
    if command == 'tried': return k.get('families',{})
    if command == 'residual': return {'canonical':k.get('residuals',{}), 'candidate':k.get('candidate_residuals',{}),
                                     'scope':'guidance only; last observed source identities in knowledge record'}
    if command == 'similar': return K.similar(fn)
    return packet(func,options.get('module'),options.get('tu'),options.get('other_module',False),
                  False,options.get('pin_rev'),options.get('more',0),options.get('asm',False),
                  options.get('diff',False),options.get('callers',False),options.get('seed',False))


def main(argv):
    if not argv or argv[0] not in COMMANDS: argv = ['context'] + argv
    ap = argparse.ArgumentParser(description=__doc__,formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('command',choices=COMMANDS)
    ap.add_argument('function',nargs='?')
    ap.add_argument('--suite',choices=A.suites.SUITES)
    ap.add_argument('--module'); ap.add_argument('--tu'); ap.add_argument('--pin-rev')
    ap.add_argument('--cluster')
    ap.add_argument('--capability',choices=('mechanical','cheap','medium','deep','synthesis','brute_force','verification'))
    ap.add_argument('--meta',type=Path); ap.add_argument('--top',type=int,default=10)
    ap.add_argument('--more',action='count',default=0)
    ap.add_argument('--rebuild',action='store_true',help='replay all WARM inputs for the derived index')
    for flag in ('asm','diff','callers','seed','other-module','body','history','no-build','families','apply'):
        ap.add_argument('--'+flag,action='store_true')
    a = ap.parse_args(argv); A.configure_query(a.suite, a.module, a.function, a.tu)
    if a.command in ('context','state','best','tried','residual','similar','claim','resume') and not (a.function or a.tu or a.cluster):
        ap.error('Supply FUNC, --tu NAME or --cluster ID')
    if a.command == 'record' and not a.meta: ap.error('record requires --meta')
    options = dict(vars(a)); options.pop('command'); options.pop('function'); options.pop('suite')
    print(json.dumps(query(a.command,a.function,**options),indent=1))


if __name__ == '__main__': main(sys.argv[1:])
