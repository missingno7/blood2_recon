"""SP3 allocator pressure, region adoption, masks, and cuts (OURS).

Ported from blupi_recon tools/c2trace/cut_trace.py at
5e33b05669df32662e480d17b54b751761a6c97a. Cut membership also uses
tools/c2trace/colour_trace.py at 8c31c7a97fbc1fb79ebb2f8fed56861e73d5e1c9.
"""

from collections import Counter

import alloc_common as alloc
import freelist
import observe


SELECT, REGION, ADOPT = 0x41a985, 0x439385, 0x439619
CUT, MASKS, COST, PRESSURE = 0x437d7c, 0x4380cf, 0x40ee1d, 0x41b06a
REMAT, REMAT_END = 0x45a444, 0x45a4a7


def bits(p, address):
    return set(alloc.bitset(p, address))


def range_row(p, address):
    return dict(freelist.describe(p, address), ptr=hex(address),
                priority=alloc.signed(p.u32(address + 0xc)),
                benefit=alloc.signed(p.u32(address + 0x3c)),
                available=sorted(bits(p, p.u32(address + 0x20))),
                binding=p.u32(address + 0x10))


def tuple_row(p, address):
    return dict(tuple=hex(address), op=p.u32(address + 4), line=p.u32(address + 0x10) & 0xffff)


def operand(p, use):
    tag = p.u8(use + 8)
    ptr = p.u32(use + 0x18)
    row = dict(tag=tag, flags=p.u32(use + 0x10), value=ptr)
    if tag == 1:
        kind = p.u8(ptr + 4)
        row.update(kind=kind, identity=p.u32(ptr + 0x1c))
        if kind == 2:
            row["range"] = range_row(p, ptr)
    return row


def cut_members(live, touches, exclude, force):
    return sorted((live - touches - exclude) | force)


def predict_cut(p, t, live, exclude, force):
    initial = bits(p, live)
    touched = set()
    if live:
        for offset in (0x18, 0x1c):
            for use in observe.operands(p, t, offset):
                if p.u8(use + 8) == 1:
                    desc = p.u32(use + 0x18)
                    if p.u8(desc + 4) == 2:
                        touched.add(p.u32(desc + 0x1c))
    excluded, forced = bits(p, exclude), bits(p, force)
    return dict(initial=sorted(initial), tuple_lrs=sorted(touched), excluded=sorted(excluded),
                forced=sorted(forced), expected=cut_members(initial, touched, excluded, forced))


def adopt(p, selected, block, available, mode, universe, singleton, rematerialize=False):
    """Scan lowered tuples for the available colours and required cuts at 0x439619."""
    first = bits(p, p.u32(block + 0x24))
    remain = universe - first if rematerialize else set(available)
    cuts, steps = [], []
    selected_id = p.u32(selected + 0x1c)

    def result(ok, reason):
        return dict(result=ok, available=sorted(available), cuts=cuts, steps=steps, reason=reason)

    def cut(anchor, reason):
        # 0x401462 inserts after the anchor.
        merge = reason == "no-exit-colour" and p.u8(anchor + 8) == 26
        cuts.append(dict(anchor=hex(anchor), forced=sorted(singleton), reason=reason,
                         action="merge" if merge else "insert",
                         members_before=sorted(bits(p, p.u32(anchor + 0x14))) if merge else []))

    for t in observe.tuples(p, block):
        if not p.u8(t + 9) & 1:
            if (not rematerialize and p.u8(t + 8) == 26
                    and selected_id in bits(p, p.u32(t + 0x14))):
                if not mode:
                    return result(0, "existing-cut")
                remain.clear()
            continue
        reads, writes = (observe.operands(p, t, offset) for offset in (0x18, 0x1c))
        op = p.u32(t + 4)
        # Pre-scan the selected reads before applying read last-use updates.
        if op != 0x13a:
            for use in reads:
                if p.u8(use + 8) != 1 or p.u32(use + 0x18) != selected:
                    continue
                if remain:
                    available = set(remain)
                    steps.append(dict(**tuple_row(p, t), reason="selected-read",
                                      remaining=sorted(remain), available=sorted(available)))
                else:
                    remain = universe - first
                    cut(p.u32(t + 0xc), "no-colour-before-read")
                    if not mode:
                        return result(0, "no-colour-before-read")

        for use in reads:
            if p.u8(use + 8) != 1:
                continue
            desc = p.u32(use + 0x18)
            kind = p.u8(desc + 4)
            last = p.u8(use + 0x11) & 16 and not p.u8(use + 0x10) & 128
            if kind == 2:
                reg = p.u32(desc + 0x10)
                if reg and last:
                    first.discard(p.u32(reg + 0x1c))
            elif kind == 1:
                reg = p.u32(desc + 8)
                aux = p.u32(use + 0x14)
                if p.u8(aux + 4) != 3:
                    remain.discard(p.u32(reg + 0x1c))
                elif last:
                    first.discard(p.u32(reg + 0x1c))

        if p.u8(t + 0x12) & 2 and not p.u8(selected + 6) & 2:
            nonbyte = bits(p, p.u32(0x4931c8))
            remain &= nonbyte
            if not remain:
                remain = (universe - first) & nonbyte
                cut(p.u32(t + 0xc), "byte-constraint")
                if not mode:
                    return result(0, "byte-constraint")

        for use in writes:
            tag = p.u8(use + 8)
            if tag == 9:
                remain -= bits(p, p.u32(use + 0x14))
            if tag != 1:
                continue
            desc = p.u32(use + 0x18)
            kind = p.u8(desc + 4)
            if kind == 2:
                reg = p.u32(desc + 0x10)
                if reg:
                    remain.discard(p.u32(reg + 0x1c))
                    first.add(p.u32(reg + 0x1c))
            elif kind == 1:
                reg = p.u32(desc + 8)
                remain.discard(p.u32(reg + 0x1c))
                if p.u8(p.u32(use + 0x14) + 4) == 3:
                    first.add(p.u32(reg + 0x1c))

        if op != 0x139 and any(p.u8(u + 8) == 1 and p.u32(u + 0x18) == selected
                               and not p.u8(u + 0x10) & 15 for u in writes):
            remain = universe - first
            if not mode:
                return result(0, "selected-write")
        steps.append(dict(**tuple_row(p, t), reason="tuple-end", first=sorted(first),
                          remaining=sorted(remain), available=sorted(available)))

    if rematerialize:
        return dict(cuts=cuts, steps=steps, first=sorted(first), remaining=sorted(remain))
    if remain:
        available = remain
        return result(1, "adopt")
    cut(p.u32(p.u32(block + 0x20) + 0xc), "no-exit-colour")
    return result(0, "no-exit-colour")


def masks(p, head, batch):
    """Reconstruct 0x4380cf masks from tuples, cut membership and batch bits."""
    data = {}
    extra = 0
    ranges = alloc.ranges(p)
    for link in alloc.chain(p, head):
        block = p.u32(link + 8)
        gen = use = kill = auxiliary = touched = 0
        for t in reversed(list(observe.tuples(p, block))):
            if not p.u8(t + 9) & 1:
                if p.u8(t + 8) == 26:
                    mask = 0
                    members = p.u32(t + 0x14)
                    if p.u8(t + 0x12):
                        for item in alloc.chain(p, members):
                            mask |= p.u32(p.u32(item + 4) + 0x10)
                    else:
                        for lr in bits(p, members) & batch & bits(p, p.u32(block + 0x48)):
                            mask |= p.u32(ranges[lr] + 0x10)
                    use &= ~mask
                    kill |= mask
                    auxiliary |= mask
                continue

            for u in observe.operands(p, t, 0x1c):
                if p.u8(u + 8) != 1:
                    continue
                desc = p.u32(u + 0x18)
                if p.u8(desc + 4) != 2 or not p.u8(desc + 5) & 2:
                    continue
                mask = p.u32(desc + 0x10)
                if not kill & mask and not p.u8(u + 0x10) & 15:
                    gen |= mask
                    kill |= mask
                use &= ~mask
                auxiliary &= ~mask
                touched |= mask
                extra |= p.u32(u + 0xc)

            for u in observe.operands(p, t, 0x18):
                tag = p.u8(u + 8)
                if tag == 1:
                    desc = p.u32(u + 0x18)
                    if p.u8(desc + 4) != 2 or not p.u8(desc + 5) & 2:
                        continue
                    mask = p.u32(desc + 0x10)
                    if not kill & mask:
                        gen |= mask
                    use |= mask
                    if p.u8(u + 0x11) & 16:
                        touched |= mask
                        auxiliary &= ~mask
                elif tag == 2 and p.u32(u + 0xc):
                    auxiliary |= p.u32(ranges[p.u32(u + 0xc)] + 0x10)
        data[block] = {0x2c: gen, 0x30: use, 0x34: kill, 0x50: auxiliary, 0x54: touched, 0x38: use}
    return data, extra


def trace(name, selector, module=None, suite="engine"):
    replay = observe.Replay(name, selector, "cut", module, suite)
    counts = Counter()
    events, errors, active_scans = [], [], []
    cost = 0
    selection = None
    block_ids, tuple_blocks = {}, {}

    def check(kind, predicted, actual, **context):
        counts[kind] += 1
        if predicted != actual:
            errors.append(dict(check=kind, predicted=predicted, actual=actual, **context))

    def record(stage, **fields):
        event = dict(stage=stage, cost=cost, **fields)
        events.append(event)
        return event

    def scan(p, c, remat):
        s, b = (c.Edx, c.Ecx) if remat else (c.Ecx, c.Edx)
        args = alloc.words(p, c.Esp + 4, 4)
        available = set() if remat else bits(p, args[0])
        universe = bits(p, args[0] if remat else args[3])
        singleton = {p.u32(s + 0x1c)} if remat else bits(p, args[1])
        mode = 1 if remat else args[2]
        predicted = adopt(p, s, b, available, mode, universe, singleton, remat)
        stage = "remat" if remat else "adopt"
        event_index = len(events)
        event = record(stage, node=range_row(p, s), block=block_ids.get(b),
                       mode=mode, available_before=sorted(available),
                       entry_occupied=sorted(bits(p, p.u32(b + 0x24))),
                       universe=sorted(universe), predicted=predicted, native_cuts=[])
        active_scans.append(event)

        def finish(q, ctx):
            active_scans.pop()
            context = dict(event=event_index, block=event["block"])
            if not remat:
                event.update(result=ctx.Eax, available_after=sorted(bits(q, args[0])))
                check("adopt-result", predicted["result"], event["result"], **context)
                check("adopt-available", predicted["available"], event["available_after"], **context)
            expected = [(x["anchor"], x["forced"]) for x in predicted["cuts"] if x["action"] == "insert"]
            actual = [(x["tuple"], x["prediction"]["forced"]) for x in event["native_cuts"]]
            check(stage + "-cuts", expected, actual, **context)
            for cut in predicted["cuts"]:
                if cut["action"] == "merge":
                    expected = sorted(set(cut["members_before"]) | set(cut["forced"]))
                    actual = sorted(bits(q, q.u32(int(cut["anchor"], 16) + 0x14)))
                    check("adopt-merge", expected, actual, **context)

        replay.at_return(p.process, c, finish)

    def hit(p, c, site):
        nonlocal cost, selection, block_ids, tuple_blocks
        if site == COST:
            cost += 1
        elif site == SELECT:
            selection = range_row(p, c.Edx)
            blocks = observe.blocks(p, replay.root)
            block_ids = {b: i for i, b in enumerate(blocks)}
            tuple_blocks = {t: i for i, b in enumerate(blocks)
                            for t in observe.tuples(p, b, include_end=True)}
            record("selection", node=selection)
        elif site == REGION:
            record("region-start", node=range_row(p, c.Ecx), available=sorted(bits(p, c.Edx)))
        elif site in (ADOPT, REMAT):
            scan(p, c, site == REMAT)
        elif site == REMAT_END:
            event = active_scans[-1]
            event["actual"] = dict(first=sorted(bits(p, c.Ebx)), remaining=sorted(bits(p, c.Ebp)))
            for key, actual in event["actual"].items():
                check("remat-" + key, event["predicted"][key], actual, block=event["block"])
        elif site == CUT:
            predicted = predict_cut(p, c.Ecx, c.Edx, p.u32(c.Esp + 4), p.u32(c.Esp + 8))
            event = record("cut", selection=selection, caller=hex(p.u32(c.Esp)),
                           block=tuple_blocks.get(c.Ecx), **tuple_row(p, c.Ecx), prediction=predicted)
            for parent in active_scans:
                parent["native_cuts"].append(event)

            def finish(q, ctx):
                event["actual"] = sorted(bits(q, q.u32(ctx.Eax + 0x14))) if ctx.Eax else []
                check("cut-members", predicted["expected"], event["actual"], tuple=event["tuple"])

            replay.at_return(p.process, c, finish)
        elif site == MASKS:
            expected, extra = masks(p, c.Ecx, bits(p, c.Edx))
            ids = {b: i for i, b in enumerate(observe.blocks(p, replay.root))}

            def finish(q, ctx):
                for block, fields in expected.items():
                    for offset, value in fields.items():
                        check("mask-field", value, q.u32(block + offset),
                              block=ids.get(block), field=hex(offset))
                check("mask-extra", extra, ctx.Eax)

            replay.at_return(p.process, c, finish)
        elif site == PRESSURE:
            base, defs, reads = (p.u32(c.Esp + off) for off in (0x70, 0x18, 0x28))
            check("instruction-pressure", base + max(defs, reads), c.Edi, tuple=hex(c.Ebx))
            record("instruction-pressure", selection=selection, block=tuple_blocks.get(c.Ebx),
                   **tuple_row(p, c.Ebx), base=base, definitions=defs, reads=reads,
                   pressure=c.Edi, capacity=c.Eax,
                   physical=sorted(bits(p, p.u32(c.Esp + 0x44))),
                   pending=sorted(bits(p, p.u32(c.Esp + 0x20))),
                   already_cut=bool(p.u8(c.Ebx + 0x12) & 1),
                   read_operands=[operand(p, u) for u in observe.operands(p, c.Ebx, 0x18)],
                   write_operands=[operand(p, u) for u in observe.operands(p, c.Ebx, 0x1c)])

    result = replay.run((SELECT, REGION, ADOPT, CUT, MASKS, COST, PRESSURE, REMAT, REMAT_END), hit)
    return dict(result, checks=counts, events=events, errors=errors,
                event_counts=Counter(event["stage"] for event in events), cost_passes=cost)
