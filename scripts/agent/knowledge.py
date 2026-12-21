"""Compact active evidence. Accepted proof lives only in ledgercheck's state files.

Workers write immutable receipts, never shared target records. The ignored index is a
content-keyed fold of reviewed knowledge + receipts + accepted claims, not another truth.
"""
import copy, datetime, json, re, uuid
from bisect import bisect_right
from collections import defaultdict
from pathlib import Path
import agentlib as A
import progress as G
import receipts as R

CLASSES = ('structural source', 'prototype/type', 'declaration/TU context', 'inlining decision',
           'register allocation', 'branch layout', 'scheduling', 'x87 operand order',
           'commutative addressing', 'relocation/layout', 'data ownership', 'linker artifact', 'unknown')

LIBRARY_STATES = ('FIRST_PARTY_LIBRARY', 'THIRD_PARTY_EXTERNAL')


def _union(spans):
    merged = []
    for start, end in sorted(spans):
        if merged and start <= merged[-1][1]:
            merged[-1] = (merged[-1][0], max(end, merged[-1][1]))
        elif start < end:
            merged.append((start, end))
    return merged


class NativeCoverage:
    """Projection of accepted physical coverage for advisory scheduling."""
    def __init__(self, ledger, inventory, configs):
        spans = defaultdict(list)
        self.sizes, self.copies = {}, defaultdict(set)
        for module, rows in ledger['images'].items():
            for _, symbol, rva, size, state, _ in rows:
                if state in A.STRICT and size > 0:
                    start = int(rva, 16)
                    spans[module].append((start, start + size))
                    self.copies[module, symbol].add((start, size))
        for row in inventory:
            module, start, size = row['module'], int(row['rva'], 16), row['size']
            self.sizes[module, start] = size
            if size > 0 and A.suites.inventory_state(row, configs.get(module, {})) in LIBRARY_STATES:
                spans[module].append((start, start + size))
        self.spans = {m: _union(rows) for m, rows in spans.items()}
        self.ends = {m: [end for _, end in rows] for m, rows in self.spans.items()}

    def remaining(self, module, start, size):
        end = start + size
        rows = self.spans.get(module, ())
        i = bisect_right(self.ends.get(module, ()), start)
        while i < len(rows) and rows[i][0] < end:
            left, right = rows[i]
            if start < left:
                yield start, left
            start = right
            i += 1
        if start < end:
            yield start, end

    def region_members(self, module, members):
        for member in members:
            start = int(member['rva'], 16)
            size = member.get('size') or self.sizes.get((module, start))
            if size is None:
                yield member  # No extent evidence. Preserve the lead without adding bytes.
                continue
            for left, right in self.remaining(module, start, size):
                result = dict(member, rva=hex(left), size=right-left)
                if left != start or right != start + size:
                    result['inventory_rva'] = member['rva']
                yield result

    def resolved(self, module, symbol, observation, locator=None):
        rva = observation.get('rva') or observation.get('expected') or locator
        if rva:
            start = int(rva, 16) if isinstance(rva, str) else rva
            # Only a native extent can close a located target. The emitted size may differ.
            size = self.sizes.get((module, start))
            return bool(size) and not any(self.remaining(module, start, size))
        if observation.get('status') in ('IGNORED', 'NOT_LINKED', 'NOT_LINKED_UNCONFIRMED'):
            return True
        return (observation.get('status', 'NOT_EMITTED') == 'NOT_EMITTED'
                and symbol.startswith('?') and len(self.copies.get((module, symbol), ())) == 1)


def native_coverage(ledger):
    path = Path(A.suites.input_path('analysis/engine_functions.json'))
    inventory = A.read_json(path).get('functions', []) if path.is_file() else []
    return NativeCoverage(ledger, inventory, A.suites.inventory_modules(A.ROOT))


def paths():
    return A.RESULTS, A.KNOWLEDGE


def target_id(suite, obj, sym):
    return suite + '/' + A.slug(obj + '!' + sym)


def accepted(ledger, obj, sym):
    return {m: {'rva': r[2], 'size': r[3], 'status': r[4], 'tu': r[5]}
            for m, rr in ledger['images'].items() for r in rr
            if r[0] == obj and r[1] == A.ledgercheck.stable_symbol(m, obj, sym)}


def residual(response, shape=None, diagnosis=None):
    """Conservative guidance, never a match claim. Unknown is deliberately common.
    Shape is normalized instruction context around the first differing byte island.
    Historical responses without instructions have no shape hash (no fabricated cluster).
    """
    flags = (response.get('deltaclass') or {}).get('flags') or []
    cls = 'unknown'
    if diagnosis in CLASSES:
        cls = diagnosis
    elif 'regalloc' in flags:
        cls = 'register allocation'
    elif 'x87' in flags:
        cls = 'x87 operand order'
    elif 'scheduling' in flags:
        cls = 'scheduling'
    elif any(f.startswith('inline_outline') for f in flags):
        cls = 'inlining decision'
    elif any(f.startswith('layout_or_constant_delta') for f in flags):
        cls = 'prototype/type'
    elif 'branch' in flags:
        cls = 'branch layout'
    elif response.get('differing_bytes', 0) > max(50, (response.get('original_size') or 0) // 3):
        cls = 'structural source'
    return {'class': cls, 'classification': 'heuristic' if not diagnosis else 'reported',
            'shape_hash': A.digest(shape)[:20] if shape else None,
            'first_island_pattern':shape if shape else None,
            'first_difference': response.get('first_difference'),
            'differing_bytes': response.get('differing_bytes'),
            'islands': response.get('mismatch_island_count'),
            'size_delta': ((response.get('candidate_size') or 0) - response['original_size'])
                          if response.get('original_size') else None}


def receipt_path(lane='worker'):
    stamp = datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%S%fZ')
    lane = re.sub('[^A-Za-z0-9_-]', '_', lane)[:40]
    return A.RESULTS / (stamp + '-' + lane + '-' + uuid.uuid4().hex[:12] + '.json')


def write_receipt(value, path=None, shared=None):
    """Exclusive create; no shared append, filename collisions fail closed."""
    p = Path(path) if path else receipt_path(value.get('lane', 'worker'))
    if p.exists(): raise FileExistsError(p)
    value = R.pack(value, shared=shared)
    return write_immutable(p, A.json_bytes(value))


def write_immutable(p, data):
    p.parent.mkdir(parents=True, exist_ok=True)
    with p.open('xb') as f:
        f.write(data)
        f.flush()
        __import__('os').fsync(f.fileno())
    return p


def read_receipt(path, dependencies=None):
    return R.read(path, dependencies)


def receipt_rows(value):
    for r in value.get('observations', []):
        if not isinstance(r, dict):
            # Audit prose remains in the immutable receipt; it is not a function
            # matching round. Malformed search evidence still fails closed.
            if value.get('kind') in ('handoff', 'claim', 'insight'):
                continue
            raise ValueError('Matching observations must be structured records')
        for round_id in r.get('legacy_rounds', [r.get('round')]):
            yield dict(r, round=round_id, suite=r.get('suite', value.get('suite')), obj=r.get('obj', value.get('obj')))


def output_identity(modules):
    """Image-tagged, order-independent composition of emitted output identities.
    An unknown/unlocated output cannot collapse all other unknown candidates.
    """
    identities = {m:r.get('effective_output_id') for m,r in modules.items()}
    return A.digest(identities) if identities and all(identities.values()) else None


def costs(r):
    ms = r.get('modules') or {}
    # Per-image metrics preserve trade-offs, rather than summing away a dual-oracle loss.
    return tuple(v for _, m in sorted(ms.items()) for v in (
        -A.RANK.get(m.get('status'), 0), len(m.get('peer_losses', [])),
        m.get('differing_bytes') if isinstance(m.get('differing_bytes'), int) else 10**9,
        abs((m.get('candidate_size') or 0) - (m.get('original_size') or m.get('candidate_size') or 0)),
        -(m.get('first_difference') if isinstance(m.get('first_difference'), int) else -1),
        m.get('mismatch_island_count') if isinstance(m.get('mismatch_island_count'), int) else 10**9))


def frontier(rows):
    unique = {}
    for r in rows:
        ident = r.get('effective_output_id')
        if ident and r.get('candidate_sha256') and r.get('modules'):
            # Newer responses include broader peer/protection checks than old receipts.
            unique[ident] = r
    valid = list(unique.values())
    out = [r for r in valid if not any(len(costs(q)) == len(costs(r)) and
           all(x <= y for x,y in zip(costs(q), costs(r))) and costs(q) != costs(r) for q in valid)]
    # Cap deterministic trade-offs, preferring strict-safe probes. Unsafe probes remain explicitly
    # labelled; they can explain dual-oracle conflicts, but cannot become accepted state.
    out.sort(key=lambda r: (unsafe(r), costs(r), r['effective_output_id']))
    # Equal objectives are equivalent frontier choices; one spelling is sufficient.
    out = list({costs(r):r for r in reversed(out)}.values())
    out.sort(key=lambda r: (unsafe(r), costs(r), r['effective_output_id']))
    return [{k: r.get(k) for k in ('candidate_sha256', 'candidate_kind', 'effective_output_id',
                                  'family', 'ref', 'archive_ref', 'candidate_ref', 'environment', 'modules')} | {'unsafe': unsafe(r)} for r in out[:3]]


def unsafe(r):
    return any(m.get('peer_losses') or (m.get('baseline_status') in A.STRICT and
               A.RANK.get(m.get('status'), 0) < A.RANK[m['baseline_status']])
               for m in (r.get('modules') or {}).values())


def region_frontier(receipts):
    """Derived whole-region choices; unsafe probes remain cold diagnostic references."""
    unique = {}
    for ref, value in receipts:
        for summary in value.get('summaries', []):
            ident, feedback = summary.get('region_output_id'), summary.get('feedback', {})
            if not ident or not feedback.get('strict_safe_exploratory'): continue
            metrics = tuple(x for _, image in sorted(feedback['images'].items()) for x in (
                -image['counts']['newly_strict'], image['counts']['regressed'],
                image['counts']['reference_failures'], image['counts']['structural_mismatches'],
                -image['counts']['improved_non_strict']))
            distances = tuple(sorted((g['residual'].get('differing_bytes') or 0)
                                    for g in feedback.get('residual_groups', {}).values()))
            unique.setdefault(ident, {'effective_output': ident, 'candidate': summary.get('candidate_sha256'),
                              'ref': ref, 'costs':metrics + (sum(distances),),
                              'images':{m:i['counts'] for m,i in feedback['images'].items()}})
    rows = list(unique.values())
    rows = [r for r in rows if not any(len(q['costs'])==len(r['costs']) and
             all(x<=y for x,y in zip(q['costs'],r['costs'])) and q['costs']!=r['costs'] for q in rows)]
    rows.sort(key=lambda r:(r['costs'],r['effective_output']))
    representatives = {}
    for r in rows: representatives.setdefault(r['costs'],r)
    return [{k:v for k,v in r.items() if k!='costs'} for r in list(representatives.values())[:3]]


def summarize(rows):
    families, insights, blockers = {}, [], []
    routing = {}
    for r in rows:
        family = r.get('family') or 'unspecified'
        f = families.setdefault(family, {'attempts': 0, 'outputs': [], 'verdict': 'inconclusive', 'refs': []})
        f['attempts'] += 0 if r.get('outcome') == 'cold-knowledge' else r.get('attempt_count', 1)
        ident = r.get('effective_output_id')
        if ident and ident not in f['outputs']:
            f['outputs'].append(ident)
        if r.get('verdict') in ('falsified', 'inconclusive', 'blocked-by'):
            f['verdict'] = r['verdict']
        if r.get('new_discriminator') or r.get('new_evidence'):
            f['verdict'] = r.get('verdict', 'inconclusive')
        for key in ('prediction', 'falsifier', 'conclusion'):
            if r.get(key):
                f[key] = str(r[key])[:600]
        if r.get('ref') and r['ref'] not in f['refs'] and len(f['refs']) < 3:
            f['refs'].append(r['ref'])
        if unsafe(r):
            f.setdefault('blockers', [])
            if 'strict peer / dual-oracle regression' not in f['blockers']:
                f['blockers'].append('strict peer / dual-oracle regression')
        for key in ('insight', 'conclusion'):
            val = r.get(key)
            if val and isinstance(val, str) and val not in insights:
                insights.append(val[:800])
        if r.get('blocker') and r['blocker'] not in blockers:
            blockers.append(r['blocker'])
        for key in ('bounded_discriminator','new_evidence','reentry_condition','compiler_search'):
            if r.get(key): routing[key]=r[key]
    for f in families.values():
        f['distinct_outputs'] = len(f.pop('outputs'))
    return {'families': families, 'insights': insights[-12:], 'blockers': blockers,
            'frontier': frontier(rows), 'stagnant_rounds': G.stagnant_tail(rows),
            'attempts': sum(r.get('attempt_count', 1) for r in rows),
            'distinct_outputs': len({r.get('effective_output_id') for r in rows} - {None}), **routing}


def index(rebuild=False):
    """Stat-keyed incremental ingestion; full rebuilding is an independent replay.

    Common immutable additions read/hash/parse only new receipts. The cached derived
    histories are refolded deterministically; neither originals nor COLD are replayed.
    Modified/deleted files, environment changes and backdated additions rebuild safely.
    """
    import receipt_index as I
    A.ensure_consistent()
    ledger = A.ledgercheck.load()
    knowledge_files = (p for entry in A.KNOWLEDGE.iterdir() if entry != R.fact_dir()
                       for p in (entry.rglob('*.json') if entry.is_dir() else [entry]) if p.suffix == '.json') if A.KNOWLEDGE.exists() else []
    lane_receipts = (A.LANE_DIR / 'receipts').glob('*.expanded.json') if A.LANE_DIR else ()
    source = sorted([*A.RESULTS.rglob('*.json'), *knowledge_files, *lane_receipts],
                    key=lambda p:(0 if p.name.startswith(('legacy-','cold-')) else 1,str(p)))
    build_identity = A.digest([A.inputs_digest(A.build_inputs()),None])
    environment = A.digest([ledger, build_identity, *[A.sha(Path(m.__file__).read_bytes()) for m in (G,R,I)],
                            A.sha(Path(__file__).read_bytes())])
    cache = A.AGENT / 'knowledge-index.json'
    old = A.read_json(cache) if cache.exists() and not rebuild else None
    with I.inputs(source, rebuild=rebuild) as inputs:
        hashes, additions, unchanged = inputs.scan()
        ident = A.digest([hashes, environment])
        if old and old.get('identity') == ident and unchanged and not additions:
            inputs.complete()
            return old
        append = (old and old.get('_environment') == environment and unchanged and
                  all(p.is_relative_to(A.RESULTS) or A.LANE_DIR and p.is_relative_to(A.LANE_DIR / 'receipts')
                      for p in additions) and
                  (not old.get('_last_source') or all(I.order(p) > tuple(old['_last_source']) for p in additions)))
        if append:
            targets = copy.deepcopy(old['_base_targets'])
            clusters = copy.deepcopy(old['_base_clusters'])
            histories, outputs, claims, regions = (old[k] for k in ('histories','outputs','claims','_regions'))
            ingest = additions
        else:
            targets, histories, outputs, clusters, claims, regions = {}, {}, {}, {}, {}, {}
            ingest = source
            inputs.reset_dependencies()
        for p in ingest:
            value = inputs.read(p)
            _ingest(p, value, targets, histories, outputs, clusters, claims, regions)
        value = _fold(targets, histories, outputs, clusters, claims, regions, ledger, build_identity,
                      native_coverage(ledger))
        value.update(identity=ident, _environment=environment, _last_source=list(I.order(source[-1])) if source else None)
        A.write_json(cache, value)
        inputs.complete()
        return value


def _ingest(p, value, targets, histories, outputs, clusters, claims, regions):
    for seen in value.get('archived_outputs',[]):
        outputs.setdefault(seen['id'],[]).append({'target':None,'ref':seen['ref'],'scope':'historical identity only'})
    scope = A.migrate_tu_key(value['scope']) if isinstance(value.get('scope'), str) else value.get('scope')
    if value.get('kind') == 'region-search':
        regions.setdefault(scope,[]).append([str(p.relative_to(A.ROOT)) if p.is_relative_to(A.ROOT) else str(p),value])
    if value.get('scope') and value.get('handoff'):
        handoff = value['handoff']
        claims[scope] = {'scope':scope,'lane':value.get('lane'),
                   'status':handoff.get('status','working'),'source_identity':value.get('source_identity'),
                   'ref':str(p),'next_discriminator':handoff.get('next_discriminator')}
    if value.get('kind') == 'cluster':
        if p.is_relative_to(A.KNOWLEDGE):
            clusters[value['id']] = copy.deepcopy(value)
            return
        c = clusters.setdefault(value['id'], {'id':value['id'],'kind':'cluster','members':[]})
        for field in ('sources','members'):
            if field not in value: continue
            seen={A.digest(item) for item in c.get(field,[])}
            for item in value[field]:
                identity=A.digest(item)
                if identity not in seen:
                    c.setdefault(field,[]).append(copy.deepcopy(item));seen.add(identity)
        c['insights'] = list(dict.fromkeys(c.get('insights',[]) + value.get('insights',[])))
        if 'blocked' in value: c['blocked'] = value['blocked']
        for field in ('new_evidence','next_discriminator','reentry'):
            if value.get(field): c[field]=value[field]
        return
    if p.is_relative_to(A.KNOWLEDGE):
        if value.get('kind') == 'cluster':
            clusters[value['id']] = value
        elif value.get('id'):
            targets[value['id']] = value
        return
    for r in receipt_rows(value):
        sym, suite, obj = r.get('function'), r.get('suite'), r.get('obj')
        if not sym or not suite or not obj:
            continue
        tid = target_id(suite, obj, sym)
        r['ref'] = str(p.relative_to(A.ROOT)).replace('\\', '/') if p.is_relative_to(A.ROOT) else str(p)
        # Upgrade old list-order identities in the derived view only. Exact old
        # values survive in immutable receipts and the archive catalog.
        if any(v.get('effective_output_id') for v in (r.get('modules') or {}).values()):
            old = r.get('effective_output_id')
            canonical = output_identity(r['modules'])
            if old and old != canonical:
                r['legacy_effective_output_id']=old
                outputs.setdefault(old,[]).append({'target':tid,'ref':r['ref'],'scope':'legacy identity alias'})
            r['effective_output_id'] = canonical
        histories.setdefault(tid, []).append(r)
        if r.get('effective_output_id'):
            outputs.setdefault(r['effective_output_id'], []).append({'target': tid, 'ref': r['ref']})

def _fold(targets, histories, outputs, clusters, claims, regions, ledger, build_identity, coverage):
    base_targets, base_clusters = copy.deepcopy(targets), copy.deepcopy(clusters)
    locators = {(module, A.tu_obj(tu), symbol): rva
                for suite in A.suites.SUITES for tu in A.suites.manifest(suite, A.ROOT)['translation_units']
                for module, symbols in tu.get('functions', {}).items() for symbol, rva in symbols.items()}
    for tid, rr in histories.items():
        r = rr[-1]
        k = targets.setdefault(tid, {'id': tid, 'suite': r['suite'], 'obj': r['obj'],
                                     'function': r['function'], 'tu': r.get('tu')})
        summary = summarize(rr)
        summary['insights'] = list(dict.fromkeys(k.get('cold_insights',[]) + k.get('insights',[]) + summary['insights']))[-12:]
        summary['blockers'] = list(dict.fromkeys(k.get('blockers',[]) + summary['blockers']))
        k.update(summary)
        for row in reversed(rr):
            if row.get('modules'):
                k['candidate_residuals'] = {m:v['residual'] for m,v in row['modules'].items() if v.get('residual')}
                if k['candidate_residuals']: break
    for tid, k in targets.items():
        if k.get('kind') == 'region':
            members = k.get('members', [])
            k['members'] = list(coverage.region_members(k['modules'][0], members))
            k['closed'] = bool(members) and not k['members']
            continue
        claim = accepted(ledger, k['obj'], k['function'])
        k['accepted'] = claim
        source = str(k.get('tu') or '').split('@')[0]
        current = A.ROOT / A.suites.migrated_path(source, A.ROOT)
        k['residual_current'] = bool(k.get('source_identity') and current.is_file() and
                                     k['source_identity'] == A.sha(current.read_bytes()) and
                                     k.get('build_identity') == build_identity)
        modules = set(k.get('modules', [])) or set(k.get('residuals', {}))
        if not modules:
            modules = {m for r in histories.get(tid,[]) for m,v in (r.get('modules') or {}).items()
                       if v.get('status') not in ('IGNORED','NOT_LINKED','NOT_LINKED_UNCONFIRMED')}
            if not modules:
                # Cold TU notes can refer to accepted functions with no compile row.
                # Their absence from the last full unresolved inventory closes HOT.
                modules = set(claim)
            k['modules'] = sorted(modules)
        observations = k.get('observations', {})
        historically_emitted = {m for r in histories.get(tid, ()) for m, row in (r.get('modules') or {}).items()
                                if row.get('status') not in ('NOT_EMITTED', 'IGNORED', 'NOT_LINKED',
                                                             'NOT_LINKED_UNCONFIRMED', 'MISSING')}
        done = set(claim)
        for module in modules - done:
            observed = observations.get(module, {})
            has_body = module in k.get('residuals', {}) or module in historically_emitted
            status = observed.get('status') or ('UNPROVEN' if has_body else 'NOT_EMITTED')
            locator = locators.get((module, k['obj'], k['function']))
            # A strict copy in another image only closes an unlocated, nonemitted side
            # of this same TU. Distinct emitted bodies still need their own evidence.
            absent_side = (claim and status == 'NOT_EMITTED' and
                           not (locator or observed.get('rva') or observed.get('expected')))
            if absent_side or coverage.resolved(module, k['function'], dict(observed, status=status), locator):
                done.add(module)
        k['resolved_modules'] = sorted(done)
        k['closed'] = bool(modules) and modules <= done
        k['residuals'] = {m: r for m, r in k.get('residuals', {}).items() if m not in done}
        if k['closed']:
            k['frontier'] = []
        for module, r in (k.get('residuals') or {}).items():
            shape = r.get('shape_hash')
            if module not in claim and shape and k['residual_current']:
                cid = r['class'] + ':' + shape
                c = clusters.setdefault(cid, {'id': cid, 'kind': 'cluster', 'class': r['class'], 'members': []})
                member = {'target': tid, 'module': module}
                if member not in c.setdefault('members', []): c['members'].append(member)
    for cluster in clusters.values():
        cluster['members'] = [m for m in cluster.get('members', [])
                              if m['module'] not in targets.get(m['target'], {}).get('resolved_modules', ())]
    value = {'targets': targets, 'histories': histories,
             'outputs': outputs, 'clusters': clusters, 'claims':claims,
             '_base_targets':base_targets, '_base_clusters':base_clusters, '_regions':regions,
             'region_frontiers':{scope:region_frontier(rr) for scope,rr in regions.items()}}
    return value


def history(sym, obj=None):
    idx = index()
    return [r for tid, rows in idx['histories'].items() for r in rows
            if r['function'] == sym and r['suite'] == A.SUITE and (obj is None or r['obj'] == obj)]


def record(fn, idx=None, ledger=None):
    idx = idx or index()
    tid = target_id(A.SUITE, fn['obj'], fn['symbol'])
    k = copy.deepcopy(idx['targets'].get(tid, {'id': tid, 'function': fn['symbol'],
                          'suite': A.SUITE, 'obj': fn['obj'], 'tu': fn['tu']['source']}))
    k['accepted'] = accepted(ledger or A.ledgercheck.load(), fn['obj'], fn['symbol'])
    k['modules'] = list(fn['modules'])
    k['closed'] = set(fn['modules']) <= (set(k['accepted']) | set(k.get('resolved_modules', ())))
    k['shared_insights'] = [insight for c in idx['clusters'].values()
                           if any(m['target'] == tid for m in c.get('members', []))
                           for insight in c.get('insights', [])]
    return k


def similar(fn):
    k, idx = record(fn), index()
    shapes = {r.get('shape_hash') for r in (k.get('residuals') or {}).values()} - {None}
    classes = {r['class'] for r in (k.get('residuals') or {}).values()} - {'unknown'}
    out = []
    for tid, q in idx['targets'].items():
        if tid == k['id'] or q.get('closed'): continue
        for m, r in (q.get('residuals') or {}).items():
            if r.get('shape_hash') in shapes or r['class'] in classes:
                out.append({'target': tid, 'function': q['function'], 'module': m,
                            'relationship': 'same-shape' if r.get('shape_hash') in shapes else 'same-class',
                            'class': r['class']})
    return out


def guard_family(fn, meta, idx=None):
    k = record(fn,idx)
    family = meta.get('family', 'unspecified')
    previous = k.get('families', {}).get(family)
    if previous and previous['verdict'] == 'falsified' and not (
            meta.get('new_discriminator') or meta.get('new_evidence')):
        raise ValueError('Falsified family %r: supply --meta new_discriminator or new_evidence. %s' % (family, previous))
    return {name: value for name,value in k.get('families', {}).items()
            if name == family or value['verdict'] == 'falsified'}


def _source_signature(name):
    """Exact named interface key, ignoring MSVC spelling of type/calling-convention keywords.

    Keep all argument types and qualifiers; a name alone never joins overloads.
    This locates source candidates for scheduling, not corresponding binary targets.
    """
    text = re.sub(r'\b(?:struct|class|enum|union|__cdecl|__stdcall|__fastcall|__thiscall)\s+',
                  '', A.undecorate(name))
    match = re.search(r'([^\s()]+)\((.*)\)$', text)
    return (match[1], re.sub(r'\s+', '', match[2])) if match else None


def _next_ranking_evidence():
    """Return current source-candidate coverage and native sizes for advisory task ranking."""
    import leverage as L
    import evidence as E
    local = A.ROOT / 'analysis/leverage.json'
    leverage = A.read_json(local if local.is_file() else A.suites.input_path('analysis/leverage.json'))
    clusters, named = {}, {}
    for row in leverage.get('functions', []):
        key = (row.get('module'), row.get('cluster'))
        if not all(key):
            continue
        try:
            rva = int(row['rva'], 16)
            size = int(row.get('size') or 0)
        except (KeyError, TypeError, ValueError):
            continue
        clusters.setdefault(key, []).append((rva, size))
        signature = _source_signature(row.get('name') or '')
        if signature:
            named.setdefault((row['module'], signature), set()).add(rva)

    compiled = set()
    owners, anchors = {}, {}
    for suite in A.suites.SUITES:
        manifest = A.suites.manifest(suite)
        for tu in manifest.get('translation_units', []):
            for module in tu.get('modules', []):
                owners[(module, A.tu_obj(tu))] = tu['source']
                for sym, rv in tu.get('functions', {}).get(module, {}).items():
                    anchors[(module, A.tu_obj(tu), sym)] = rv
    # A manifest anchor identifies an oracle location, not an implemented body.
    # Accepted source-owned extents remain known when no current cache exists.
    for module, rows in A.ledgercheck.load()['images'].items():
        for row in rows:
            source = owners.get((module, row[0]))
            if source and (A.ROOT / source).is_file():
                compiled.add((module, int(row[2], 16)))
    # Header COMDATs and generated helpers need not have explicit manifest anchors.
    # A current, accepted-state-checked cached build identifies their ordinary TU.
    # Never build for ranking, use stale generated status, or count binary-library owners.
    baseline = E.baseline(build=False)
    for module, status in (baseline or {}).get('status', {}).items():
        for row in status.get('results', []):
            source = owners.get((module, row.get('obj')))
            if (not source or not (A.ROOT / source).is_file() or
                    row.get('status') in ('IGNORED', 'NOT_LINKED', 'NOT_LINKED_UNCONFIRMED', 'NOT_EMITTED', 'MISSING') or
                    row.get('size', 0) <= 0):
                continue
            # A non-strict emitted body has no verified RVA; its TU's manifest anchor locates the native extent
            # it is a candidate for (source availability for ranking only, never correspondence proof).
            rva = row.get('rva') or anchors.get((module, row.get('obj'), row.get('func')))
            try:
                compiled.add((module, int(rva, 16) if isinstance(rva, str) else int(rva)))
            except (TypeError, ValueError):
                pass
            # A currently emitted body can already provide the recovered named interface
            # even when its native locator is unresolved (e.g. MatMul header copies).
            # This is source availability only: duplicate targets, ownership and strict
            # correspondence remain unresolved and acceptance never reads this ranking.
            if row.get('size', 0) > 0:
                signature = _source_signature(row.get('func') or '')
                compiled.update((module, rva) for rva in named.get((module, signature), ()))
    return clusters, compiled, L.PRIORITY


def _task_reason(task, no_source_bytes):
    task['no_source_bytes'] = int(no_source_bytes)
    task['why'] = '%s; native bytes without current emitted-source evidence: %d' % (str(task['why']).rstrip('; '), no_source_bytes)
    return task


def next_tasks(capability=None):
    idx = index()
    route_file = A.ROOT / 'recon/routing.json'       # local choice of worker per task class; optional
    workers = A.read_json(route_file)['capabilities'] if route_file.is_file() else {}
    cluster_bytes, compiled_rvas, module_priority = _next_ranking_evidence()
    tasks, clustered = [], set()
    owned = {c['scope'] for c in idx.get('claims',{}).values() if c['status'] not in ('returned','closed','released')}
    coverage = native_coverage(A.ledgercheck.load())
    for cid, c in idx['clusters'].items():
        members = [m for m in c.get('members', []) if not idx['targets'].get(m['target'], {}).get('closed') and
                   (not idx['targets'].get(m['target'],{}).get('blockers') or c.get('new_evidence')) and
                   (idx['targets'].get(m['target'],{}).get('stagnant_rounds',0)<10 or c.get('new_evidence')) and
                   idx['targets'].get(m['target'],{}).get('tu') not in owned and m['target'] not in owned]
        if len({m['target'] for m in members}) >= 2 and not c.get('blocked') and cid not in owned:
            task = {'scope': cid, 'granularity': 'cluster', 'capability': 'deep',
                    'why': 'Shared normalized residual; one cause investigation can benefit several targets',
                    'members': members,'reentry':c.get('new_evidence') or c.get('next_discriminator')}
            tasks.append(_task_reason(task, 0) | {'_rank_band': 1, '_rank_subband': 0})
            clustered.update(m['target'] for m in members)
    tus = {}
    for tid, k in idx['targets'].items():
        if k.get('closed') or tid in clustered or k.get('tu') in owned or tid in owned: continue
        if (k.get('blockers') or k.get('stagnant_rounds', 0) >= 10) and not k.get('new_evidence'):
            continue
        if k.get('bounded_discriminator'):
            task = {'scope': tid, 'granularity': 'codegen-tail' if k.get('compiler_search') else 'function',
                    'capability': 'brute_force' if k.get('compiler_search') else 'cheap',
                    'why': k['bounded_discriminator']}
            tasks.append(_task_reason(task, 0) | {'_rank_band': 2, '_rank_subband': 0})
        elif k.get('kind') == 'region' and k.get('seed_support'):
            if any(source in owned for source in k.get('sources',[])): continue
            module = (k.get('modules') or [None])[0]
            label = k.get('tu') or k.get('subsystem')
            candidates = cluster_bytes.get((module, label), [])
            rows = [(rva, spans) for rva, size in candidates
                    if (spans := list(coverage.remaining(module, rva, size)))]
            if candidates and not rows: continue
            no_source = sum(end - start for start, end in _union(
                span for rva, spans in rows if (module, rva) not in compiled_rvas for span in spans))
            any_compiled = any((module, rva) in compiled_rvas for rva, _ in rows)
            routes = (k.get('seed_support') or {}).get('routes') or {}
            has_support = any(routes.get(route, 0) for route in ('SEED_NEAR', 'SEED_RELATED', 'BINARY_GUIDED'))
            has_owner = bool(label) and not str(label).startswith('(unlabelled ')
            unwritten = bool(rows) and not any_compiled and not k.get('sources') and has_owner and has_support
            if unwritten:
                why = 'Region needs current emitted-source evidence, with TU ownership and ancestry/layout support'
                rank_band, rank_subband = 0, 0
            elif any_compiled or k.get('sources'):
                why = 'Recover supported region in existing source/TU context'
                rank_band, rank_subband = 1, 1
            else:
                why = 'Atlas region needs ownership confirmation before source recovery'
                rank_band, rank_subband = 1, 2
            task = {'scope': tid, 'granularity': 'TU' if len(k.get('sources',[]))==1 else 'cluster',
                    'capability': 'synthesis', 'why': why}
            task = _task_reason(task, no_source)
            task.update(_rank_band=rank_band, _rank_subband=rank_subband,
                        _priority_bytes=no_source * module_priority.get(module, 0.3))
            tasks.append(task)
        elif k.get('tu') and k.get('seed_support'):
            tus.setdefault(k['tu'], []).append(tid)
    for tu, members in tus.items():
        task = {'scope': tu, 'granularity': 'TU', 'capability': 'synthesis',
                'why': 'Recover shared source and declaration context with a TU owner', 'members': members}
        tasks.append(_task_reason(task, 0) | {'_rank_band': 1, '_rank_subband': 1})
    tasks = [t | {'route': workers.get(t['capability'])} for t in tasks
             if not capability or t['capability'] == capability]
    tasks = sorted(tasks, key=lambda t: (
        t['_rank_band'], t['_rank_subband'],
        -t.get('_priority_bytes', 0) if t['_rank_band'] == 0 else -len(t.get('members', [])),
        -t['no_source_bytes'] if t['_rank_band'] == 0 else 0,
        t['scope']))
    for task in tasks:
        for key in ('_rank_band', '_rank_subband', '_priority_bytes'):
            task.pop(key, None)
    return tasks
