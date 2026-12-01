"""Deterministic, local-TU diagnostics over retained edits and residue-directed forms.

Run with ``combine TU REF REF`` or ``forms FUNC --module IMAGE``. A REF is a full
TU file, a source-only patch, or a WARM search receipt with optional #variant or
#artifact hash. The verifier checks the TU and its strict peers in each image.
Measured sources under build/agent can be passed to a separate search.py run.
"""
import argparse
from bisect import bisect_right
from collections import defaultdict
from dataclasses import dataclass
from difflib import SequenceMatcher
from itertools import combinations
import json
from pathlib import Path
import re
import sys
from time import perf_counter

import agentlib as A
import compiler_kb as KB
import evidence as E
import knowledge as K
from promote import protect
import scratch as S
from search import failure_summary
import source_forms as F


HASH = re.compile(r'[0-9a-f]{64}')
UNKNOWN = 10**9


@dataclass(frozen=True, order=True)
class Hunk:
    start: int
    stop: int
    replacement: bytes


def _lines(data):
    return [text + ending for text, ending in A._source_lines(data)]


def changes(base, candidate):
    before, after = _lines(base), _lines(candidate)
    return tuple(Hunk(i, j, b''.join(after[k:l]))
                 for op, i, j, k, l in SequenceMatcher(None, before, after, autojunk=False).get_opcodes()
                 if op != 'equal')


def overlaps(a, b):
    if a == b:
        return False
    if a.start == a.stop or b.start == b.stop:
        point, extent = (a, b) if a.start == a.stop else (b, a)
        return extent.start <= point.start <= extent.stop
    return a.start < b.stop and b.start < a.stop


def assemble(base, hunks):
    lines = _lines(base)
    hunks = sorted(set(hunks))
    if any(overlaps(a, b) for a, b in zip(hunks, hunks[1:])):
        raise ValueError('Overlapping baseline hunks')
    out, end = [], 0
    for h in hunks:
        out.extend(lines[end:h.start])
        out.append(h.replacement)
        end = h.stop
    out.extend(lines[end:])
    return b''.join(out)


def _tokens(data):
    return set(re.findall(F.IDENT, data))


def _declared(text):
    type_name = rf'{F.IDENT}(?:::{F.IDENT})*(?:<[^;{{}}\r\n]*?>)?'
    return set(re.findall(rf'(?m)(?:^|[;{{}}])\s*(?!return\b|case\b|else\b|delete\b)(?:{type_name}[ \t]+)+'
                          rf'[*& \t]*({F.IDENT})(?=[ \t]*[;(=\[])', text))


def _balance(indices, delta, required):
    """Group the smallest runs of changed delimiters whose net depth is preserved."""
    pending, depth = [], 0
    for i in indices:
        if not delta[i]:
            continue
        pending.append(i)
        depth += delta[i]
        if not depth:
            for h in pending:
                required[h].update(j for j in pending if j != h)
            pending = []


def relations(base, hunks, groups, regions):
    """Find textual conflicts and potential dependencies. Compile tests decide codegen interactions."""
    lines = _lines(base)
    old_text = [A.sanitized(b''.join(lines[h.start:h.stop]).decode('latin-1')) for h in hunks]
    new_text = [A.sanitized(h.replacement.decode('latin-1')) for h in hunks]
    old, new = list(map(_tokens, old_text)), list(map(_tokens, new_text))
    old_decls, new_decls = list(map(_declared, old_text)), list(map(_declared, new_text))
    added = [n - o for o, n in zip(old_decls, new_decls)]
    removed = [o - n for o, n in zip(old_decls, new_decls)]
    deltas = [[n.count(a)-n.count(b)-o.count(a)+o.count(b) for o, n in zip(old_text, new_text)]
              for a, b in ('{}', '()')]
    def conditional_depth(data):
        return len(re.findall(rb'(?m)^\s*#\s*if(?:def|ndef)?\b', data)) - len(re.findall(rb'(?m)^\s*#\s*endif\b', data))
    deltas.append([conditional_depth(h.replacement) - conditional_depth(b''.join(lines[h.start:h.stop])) for h in hunks])
    conflicts = {pair for pair in combinations(range(len(hunks)), 2) if overlaps(*(hunks[i] for i in pair))}
    alternatives = defaultdict(set)
    for group in groups:
        required = defaultdict(set)
        for i, j in combinations(sorted(group), 2):
            if added[i] & (new[j] - old[j]) or removed[j] & (old[i] - new[i]):
                required[j].add(i)
            if added[j] & (new[i] - old[i]) or removed[i] & (old[j] - new[j]):
                required[i].add(j)
            if added[i] & removed[j] or added[j] & removed[i]:
                required[i].add(j)
                required[j].add(i)
        grouped = defaultdict(list)
        for i in sorted(group):
            grouped[regions[i]].append(i)
        for delta in deltas:
            remaining = []
            for indices in grouped.values():
                # Only balance a region in isolation when it nets to zero. A moved or
                # split construct can instead straddle a region boundary.
                if sum(delta[i] for i in indices):
                    remaining.extend(indices)
                else:
                    _balance(indices, delta, required)
            _balance(sorted(remaining), delta, required)
        for i in group:
            alternatives[i].add(tuple(sorted(required[i])))
    return conflicts, {i: sorted(opts, key=lambda group: (len(group), group)) for i, opts in alternatives.items()}


def _closure(group, dependencies, conflicts):
    todo, seen = [frozenset(group)], set()
    while todo and len(seen) < 128:
        current = todo.pop()
        if current in seen or any(i in current and j in current for i, j in conflicts):
            continue
        seen.add(current)
        pending = next((dependencies[i] for i in sorted(current) if i in dependencies and
                        not any(current.issuperset(option) for option in dependencies[i])), None)
        if pending is None:
            return tuple(sorted(current))
        todo.extend(current.union(option) for option in reversed(pending))
    return None


def _patch(value, rel, base):
    edits = value.get('edits', [])
    if not edits or value.get('manifest_delta') or any(
            e.get('file', '').replace('\\', '/') != rel or e.get('create') for e in edits):
        raise ValueError('Expected source-only edits to ' + rel)
    text = base.decode('latin-1')
    base_sha = A.sha(base)
    for e in edits:
        if e.get('base_sha256') != base_sha:
            raise ValueError('Retained patch was made against a different baseline source: ' + rel)
        if not e.get('old') or text.count(e['old']) != 1:
            raise ValueError('Retained patch old text is absent or ambiguous: ' + rel)
        text = text.replace(e['old'], e['new'], 1)
    return text.encode('latin-1')


def _artifact(key):
    if not isinstance(key, str) or not HASH.fullmatch(key):
        raise ValueError('Invalid retained patch identity: ' + str(key))
    path = A.EXPERIMENTS / 'patches' / (key + '.json')
    data = path.read_bytes()
    if A.sha(data) != key:
        raise ValueError('Retained patch content hash mismatch: ' + str(path))
    return json.loads(data)


def _guard_source(base, data, rel):
    A.preserve_line_endings(base, data, rel)
    A.acceptance_syntax_patch([{'file': rel, 'old': base.decode('latin-1'), 'new': data.decode('latin-1')}])


def _retained(value, name, selector, scope, rel, base):
    if value.get('kind') == 'region-search':
        if (value.get('scope') != scope or value.get('manifest_delta') or
                value.get('source_identity', {}).get(rel) != A.sha(base)):
            raise ValueError(f'{name}: wrong scope, baseline source, or unsupported manifest delta')
        summaries = [s for s in value.get('summaries', []) if s.get('candidate_sha256') and
                     s.get('feedback', {}).get('strict_safe_exploratory')]
        keys = [f['candidate'] for f in K.region_frontier([(name, value)]) if f.get('candidate')] if not selector else []
        receipt_base = value.get('baseline')
    elif value.get('kind') == 'search':
        environment = value.get('environment', {})
        if environment.get('tu') != scope or environment.get('rvas'):
            raise ValueError(f'{name}: wrong TU or unsupported locator override')
        summaries = [s for s in K.receipt_rows(value) if s.get('candidate_kind') == 'tu_patch' and
                     s.get('candidate_sha256') and s.get('modules') and not K.unsafe(s)]
        keys = [r['candidate_sha256'] for r in K.frontier(summaries)] if not selector else []
        receipt_base = environment.get('baseline')
    else:
        raise ValueError(f'{name}: expected a region or function search receipt')
    if not receipt_base:
        raise ValueError(f'{name}: missing receipt baseline identity')
    if selector:
        keys = {s['candidate_sha256'] for s in summaries if selector in (s.get('variant'), s['candidate_sha256'])}
        if len(keys) != 1:
            raise ValueError(f'{name}#{selector}: expected one strict-safe retained TU source variant')
    if not keys:
        raise ValueError(f'{name}: no strict-safe retained TU source candidates')
    return sorted(set(keys)), receipt_base


def read_candidates(refs, scope, rel, base):
    sources, receipts = {}, set()
    for ref in refs:
        name, sep, selector = ref.partition('#')
        if HASH.fullmatch(name) and not sep:
            sources[ref] = _patch(_artifact(name), rel, base)
            continue
        path = Path(name)
        if path.suffix.lower() != '.json' and not sep:
            sources[ref] = path.read_bytes()
            continue
        value = K.read_receipt(path)
        if 'edits' in value and not sep:
            sources[ref] = _patch(value, rel, base)
            continue
        selected, receipt_base = _retained(value, name, selector, scope, rel, base)
        receipts.add(receipt_base)
        for key in sorted(selected):
            sources[f'{name}#{key}'] = _patch(_artifact(key), rel, base)
    if len(receipts) > 1:
        raise ValueError('Selected receipts have different build baseline identities')
    unique = defaultdict(list)
    for ref, data in sources.items():
        if data == base:
            raise ValueError(f'{ref}: no change from baseline')
        _guard_source(base, data, rel)
        unique[data].append(ref)
    if len(unique) < 2:
        raise ValueError('Need at least two distinct retained sources')
    return [(sorted(refs), data) for data, refs in sorted(unique.items(), key=lambda item: A.sha(item[0]))], next(iter(receipts), None)


def region_names(base, hunks, functions):
    text = base.decode('latin-1')
    starts, offset = [0], 0
    for line in _lines(base):
        offset += len(line)
        starts.append(offset)
    spans = defaultdict(set)
    for symbol in sorted(functions):
        for start, end in A.function_spans(text, symbol):
            spans[bisect_right(starts, start)-1, bisect_right(starts, end-1)-1].add(symbol)
    out = []
    for h in hunks:
        found = [names for (start, end), names in spans.items() if start <= h.start <= end and h.stop <= end+1]
        out.append(' / '.join(sorted(found[0])) if len(found) == 1 else 'TU context')
    return out


def _distance(row, key):
    value = row.get(key)
    return value if isinstance(value, int) else UNKNOWN


def _size_delta(row):
    original, candidate = row.get('original_size'), row.get('candidate_size')
    return abs(original-candidate) if original is not None and candidate is not None else UNKNOWN


def objectives(result):
    return tuple(n for _, row in sorted(result['images'].items()) for n in (
        len(row['strict_losses']), -len(row['strict_gains']), row['differing_bytes'],
        row['mismatch_islands'], row['absolute_size_delta'])) + (len(result['cross_image_disagreements']),)


def rank(rows):
    return sorted(rows, key=lambda row: (not row['strict_safe_local'], objectives(row),
                                         row['trials'][0]['stage'] != 'baseline', row['sha256']))


def frontier(rows):
    ranked = rank(r for r in rows if r.get('complete'))
    if any(r['strict_safe_local'] for r in ranked):
        ranked = [r for r in ranked if r['strict_safe_local']]
    reps = {}
    for row in ranked:
        reps.setdefault(objectives(row), row)
    return [r for costs, r in reps.items() if not any(other != costs and all(x <= y for x, y in zip(other, costs))
                                                       for other in reps)]


class Probe:
    """One fixed scratch tree and hash memo, reusing the normal TU compiler and verifier."""

    def __init__(self, root, tu, modules, base, budget, targets=None):
        self.root, self.tu, self.base, self.budget = root, tu, base, budget
        self.modules, self.targets = sorted(modules), targets
        self.rel, self.obj = A.tu_text_path(tu), A.tu_obj(tu)
        self.seen, self.compiles, self.cache_hits, self.reuses = {}, 0, 0, 0
        self.manifests = {s: A.suites.manifest(s, root) for s in A.suites.SUITES}
        self.module_suite = {m: s for s, man in self.manifests.items() for m in man['modules'] if m in modules}
        if self.module_suite.keys() != set(self.modules):
            raise ValueError('Missing manifest configuration for a TU image')
        for module, suite in self.module_suite.items():
            matching = [t for t in self.manifests[suite]['translation_units']
                        if module in t['modules'] and self.rel.lower() in t['source'].lower()]
            if len(matching) != 1 or A.tu_key(matching[0]) != A.tu_key(tu):
                raise ValueError(f'{module}: scratch TU filter is ambiguous')
        self.images = {m: A.suites.input_path(self.manifests[s]['modules'][m]['image'])
                       for m, s in self.module_suite.items()}
        inventory = Path(A.suites.input_path('analysis/engine_functions.json'))
        self.sizes = {(r['module'], int(r['rva'], 16)): r['size']
                      for r in A.read_json(inventory)['functions'] if r['module'] in modules} if inventory.is_file() else {}
        self.ledger = A.ledgercheck.load()
        self.accepted = A.ledgercheck.expand({'images': {
            m: [row for row in self.ledger['images'].get(m, []) if row[0] == self.obj] for m in self.modules}})
        self.base_status = None
        self.anchor_rows = None
        self.base_metrics = None

    def _anchors(self, status):
        anchors = {}
        for module in self.modules:
            accepted = {sym: (int(rva, 16), size) for obj, sym, rva, size, *_ in self.ledger['images'].get(module, [])
                        if obj == self.obj}
            image_rows = S.rows(status, module)
            anchors[module] = {}
            for (obj, sym), row in sorted(image_rows.items()):
                if obj != self.obj or row['status'] in ('IGNORED', 'NOT_LINKED', 'NOT_LINKED_UNCONFIRMED'):
                    continue
                if self.targets is not None and not any(A.symbol_matches(t, row['func']) for t in self.targets):
                    continue
                if self.targets is None and row['status'] in A.STRICT:
                    continue  # strict peers are tracked independently, including extent and vtables
                raw = row.get('expected') or row.get('rva')
                rva = int(raw, 16) if isinstance(raw, str) else raw
                extent = row['size'] if row['status'] in A.STRICT else None
                if sym in accepted:
                    rva, extent = accepted[sym]
                if rva is not None:
                    anchors[module][sym] = rva, extent or self.sizes.get((module, rva))
        return anchors

    def _metrics(self, status, objects, modules):
        measured = {}
        for module in modules:
            rows = S.rows(status, module)
            measured[module] = {}
            for sym, (rva, size) in self.anchor_rows[module].items():
                row = rows.get((self.obj, sym), {})
                detail = S.compare(module, self.images[module], objects[module][self.obj], row['func'], rva,
                                   with_delta=False, expected_size=size) if row else {}
                measured[module][sym] = {k: detail.get(k) for k in (
                    'differing_bytes', 'mismatch_island_count', 'first_difference', 'mismatch_islands',
                    'original_size', 'candidate_size', 'effective_output_id')} | {
                    'status': row.get('status', 'MISSING'), 'rva': hex(rva), 'problems': row.get('problems', [])[:4]}
        return measured

    def measure(self, source, label, stage, members=(), classify=False):
        key = A.sha(source)
        trial = {'label': label, 'stage': stage, 'hunks': list(members)}
        if key in self.seen:
            row = self.seen[key]
            row['trials'].append(trial | {'seconds': 0, 'compiles': 0, 'source_cache_hit': True})
            self.reuses += 1
            return row
        if self.compiles + len(self.modules) > self.budget:
            return None
        start = perf_counter()
        A.ensure_consistent()
        _guard_source(self.base, source, self.rel)
        path = A.AGENT / 'source-forms' / (key + Path(self.rel).suffix)
        if not path.exists():
            A.atomic_bytes(path, source)
        elif path.read_bytes() != source:
            raise ValueError('Content hash mismatch: ' + str(path))
        (self.root / self.rel).write_bytes(source)
        for suite in set(self.module_suite.values()):
            (self.root / 'analysis' / (suite + '_recon_status.json')).unlink(missing_ok=True)
        for module, suite in self.module_suite.items():
            (self.root / 'build' / suite / module / self.obj).unlink(missing_ok=True)
        build = S.build(self.root, self.modules, cache=E.OBJCACHE, tu_filter=self.rel)
        compiles, hits = build['cache']['misses'], build['cache']['hits']
        self.compiles += compiles
        self.cache_hits += hits
        successful = [m for m in self.modules if self.obj in build['objects'].get(m, {}) and m in build['status']]
        complete = not build['rc'] and successful == self.modules
        row = {'sha256': key, 'source': str(path.relative_to(A.ROOT)), 'complete': complete,
               'strict_safe_local': False, 'images': {}, 'cross_image_disagreements': [], 'cache_hits': hits,
               'trials': [trial], 'compiles': compiles}
        if not complete:
            row['error'] = failure_summary(build['log'])
            row['images'] = {m: {'compile_or_verify_failed': True} for m in self.modules if m not in successful}
        status = {m: build['status'][m] for m in successful}
        if self.base_status is None and complete:
            self.anchor_rows = self._anchors(status)
            self.base_status = status
        if self.base_status is not None:
            current = self._metrics(status, build['objects'], successful)
            if self.base_metrics is None:
                self.base_metrics = current
            direction = defaultdict(set)
            prior = {m: self.base_status[m] for m in successful}
            bad = protect(prior, status, {}) + A.ledgercheck.compare(prior, status)
            row['protected_failures'] = list(dict.fromkeys(bad))
            row['accepted_peer_gaps'] = A.ledgercheck.compare({m: self.accepted[m] for m in successful}, status)
            row['strict_safe_local'] = complete and not bad and not row['accepted_peer_gaps']
            for m, functions in current.items():
                gains, losses = S.peer_delta(self.base_status, status, m, self.obj)
                strict_before = len(S.strict_set(self.base_status, m))
                strict_after = len(S.strict_set(status, m))
                row['images'][m] = {'strict_before': strict_before, 'strict_after': strict_after,
                                    'strict_gains': gains, 'strict_losses': losses, 'functions': functions,
                                    'differing_bytes': sum(_distance(r, 'differing_bytes') for r in functions.values()),
                                    'mismatch_islands': sum(_distance(r, 'mismatch_island_count') for r in functions.values()),
                                    'absolute_size_delta': sum(_size_delta(r) for r in functions.values())}
                for sym, detail in functions.items():
                    old = self.base_metrics[m][sym]
                    before = (old['status'] not in A.STRICT, _distance(old, 'differing_bytes'))
                    after = (detail['status'] not in A.STRICT, _distance(detail, 'differing_bytes'))
                    if before != after:
                        direction[sym].add(after > before)
                    if classify and detail['status'] not in A.STRICT and detail['candidate_size'] is not None:
                        actual = S.rows(status, m)[self.obj, sym]['func']
                        symptoms = KB.symptoms_for(m, self.images[m], build['objects'][m][self.obj], actual,
                                                   int(detail['rva'], 16), detail['original_size']) or {}
                        detail['tags'] = symptoms.get('tags', [])
                for change, value in ((gains, False), (losses, True)):
                    for peer in change:
                        direction[peer.split('!', 1)[1]].add(value)
            row['cross_image_disagreements'] = sorted(sym for sym, dirs in direction.items() if len(dirs) > 1)
        row['seconds'] = round(perf_counter()-start, 3)
        trial.update(seconds=row['seconds'], compiles=compiles, source_cache_hit=False)
        self.seen[key] = row
        return row


def combine(probe, candidates, functions, beam, max_groups):
    base = probe.base
    member_hunks = [changes(base, data) for _, data in candidates]
    hunks = sorted(set(h for group in member_hunks for h in group))
    ids = {h: i for i, h in enumerate(hunks)}
    groups = [tuple(ids[h] for h in group) for group in member_hunks]
    regions = region_names(base, hunks, functions)
    conflicts, dependencies = relations(base, hunks, groups, regions)
    mandatory = 1 + len({A.sha(data) for _, data in candidates} |
                        {A.sha(assemble(base, [h])) for h in hunks})
    if mandatory * len(probe.modules) > probe.budget:
        raise ValueError(f'Budget must cover baseline, retained sources and individual hunks ({mandatory * len(probe.modules)} compiles)')
    baseline = probe.measure(base, 'baseline', 'baseline')
    if not baseline['complete']:
        return {'blocked': baseline['error']}
    proposals = {}
    excluded = {}

    def attempt(group, label, stage):
        if group not in proposals:
            try:
                source = assemble(base, [hunks[i] for i in group])
                _guard_source(base, source, probe.rel)
            except ValueError as error:
                excluded[group] = str(error)
                return None
            result = probe.measure(source, label, stage, group)
            if result is not None:
                proposals[group] = result
            return result
        return proposals[group]

    for i in range(len(hunks)):
        attempt((i,), f'hunk {i}', 'single')
    for (refs, data), group in zip(candidates, groups):
        # A retained original is independently measured even if split hunks have dependencies.
        row = probe.measure(data, ', '.join(refs), 'retained', group)
        proposals[tuple(sorted(group))] = row

    checked = 0
    budget_exhausted = False
    singles = rank(proposals[(i,)] for i in range(len(hunks)) if (i,) in proposals and proposals[(i,)]['complete'])
    priority = {row['trials'][0]['hunks'][0]: n for n, row in enumerate(singles)}
    origin = {i: {j for j, g in enumerate(groups) if i in g} for i in range(len(hunks))}
    pairs = sorted(combinations(range(len(hunks)), 2), key=lambda p: (
        sum(priority.get(i, len(hunks)) for i in p), bool(origin[p[0]] & origin[p[1]]), regions[p[0]] == regions[p[1]], p))
    for pair in pairs:
        if checked >= max_groups:
            break
        group = _closure(pair, dependencies, conflicts)
        if group is None or group in proposals or group in excluded:
            continue
        if attempt(group, f'pair {pair}', 'pair') is None:
            if group in excluded:
                continue
            budget_exhausted = True
            break
        checked += 1
    pair_count = checked
    # Keep a compile reserve for beam depth, even when the number of possible pairs is large.
    while not budget_exhausted and checked < 2 * max_groups:
        sets = {row['sha256']: group for group, row in proposals.items() if row['complete'] and len(group) >= 2}
        rows = [probe.seen[k] for k in sets]
        leading = (frontier(rows) + rank(rows))
        parents = list(dict.fromkeys(r['sha256'] for r in leading))[:beam]
        added = False
        for ident in parents:
            parent = sets[ident]
            for i in range(len(hunks)):
                group = _closure((*parent, i), dependencies, conflicts)
                if group is None or group in proposals or group in excluded:
                    continue
                if attempt(group, f'extend {parent} with {i}', 'beam') is None:
                    if group in excluded:
                        continue
                    budget_exhausted = True
                    break
                added = True
                checked += 1
                if checked >= 2 * max_groups:
                    break
            if budget_exhausted or checked >= 2 * max_groups:
                break
        if not added:
            break
    return {'hunks': [{'id': i, 'baseline_lines': [h.start+1, h.stop+1], 'region': regions[i],
                       'dependency_alternatives': dependencies[i]} for i, h in enumerate(hunks)],
            'overlaps': sorted(conflicts), 'excluded_hunks': [{'hunks': g, 'reason': why} for g, why in excluded.items()],
            'pair_tests': pair_count, 'beam_tests': checked-pair_count,
            'budget_exhausted': budget_exhausted}


def forms(probe, fn, args):
    span = A.body_span(probe.base.decode('latin-1'), fn['symbol'])
    base = probe.measure(probe.base, 'baseline', 'baseline', classify=True)
    if not base['complete']:
        return {'blocked': base['error']}
    measured = base['images'][args.module]['functions']
    if not measured:
        return {'blocked': 'Target has no comparable function anchor in ' + args.module}
    tags = args.tag or [tag for detail in measured.values() for tag in detail.get('tags', [])]
    selected = F.family(tags)
    if not selected:
        return {'tags': tags, 'blocked': 'No targeted form family for the baseline residue tags'}
    attempted, exhausted = 0, False
    for label, source in F.variants(probe.base, span, selected, args.max_forms, args.line, args.integer_type):
        if probe.measure(source, label, selected) is None:
            exhausted = True
            break
        attempted += 1
    return {'tags': tags, 'family': selected, 'forms_tested': attempted,
            'budget_exhausted': exhausted}


def positive_int(value):
    n = int(value)
    if n < 1:
        raise argparse.ArgumentTypeError('Expected a positive integer')
    return n


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest='command', required=True)
    c = sub.add_parser('combine', help='measure and combine retained edits in one TU')
    c.add_argument('tu')
    c.add_argument('candidates', nargs='+')
    c.add_argument('--base', type=Path, help='explicit historical TU bytes (current manifests and headers still apply)')
    c.add_argument('--beam', type=positive_int, default=3)
    c.add_argument('--max-pairs', type=positive_int, default=12, help='pair proposals and additional beam proposals each have this cap')
    f = sub.add_parser('forms', help='measure small source-form alternatives in one function')
    f.add_argument('function')
    f.add_argument('--module', required=True, help='image whose baseline residue selects the family')
    f.add_argument('--tag', action='append', default=[], help='override with an independently measured residue tag')
    f.add_argument('--line', type=positive_int, help='restrict generated forms to a source line')
    f.add_argument('--max-forms', type=positive_int, default=12)
    f.add_argument('--integer-type', action='append', default=[], help='reviewed alias for an unqualified primitive integer')
    for p in (c, f):
        p.add_argument('--suite', choices=A.suites.SUITES)
        p.add_argument('--compile-budget', type=positive_int, default=64, help='max compiler calls including the baseline, across all images')
    args = parser.parse_args(argv)
    started = perf_counter()
    try:
        A.ensure_consistent()
        if args.command == 'combine':
            A.configure(args.suite or 'engine')
            scope = A.resolve_scope(tu_hint=args.tu)
            if len(scope['tus']) != 1:
                raise ValueError('Combine expects one TU')
        else:
            if any(not re.fullmatch(F.IDENT, t) or t in F.FLOATS + ('void', 'wchar_t') for t in args.integer_type):
                raise ValueError('Integer aliases must be single identifiers')
            A.configure_query(args.suite, args.module, args.function)
            fn = A.resolve(args.function, module=args.module, man=A.manifest())
            scope = {'id': A.tu_key(fn['tu']), 'tus': [fn['tu']], 'modules': fn['modules']}
            if args.module not in scope['modules']:
                raise ValueError('Function does not belong to ' + args.module)
        tu = scope['tus'][0]
        rel = A.tu_text_path(tu)
        current = (A.ROOT / rel).read_bytes()
        base = args.base.read_bytes() if args.command == 'combine' and args.base else current
        if args.compile_budget < len(scope['modules']):
            raise ValueError('Compile budget must cover every baseline image')
        receipt_base = None
        if args.command == 'combine':
            candidates, receipt_base = read_candidates(args.candidates, scope['id'], rel, base)
        inputs = A.canonical_inputs()
        with S.tree(label='source-forms') as root:
            probe = Probe(root, tu, scope['modules'], base, args.compile_budget,
                          targets=[fn['symbol']] if args.command == 'forms' else None)
            if args.command == 'combine':
                detail = combine(probe, candidates, {f['symbol'] for f in scope['functions']}, args.beam, args.max_pairs)
            else:
                detail = forms(probe, fn, args)
        A.ensure_consistent()
        changed = A.changed_inputs(inputs, A.canonical_inputs())
        if changed or (A.ROOT / rel).read_bytes() != current:
            raise ValueError('Canonical inputs changed during diagnostics: ' + ', '.join(changed[:8] or [rel]))
        rows = list(probe.seen.values())
        print(json.dumps({'scope': scope['id'], 'mode': args.command, 'baseline_source': A.sha(base),
                          'canonical_baseline_source': base == current, 'receipt_build_baseline': receipt_base,
                          'canonical_inputs': A.inputs_digest(inputs),
                          'verification': 'scratch TU builds with the compiler_kb try --peers verification scope',
                          'compiles': probe.compiles, 'object_cache_hits': probe.cache_hits, 'source_cache_hits': probe.reuses,
                          'seconds': round(perf_counter()-started, 3), 'frontier': [r['sha256'] for r in frontier(rows)],
                          'results': rows, **detail}, indent=2))
        return 1 if detail.get('blocked') else 0
    except (OSError, RuntimeError, ValueError) as error:
        print(f'{args.command}: {error}', file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
