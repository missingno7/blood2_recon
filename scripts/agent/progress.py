"""Shared strict-safe search productivity and plateau summaries."""
from collections import defaultdict


PRODUCTIVITY_RULE = 'strict-safe-frontier-v2'


def _peer_safe(record):
    modules = record.get('modules') or {}
    ranks = {'EXACT_MATCH':2,'FUNCTION_MATCH_STRICT':1}
    return bool(modules) and not any(m.get('peer_losses') or
        (m.get('baseline_status') in ranks and ranks.get(m.get('status'),0)<ranks[m['baseline_status']])
        for m in modules.values())


def _metric(module):
    distance = module.get('differing_bytes')
    first = module.get('first_difference')
    if not isinstance(distance, int) or distance < 0:
        return None
    if not isinstance(first, int) or first < 0:
        first = -1
    return distance, first


def _better(candidate, previous):
    if previous is None:
        return True
    return candidate[0] < previous[0] or (candidate[0] == previous[0] and candidate[1] > previous[1])


def classify_rounds(rows):
    """Return round -> productive using strict gain or a peer-safe target frontier improvement.

    Novel output and insight are deliberately independent of productivity. Safe candidates advance the
    per-module frontier; peer-regressing candidates do not.
    """
    groups = defaultdict(list)
    for row in rows:
        round_id = row.get('round')
        if isinstance(round_id, int):
            groups[round_id].append(row)
    frontier = {}
    result = {}
    for round_id in sorted(groups):
        productive = False
        for row in groups[round_id]:
            modules = row.get('modules') or {}
            if not _peer_safe(row):
                continue
            if any(m.get('strict') and m.get('baseline_status') not in ('EXACT_MATCH', 'FUNCTION_MATCH_STRICT')
                   for m in modules.values()):
                productive = True
            for name, module in modules.items():
                metric = _metric(module)
                if metric is None:
                    continue
                if _better(metric, frontier.get(name)):
                    productive = True
                    frontier[name] = metric
        result[round_id] = productive
    return result


def stagnant_tail(rows):
    """Number of consecutive non-productive recorded rounds at the end of a history."""
    productivity = classify_rounds(rows)
    count = 0
    for round_id in sorted(productivity, reverse=True):
        if productivity[round_id]:
            break
        count += 1
    return count


def best_shapes(rows):
    """Best observed target byte distance / first difference per module, including unsafe probes."""
    best = {}
    for row in rows:
        for name, module in (row.get('modules') or {}).items():
            metric = _metric(module)
            if metric is not None and _better(metric, best.get(name)):
                best[name] = metric
    return {name: {'differing_bytes': value[0], 'first_difference': (value[1] if value[1] >= 0 else None)}
            for name, value in best.items()}
