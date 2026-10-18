"""OURS: measured VC5 x87 lowering diagnostics, not matching proof.

Addresses and field names are reconstructed for the SHA-256 pinned compiler.
The executable on disk is read only. No diagnostic object is a source winner.
"""
import json
import struct
from pathlib import Path

import c2dbg
import colour
import counter

LOWER_BINARY = 0x462BA7
REVERSE = 0x45F3DF
LOAD = 0x45F434
SWAP = 0x454FCE
SPILL = 0x47DE81
SPILL_PLAN = 0x47DE15
STACK = 0x496800
TOP = 0x496900


def predict_opcode(op, reverse, pop):
    """The machine opcode switch at 0x45f3df (OURS names)."""
    if op not in (0x45,0x46,0x47,0x49):
        raise ValueError('unsupported x87 arithmetic opcode %#x' % op)
    if pop:
        return {0x45:0x4B,0x46:0x4C,0x47:0x4E-int(bool(reverse)),
                0x49:0x50-int(bool(reverse))}[op]
    if reverse:
        return {0x45:0x45,0x46:0x46,0x47:0x48,0x49:0x4A}[op]
    return op


def overlaps(a,b):
    return (a['lr_address']==b['lr_address'] or
            (a['alias']==b['alias'] and a['offset']<b['offset']+b['size'] and
             b['offset']<a['offset']+a['size']))


def predict_spill_plan(row):
    top=row['stack']['top']
    if (row['op']==0x60 and row['next_machine'] and top>=0 and
        any(overlaps(o,row['top_record']) for o in row['next_inputs'] if o['kind'] in (1,2))):
        return [top-1]
    return list(range(top-row['skip'],max(-1,top-row['skip']-row['count']),-1))


def predict_binary(left, right, stack):
    """Predict lowering calls from operand residence and alias inputs."""
    l, r = left['resident'], right['resident']
    if l and r:
        if stack['top_alias'] == right['alias']:
            return [('reverse', 1, 1)]
        return [('reverse', 0, 1), ('swap',)]
    if r:
        return [('reverse', 1, 0), ('swap',)]
    if not l:
        return [('load',)]
    return []


def _operand(proc, ptr):
    if not ptr:
        return None
    kind = proc.rd(ptr+8, 1)[0]
    result = dict(address=ptr, kind=kind, op=proc.u32(ptr+4),
                  type=int.from_bytes(proc.rd(ptr+10,2),'little'),
                  key=proc.u32(ptr+12), descriptor=proc.u32(ptr+24), resident=False)
    if kind in (1,2,3):
        lr=proc.u32(ptr+20)
        result.update(lr_address=lr,lr=proc.u32(lr+28), lr_kind=proc.rd(lr+4,1)[0],
                      definition=proc.u32(lr+20), alias=proc.u32(lr+8),
                      size=proc.u32(lr+32),offset=colour.signed(proc.u32(lr+36)))
        result['source']=colour.symbol(proc,lr)
        result['resident']=(kind==1 and result['lr_kind']==3 and result['definition']!=0)
    return result


def _tuple(proc, ptr):
    head=proc.u32(ptr+24)
    return dict(address=ptr,op=proc.u32(ptr+4),
                left=_operand(proc,head), right=_operand(proc,proc.u32(head)) if head else None)


def _stack(proc):
    top=proc.u32(TOP)
    if top & 0x80000000:
        top-=0x100000000
    slots=list(struct.unpack('<8I',proc.rd(STACK,32)))
    return dict(top=top, slots=slots,
                top_alias=proc.u32(slots[top]+8) if 0<=top<8 and slots[top] else None)


def trace(cap, function):
    """Observe arithmetic lowering, reverse selection and stack spills."""
    colour.check_compiler()
    cap=Path(cap).resolve(); seed=counter._header_seed(cap)
    state=dict(function='', pending={}, active=[],spill_pending={},spill_active=[])
    events=[]

    def hit(proc,ctx,address):
        if address==counter.FUNCTION:
            symbol=counter._symbol(proc,ctx.Ecx,seed)
            state['function']=symbol.get('strings',{}).get('0x18','')
            return
        spill_pending=state['spill_pending'].get(address,[])
        if spill_pending:
            row=spill_pending.pop();row['predicted']=predict_spill_plan(row)
            row['passed']=row['predicted']==row['observed']
            row['stack_after']=_stack(proc);state['spill_active'].remove(row)
            return
        pending=state['pending'].get(address,[])
        if pending:
            row=pending.pop()
            row['after']=_tuple(proc,row['before']['address'])
            row['stack_after']=_stack(proc)
            row['observed_calls']=[list(v) for v in row['calls']]
            row['predicted_calls']=[list(v) for v in predict_binary(row['before']['left'],row['before']['right'],row['stack_before'])]
            op=row['before']['op']
            for call in row['predicted_calls']:
                if call[0]=='reverse': op=predict_opcode(op,*call[1:])
            row['predicted_opcode']=op
            row['passed']=(row['observed_calls']==row['predicted_calls'] and row['after']['op']==op)
            state['active'].remove(row)
            return
        owner=proc.u32(colour.CURRENT_FUNCTION)
        if owner:
            symbol=proc.u32(owner)
            name_ptr=proc.u32(symbol+24)
            raw=bytearray()
            if name_ptr:
                while len(raw)<2048:
                    b=proc.rd(name_ptr+len(raw),1)
                    if b==b'\0': break
                    raw.extend(b)
                state['function']=raw.decode('ascii',errors='replace')
        if function not in state['function']:
            return
        if address==LOWER_BINARY:
            before=_tuple(proc,ctx.Ecx)
            row=dict(kind='binary',function=state['function'],before=before,
                     stack_before=_stack(proc),calls=[])
            events.append(row);state['active'].append(row)
            ret=proc.u32(ctx.Esp);state['pending'].setdefault(ret,[]).append(row)
            proc.arm(ret)
        elif address in (REVERSE,SWAP,LOAD):
            call={REVERSE:('reverse',ctx.Edx,proc.u32(ctx.Esp+4)),
                  SWAP:('swap',),LOAD:('load',)}[address]
            if state['active'] and ctx.Ecx==state['active'][-1]['before']['address']:
                state['active'][-1]['calls'].append(call)
            events.append(dict(kind=call[0],function=state['function'],args=list(call[1:]),
                               tuple=_tuple(proc,ctx.Ecx),stack=_stack(proc)))
        elif address==SPILL:
            events.append(dict(kind='spill',function=state['function'],slot=ctx.Edx,
                               tuple=_tuple(proc,ctx.Ecx),stack=_stack(proc)))
            if state['spill_active']:state['spill_active'][-1]['observed'].append(ctx.Edx)
        elif address==SPILL_PLAN:
            s=_stack(proc);nxt=proc.u32(ctx.Ecx)
            lr=s['slots'][s['top']] if s['top']>=0 else 0
            top_record=dict(lr_address=lr,alias=proc.u32(lr+8),size=proc.u32(lr+32),
                            offset=colour.signed(proc.u32(lr+36))) if lr else None
            next_inputs=[];head=proc.u32(nxt+24) if nxt else 0
            while head:
                next_inputs.append(_operand(proc,head));head=proc.u32(head)
            row=dict(kind='spill_plan',function=state['function'],op=proc.u32(ctx.Ecx+4),
                     count=ctx.Edx,skip=proc.u32(ctx.Esp+4),stack=s,
                     next_machine=bool(nxt and proc.rd(nxt+9,1)[0]&1),next_inputs=next_inputs,
                     top_record=top_record,observed=[])
            row['prediction_at_entry']=predict_spill_plan(row)
            events.append(row);state['spill_active'].append(row)
            ret=proc.u32(ctx.Esp);state['spill_pending'].setdefault(ret,[]).append(row);proc.arm(ret)

    obj=c2dbg.run(cap,[counter.FUNCTION,LOWER_BINARY,REVERSE,SWAP,LOAD,SPILL,SPILL_PLAN],hit)
    import c2trace
    meta=json.loads((cap/'capture.json').read_text())
    stem=Path(meta.get('tu',meta.get('source_path','micro.cpp'))).stem
    original=Path(meta.get('object') or cap/(stem+'.obj'))
    if not original.exists(): original=cap/(stem+'.obj')
    equal=counter._object_functions(original)==counter._object_functions(obj)
    if not equal: raise ValueError('unperturbed trace changed captured function bytes')
    binary=[e for e in events if e['kind']=='binary']
    plans=[e for e in events if e['kind']=='spill_plan']
    if not binary: raise ValueError('no x87 binary lowering events for '+function)
    if any('passed' not in e for e in binary): raise ValueError('missing lowering return')
    result=dict(function=function,events=events,unperturbed_functions_equal=equal,
                binary_checks=len(binary),spill_plan_checks=len(plans),
                mismatches=sum(not e.get('passed',False) for e in binary+plans),
                scope='lowering residence/reversal model; frame-slot allocation and final fxch placement not modelled')
    (cap/'x87-last-trace.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf8')
    return result


def native_profile(cap, function, maximum, domain, overhead):
    """Recognize only the three independently isolated x87 choice shapes."""
    cap=Path(cap).resolve()
    meta=json.loads((cap/'capture.json').read_text())
    events=counter.keys(cap);seed=counter._header_seed(cap)
    candidates=[];label=None
    for index,event in enumerate(events):
        if event.get('event')!='compare' or event.get('caller')!=0x409324: continue
        name=(event.get('function') or {}).get('strings',{}).get('0x18','')
        if function not in name: continue
        a,b=event['a'],event['b']
        try: ra,rb=counter.recipe(a,seed),counter.recipe(b,seed)
        except ValueError: continue
        na={t['name'] for t in ra['terms']};nb={t['name'] for t in rb['terms']}
        if 'ic_UncompressSuperRotation@@' in name and meta['module']=='Server.dll':
            if (a.get('kind')==b.get('kind')==6 and a.get('value')==b.get('value')==0 and
                na=={'_forward'} and nb=={'_up'} and
                ra['constant']==rb['constant']==0x122 and ra['high']==rb['high']==0x10000):
                candidates.append((index,ra,rb));label='Server +0x7b: fld [ecx]; fmul [eax]; 2 of the 4 differing bytes'
        elif 'MoveAttachments@SMoveAbstract@@' in name and meta['module']=='Client.exe':
            if (a.get('kind')==2 and b.get('kind')==6 and b.get('value')==0 and
                ra['high']==rb['high']==0x10000 and ra['constant']==0 and rb['constant']==0x122 and
                len(ra['terms'])==len(rb['terms'])==1 and
                all(t['domain']=='back_end' for t in ra['terms']+rb['terms'])):
                candidates.append((index,ra,rb));label='Client x-add native order; isolated comparator reversal removes all 23 bytes'
        elif 'ic_EncodeCompressRotation@@' in name and meta['module']=='Client.exe':
            if (na=={'_zs','_pRot'} and nb=={'_ys'} and
                ra['high']==rb['high']==0x01020000 and
                a.get('definition',{}).get('op')==b.get('definition',{}).get('op')==0x138):
                candidates.append((index,ra,rb));label='Client xz+wy ordering; isolated comparator reversal removes all 19 bytes including slot differences'
    if not candidates: raise ValueError('no verified x87 native profile for this image/input shape')
    signatures={json.dumps([a,b],sort_keys=True) for _,a,b in candidates}
    if len(signatures)!=1: raise ValueError('ambiguous x87 input profile; use --choice with measured native evidence')
    index,_,_=candidates[-1]
    result=counter.inspect(cap,function,maximum,domain,index,'b-first',overhead)
    result.update(native_choice=label,scope='Causal choice under the recognized input shape, not a full allocator or peer-safety proof',
                  source_property='Genuine declaration/inline-clone history changes FE/BE IDs; pointer CSE, local lifetime and helper boundaries can also change internal LR keys. Source operand permutations preserve this recipe.')
    return result
