"""OURS diagnostic (lane opus-iclids, round 2): read a trace2.py log and print each CSE region emission:
the initial worklist (pushes before the first pop), then every pop (stack, node, old op id/opcode, new id) and the
users it readied. Old ids come from the frees of the same pass (inst pointer -> id); new ids are named with the final
pre-phase3 op where the id survives.
python emit.py TAG [--routine N] [--pass K] [--region R] [--ids a,b] (pass: 0/1 = first/second CSE of the routine)"""
import sys, re, argparse
from pathlib import Path
LANE = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(LANE / 'tools'))
import opids


def load(tag):
    return [l.rstrip('\n').split('\t') for l in open(LANE / 'trace' / (tag + '.e2'), encoding='latin-1')]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('tag')
    ap.add_argument('--routine', type=int, default=0)
    ap.add_argument('--pass', dest='cse', type=int, default=1)
    ap.add_argument('--region', type=int, default=None)
    ap.add_argument('--contains', type=int, default=None, help='pick the region whose new ids contain this id')
    a = ap.parse_args()
    ev = load(a.tag)
    out = (LANE / 'trace' / (a.tag + '.out')).read_text(errors='replace')
    pre3, _ = opids.graph_ops(out, a.routine, 'pre-phase3')
    pre2, _ = opids.graph_ops(out, a.routine, 'pre-phase2')
    # routine boundaries by PRE2/PRE3 marks
    marks = [i for i, e in enumerate(ev) if e[1] == 'M']
    pre2i = [i for i in marks if ev[i][2] == 'PRE2']
    pre3i = [i for i in marks if ev[i][2] == 'PRE3']
    s, e = pre2i[a.routine], pre3i[a.routine]
    # CSE passes
    cses = [i for i in range(s, e) if ev[i][1] == 'P' and ev[i][2] == 'CSE_Eliminate_Common_Subexpressions']
    k = cses[a.cse]
    kend = next((i for i in range(k + 1, e) if ev[i][1] == 'P'), e)
    inst2id = {}
    regions = []
    cur = None
    for i in range(k, kend):
        x = ev[i]
        t = x[1]
        if t == 'F':
            inst2id[x[3]] = int(x[2])
        elif t == 'EB':
            cur = {'pushes0': [], 'events': [], 'new': []}
            regions.append(cur)
        elif cur is not None and t == 'PU':
            node = x[4]
            rec = ('PU', x[2], x[3], x[4:])
            if not any(ev_[0] == 'PO' for ev_ in cur['events']):
                cur['pushes0'].append(rec)
            cur['events'].append(rec)
        elif cur is not None and t == 'PO':
            cur['events'].append(('PO', x[2], x[3:]))
        elif cur is not None and t == 'NW':
            cur['events'].append(('NW', x[2], int(x[3])))
            cur['new'].append(int(x[3]))
    if a.contains is not None:
        sel = [r for r in regions if a.contains in r['new']]
    elif a.region is not None:
        sel = [regions[a.region]]
    else:
        sel = regions
    nodename = {}

    def desc(info):
        # info: node, kind, inst, op, deg, flags
        node = info[0]
        if len(info) < 6:
            return node + ' ?'
        kind, inst, op = info[1], info[2], info[3]
        old = inst2id.get(inst)
        nm = nodename.get(node, '')
        if kind != '1':
            return '%s leaf(k%s)' % (node[-4:], kind)
        o2 = pre2.get(old)
        return '%s op%s old=%s%s %s' % (node[-4:], op, old, '' if not o2 else '[%s:%d]' % (o2[0], o2[1]), nm)

    for r in sel:
        print('=== region: %d pops, new ids %s' % (sum(1 for x in r['events'] if x[0] == 'PO'), r['new'][:60]))
        # name nodes by the new id they produce
        last = None
        for x in r['events']:
            if x[0] == 'PO':
                last = x[2][0]
            elif x[0] == 'NW' and last:
                fin = pre3.get(x[2])
                nodename[last] = '-> new %d %s' % (x[2], (fin[0] + ':' + str(fin[1]) + ' ' + fin[2][:60]) if fin else '')
        print(' initial stack (bottom..top):')
        for p in r['pushes0']:
            print('   %s %s' % (p[1], desc(p[3])))
        for x in r['events']:
            if x[0] == 'PO':
                print(' POP %s %s' % (x[1], desc(x[2])))
            elif x[0] == 'PU' and x not in r['pushes0']:
                print('      push %s %s' % (x[1], desc(x[3])))


if __name__ == '__main__':
    main()
