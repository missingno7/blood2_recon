"""OURS: VC5 physical x87 stack permutation model, traced in child memory."""
import json
import struct
from pathlib import Path
import c2dbg, colour, counter, x87

BEGIN=0x4636FA
END=0x4636B8
FXCH=0x46397B
STACK=0x499FA0
FLOOR=0x49A000
BASE=0x495108

POP1={0x4b,0x4c,0x4d,0x4e,0x4f,0x50,0x53,0x5b,0x5d,0x63,0x69,0x86,0x91,0x92,0xd2}
PUSH1={0x56,0x60,0x64,0x7f,0x80,0x81,0x82,0x83,0x84,0x88,0x90,0x94}
GENERAL_IF_ZERO={0x47,0x49,0x4a,0x4d,0x4f,0x50,0x5c,0x5d,0x5e,0xd1,0xd2,0xd3}
GENERAL_ALWAYS={0x86,0x87,0x8a,0x91,0x92,0xd4}


def stack(p):
    return dict(floor=int.from_bytes(p.rd(FLOOR,2),'little',signed=True),
                slots=list(struct.unpack('<8I',p.rd(STACK,32))))


def operands(p,head):
    rows=[];seen=set()
    while head:
        if head in seen or len(rows)>32: raise ValueError('invalid operand chain')
        seen.add(head)
        row=x87._operand(p,head)
        row['desired']=row['key']
        if row.get('definition'):
            row['definition_op']=p.u32(row['definition']+4)
        rows.append(row);head=p.u32(head)
    return rows


def snapshot(p,ptr):
    return dict(address=ptr,op=p.u32(ptr+4),kind=p.rd(ptr+8,1)[0],
                type=int.from_bytes(p.rd(ptr+10,2),'little'),
                inputs=operands(p,p.u32(ptr+24)),outputs=operands(p,p.u32(ptr+28)),
                stack=stack(p))


def model(row):
    """Replay 0x46333c from ordered aliases, required slots, types and opcode."""
    state=dict(floor=row['stack']['floor'],slots=list(row['stack']['slots']))
    ins=row['inputs'];outs=row['outputs'];op=row['op']
    descriptors={};exchanges=[]
    def floating(o):return o['type']&0xf000==0x4000
    def resident(o):return o['resident'] and floating(o)
    def pos(alias):
        for i in range(state['floor'],8):
            if state['slots'][i]==alias:return i-state['floor']
        raise ValueError('alias not on physical x87 stack')
    def exchange(i):
        if not 0<=i<8-state['floor']: raise ValueError('invalid physical stack exchange')
        if i:
            a=state['floor'];b=a+i
            state['slots'][a],state['slots'][b]=state['slots'][b],state['slots'][a]
            exchanges.append(i)
    def pair(a,b):
        if a!=b:exchange(a);exchange(b)
    def assign(o,slot):descriptors[o['address']]=BASE+80*slot

    delta=-1 if op in POP1 else 1 if op in PUSH1 else -2 if op in (0x5e,0xd3) else 0
    general=(row['kind']==13 or op in GENERAL_ALWAYS or
             (op in GENERAL_IF_ZERO and ins and ins[0]['desired']==0) or
             len(ins)<2 or not resident(ins[0]) or not resident(ins[1]))
    if op==0x138:
        i=pos(ins[0]['alias']);assign(ins[0],i);assign(outs[0],i)
        state['slots'][state['floor']+i]=outs[0]['alias']
    elif general:
        consumed=0;pending=None
        for operand in ins:
            if not resident(operand):continue
            if operand.get('definition_op')==0x16c:
                assign(operand,operand['desired'])
            else:
                consumed+=1
                if operand['desired']:
                    pair(pos(operand['alias']),operand['desired'])
                    assign(operand,operand['desired'])
                else:pending=operand
        if pending is not None:
            pair(pos(pending['alias']),0);assign(pending,0)
        floor=state['floor']+consumed;count=0;selected=[]
        for operand in outs:
            if operand['kind']==1 and (resident(operand) or op==0x60):
                count+=1;selected.append(operand)
                if op!=0x16c:
                    floor-=1;state['slots'][floor]=operand['alias']
                assign(operand,operand['desired'])
        state['floor']=floor
        if count>1:
            assign(selected[0],1);state['slots'][floor+1]=selected[0]['alias']
            assign(selected[1],0);state['slots'][floor]=selected[1]['alias']
    else:
        left,right=ins[:2];out=outs[0]
        i=pos(left['alias'])
        if i==0 and delta<0 and floating(out):
            pair(0,1);i=1
        assign(left,i)
        if floating(out):
            assign(out,i)
            state['slots'][state['floor']+pos(left['alias'])]=out['alias']
        if i==0:
            assign(right,pos(right['alias']))
        else:
            exchange(pos(right['alias']));assign(right,0)
        state['floor']-=delta
    return dict(stack=state,descriptors=descriptors,fxch=exchanges)


def trace(cap,function):
    colour.check_compiler();cap=Path(cap).resolve()
    rows=[];active=None;names={};pending_fxch={}
    def hit(p,c,a):
        nonlocal active
        pending=pending_fxch.get(a,[])
        if pending:
            event=pending.pop();anchor=event['anchor'];node=p.u32(anchor)
            regs=[]
            for head in (p.u32(node+24),p.u32(node+28)):
                while head:
                    if p.rd(head+8,1)[0] in (1,2):regs.append(p.u32(p.u32(head+20)+28))
                    head=p.u32(head)
            event.update(inserted=node,opcode=p.u32(node+4),registers=regs,
                         actual_previous=p.u32(node+12),actual_next=p.u32(node))
            event['passed']=(event['opcode']==0x5f and set(regs)=={31,31+event['index']} and
                             event['actual_previous']==anchor and event['actual_next']==event['old_next'])
            return
        if a==END:
            if active is not None:
                active['after_stack']=stack(p)
                active['after_descriptors']={o['address']:p.u32(o['address']+24)
                    for o in active['before']['inputs']+active['before']['outputs']
                    if o['address'] in active['prediction']['descriptors']}
                predicted=active['prediction']
                active['passed']=(active['after_stack']==predicted['stack'] and
                                  active['after_descriptors']==predicted['descriptors'] and
                                  active['observed_fxch']==predicted['fxch'])
                active=None
            return
        if a==FXCH:
            if active is not None and c.Edx:
                active['observed_fxch'].append(c.Edx)
                prev=p.u32(c.Ecx+12)
                chain=[]
                while prev:
                    node=dict(address=prev,type=int.from_bytes(p.rd(prev+10,2),'little'),kind=p.rd(prev+8,1)[0],op=p.u32(prev+4))
                    chain.append(node)
                    if (node['type']&0xf000==0x4000 or node['kind']==13) and node['op']!=0x138:break
                    prev=p.u32(prev+12)
                event=dict(index=c.Edx,consumer=c.Ecx,anchor=prev,previous_chain=chain,old_next=p.u32(prev))
                active['placements'].append(event)
                ret=p.u32(c.Esp);pending_fxch.setdefault(ret,[]).append(event);p.arm(ret)
            return
        if a!=BEGIN:return
        owner=p.u32(colour.CURRENT_FUNCTION)
        if not owner:return
        symbol=p.u32(owner);key=(owner,symbol)
        if key not in names:
            ptr=p.u32(symbol+24);raw=bytearray()
            while ptr and p.rd(ptr+len(raw),1)!=b'\0':raw.extend(p.rd(ptr+len(raw),1))
            names[key]=raw.decode('ascii',errors='replace')
        if function not in names[key]:return
        before=snapshot(p,c.Ebp)
        try:prediction=model(before)
        except (ValueError,IndexError,KeyError):
            (cap/'physical-failure-input.json').write_text(json.dumps(before,indent=2)+'\n')
            raise
        active=dict(before=before,prediction=prediction,observed_fxch=[],placements=[],function=names[key])
        rows.append(active)
    obj=c2dbg.run(cap,[BEGIN,END,FXCH],hit)
    meta=json.loads((cap/'capture.json').read_text())
    stem=Path(meta.get('tu',meta.get('source_path','micro.cpp'))).stem
    original=Path(meta.get('object') or cap/(stem+'.obj'))
    if not original.exists():original=cap/(stem+'.obj')
    equal=counter._object_functions(original)==counter._object_functions(obj)
    if not equal:raise ValueError('physical-stack trace changed unperturbed function bytes')
    result=dict(function=function,events=rows,physical_checks=len(rows),
                pass_invoked=bool(rows),
                fxch_placement_checks=sum(len(r['placements']) for r in rows),
                mismatches=sum(not r.get('passed',False) or any(not e.get('passed',False) for e in r['placements']) for r in rows),
                unperturbed_functions_equal=equal)
    (cap/'physical-last-trace.json').write_text(json.dumps(result,indent=2)+'\n')
    return result
