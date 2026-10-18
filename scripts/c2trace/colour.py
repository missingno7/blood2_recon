"""OURS: VC5 SP3 graph-colour / address-formation diagnostics.

Names and structure field names here are reconstructed, not Microsoft symbols.
Only process-memory breakpoints are installed. This module does not perturb IL.
"""
import hashlib
from pathlib import Path
import c2dbg

COLOUR_ENTRY = 0x41B785
COLOUR_SCAN = 0x41B894
COLOUR_STORE = 0x41B90E
FORM_ENTRY = 0x410F45
ADDRESS_CTOR = 0x40DC53
SIB_STORE = 0x42CE71
CURRENT_FUNCTION = 0x48FB48
SCORE = 0x4931D8
REG_ORDER = 0x4931D0
LIST_INSERT = 0x41B6FA
LIST_HEAD = 0x4171FA
EXPR_COMPARE = 0x408D58
EXPECTED_SHA256 = 'e75aecaf4073b0817ffb638cae5fff636b2e2d1a090daabf8f68dbc954515fae'


def dwords(p, a, n):
    return [p.u32(a + i * 4) for i in range(n)]


def signed(v):
    return v if v < 0x80000000 else v - 0x100000000


def bitset(p, a):
    out = []
    if not a:
        return out
    node = p.u32(a)
    seen = set()
    while node:
        if node in seen or len(seen) > 10000:
            raise ValueError('invalid c2 bitset chain')
        seen.add(node)
        start, node, mask = dwords(p, node, 3)
        out.extend(start + i for i in range(32) if mask & (1 << i))
    return out


def zlist(p, a):
    out = []
    for i in range(256):
        v = p.u32(a + i * 4)
        if not v:
            return out
        out.append(v)
    raise ValueError('unterminated c2 register order')


def symbol(p, a):
    if not a:
        return None
    d = dwords(p, a, 17)
    result={'ptr': a, 'kind': d[1] & 255, 'id_1c': d[7], 'flags': d[1],
            'type': d[4], 'definition': d[5], 'field_40': d[16]}
    if result['kind'] in (4,5,6) and d[2]:
        front=p.u32(d[2])
        if front:
            result['frontend_id_28']=p.u32(front+40)
            name=p.u32(front+24)
            raw=bytearray()
            if name:
                for i in range(1024):
                    b=p.rd(name+i,1)
                    if b==b'\0':
                        result['frontend_name']=raw.decode('ascii',errors='replace')
                        break
                    raw.extend(b)
    return result


def operand(p, a, depth=0):
    if not a:
        return None
    d = dwords(p, a, 11)
    kind = d[2] & 255
    out = {'ptr': a, 'op': d[1], 'kind': kind, 'flags': d[4], 'sort_key':d[3]}
    if kind in (1, 2):
        out['symbol'] = symbol(p, d[5])
        out['range'] = symbol(p, d[6])
    elif kind == 7:
        out['immediate'] = signed(d[6])
    elif kind in (5, 6):
        out.update(displacement=signed(d[8]), scale_log2=d[4] & 15)
        if depth < 2:
            out.update(base=operand(p, d[9], depth+1), index=operand(p, d[10], depth+1))
    return out


def choose(order, available, scores):
    """First minimum signed score among allowed entries (strict <, stable ties)."""
    allowed = set(available)
    candidates = [r for r in order if r in allowed]
    return min(candidates, key=lambda r: signed(scores[r])) if candidates else 0


def copy_edges(p, a):
    edges=[]
    seen=set()
    while a:
        if a in seen or len(seen)>10000:
            raise ValueError('invalid c2 copy-affinity chain')
        seen.add(a)
        a,other,weight=dwords(p,a,3)
        edges.append({'other_id':p.u32(other+28),'weight':signed(weight)})
    return edges


def graph_node(p, a):
    return {'lr':p.u32(a+28),'priority':signed(p.u32(a+12)),
            'benefit':signed(p.u32(a+60)), 'tie_40':p.u32(a+64),
            'available':bitset(p,p.u32(a+32)), 'copies':copy_edges(p,p.u32(a+52))}


def lookup_graph(p, ident):
    a=p.u32(0x493238+(ident&1023)*4)
    seen=set()
    while a and a not in seen:
        seen.add(a)
        if p.u32(a+28)==ident:
            return a
        a=p.u32(a+44)
    raise ValueError('graph live range not found: %d'%ident)


def predict_scores(node, neighbours):
    scores=[0]*9
    for n in neighbours:
        if n['benefit']>0:
            for e in n['copies']:
                r=e['other_id']
                if r in n['available']:
                    scores[r]+=e['weight']
            if len(n['available'])==1:
                scores[n['available'][0]]+=n['benefit']*100
    for e in node['copies']:
        scores[e['other_id']]-=e['weight']
    return [s&0xffffffff for s in scores]


def priority_key(node):
    return (node['priority'],node['tie_40'])


def insert_priority(node, queue):
    """Descending priority, then descending reverse-tuple ordinal; new first on tie."""
    i=0
    while i<len(queue) and priority_key(queue[i])>priority_key(node):
        i+=1
    return queue[:i]+[node]+queue[i:]


def queue_nodes(p,a):
    rows=[];seen=set()
    while a:
        if a in seen or len(seen)>10000:
            raise ValueError('invalid c2 colour queue')
        seen.add(a)
        rows.append({'lr':p.u32(a+28),'priority':signed(p.u32(a+12)),'tie_40':p.u32(a+64)})
        a=p.u32(a+20)
    return rows


def predict_sib(base_encoding, index_encoding, scale_log2):
    return ((scale_log2 & 3) << 6) | ((index_encoding & 7) << 3) | (base_encoding & 7)


def check_compiler():
    digest=hashlib.sha256(c2dbg.C2.read_bytes()).hexdigest()
    if digest!=EXPECTED_SHA256:
        raise ValueError('colour probes require the pinned VC5 SP3 c2.exe SHA-256')
    return digest


def trace(capdir, function_index, target_name=None):
    digest=check_compiler()
    owners, rows, active = [], [], None
    last_form = {}
    pending={}
    owner_names={}
    persistent={c2dbg.FUNC_MARK,COLOUR_ENTRY,COLOUR_SCAN,COLOUR_STORE,
                FORM_ENTRY,ADDRESS_CTOR,SIB_STORE,LIST_INSERT,LIST_HEAD,EXPR_COMPARE}

    def hit(p, c, a):
        nonlocal active
        owner = p.u32(CURRENT_FUNCTION)
        if a in pending:
            e=pending[a].pop()
            e['observed']=c.Eax if e['kind']=='expression_compare' else queue_nodes(p,c.Eax)
            rows.append(e)
            if not pending[a]:
                del pending[a]
                if a not in persistent:
                    p.oneshot.add(a)
        if a==EXPR_COMPARE:
            if not owner:
                return
            if target_name:
                if owner not in owner_names:
                    sp=p.u32(p.u32(owner)+24)
                    raw=bytearray()
                    while p.rd(sp+len(raw),1)!=b'\0':
                        raw.extend(p.rd(sp+len(raw),1))
                    owner_names[owner]=raw.decode('ascii')
                if owner_names[owner]!=target_name:
                    return
            x,y=operand(p,c.Ecx),operand(p,c.Edx)
            xkey,ykey=x['sort_key'],y['sort_key']
            e={'owner':owner,'kind':'expression_compare','at':a,'left':x,'right':y,
               'predicted':(1 if xkey<ykey else -1 if xkey>ykey else 0)&0xffffffff}
            ret=p.u32(c.Esp)
            pending.setdefault(ret,[]).append(e)
            if not p.arm(ret,oneshot=ret not in persistent):
                p.oneshot.discard(ret)
        if a==LIST_INSERT:
            n={'lr':p.u32(c.Ecx+28),'priority':signed(p.u32(c.Ecx+12)),'tie_40':p.u32(c.Ecx+64)}
            q=queue_nodes(p,c.Edx)
            e={'owner':owner,'kind':'queue_insert','node':n,'before':q,'predicted':insert_priority(n,q)}
            ret=p.u32(c.Esp)
            pending.setdefault(ret,[]).append(e)
            if not p.arm(ret,oneshot=ret not in persistent):
                p.oneshot.discard(ret)
        elif a==LIST_HEAD:
            rows.append({'owner':owner,'kind':'queue_head','queue':queue_nodes(p,c.Ecx)})
        if a == c2dbg.FUNC_MARK:
            owners.append(owner)
            return
        if a == COLOUR_ENTRY:
            lr = c.Ecx
            neighbour_ids=bitset(p,p.u32(c.Esp+4))
            node=graph_node(p,lr)
            neighbours=[graph_node(p,lookup_graph(p,n)) for n in neighbour_ids]
            active = {'owner': owner, 'kind': 'colour', 'at': a,
                      'range_ptr': lr, 'lr': p.u32(lr + 28),
                      'source_symbol': symbol(p, p.u32(lr)),
                      'priority_0c': signed(p.u32(lr+12)), 'tie_40': p.u32(lr+64),
                      'class': c.Edx, 'neighbours':neighbour_ids,'node':node,
                      'neighbour_inputs':neighbours,'predicted_scores':predict_scores(node,neighbours)}
        elif a == COLOUR_SCAN:
            lr = c.Esi
            if active is None or active['range_ptr'] != lr:
                raise ValueError('colour entry/scan mismatch')
            active.update(available=bitset(p,p.u32(lr+32)),
                          order=zlist(p,p.u32(REG_ORDER+c.Ebx*4)), scores=dwords(p,SCORE,9))
        elif a == COLOUR_STORE:
            active.update(chosen=c.Edi, predicted=choose(active['order'],active['available'],active['predicted_scores']))
            rows.append(active)
            active = None
        elif a == FORM_ENTRY:
            # Snapshot root and the linked input operands before address formation.
            walk = c.Edx
            ops = []
            if walk:
                cur = p.u32(walk+24)
                seen = set()
                while cur and len(ops)<32 and cur not in seen:
                    seen.add(cur)
                    ops.append(operand(p,cur))
                    cur=p.u32(cur)
            last_form[owner] = {'at': a, 'tuple_ptr':walk, 'tuple_op':p.u32(walk+4) if walk else None,
                                'inputs':ops,'original_address':operand(p,p.u32(c.Esp+4))}
        elif a == ADDRESS_CTOR and p.u32(c.Esp)==0x41135E:
            rows.append({'owner':owner,'kind':'formation','at':a,'caller':0x41135E,
                         'base':operand(p,p.u32(c.Esp+12)),
                         'index':operand(p,p.u32(c.Esp+16)), 'input':last_form.get(owner)})
        elif a == SIB_STORE:
            addr = operand(p,c.Esi)
            b,ix = addr['base'],addr['index']
            breg = p.u32(p.u32(b['ptr']+24)+40)
            ireg = p.u32(p.u32(ix['ptr']+24)+40)
            rows.append({'owner':owner,'kind':'sib','at':a,'address':addr,
                         'base_encoding':breg,'index_encoding':ireg,
                         'predicted':predict_sib(breg,ireg,addr['scale_log2']), 'observed':c.Edx&255,
                         'output_ptr':c.Eax})

    obj=c2dbg.run(Path(capdir),sorted(persistent),hit)
    if not 0 <= function_index < len(owners):
        raise ValueError('function index outside trace')
    rows=[r for r in rows if r['owner']==owners[function_index]]
    return {'compiler_sha256':digest,
            'function_index':function_index,'events':rows},obj
