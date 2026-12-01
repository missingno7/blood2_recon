"""OURS: per-block crowding reader for BLUPI-ALLOC-17, VC5 SP3 only.

Cost entry 40ee1d, popcount 40eda6, complete crowding 40f5f5,
operand benefit 40fada. Model deltas are computed from pre-update block
sets and benefit accumulators, then checked against the cost-pass return.
These are compiler inputs, independent of final instruction peepholes.
Per-write checks and pooled literal read census ported from blupi_recon
tools/c2trace/cost_trace.py at b1974ac7675607aac4151e5a74ef1fdc402c3324.
"""
import argparse
from collections import defaultdict
import json
import alloc_common as F
import freelist
import observe

START, COUNT, BLOCK, BENEFIT, INSERT = 0x40ee1d,0x40eda6,0x40f5f5,0x40fada,0x41b6fa
POSITIVE, NEGATIVE, LIVE_BENEFIT, LIVE_POSITIVE = 0x40f71e, 0x40f72c, 0x40f745, 0x40f75a

def block_deltas(weight, crowding, referenced, live):
    p=weight*crowding
    return {lr:p*benefit for lr,benefit in referenced.items()} | {lr:-p for lr in live if lr not in referenced}

def predicted_benefit(p,tuple_ptr,operand):
    if not p.u32(0x48fb60):return None
    if p.rd(operand+4,1)[0]!=13:return 2
    op=p.u32(tuple_ptr+4)
    literal=p.u32(operand+0x28)
    if op==0x2f and p.rd(literal+8,1)[0]==7 and p.u32(literal+0x18)==0:return 0
    read_first=0<op<0x11b and not (int.from_bytes(p.rd(0x494400+op*2,2),'little')&0x800)
    first=p.u32(tuple_ptr+(0x18 if read_first else 0x1c))
    kind=p.rd(first+8,1)[0]
    if kind==2:return 1
    if kind==6 and (p.u32(first+0x1c) or p.u32(first+0x20)):return 1
    return 0


def pooled_reads(p, root, pooled):
    """Count pooled read operands from cost-time tuples without the LR ref field."""
    rows = {ptr: [] for ptr in pooled}
    if not rows:
        return rows
    for index, block in enumerate(observe.blocks(p, root)):
        for t in observe.tuples(p, block, include_end=True):
            if not p.u8(t + 9) & 1:
                continue
            for use in observe.operands(p, t, 0x18):
                if p.u8(use + 8) == 1:
                    ptr = p.u32(use + 0x18)
                    if ptr in rows:
                        rows[ptr].append(dict(block=index, line=p.u32(t + 0x10) & 0xffff,
                                              op=p.u32(t + 4)))
    return rows


def trace(name, selector, module=None, suite="engine"):
    replay = observe.Replay(name, selector, "costs", module, suite)
    state=dict(passes=[],insertions=[],selections=[])
    errors = []
    points = (START, COUNT, BLOCK, BENEFIT, INSERT, 0x41b785, 0x41b90e,
              POSITIVE, NEGATIVE, LIVE_BENEFIT, LIVE_POSITIVE)
    def nodes(p,head):return list(F.chain(p,head,0x14))
    def describe(p,a):
        d=freelist.describe(p,a)
        d.update(priority=F.signed(p.u32(a+0xc)),benefit=F.signed(p.u32(a+0x3c)),ptr=hex(a))
        symbol=F.colour.symbol(p,p.u32(a))
        d['name']=symbol.get('frontend_name') if symbol else None
        return d
    def finish_pass(p, data):
        ranges = {ptr: describe(p, ptr) for ptr in F.ranges(p).values()}
        data['after'] = list(ranges.values())
        totals = defaultdict(int)
        for block in data['blocks']:
            for lr, delta in block['deltas'].items():
                totals[lr] += delta
        before = {row['lr']: row for row in data['before']}
        checks = []
        for row in data['after']:
            lr = row['lr']
            if lr in before:
                expected = F.signed((before[lr]['priority'] + totals[lr]) & 0xffffffff)
                checks.append(dict(lr=lr, value=row['value'], refs=row['refs'], kind=row['kind'],
                                   initial=before[lr]['priority'], sum=totals[lr],
                                   predicted=expected, observed=row['priority'],
                                   ok=expected == row['priority']))
        data['checks'] = checks
        pooled = [ptr for ptr, row in ranges.items() if row['kind'] == 13]
        for ptr, uses in pooled_reads(p, replay.root, pooled).items():
            row = ranges[ptr]
            data['pooled_reads'].append(dict(lr=row['lr'], value=row['value'],
                                            refs=row['refs'], reads=uses,
                                            ok=row['refs'] == len(uses)))
        state['current'] = None

    def hit(p,c,a):
        if a==START:
            blocklist=list(F.chain(p,p.u32(p.u32(c.Ecx+8))))
            data=dict(pass_index=len(state['passes']),region_weight=c.Edx,
                      block_order=[hex(q) for q in blocklist],
                      before=[describe(p,q) for q in F.ranges(p).values()],blocks=[],operands=[],
                      writes=[], pooled_reads=[])
            state['passes'].append(data);state['current']=data
            replay.at_return(p.process, c, lambda q, _: finish_pass(q, data))
        elif a==INSERT:
            state['insertions'].append(dict(k=len(state['insertions']),**describe(p,c.Ecx),rank=p.u32(c.Ecx+0x40)))
        elif a==0x41b785:
            state['selections'].append(dict(node=describe(p,c.Ecx),available=F.bitset(p,p.u32(c.Ecx+0x20)),
                neighbours=[describe(p,F.colour.lookup_graph(p,n)) for n in F.bitset(p,p.u32(c.Esp+4))]))
        elif a==0x41b90e:
            state['selections'][-1]['chosen']=F.dbg.REG.get(c.Edi,c.Edi)
        elif a==COUNT and p.u32(c.Esp)==0x40f5ce:
            state['count_set']=F.bitset(p,c.Ecx)
        elif a==BLOCK and state.get('current'):
            # 40f5f5 precedes imul edi,esi. ebx=touched list; ecx=live list.
            touched=nodes(p,c.Ebx);live=nodes(p,c.Ecx)
            referenced={p.u32(q+0x1c):F.signed(p.u32(q+0x18)) for q in touched if p.u32(q+0x10)==0}
            referenced.update({p.u32(q+0x1c):F.signed(p.u32(q+0x18)) for q in live if p.rd(q+6,1)[0]&0x10})
            live_ids=[p.u32(q+0x1c) for q in live]
            bb=p.u32(c.Esp+0x20)
            n_model=len(state.get('count_set',[]))+len(touched)+sum(bool(p.rd(q+6,1)[0]&0x10) for q in live)
            if n_model!=c.Esi:raise ValueError('block crowding count disagrees with compiler')
            state['factor'] = c.Edi * n_model
            state['current']['blocks'].append(dict(block=hex(bb),weight=c.Edi,n_b=c.Esi,
                n_model=n_model,
                block_index=state['current']['block_order'].index(hex(bb)),
                count_set=state.get('count_set'),referenced=referenced,live=live_ids,
                deltas=block_deltas(c.Edi,c.Esi,referenced,live_ids)))
        elif a==BENEFIT and state.get('current'):
            operand=c.Edx;kind=p.rd(operand+4,1)[0]
            first=p.u32(c.Ecx+0x18);op=p.u32(c.Ecx+4)
            event=dict(op=op,line=p.u32(c.Ecx+0x10)&0xffff,kind=kind,
                       lr=p.u32(c.Esi+0x1c),block=hex(p.u32(c.Esp+0x24)),
                       predicted=predicted_benefit(p,c.Ecx,operand),
                       operand=hex(operand),first_operand_kind=p.rd(first+8,1)[0] if first else None,
                       reads=[F.colour.operand(p,q) for q in F.chain(p,p.u32(c.Ecx+0x18))],
                       writes=[F.colour.operand(p,q) for q in F.chain(p,p.u32(c.Ecx+0x1c))])
            state['current']['operands'].append(event)
            def finish(q, ctx):
                event['observed'] = F.signed(ctx.Eax)
                event['ok'] = event['predicted'] is None or event['predicted'] == event['observed']

            replay.at_return(p.process, c, finish)
        elif a == LIVE_BENEFIT:
            state['live_benefit'] = F.signed(p.u32(c.Eax + 0x18))
        elif a in (POSITIVE, NEGATIVE, LIVE_POSITIVE):
            old = p.u32(c.Eax + 0xc)
            if a == NEGATIVE:
                expected, actual = -state['factor'], -c.Edx
            else:
                benefit = (state['live_benefit'] if a == LIVE_POSITIVE
                           else F.signed(p.u32(c.Eax + 0x18)))
                expected = state['factor'] * benefit
                actual = (c.Edi if a == POSITIVE else c.Esi) - old
            expected, actual = (F.signed(v & 0xffffffff) for v in (expected, actual))
            state['current']['writes'].append(dict(lr=p.u32(c.Eax + 0x1c), site=hex(a),
                                                   predicted=expected, observed=actual,
                                                   ok=expected == actual))

    result=replay.run(points, hit)
    state.pop('current',None);result.update(trace=state)
    result['checks']=sum(len(p.get('checks',[])) for p in state['passes'])
    result['mismatches']=sum(not c['ok'] for p in state['passes'] for c in p.get('checks',[]))
    result['operand_checks']=sum(c['predicted'] is not None
                                 for p in state['passes'] for c in p['operands'])
    result['operand_mismatches']=sum(not c['ok'] for p in state['passes'] for c in p['operands'])
    for key in ('checks', 'operands', 'writes', 'pooled_reads'):
        for data in state['passes']:
            errors.extend(dict(check=key, pass_index=data['pass_index'], **row)
                          for row in data[key] if not row['ok'])
    result.update(errors=errors, write_checks=sum(len(p['writes']) for p in state['passes']),
                  pooled_read_checks=sum(len(p['pooled_reads']) for p in state['passes']))
    return result

def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('name');ap.add_argument('--function',required=True);ap.add_argument('--json',required=True);a=ap.parse_args()
    r=trace(a.name,a.function);F.save(a.json,r)
    print(json.dumps({k:v for k,v in r.items() if k!='trace'},indent=2))
    for p in r['trace']['passes']:
        print('PASS',p['pass_index'],'blocks',len(p['blocks']),'checks',len(p.get('checks',[])))
        for c in p.get('checks',[]):
            if c['kind']==13 or not c['ok']:print(json.dumps(c))
    if r['errors']:raise SystemExit('cost model mismatch')
if __name__=='__main__':main()
