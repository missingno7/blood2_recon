"""OURS: per-block crowding reader for BLUPI-ALLOC-17, VC5 SP3 only.

Cost entry 40ee1d, popcount 40eda6, complete crowding 40f5f5,
operand benefit 40fada. Model deltas are computed from pre-update block
sets and benefit accumulators, then checked against the cost-pass return.
These are compiler inputs, independent of final instruction peepholes.
"""
import argparse
from collections import defaultdict
import json
import alloc_common as F
import freelist

START, COUNT, BLOCK, BENEFIT, INSERT = 0x40ee1d,0x40eda6,0x40f5f5,0x40fada,0x41b6fa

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

def trace(name, selector):
    cap=F.load(name)[0];dest=F.clone(cap,'costs')
    state=dict(active=False,passes=[],insertions=[],selections=[])
    pending={}
    points=(START,COUNT,BLOCK,BENEFIT,INSERT,0x41b785,0x41b90e)
    def nodes(p,head):return list(F.chain(p,head,0x14))
    def describe(p,a):
        d=freelist.describe(p,a)
        d.update(priority=F.signed(p.u32(a+0xc)),benefit=F.signed(p.u32(a+0x3c)),ptr=hex(a))
        symbol=F.colour.symbol(p,p.u32(a))
        d['name']=symbol.get('frontend_name') if symbol else None
        return d
    def hit(p,c,a):
        if a in pending and pending[a]:
            kind,data=pending[a].pop()
            if kind=='benefit':
                data['observed']=F.signed(c.Eax)
                data['ok']=data['predicted'] is None or data['predicted']==data['observed']
            else:
                rs=F.ranges(p);data['after']=[describe(p,q) for q in rs.values()]
                totals=defaultdict(int)
                for b in data['blocks']:
                    for lr,d in b['deltas'].items():totals[lr]+=d
                before={r['lr']:r for r in data['before']}
                checks=[]
                for r in data['after']:
                    lr=r['lr']
                    if lr in before:
                        expected=F.signed((before[lr]['priority']+totals[lr])&0xffffffff)
                        checks.append(dict(lr=lr,value=r['value'],refs=r['refs'],kind=r['kind'],
                                           initial=before[lr]['priority'],sum=totals[lr],
                                           predicted=expected,observed=r['priority'],ok=expected==r['priority']))
                data['checks']=checks
                state['current']=None
            return
        if a==freelist.SNAPSHOT:
            state['active']=selector in freelist.function_name(p)
            for q in points:
                if state['active']:p.arm(q)
                elif q in p.orig:p.wr(q,p.orig.pop(q))
            return
        if not state['active']:return
        if a==START:
            blocklist=list(F.chain(p,p.u32(p.u32(c.Ecx+8))))
            data=dict(pass_index=len(state['passes']),region_weight=c.Edx,
                      block_order=[hex(q) for q in blocklist],
                      before=[describe(p,q) for q in F.ranges(p).values()],blocks=[],operands=[])
            state['passes'].append(data);state['current']=data
            ret=p.u32(c.Esp);pending.setdefault(ret,[]).append(('cost',data));p.arm(ret)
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
            ret=p.u32(c.Esp);pending.setdefault(ret,[]).append(('benefit',event));p.arm(ret)
    obj=F.owned_run(dest,(freelist.SNAPSHOT,),hit)
    result=F.finish(name,selector,obj,True)
    state.pop('current',None);result.update(trace=state)
    result['checks']=sum(len(p.get('checks',[])) for p in state['passes'])
    result['mismatches']=sum(not c['ok'] for p in state['passes'] for c in p.get('checks',[]))
    result['operand_checks']=sum(len(p['operands']) for p in state['passes'])
    result['operand_mismatches']=sum(not c['ok'] for p in state['passes'] for c in p['operands'])
    return result

def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('name');ap.add_argument('--function',required=True);ap.add_argument('--json',required=True);a=ap.parse_args()
    r=trace(a.name,a.function);F.save(a.json,r)
    print(json.dumps({k:v for k,v in r.items() if k!='trace'},indent=2))
    for p in r['trace']['passes']:
        print('PASS',p['pass_index'],'blocks',len(p['blocks']),'checks',len(p.get('checks',[])))
        for c in p.get('checks',[]):
            if c['kind']==13 or not c['ok']:print(json.dumps(c))
    if r['mismatches'] or r['operand_mismatches']:raise SystemExit('per-block/operand model mismatch')
if __name__=='__main__':main()
