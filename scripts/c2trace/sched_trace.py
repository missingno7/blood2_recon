"""SP3 scheduling windows, dependencies, ready queues and issues (OURS).

Ported from blupi_recon tools/c2trace/sched/tracer.py at
b536b151f97e5614168bfb1b04afde8e517c2a63.
"""

from collections import Counter
import json
import struct

import alloc_common as alloc
import observe
import sched_model as model


PHASE, WINDOW, READY, SELECT, INSERT = 0x40d9be, 0x4315f1, 0x43179a, 0x431be3, 0x43170c
PIPE_RETURN = 0x431800
CURRENT_SYMBOL = 0x495f1c


def u16(p, address):
    return int.from_bytes(p.rd(address, 2), "little")


def register(p, descriptor):
    reg = p.u32(descriptor + 28)
    return alloc.dbg.REG.get(reg, reg)


def tree(p, address, seen=()):
    if not address:
        return None
    if len(seen) > 12 or address in seen:
        return dict(ptr=hex(address), truncated=True)
    raw = alloc.words(p, address, 12)
    tag = raw[2] & 255
    row = dict(ptr=hex(address), kind=tag, op=raw[1], type=raw[2] >> 16)

    def child(ptr):
        return tree(p, ptr, (*seen, address))

    if tag in (1, 2, 3):
        desc, binding = raw[5:7]
        kind = p.u8(desc + 4)
        row.update(desc=hex(desc), desc_kind=kind, id=p.u32(desc + 28),
                   binding=hex(binding))
        if binding and p.u8(binding + 4) == 1:
            row["assigned_register"] = register(p, binding)
        if kind == 1:
            row["register"] = register(p, desc)
        else:
            provider = p.u32(desc + 8)
            if provider and p.u32(provider):
                row["symbol"] = observe.function_name(p, provider)
        expr = p.u32(desc + 20)
        if expr:
            row["expr"] = child(expr)
    elif tag == 4:
        row["symbol"] = observe.read_name(p, p.u32(raw[5] + 24))
    elif tag in (5, 6):
        row.update(offset=alloc.signed(raw[8]), base=child(raw[9]), index=child(raw[10]),
                   scale=raw[4] & 15)
    elif tag == 7:
        row["value"] = alloc.signed(raw[6])
    else:
        row["raw"] = [hex(v) for v in raw[4:]]
    return row


def tuple_row(p, address):
    op, flags, line = (p.u32(address + offset) for offset in (4, 8, 0x10))
    # A kind-0x18 boundary carries metadata, including a non-list at +0x1c.
    instruction = bool(flags & 0x100)
    return dict(ptr=hex(address), op=op, kind=flags & 255, flags=flags, line=line & 0xffff,
                inputs=[tree(p, u) for u in observe.operands(p, address, 0x18)] if instruction else [],
                outputs=[tree(p, u) for u in observe.operands(p, address, 0x1c)] if instruction else [])


def node(p, address, full=False):
    t = p.u32(address + 28)
    row = dict(ptr=hex(address), priority=p.u32(address + 44),
               base_priority=p.u32(address + 40), earliest=p.u32(address + 48),
               ordinal=u16(p, address + 54), incoming=u16(p, address + 32),
               outgoing=u16(p, address + 34), height=u16(p, address + 52),
               soft_incoming=u16(p, address + 36), flags=p.u8(address + 57),
               flags2=p.u8(address + 58))
    if full:
        row["edges"] = [dict(dest=hex(p.u32(edge + 12)), latency=u16(p, edge + 20),
                             kind=p.u8(edge + 22) & 31, flags=hex(p.u32(edge + 16)))
                        for edge in alloc.chain(p, p.u32(address + 12), limit=2000)]
    row["tuple"] = None
    if t:
        op = p.u32(t + 4)
        table = p.u32(0x4930a4)
        row.update(tuple=tuple_row(p, t) if full else dict(ptr=hex(t), op=op, flags=p.u32(t + 8)),
                   pair_class=p.u32(table + op * 12 + 8) if op < 0x11b else 0x300,
                   issue_cost=p.u32(table + op * 12 + 4) if op < 0x11b else 0,
                   cost=p.u8(address + 56))
    return row


def queue(p):
    return [node(p, n) for n in alloc.chain(p, p.u32(0x493134), 16, limit=2000)]


def trace(name, selector, module=None, suite="engine", *, line_min=0, line_max=65535):
    if not 0 <= line_min <= line_max <= 65535:
        raise ValueError("scheduler lines must satisfy 0 <= line-min <= line-max <= 65535")
    replay = observe.Replay(name, selector, "sched", module, suite)
    events = []
    phase = current = None
    windows = 0
    path = replay.dest / "predictions.jsonl"
    active = False
    sites = (WINDOW, READY, SELECT, INSERT, PIPE_RETURN)

    def hit(process, c, site):
        nonlocal phase, current, windows, active
        p = observe.Snapshot(process)
        replay.returned(p, c, site, sites)
        if site == PHASE:
            if current is not None or replay.pending:
                raise ValueError("missing scheduler return before next phase")
            symbol = p.u32(CURRENT_SYMBOL)
            active = bool(symbol and observe.read_name(p, p.u32(symbol + 24)) == replay.symbol)
            observe.set_breakpoints(process, sites, active)
            if active:
                phase = c.Edx
                events.append(dict(stage="phase", phase=phase))
        elif not active:
            return
        elif site == WINDOW:
            windows += 1
            start, end = p.u32(0x493224), p.u32(0x493228)
            addresses = []
            for t in alloc.chain(p, start, limit=2000):
                addresses.append(t)
                if t == end:
                    break
            if not addresses or addresses[-1] != end:
                raise ValueError("scheduler window is missing its terminal tuple")
            lines = [p.u32(t + 0x10) & 0xffff for t in addresses]
            events.append(dict(stage="window-lines", window=windows, phase=phase, lines=lines))
            if not any(line_min <= line <= line_max for line in lines):
                return
            if current is not None:
                raise ValueError("nested scheduling window")
            current = dict(stage="window", window=windows, phase=phase,
                           tuples=[tuple_row(p, t) for t in addresses],
                           nodes=[node(p, n, True) for n in alloc.chain(p, p.u32(c.Ecx), limit=2000)],
                           model=p.u32(0x49309c), issue_width=p.u32(0x493078),
                           preallocation=p.u32(0x49321c),
                           weights=list(struct.unpack("<8h", p.rd(p.u32(0x493070), 16))))
            prediction = model.schedule(current)
            current["prediction_before_schedule"] = prediction
            registered.write(json.dumps(dict(window=windows, prediction=prediction)) + "\n")
            registered.flush()
            events.append(current)

            def finish(q, ctx):
                nonlocal current
                events.append(dict(stage="window-end", window=current["window"]))
                current = None

            replay.at_return(p.process, c, finish)
        elif current is not None:
            cycle = p.u32(0x4930ac)
            if site == PIPE_RETURN:
                first = p.u32(0x4930b0)
                actual = c.Eax & 0xffff
                if actual & 0x8000:
                    actual -= 0x10000
                events.append(dict(stage="pipe-try", window=windows, cycle=cycle,
                                   slot=c.Ebp, node=node(p, c.Esi), actual=actual,
                                   first=node(p, first) if c.Ebp and first else None,
                                   resources=[dict(capacity=u16(p, 0x4930e0 + 12*i),
                                                   busy=alloc.signed(p.u32(0x4930e8 + 12*i)))
                                              for i in range(u16(p, 0x493138))],
                                   rep_block=alloc.signed(p.u32(0x493084))))
            elif site == INSERT:
                before, inserted = queue(p), node(p, c.Ecx)

                def finish(q, _):
                    events.append(dict(stage="insert-result", window=windows,
                                       node=inserted, before=before, after=queue(q)))

                replay.at_return(p.process, c, finish)
            elif site == SELECT:
                events.append(dict(stage="select", window=windows, cycle=cycle,
                                   ready=queue(p), node=node(p, c.Ecx)))
            elif site == READY:
                events.append(dict(stage="cycle", window=windows, cycle=cycle, ready=queue(p)))

    with path.open("w", encoding="utf-8") as registered:
        obj = alloc.owned_run(replay.dest, (PHASE,), hit)
    if current is not None or replay.pending:
        raise ValueError("incomplete scheduler trace")
    result = replay.finish(obj)
    checks, details, errors = model.validate(events)
    return dict(result, checks=checks, windows_seen=windows, window_results=details,
                events=events, errors=errors, registered_predictions=str(path),
                event_counts=Counter(event["stage"] for event in events))
