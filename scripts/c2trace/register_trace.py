"""SP3 colour picks, local evictions and late saved-register demotion (OURS).

Late demotion and eviction ported from blupi_recon tools/c2trace/colour_trace.py
at 8c31c7a97fbc1fb79ebb2f8fed56861e73d5e1c9. Reuses Blood II's colour model.
"""

from collections import Counter

import alloc_common as alloc
import colour
import freelist
import observe


THRESHOLD, DEMOTE = 0x42bf00, 0x443d3f
EVICT = 0x48a4a2


def saved_demotions(order, scores):
    return [reg for reg in order if scores[reg] < 3]


def temporaries(p, t, offset):
    for operand in observe.operands(p, t, offset):
        desc = p.u32(operand + 0x18)
        if p.u8(operand + 8) == 1 and p.u8(desc + 4) == 3:
            yield dict(operand=hex(desc), identity=p.u32(desc + 0x1c),
                       cls=p.u32(0x494350 + 4 * (p.u32(operand + 8) >> 28)))


def predict_eviction(p, t, cls):
    excluded = {u["identity"] for u in temporaries(p, t, 0x18)}
    candidate, path = None, []
    for previous in alloc.chain(p, p.u32(t + 0xc), 0xc):
        if p.u8(previous + 8) == 0x18:
            break
        if not p.u8(previous + 9) & 1:
            continue
        eligible = [u for u in temporaries(p, previous, 0x1c)
                    if u["cls"] == cls and u["identity"] not in excluded]
        if eligible:
            candidate = eligible[-1]
            path.append(dict(tuple=hex(previous), candidates=eligible))
        excluded.update(u["identity"] for u in temporaries(p, previous, 0x18))
    return candidate, path


def trace(name, selector, module=None, suite="engine"):
    replay = observe.Replay(name, selector, "registers", module, suite)
    checks = Counter()
    events, errors = [], []
    pick = late = None

    def check(kind, predicted, actual, **details):
        checks[kind] += 1
        if predicted != actual:
            errors.append(dict(check=kind, predicted=predicted, actual=actual, **details))

    def hit(p, c, site):
        nonlocal pick, late
        if site == colour.COLOUR_ENTRY:
            node = colour.graph_node(p, c.Ecx)
            neighbours = [colour.graph_node(p, colour.lookup_graph(p, lr))
                          for lr in colour.bitset(p, p.u32(c.Esp + 4))]
            pick = dict(stage="pick", range=freelist.describe(p, c.Ecx),
                        priority=node["priority"], ptr=c.Ecx, neighbours=neighbours,
                        predicted_scores=colour.predict_scores(node, neighbours))
        elif site == colour.COLOUR_SCAN:
            if pick is None or pick["ptr"] != c.Esi:
                raise ValueError("register scan without corresponding entry")
            order = colour.zlist(p, p.u32(colour.REG_ORDER + c.Ebx * 4))
            available = colour.bitset(p, p.u32(c.Esi + 0x20))
            scores = colour.dwords(p, colour.SCORE, 9)
            pick.update(order=order, available=available, scores=scores,
                        predicted=colour.choose(order, available, pick["predicted_scores"]))
            check("colour-scores", pick["predicted_scores"], scores, lr=pick["range"]["lr"])
        elif site == colour.COLOUR_STORE:
            pick["chosen"] = c.Edi
            check("colour-pick", pick["predicted"], c.Edi, lr=pick["range"]["lr"])
            events.append(pick)
            pick = None
        elif site == EVICT:
            t = p.u32(c.Esp + 4)
            candidate, path = predict_eviction(p, t, c.Edx)
            event = dict(stage="evict", tuple=hex(t), cls=c.Edx, prediction=candidate, path=path)
            events.append(event)

            def finish(q, ctx):
                event["actual"] = hex(ctx.Eax) if ctx.Eax else None
                check("eviction", candidate["operand"] if candidate else None, event["actual"],
                      tuple=event["tuple"])

            replay.at_return(p.process, c, finish)
        elif site == THRESHOLD:
            order = colour.zlist(p, 0x491100)
            scores = {reg: alloc.signed(p.u32(0x494758 + reg * 0x50 + 0x34)) for reg in order}
            late = dict(stage="late", order=order, scores=scores,
                        predicted_demotions=saved_demotions(order, scores), actual_demotions=[])
            events.append(late)
        elif site == DEMOTE:
            if late is None:
                raise ValueError("saved-register demotion without a threshold snapshot")
            late["actual_demotions"].append(p.u32(c.Edx + 0x1c))

    result = replay.run((colour.COLOUR_ENTRY, colour.COLOUR_SCAN, colour.COLOUR_STORE, EVICT),
                        hit, late_sites=(THRESHOLD, DEMOTE))
    if late is not None:
        check("saved-demotions", late["predicted_demotions"], late["actual_demotions"])
    return dict(result, checks=checks, events=events, errors=errors,
                event_counts=Counter(event["stage"] for event in events))
