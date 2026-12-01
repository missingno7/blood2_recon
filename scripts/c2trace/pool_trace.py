"""SP3 literal eligibility, interning and initial pooled webs (OURS).

Ported from blupi_recon tools/c2trace/pool_trace.py at
b1974ac7675607aac4151e5a74ef1fdc402c3324.
"""

import alloc_common as alloc
import freelist
import observe


ELIGIBILITY = 0x4156b6
RETURNS = (0x414ddb, 0x414dff)
INTERN = 0x417fb7
COST = 0x40ee1d
REJECT = {4, 6, 8, 10, 11, *range(0x25, 0x2c), 0xa3, 0xc1, 0xca, 0xcb,
          0x109, 0x13c, 0x14c}


def operand(p, address):
    tag = p.u8(address + 8)
    value = p.u32(address + 0x18)
    row = dict(tag=tag, value=value, type=p.u32(address + 8) >> 16,
               flags=p.u32(address + 0x10), ptr=hex(address))
    if tag == 1:
        row.update(kind=p.u8(value + 4), desc=hex(value), backlink=hex(p.u32(value + 0x14)))
    return row


def tuple_row(p, address):
    return dict(ptr=hex(address), op=p.u32(address + 4), flags=hex(p.u32(address + 8)),
                line=p.u32(address + 0x10) & 0xffff,
                reads=[operand(p, u) for u in observe.operands(p, address, 0x18)],
                writes=[operand(p, u) for u in observe.operands(p, address, 0x1c)])


def predict(row):
    op, reads, writes = row["op"], row["reads"], row["writes"]
    if op in REJECT:
        return 0, "opcode"
    if op == 1 and reads and writes:
        src, dst = reads[0], writes[0]
        if src["tag"] == 7 and src["value"] == 0 and dst["tag"] == 1 and dst["kind"] != 2:
            return 0, "zero-copy-virtual"
    if op == 0x2f and len(reads) > 1:
        lhs, rhs = reads[:2]
        if rhs["tag"] == 7 and rhs["value"] == 0 and lhs["tag"] == 1 and lhs["kind"] != 2:
            return 0, "zero-rhs-virtual"
    if op in (0x2d, 0x32) and writes and writes[0]["tag"] == 1:
        if writes[0]["value"] in (0x494938, 0x4948e8):
            return 0, "fixed-result"
    return 1, "default"


def trace(name, selector, module=None, suite="engine"):
    replay = observe.Replay(name, selector, "pool", module, suite)
    events, pending, webs = [], [], []
    initial_cost_seen = False

    def hit(p, c, site):
        nonlocal initial_cost_seen
        if site == ELIGIBILITY:
            row = tuple_row(p, c.Ecx)
            predicted, reason = predict(row)
            pending.append(dict(stage="eligibility", tuple=row, predicted=predicted,
                                reason=reason))
        elif site in RETURNS:
            if not pending:
                raise ValueError("pool eligibility return without an entry")
            row = pending.pop()
            row.update(actual=c.Eax, ok=c.Eax == row["predicted"])
            events.append(row)
        elif site == INTERN:
            events.append(dict(stage="intern", tuple=tuple_row(p, c.Ecx),
                               operand=operand(p, c.Edx)))
        elif not initial_cost_seen:
            initial_cost_seen = True
            for ptr in alloc.ranges(p).values():
                web = freelist.describe(p, ptr)
                if web["kind"] == 13:
                    webs.append(web)

    result = replay.run((ELIGIBILITY, *RETURNS, INTERN, COST), hit)
    if pending:
        raise ValueError("pool observer missed an eligibility return")
    eligibility = [row for row in events if row["stage"] == "eligibility"]
    return dict(result, checks=len(eligibility), intern_calls=len(events) - len(eligibility),
                initial_cost_seen=initial_cost_seen, initial_webs=webs, events=events,
                errors=[row for row in eligibility if not row["ok"]])
