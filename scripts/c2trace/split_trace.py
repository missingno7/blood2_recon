"""SP3 live masks and connected-component splitting (OURS).

Ported from blupi_recon tools/c2trace/split_trace.py at
b1974ac7675607aac4151e5a74ef1fdc402c3324.
"""

import alloc_common as alloc
import freelist
import observe


FLOW, SPLIT, SPLIT_RETURN = 0x43837a, 0x438544, 0x437f2e
FLOW_FIELDS = (0x24, 0x28, 0x2c, 0x30, 0x34, 0x38, 0x3c, 0x50, 0x54)
OUTPUT_FIELDS = (0x24, 0x28, 0x50)


def partition(rows):
    """Partition live endpoints using uncut through-block and CFG edges."""
    roots = {(row["block"], direction): (row["block"], direction)
             for row in rows for direction, field in (("i", "incoming"), ("o", "outgoing"))
             if row[field]}

    def find(endpoint):
        while roots[endpoint] != endpoint:
            roots[endpoint] = roots[roots[endpoint]]
            endpoint = roots[endpoint]
        return endpoint

    def join(a, b):
        if a in roots and b in roots:
            roots[find(a)] = find(b)

    for row in rows:
        block = row["block"]
        if not row["cut"]:
            join((block, "i"), (block, "o"))
        for predecessor in row["pred"]:
            join((predecessor, "o"), (block, "i"))
        for successor in row["succ"]:
            join((block, "o"), (successor, "i"))
    groups = {}
    for endpoint in roots:
        groups.setdefault(find(endpoint), []).append(endpoint)
    return sorted(sorted(group) for group in groups.values())


def predecessors(p, block):
    return [p.u32(edge + 8) for edge in alloc.chain(p, p.u32(block + 8), 4)]


def successors(p, block):
    return [p.u32(edge + 12) for edge in alloc.chain(p, p.u32(block + 12))]


def graph(p, blocks, parent):
    mask = p.u32(parent + 0x10)
    ids = {block: i for i, block in enumerate(blocks)}
    first, last = p.u32(parent + 0x28), p.u32(parent + 0x30)
    if not mask or first not in ids or last not in ids:
        return None
    rows = []
    for block in blocks[ids[first]:ids[last] + 1]:
        if p.u32(block + 0x18) & 1:
            rows.append(dict(block=ids[block], ptr=hex(block),
                             incoming=bool(p.u32(block + 0x24) & mask),
                             outgoing=bool(p.u32(block + 0x28) & mask),
                             cut=bool(p.u32(block + 0x34) & mask),
                             pred=[ids.get(b, -1) for b in predecessors(p, block)],
                             succ=[ids.get(b, -1) for b in successors(p, block)]))
    return dict(parent=dict(freelist.describe(p, parent), ptr=hex(parent)), mask=mask,
                rows=rows, predicted_groups=partition(rows))


def flow(active, data, pred, succ, extra):
    """Compute the 0x43837a masks from the input fields and CFG."""
    data = {block: fields.copy() for block, fields in data.items()}

    def joined(neighbours, offset):
        result = 0
        for block in neighbours:
            result |= data.get(block, {}).get(offset, 0)
        return result

    def fixed(backward, auxiliary=False):
        for iteration in range(10000):
            change = False
            for block in reversed(active) if backward else active:
                row = data[block]
                if backward:
                    outside = joined(succ[block], 0x38)
                    kill, use = (0x54, 0x50) if auxiliary else (0x34, 0x30)
                    inside = outside & ~row[kill] | row[use]
                    if outside != row[0x3c]:
                        row[0x3c] = outside
                        change |= inside != row[0x38]
                        row[0x38] = inside
                else:
                    inside = joined(pred[block], 0x3c) & row[0x24]
                    outside = (inside & ~row[0x34] | row[0x2c]) & row[0x28]
                    if inside != row[0x38]:
                        row[0x38] = inside
                        change |= outside != row[0x3c]
                        row[0x3c] = outside
            if not change:
                return iteration + 1
        raise ValueError("nonconverging liveness model")

    rounds = [fixed(True)]
    for block in active:
        row = data[block]
        row[0x24], row[0x28] = row[0x38], row[0x3c]
        row[0x38], row[0x3c] = 0, row[0x2c] & row[0x3c]
    rounds.append(fixed(False))
    for block in active:
        row = data[block]
        row[0x24], row[0x28] = row[0x38], row[0x3c]
        row[0x38], row[0x3c] = row[0x50] if extra else 0, 0
        if not extra:
            row[0x50] = 0
    if extra:
        rounds.append(fixed(True, True))
        for block in active:
            row = data[block]
            row[0x50], row[0x38], row[0x3c] = row[0x3c], 0, 0
    return {b: {off: data[b][off] for off in OUTPUT_FIELDS} for b in active}, rounds


def trace(name, selector, module=None, suite="engine"):
    replay = observe.Replay(name, selector, "split", module, suite)
    checks = dict(flow=0, partitions=0)
    events, errors = [], []
    pending = None

    def collect_flow(p, c):
        active = [p.u32(link + 8) for link in alloc.chain(p, c.Ecx)]
        data = {b: {off: p.u32(b + off) for off in FLOW_FIELDS}
                for b in observe.blocks(p, replay.root)}
        predicted, rounds = flow(active, data, {b: predecessors(p, b) for b in active},
                                 {b: successors(p, b) for b in active},
                                 p.u32(c.Esp + 4) != 0)

        def finish_flow(q, _):
            for block, fields in predicted.items():
                for off, expected in fields.items():
                    actual = q.u32(block + off)
                    checks["flow"] += 1
                    if actual != expected:
                        errors.append(dict(stage="flow", block=hex(block), field=hex(off),
                                           expected=expected, actual=actual))
            events.append(dict(stage="flow", blocks=len(active), rounds=rounds))

        replay.at_return(p.process, c, finish_flow)

    def hit(p, c, site):
        nonlocal pending
        if site == FLOW:
            collect_flow(p, c)
        elif site == SPLIT:
            if pending is not None:
                raise ValueError("overlapping split component batches")
            blocks = observe.blocks(p, replay.root)
            pending = [row for parent in alloc.chain(p, c.Ecx, 0x14)
                       if (row := graph(p, blocks, parent)) is not None]
        elif pending is not None:
            for row in pending:
                parent = int(row["parent"]["ptr"], 16)
                children = set(alloc.bitset(p, p.u32(parent + 0x20)))
                groups = {}
                for block in row["rows"]:
                    address = int(block["ptr"], 16)
                    for direction, off in (("i", 0x40), ("o", 0x44)):
                        for lr in children.intersection(alloc.bitset(p, p.u32(address + off))):
                            groups.setdefault(lr, []).append((block["block"], direction))
                observed = sorted(sorted(group) for group in groups.values())
                row.update(stage="partition", children=sorted(children), actual_groups=groups,
                           ok=observed == row["predicted_groups"])
                checks["partitions"] += 1
                events.append(row)
                if not row["ok"]:
                    errors.append(row)
            pending = None

    result = replay.run((FLOW, SPLIT, SPLIT_RETURN), hit)
    if pending is not None:
        raise ValueError("split observer missed the component-membership checkpoint")
    return dict(result, checks=checks, events=events, errors=errors)
