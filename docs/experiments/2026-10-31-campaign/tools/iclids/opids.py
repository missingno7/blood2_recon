"""OURS diagnostic model (lane opus-iclids): predict ICL 3.0 (mcpcom P98309, -O2 -Qip) final operation ids of a CSE
region (normally the entry region that holds the hoisted array/aggregate address constants) from the id free list.

Mechanism (compiler VAs; see REPORT.txt): ids are slots of the operation vector 0x7f7b00 with a LIFO free list
(alloc 0x40c1d0 pops [vec+0x14], free 0x40c2a0 pushes). CSE_Eliminate_Common_Subexpressions (pass descriptor 0x787018)
runs twice back to back; per region it first frees every statement in block order, then re-emits the region's DAG,
each new operation popping the free list. Two reversals give:  final op k (k-th emitted by CSE#2) = L[m - n1 + k],
L = region statement ids just before CSE#1 (length m), n1 = number of ops CSE#1 emitted for the region (the ids are
matched from the END of the region). Packets are then allocated in ascending lowest-surviving-op-id order (ICL-LOC-04).

python opids.py TAG [--routine N] [--want A<B,...]   (TAG = trace.py output; routine index in compile order)
Prints L, the CSE#1/CSE#2 emissions, the prediction check, and for each alignment shift the packet order."""
import sys, re, argparse
from pathlib import Path
LANE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(LANE / 'tools'))
import evsum


def graph_ops(out_text, routine_index, phase):
    """{id: (opname, line, text)} of the routine's pre-phase2/pre-phase3 graph (routine_index-th dump of that phase)"""
    parts = re.split(r'\nFlow graph \((pre-phase[23])\):\s*\n', out_text)
    k = -1
    for i in range(1, len(parts), 2):
        if parts[i] != phase:
            continue
        k += 1
        if k != routine_index:
            continue
        body = parts[i + 1]
        cut = body.find('IL0 PRINT')
        if cut >= 0:
            body = body[:cut]
        ops = {}
        order = []
        blk = None
        for l in body.splitlines():
            bm = re.match(r'BBLOCK (\d+)', l)
            if bm:
                blk = int(bm.group(1))
            m = re.match(r'\s+(\d+) (\S+) (\d+) (.*)', l)
            if m:
                oid = int(m.group(1))
                ops[oid] = (m.group(2).split('.')[0], int(m.group(3)), m.group(4), blk)
                order.append(oid)
        return ops, order
    return {}, []


def cse_regions(ev, s, e):
    """CSE passes of a routine: list of [(frees, allocs), ...] per pass, regions split at a free after an alloc."""
    passes = []
    cur = None
    for x in ev[s:e]:
        if x[1] == 'P':
            cur = None
            if x[2] == 'CSE_Eliminate_Common_Subexpressions':
                cur = []
                passes.append(cur)
        elif cur is not None and x[1] in 'AF':
            i = int(x[2])
            if x[1] == 'F':
                if not cur or cur[-1][1]:
                    cur.append(([], []))
                cur[-1][0].append(i)
            else:
                if not cur:
                    cur.append(([], []))
                cur[-1][1].append(i)
    return passes


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('tag')
    ap.add_argument('--routine', type=int, default=0)
    ap.add_argument('--region', type=int, default=0)
    ap.add_argument('--shifts', type=int, default=4)
    a = ap.parse_args()
    ev = evsum.load(a.tag)
    rs = evsum.routines(ev)
    s, m, e = rs[a.routine]
    out = (LANE / 'trace' / (a.tag + '.out')).read_text(errors='replace')
    pre2, _ = graph_ops(out, a.routine, 'pre-phase2')
    pre3, order3 = graph_ops(out, a.routine, 'pre-phase3')
    passes = cse_regions(ev, m, e)
    if len(passes) < 2:
        raise SystemExit('need two CSE passes, found %d' % len(passes))
    L, A1 = passes[0][a.region]
    F2, A2 = passes[1][a.region]
    mlen, n1, n2 = len(L), len(A1), len(A2)
    c = mlen - n1
    print('routine %d region %d: pre-CSE#1 list m=%d, CSE#1 emits n1=%d, CSE#2 frees %d emits n2=%d, c=m-n1=%d'
          % (a.routine, a.region, mlen, n1, len(F2), n2, c))

    def label(i):
        if i in pre2:
            op, line, text, blk = pre2[i]
            sym = re.findall(r'(\w+?)_\d+_V\w+\.[\d.]+', text)
            return '%s:%d%s' % (op, line, ('(' + sym[0] + ')') if sym else '')
        return 'new'
    print('L (pre-CSE#1 region order, position:id op:line):')
    print('  ' + '  '.join('%d:%d' % (p + 1, i) for p, i in enumerate(L)))
    desc = [p + 1 for p in range(len(L) - 1) if L[p] > L[p + 1]]
    print('  descents after positions', desc)
    pred = [L[c + k] if 0 <= c + k < mlen else None for k in range(n2)]
    ok = sum(1 for x, y in zip(pred, A2) if x == y)
    print('CSE#2 emission ids (actual):  ', ' '.join(map(str, A2)))
    print('model L[m-n1+k] (predicted):  ', ' '.join(map(str, pred)))
    print('prediction matches %d/%d ops' % (ok, n2))
    # packets referenced by the region's final ops: address constants in the pre-phase3 entry block
    pk = []
    for k, i in enumerate(A2):
        if i in pre3:
            op, line, text, blk = pre3[i]
            for sym in re.findall(r'offset\((\w+?)_\d+_V\w+\.[\d.]+\)', text):
                pk.append((k, sym, i))
    print('address constants in the emission (k, packet, final id):', pk)
    if pk:
        print('alignment shifts (c+d): predicted ids and packet order')
        for d in range(-a.shifts, a.shifts + 1):
            ids = [(sym, L[c + d + k] if 0 <= c + d + k < mlen else None) for k, sym, _ in pk]
            if any(v is None for _, v in ids):
                continue
            order = [sym for sym, v in sorted(ids, key=lambda t: t[1])]
            print('  d=%+d  %s  -> %s' % (d, ' '.join('%s=%d' % t for t in ids), ' < '.join(order)))


if __name__ == '__main__':
    main()
